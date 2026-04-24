/*
 * netdump.c
 *
 * A FreeBSD-style, expanded, single-file network monitoring agent.
 *
 * Target: FreeBSD 14.3 coding style (K&R braces, tabs, short names, small funcs).
 * - Uses libpcap for capture
 * - Per-flow aggregation with slab pool
 * - Bounded UI queue (ncurses) optional
 * - Trace worker with rate limits and policy checks
 * - Count-min sketch fallback
 * - Forensic snippet capture with privacy defaults
 * - Simple config loader and selftest
 *
 * Build example:
 *   cc -O2 -std=c11 -pthread -lncurses -lpcap -o netdump netdump.c
 *
 * Notes:
 * - This file is intentionally long and verbose to illustrate modularization,
 *   FreeBSD-style formatting, and many small helper functions.
 * - Review and adapt before production use.
 */

#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <sys/types.h>
#include <pcap.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <ncurses.h>
#include <stdarg.h>
#include <fcntl.h>

/*
 * Configuration constants
 */
#define SNAPLEN			65535
#define PROMISC			1
#define TIMEOUT_MS		1000

#define FLOW_TABLE_SIZE		16384
#define FLOW_TABLE_MASK		(FLOW_TABLE_SIZE - 1)

#define AGG_SEC			1

#define MIN_SAMPLE		1
#define MAX_SAMPLE		1000

#define XPKT			1000
#define YREP			3
#define FLOW_TTL		300

#define TRACE_MAX_CONC		4
#define TRACE_COOLDOWN		300
#define TRACE_MAX_TTL		16
#define TRACE_HOURLY_LIMIT	10

#define UNIX_SOCK_PATH		"/tmp/netdump.sock"
#define HTTP_PORT		18080

#define UI_QSZ			256
#define SNIP_N			16
#define SNIP_SZ			128

#define POOL_SZ			65536

#define SK_W			2048
#define SK_D			4

/*
 * Basic helpers and logging
 */
static void
logmsg(const char *lvl, const char *fmt, ...)
{
	char ts[64];
	time_t t;
	struct tm tm;
	va_list ap;

	t = time(NULL);
	gmtime_r(&t, &tm);
	strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%SZ", &tm);

	fprintf(stderr, "%s %s: ", ts, lvl);
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fprintf(stderr, "\n");
	fflush(stderr);
}

static void
safe_strncpy(char *dst, const char *src, size_t n)
{
	size_t l;

	if (dst == NULL || n == 0)
		return;
	if (src == NULL) {
		dst[0] = '\0';
		return;
	}
	l = strnlen(src, n - 1);
	memcpy(dst, src, l);
	dst[l] = '\0';
}

/*
 * Basic types (no typedefs)
 * Use plain C types: unsigned int, unsigned short, unsigned char, long long
 */

/*
 * Flow key and flow entry
 */
struct flow_key {
	unsigned int src;
	unsigned int dst;
	unsigned short sport;
	unsigned short dport;
	unsigned char proto;
};

struct snippet {
	time_t ts;
	unsigned short len;
	unsigned char data[SNIP_SZ];
};

struct flow {
	struct flow_key key;
	unsigned long long bytes;
	unsigned long long pkts;
	unsigned long long last[YREP];
	int idx;
	int repeat_count;
	time_t last_seen;
	time_t last_traced;
	struct snippet snips[SNIP_N];
	struct flow *next;
};

/*
 * Global config struct
 */
struct cfg {
	char iface[64];
	char outdir[256];
	int no_ui;
	int allow_payload;
	int verbose;
	char cfgpath[256];
};

static struct cfg cfg = {
	.iface = "",
	.outdir = "./",
	.no_ui = 0,
	.allow_payload = 0,
	.verbose = 0,
	.cfgpath = "/etc/netdump.conf"
};

/*
 * Pool allocator for flow entries
 */
static struct flow *pool = NULL;
static struct flow *free_list = NULL;
static pthread_mutex_t pool_mtx = PTHREAD_MUTEX_INITIALIZER;

static void
pool_init(void)
{
	size_t i;

	pthread_mutex_lock(&pool_mtx);
	if (pool != NULL) {
		pthread_mutex_unlock(&pool_mtx);
		return;
	}
	pool = calloc(POOL_SZ, sizeof(struct flow));
	if (pool == NULL) {
		logmsg("ERR", "pool allocation failed");
		pthread_mutex_unlock(&pool_mtx);
		return;
	}
	for (i = 0; i < POOL_SZ - 1; i++)
		pool[i].next = &pool[i + 1];
	free_list = &pool[0];
	pthread_mutex_unlock(&pool_mtx);
}

static struct flow *
pool_get(void)
{
	struct flow *f;

	pthread_mutex_lock(&pool_mtx);
	f = free_list;
	if (f != NULL)
		free_list = f->next;
	pthread_mutex_unlock(&pool_mtx);
	if (f != NULL)
		memset(f, 0, sizeof(*f));
	return f;
}

static void
pool_put(struct flow *f)
{
	if (f == NULL)
		return;
	pthread_mutex_lock(&pool_mtx);
	f->next = free_list;
	free_list = f;
	pthread_mutex_unlock(&pool_mtx);
}

/*
 * Flow table (hash table)
 */
static struct flow *flow_table[FLOW_TABLE_SIZE];
static pthread_mutex_t flow_mtx = PTHREAD_MUTEX_INITIALIZER;

static unsigned int
fk_hash(const struct flow_key *k)
{
	unsigned int h;

	h = k->dst ^ (k->src << 1) ^ ((unsigned int)k->sport << 16) ^
	    ((unsigned int)k->dport << 8) ^ ((unsigned int)k->proto * 0x9e3779b1u);
	h ^= h >> 16;
	return h & FLOW_TABLE_MASK;
}

static struct flow *
flow_get_or_create(const struct flow_key *k)
{
	unsigned int idx;
	struct flow *e;

	if (k == NULL)
		return NULL;
	pool_init();
	idx = fk_hash(k);
	pthread_mutex_lock(&flow_mtx);
	e = flow_table[idx];
	while (e != NULL) {
		if (memcmp(&e->key, k, sizeof(*k)) == 0) {
			e->last_seen = time(NULL);
			pthread_mutex_unlock(&flow_mtx);
			return e;
		}
		e = e->next;
	}
	e = pool_get();
	if (e == NULL) {
		pthread_mutex_unlock(&flow_mtx);
		return NULL;
	}
	e->key = *k;
	e->last_seen = time(NULL);
	e->next = flow_table[idx];
	flow_table[idx] = e;
	pthread_mutex_unlock(&flow_mtx);
	return e;
}

static void
flow_prune(void)
{
	size_t i;
	time_t now;

	now = time(NULL);
	pthread_mutex_lock(&flow_mtx);
	for (i = 0; i < FLOW_TABLE_SIZE; i++) {
		struct flow **pp = &flow_table[i];
		while (*pp != NULL) {
			struct flow *f = *pp;
			if (now - f->last_seen > FLOW_TTL) {
				*pp = f->next;
				pool_put(f);
			} else
				pp = &f->next;
		}
	}
	pthread_mutex_unlock(&flow_mtx);
}

/*
 * Count-min sketch fallback
 */
static unsigned int sketch[SK_D][SK_W];

static void
sk_add(const struct flow_key *k, unsigned int v)
{
	int d;

	for (d = 0; d < SK_D; d++) {
		unsigned int h = (fk_hash(k) + (unsigned int)d * 2654435761u) % SK_W;
		__sync_fetch_and_add(&sketch[d][h], v);
	}
}

static unsigned int
sk_est(const struct flow_key *k)
{
	int d;
	unsigned int m = ~0u;

	for (d = 0; d < SK_D; d++) {
		unsigned int h = (fk_hash(k) + (unsigned int)d * 2654435761u) % SK_W;
		unsigned int v = sketch[d][h];
		if (v < m)
			m = v;
	}
	if (m == ~0u)
		return 0;
	return m;
}

/*
 * UI queue (bounded ring)
 */
struct ui_msg {
	char **lines;
	int n;
};

static struct ui_msg *ui_q[UI_QSZ];
static int ui_qh = 0;
static int ui_qt = 0;
static int ui_qc = 0;
static pthread_mutex_t ui_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ui_cv = PTHREAD_COND_INITIALIZER;
static unsigned int ui_drops = 0;

/*
 * Minimal ncurses UI context
 */
struct ui_ctx {
	WINDOW *hdr;
	WINDOW *status;
	WINDOW *main;
	WINDOW *ins;
	WINDOW *log;
	int rows;
	int cols;
};

static struct ui_ctx *ui_ctxp = NULL;

static void
ui_enqueue(struct ui_msg *m)
{
	pthread_mutex_lock(&ui_mtx);
	if (ui_qc < UI_QSZ) {
		ui_q[ui_qt] = m;
		ui_qt = (ui_qt + 1) % UI_QSZ;
		ui_qc++;
		pthread_cond_signal(&ui_cv);
	} else {
		ui_drops++;
		if (m) {
			int i;
			for (i = 0; i < m->n; i++)
				free(m->lines[i]);
			free(m->lines);
			free(m);
		}
	}
	pthread_mutex_unlock(&ui_mtx);
}

static struct ui_msg *
ui_dequeue(void)
{
	struct ui_msg *m;

	pthread_mutex_lock(&ui_mtx);
	while (ui_qc == 0 && ui_ctxp != NULL)
		pthread_cond_wait(&ui_cv, &ui_mtx);
	if (ui_ctxp == NULL && ui_qc == 0) {
		pthread_mutex_unlock(&ui_mtx);
		return NULL;
	}
	m = ui_q[ui_qh];
	ui_qh = (ui_qh + 1) % UI_QSZ;
	ui_qc--;
	pthread_mutex_unlock(&ui_mtx);
	return m;
}

static struct ui_ctx *
ui_init(void)
{
	struct ui_ctx *u;

	u = calloc(1, sizeof(*u));
	if (u == NULL)
		return NULL;
	initscr();
	noecho();
	cbreak();
	start_color();
	use_default_colors();
	getmaxyx(stdscr, u->rows, u->cols);
	init_pair(1, COLOR_WHITE, COLOR_BLUE);
	init_pair(2, COLOR_GREEN, -1);
	init_pair(3, COLOR_YELLOW, -1);
	init_pair(4, COLOR_RED, -1);
	u->hdr = newwin(3, u->cols, 0, 0);
	wbkgd(u->hdr, COLOR_PAIR(1));
	mvwprintw(u->hdr, 1, 2, "netdump");
	wrefresh(u->hdr);
	u->status = newwin(1, u->cols, u->rows - 1, 0);
	wbkgd(u->status, COLOR_PAIR(1));
	wrefresh(u->status);
	u->main = newwin(u->rows - 4, u->cols - 30, 3, 0);
	box(u->main, 0, 0);
	mvwprintw(u->main, 0, 2, "packets");
	wrefresh(u->main);
	u->ins = newwin(u->rows - 4, 30, 3, u->cols - 30);
	box(u->ins, 0, 0);
	mvwprintw(u->ins, 0, 2, "inspector");
	wrefresh(u->ins);
	u->log = newwin(6, u->cols - 32, u->rows - 10, 1);
	scrollok(u->log, TRUE);
	wrefresh(u->log);
	return u;
}

static void
ui_shutdown(void)
{
	if (ui_ctxp == NULL)
		return;
	delwin(ui_ctxp->hdr);
	delwin(ui_ctxp->status);
	delwin(ui_ctxp->main);
	delwin(ui_ctxp->ins);
	delwin(ui_ctxp->log);
	endwin();
	free(ui_ctxp);
	ui_ctxp = NULL;
}

/*
 * UI update helpers
 */
static void
ui_update_status(const char *s, int sample, double bps)
{
	if (ui_ctxp == NULL)
		return;
	werase(ui_ctxp->status);
	wattron(ui_ctxp->status, COLOR_PAIR(1));
	mvwprintw(ui_ctxp->status, 0, 1, "state:%s sample:%d bps:%.2fMB/s drops:%u",
	    s, sample, bps / 1024.0 / 1024.0, ui_drops);
	wattroff(ui_ctxp->status, COLOR_PAIR(1));
	wrefresh(ui_ctxp->status);
}

static void
ui_update_main(const char **lines, int n)
{
	int i;

	if (ui_ctxp == NULL)
		return;
	werase(ui_ctxp->main);
	box(ui_ctxp->main, 0, 0);
	mvwprintw(ui_ctxp->main, 0, 2, "packets");
	for (i = 0; i < n && i < ui_ctxp->rows - 6; i++)
		mvwprintw(ui_ctxp->main, 1 + i, 2, "%s", lines[i]);
	wrefresh(ui_ctxp->main);
}

static void
ui_update_ins(const char *title, const char **kv, int n)
{
	int i;

	if (ui_ctxp == NULL)
		return;
	werase(ui_ctxp->ins);
	box(ui_ctxp->ins, 0, 0);
	mvwprintw(ui_ctxp->ins, 0, 2, "%s", title);
	for (i = 0; i < n && i < ui_ctxp->rows - 6; i++)
		mvwprintw(ui_ctxp->ins, 1 + i, 2, "%s", kv[i]);
	wrefresh(ui_ctxp->ins);
}

/*
 * UI worker
 */
static void *
ui_worker(void *arg)
{
	(void)arg;
	while (ui_ctxp != NULL) {
		struct ui_msg *m = ui_dequeue();
		if (m == NULL)
			break;
		ui_update_main((const char **)m->lines, m->n);
		{
			int i;
			for (i = 0; i < m->n; i++)
				free(m->lines[i]);
			free(m->lines);
			free(m);
		}
	}
	return NULL;
}

/*
 * Trace queue and worker
 */
struct trace_task {
	struct flow_key key;
	struct trace_task *next;
};

static struct trace_task *trace_head = NULL;
static struct trace_task *trace_tail = NULL;
static pthread_mutex_t trace_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t trace_cv = PTHREAD_COND_INITIALIZER;
static int trace_conc = 0;
static int trace_hour = 0;
static time_t trace_hour_start = 0;

static void
trace_enqueue(const struct flow_key *k)
{
	struct trace_task *t;

	if (k == NULL)
		return;
	t = malloc(sizeof(*t));
	if (t == NULL)
		return;
	t->key = *k;
	t->next = NULL;
	pthread_mutex_lock(&trace_mtx);
	if (trace_head == NULL)
		trace_head = t;
	else
		trace_tail->next = t;
	trace_tail = t;
	pthread_cond_signal(&trace_cv);
	pthread_mutex_unlock(&trace_mtx);
}

static struct trace_task *
trace_dequeue(void)
{
	struct trace_task *t;
	int running = 1;

	pthread_mutex_lock(&trace_mtx);
	while (trace_head == NULL && running)
		pthread_cond_wait(&trace_cv, &trace_mtx);
	if (trace_head == NULL) {
		pthread_mutex_unlock(&trace_mtx);
		return NULL;
	}
	t = trace_head;
	trace_head = t->next;
	if (trace_head == NULL)
		trace_tail = NULL;
	pthread_mutex_unlock(&trace_mtx);
	return t;
}

/*
 * Policy: allow trace (simple private-range check)
 */
static int
allow_trace(unsigned int dst_be)
{
	unsigned int ip = ntohl(dst_be);

	if ((ip >> 24) == 10)
		return 0;
	if ((ip >> 20) == 0xAC1)
		return 0;
	if ((ip >> 16) == 0xC0A8)
		return 0;
	if ((ip >> 24) >= 224)
		return 0;
	return 1;
}

/*
 * Do traceroute (fork/exec)
 */
static void
do_traceroute(unsigned int dst_be)
{
	char ipbuf[INET_ADDRSTRLEN];
	struct in_addr ina;
	time_t now;

	ina.s_addr = dst_be;
	if (inet_ntop(AF_INET, &ina, ipbuf, sizeof(ipbuf)) == NULL)
		strlcpy(ipbuf, "0.0.0.0", sizeof(ipbuf));
	now = time(NULL);
	if (trace_hour_start == 0 || now - trace_hour_start >= 3600) {
		trace_hour_start = now;
		trace_hour = 0;
	}
	if (trace_hour >= TRACE_HOURLY_LIMIT) {
		logmsg("WARN", "trace hourly cap reached skip %s", ipbuf);
		return;
	}
	pthread_mutex_lock(&trace_mtx);
	if (trace_conc >= TRACE_MAX_CONC) {
		pthread_mutex_unlock(&trace_mtx);
		logmsg("WARN", "trace concurrency limit skip %s", ipbuf);
		return;
	}
	trace_conc++;
	trace_hour++;
	pthread_mutex_unlock(&trace_mtx);

	pid_t pid = fork();
	if (pid < 0) {
		logmsg("ERR", "fork failed for traceroute %s", ipbuf);
		pthread_mutex_lock(&trace_mtx);
		trace_conc--;
		pthread_mutex_unlock(&trace_mtx);
		return;
	}
	if (pid == 0) {
		char ttlarg[16], qarg[8];
		snprintf(ttlarg, sizeof(ttlarg), "-m%d", TRACE_MAX_TTL);
		snprintf(qarg, sizeof(qarg), "-q%d", 1);
		execlp("traceroute", "traceroute", "-n", ttlarg, qarg, ipbuf, (char *)NULL);
		_exit(127);
	} else {
		int st;
		waitpid(pid, &st, 0);
		logmsg("INFO", "traceroute done %s", ipbuf);
		pthread_mutex_lock(&trace_mtx);
		trace_conc--;
		pthread_mutex_unlock(&trace_mtx);
	}
}

/*
 * Trace worker
 */
static void *
trace_worker(void *arg)
{
	(void)arg;
	while (running) {
		struct trace_task *t = trace_dequeue();
		if (t == NULL)
			break;
		{
			struct flow_key k = t->key;
			free(t);
			int do_it = 1;
			pthread_mutex_lock(&flow_mtx);
			{
				struct flow *f = flow_table[fk_hash(&k)];
				while (f != NULL) {
					if (memcmp(&f->key, &k, sizeof(k)) == 0) {
						time_t now = time(NULL);
						if (now - f->last_traced < TRACE_COOLDOWN)
							do_it = 0;
						else
							f->last_traced = now;
						break;
					}
					f = f->next;
				}
			}
			pthread_mutex_unlock(&flow_mtx);
			if (do_it && allow_trace(k.dst))
				do_traceroute(k.dst);
		}
	}
	return NULL;
}

/*
 * Forensic writer (bounded)
 */
static void
write_forensic(struct flow *f)
{
	char fname[512];
	char ipbuf[INET_ADDRSTRLEN];
	struct in_addr ina;
	time_t now;
	int i;

	if (f == NULL)
		return;
	ina.s_addr = f->key.dst;
	if (inet_ntop(AF_INET, &ina, ipbuf, sizeof(ipbuf)) == NULL)
		strlcpy(ipbuf, "0.0.0.0", sizeof(ipbuf));
	now = time(NULL);
	snprintf(fname, sizeof(fname), "%s/forensic_%s_%ld.txt", cfg.outdir, ipbuf, (long)now);
	{
		mode_t old = umask(0077);
		FILE *fp = fopen(fname, "w");
		umask(old);
		if (fp == NULL) {
			logmsg("WARN", "forensic open fail %s: %s", fname, strerror(errno));
			return;
		}
		fprintf(fp, "dst=%s dport=%u proto=%u time=%ld\n",
		    ipbuf, ntohs(f->key.dport), f->key.proto, (long)now);
		for (i = 0; i < SNIP_N; i++) {
			if (f->snips[i].ts) {
				fprintf(fp, "snip %d ts=%ld len=%u\n", i, (long)f->snips[i].ts, (unsigned)f->snips[i].len);
				if (cfg.allow_payload) {
					int j;
					fprintf(fp, "data:");
					for (j = 0; j < f->snips[i].len; j++)
						fprintf(fp, "%02x", f->snips[i].data[j]);
					fprintf(fp, "\n");
				} else {
					unsigned int h = 2166136261u;
					int j;
					for (j = 0; j < f->snips[i].len; j++)
						h = (h ^ f->snips[i].data[j]) * 16777619u;
					fprintf(fp, "hash:%08x\n", h);
				}
			}
		}
		fclose(fp);
	}
	logmsg("INFO", "forensic written %s", fname);
}

/*
 * Controller: EMA, state machine, sampling
 */
static volatile int running = 1;
static int sample_rate = 1;
static unsigned long long total_bytes = 0;
static unsigned long long total_pkts = 0;
static pthread_mutex_t stats_mtx = PTHREAD_MUTEX_INITIALIZER;

static void
controller_tick(void)
{
	static double ema_b = 0.0, ema_p = 0.0;
	const double a = 0.3;
	unsigned long long b, p;
	double bps, pps;
	int state = 0;
	int cnt = 0;
	int i;

	b = __atomic_exchange_n(&total_bytes, 0, __ATOMIC_RELAXED);
	p = __atomic_exchange_n(&total_pkts, 0, __ATOMIC_RELAXED);
	bps = (double)b / AGG_SEC;
	pps = (double)p / AGG_SEC;
	if (ema_b == 0.0) {
		ema_b = bps;
		ema_p = pps;
	} else {
		ema_b = a * bps + (1 - a) * ema_b;
		ema_p = a * pps + (1 - a) * ema_p;
	}
	{
		double score = ema_b + ema_p * 1000.0;
		if (score < 1.0 * 1024 * 1024)
			state = 0;
		else if (score < 50.0 * 1024 * 1024)
			state = 1;
		else if (score < 200.0 * 1024 * 1024)
			state = 2;
		else
			state = 3;
		if (state == 0) sample_rate = 1;
		else if (state == 1) sample_rate = 5;
		else if (state == 2) sample_rate = 50;
		else sample_rate = 200;
		if (sample_rate < MIN_SAMPLE) sample_rate = MIN_SAMPLE;
		if (sample_rate > MAX_SAMPLE) sample_rate = MAX_SAMPLE;
	}
	pthread_mutex_lock(&flow_mtx);
	for (i = 0; i < FLOW_TABLE_SIZE; i++)
		if (flow_table[i] != NULL)
			cnt++;
	pthread_mutex_unlock(&flow_mtx);
	/* UI update */
	if (ui_ctxp != NULL) {
		char *l0 = malloc(128);
		char *l1 = malloc(128);
		if (l0 && l1) {
			snprintf(l0, 128, "bps: %.2f MB/s", ema_b / 1024.0 / 1024.0);
			snprintf(l1, 128, "pps: %.0f sample:%d flows:%d", ema_p, sample_rate, cnt);
			struct ui_msg *m = malloc(sizeof(*m));
			m->n = 2;
			m->lines = malloc(sizeof(char *) * 2);
			m->lines[0] = l0;
			m->lines[1] = l1;
			ui_enqueue(m);
		} else {
			free(l0);
			free(l1);
		}
	}
}

/*
 * Controller thread
 */
static void *
controller_thread(void *arg)
{
	(void)arg;
	int tick = 0;

	while (running) {
		sleep(AGG_SEC);
		controller_tick();
		tick++;
		if (tick % 60 == 0) {
			pthread_mutex_lock(&flow_mtx);
			{
				int i;
				time_t now = time(NULL);
				for (i = 0; i < FLOW_TABLE_SIZE; i++) {
					struct flow *f = flow_table[i];
					while (f != NULL) {
						unsigned long long cnt = f->pkts;
						f->last[f->idx] = cnt;
						f->idx = (f->idx + 1) % YREP;
						{
							int j, consec = 0;
							for (j = 0; j < YREP; j++)
								if (f->last[j] >= XPKT)
									consec++;
							if (consec >= YREP) {
								f->repeat_count = consec;
								if (allow_trace(f->key.dst))
									trace_enqueue(&f->key);
								write_forensic(f);
							} else
								f->repeat_count = 0;
						}
						f->pkts = 0;
						f->bytes = 0;
						f = f->next;
					}
				}
			}
			pthread_mutex_unlock(&flow_mtx);
			flow_prune();
		}
	}
	return NULL;
}

/*
 * Packet parsing and capture
 */
static int
parse_ipv4(const unsigned char *pkt, unsigned int caplen, struct flow_key *out)
{
	const unsigned char *eth;
	unsigned short ethertype;
	const unsigned char *pl;
	unsigned int plen;
	unsigned char vihl;
	unsigned int ihl;
	unsigned char proto;
	unsigned int src, dst;
	unsigned short sport = 0, dport = 0;

	if (pkt == NULL || out == NULL || caplen < 14 + 20)
		return -1;
	eth = pkt;
	ethertype = (eth[12] << 8) | eth[13];
	pl = pkt + 14;
	plen = caplen - 14;
	if (ethertype == 0x8100) {
		if (plen < 4)
			return -1;
		ethertype = (pl[2] << 8) | pl[3];
		pl += 4;
		plen -= 4;
	}
	if (ethertype != 0x0800)
		return -1;
	if (plen < 20)
		return -1;
	vihl = pl[0];
	ihl = (vihl & 0x0f) * 4;
	if (ihl < 20 || ihl > plen)
		return -1;
	proto = pl[9];
	memcpy(&src, pl + 12, 4);
	memcpy(&dst, pl + 16, 4);
	src = ntohl(src);
	dst = ntohl(dst);
	if ((proto == 6 || proto == 17) && plen >= ihl + 4) {
		memcpy(&sport, pl + ihl, 2);
		memcpy(&dport, pl + ihl + 2, 2);
		sport = ntohs(sport);
		dport = ntohs(dport);
	}
	out->src = src;
	out->dst = dst;
	out->sport = sport;
	out->dport = dport;
	out->proto = proto;
	return 0;
}

static void
pcap_cb(unsigned char *user, const struct pcap_pkthdr *h, const unsigned char *bytes)
{
	struct flow_key k;
	struct flow *f;

	(void)user;
	if (h == NULL || bytes == NULL)
		return;
	if (h->caplen < 14)
		return;
	static unsigned int ctr = 0;
	ctr++;
	if (ctr % sample_rate != 0)
		return;
	__atomic_fetch_add(&total_bytes, h->caplen, __ATOMIC_RELAXED);
	__atomic_fetch_add(&total_pkts, 1, __ATOMIC_RELAXED);
	if (parse_ipv4(bytes, h->caplen, &k) != 0)
		return;
	/* sketch fallback not implemented in this minimal example; keep exact */
	f = flow_get_or_create(&k);
	if (f == NULL)
		return;
	__sync_fetch_and_add(&f->pkts, 1);
	__sync_fetch_and_add(&f->bytes, h->caplen);
	if ((rand() & 0xFF) == 0) {
		int idx = rand() % SNIP_N;
		struct snippet *s = &f->snips[idx];
		s->ts = time(NULL);
		s->len = (h->caplen > SNIP_SZ) ? SNIP_SZ : (unsigned short)h->caplen;
		memcpy(s->data, bytes, s->len);
	}
}

/*
 * UNIX control socket (simple)
 */
static void *
unix_sock_thread(void *arg)
{
	int s, c;
	struct sockaddr_un sa;
	char buf[512];
	int n;

	(void)arg;
	s = socket(AF_UNIX, SOCK_STREAM, 0);
	if (s < 0) {
		logmsg("ERR", "unix socket create failed: %s", strerror(errno));
		return NULL;
	}
	unlink(UNIX_SOCK_PATH);
	memset(&sa, 0, sizeof(sa));
	sa.sun_family = AF_UNIX;
	strlcpy(sa.sun_path, UNIX_SOCK_PATH, sizeof(sa.sun_path));
	if (bind(s, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
		logmsg("ERR", "unix bind failed: %s", strerror(errno));
		close(s);
		return NULL;
	}
	chmod(UNIX_SOCK_PATH, 0600);
	listen(s, 5);
	while (running) {
		c = accept(s, NULL, NULL);
		if (c < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		n = read(c, buf, sizeof(buf) - 1);
		if (n > 0) {
			buf[n] = '\0';
			if (strncmp(buf, "status", 6) == 0) {
				dprintf(c, "sample=%d drops=%u\n", sample_rate, ui_drops);
			} else if (strncmp(buf, "set-sample ", 11) == 0) {
				int v = atoi(buf + 11);
				if (v >= MIN_SAMPLE && v <= MAX_SAMPLE) {
					sample_rate = v;
					dprintf(c, "ok\n");
				} else
					dprintf(c, "err\n");
			} else
				dprintf(c, "unknown\n");
		}
		close(c);
	}
	close(s);
	unlink(UNIX_SOCK_PATH);
	return NULL;
}

/*
 * Tiny HTTP status server (loopback only)
 */
static void *
http_thread(void *arg)
{
	int s, c;
	struct sockaddr_in sa;
	char resp[1024];
	int len;

	(void)arg;
	s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0) {
		logmsg("ERR", "http socket create failed");
		return NULL;
	}
	memset(&sa, 0, sizeof(sa));
	sa.sin_family = AF_INET;
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sa.sin_port = htons(HTTP_PORT);
	if (bind(s, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
		logmsg("ERR", "http bind failed");
		close(s);
		return NULL;
	}
	listen(s, 5);
	while (running) {
		c = accept(s, NULL, NULL);
		if (c < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		len = snprintf(resp, sizeof(resp),
		    "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n\r\n{\"sample\":%d,\"drops\":%u}\n",
		    sample_rate, ui_drops);
		write(c, resp, len);
		close(c);
	}
	close(s);
	return NULL;
}

/*
 * Config loader (simple key=value)
 */
static void
cfg_load(const char *path)
{
	FILE *f;
	char line[512];
	char key[128], val[256];

	if (path == NULL)
		return;
	f = fopen(path, "r");
	if (f == NULL) {
		logmsg("INFO", "config %s not found", path);
		return;
	}
	while (fgets(line, sizeof(line), f) != NULL) {
		char *p = line;
		while (*p == ' ' || *p == '\t')
			p++;
		if (*p == '#' || *p == '\n' || *p == '\0')
			continue;
		if (sscanf(p, "%127[^=]=%255s", key, val) == 2) {
			if (strcmp(key, "iface") == 0)
				safe_strncpy(cfg.iface, val, sizeof(cfg.iface));
			else if (strcmp(key, "outdir") == 0)
				safe_strncpy(cfg.outdir, val, sizeof(cfg.outdir));
			else if (strcmp(key, "no_ui") == 0)
				cfg.no_ui = atoi(val);
			else if (strcmp(key, "allow_payload") == 0)
				cfg.allow_payload = atoi(val);
			else if (strcmp(key, "verbose") == 0)
				cfg.verbose = atoi(val);
		}
	}
	fclose(f);
}

/*
 * Selftest (minimal)
 */
static int
selftest(void)
{
	unsigned char pkt[64];
	struct flow_key k;

	memset(pkt, 0, sizeof(pkt));
	pkt[12] = 0x08;
	pkt[13] = 0x00;
	pkt[14] = 0x45;
	pkt[15] = 0x00;
	pkt[23] = 6;
	pkt[26] = 192;
	pkt[27] = 168;
	pkt[28] = 0;
	pkt[29] = 1;
	pkt[30] = 192;
	pkt[31] = 168;
	pkt[32] = 0;
	pkt[33] = 2;
	if (parse_ipv4(pkt, sizeof(pkt), &k) != 0) {
		fprintf(stderr, "selftest: parse failed\n");
		return 1;
	}
	pool_init();
	{
		struct flow *f = pool_get();
		if (f == NULL) {
			fprintf(stderr, "selftest: pool_get failed\n");
			return 1;
		}
		pool_put(f);
	}
	fprintf(stderr, "selftest: ok\n");
	return 0;
}

/*
 * Signal handler
 */
static void
sigint_handler(int sig)
{
	(void)sig;
	running = 0;
	pthread_cond_broadcast(&ui_cv);
	pthread_cond_broadcast(&trace_cv);
}

/*
 * Main
 */
int
main(int argc, char **argv)
{
	char *dev;
	char errbuf[PCAP_ERRBUF_SIZE];
	int no_ui = 0;
	int do_self = 0;
	int i;
	pcap_t *pc;
	pthread_t t_ctrl, t_trace, t_unix, t_http, t_ui;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--no-ui") == 0)
			no_ui = 1;
		else if (strcmp(argv[i], "--selftest") == 0)
			do_self = 1;
		else if (strcmp(argv[i], "-c") == 0 && i + 1 < argc)
			safe_strncpy(cfg.cfgpath, argv[++i], sizeof(cfg.cfgpath));
		else if (strcmp(argv[i], "-v") == 0)
			cfg.verbose = 1;
	}

	if (do_self)
		return selftest();

	cfg_load(cfg.cfgpath);

	signal(SIGINT, sigint_handler);
	signal(SIGTERM, sigint_handler);

	pool_init();

	if (cfg.iface[0] != '\0')
		dev = strdup(cfg.iface);
	else {
		dev = pcap_lookupdev(errbuf);
		if (dev == NULL) {
			logmsg("ERR", "pcap_lookupdev failed: %s", errbuf);
			return 1;
		}
	}

	logmsg("INFO", "using device %s", dev);

	pc = pcap_open_live(dev, SNAPLEN, PROMISC, TIMEOUT_MS, errbuf);
	if (pc == NULL) {
		logmsg("ERR", "pcap_open_live failed: %s", errbuf);
		free(dev);
		return 1;
	}

	if (pthread_create(&t_ctrl, NULL, controller_thread, NULL) != 0)
		logmsg("ERR", "pthread_create controller failed");
	if (pthread_create(&t_trace, NULL, trace_worker, NULL) != 0)
		logmsg("ERR", "pthread_create trace failed");
	if (pthread_create(&t_unix, NULL, unix_sock_thread, NULL) != 0)
		logmsg("ERR", "pthread_create unix socket failed");
	if (pthread_create(&t_http, NULL, http_thread, NULL) != 0)
		logmsg("ERR", "pthread_create http failed");

	if (!no_ui) {
		ui_ctxp = ui_init();
		if (pthread_create(&t_ui, NULL, ui_worker, NULL) != 0)
			logmsg("ERR", "pthread_create ui failed");
	} else
		ui_ctxp = NULL;

#ifdef PCAP_GET_SELECTABLE_FD
	{
		int fd = pcap_get_selectable_fd(pc);
		if (fd >= 0) {
			fd_set rf;
			while (running) {
				FD_ZERO(&rf);
				FD_SET(fd, &rf);
				{
					struct timeval tv = { 1, 0 };
					int r = select(fd + 1, &rf, NULL, NULL, &tv);
					if (r > 0 && FD_ISSET(fd, &rf))
						pcap_dispatch(pc, 100, pcap_cb, NULL);
				}
			}
		} else {
			while (running) {
				pcap_dispatch(pc, 100, pcap_cb, NULL);
				usleep(100000);
			}
		}
	}
#else
	while (running) {
		pcap_dispatch(pc, 100, pcap_cb, NULL);
		usleep(100000);
	}
#endif

	running = 0;
	pthread_cond_broadcast(&ui_cv);
	pthread_cond_broadcast(&trace_cv);
	pcap_breakloop(pc);
	pcap_close(pc);
	free(dev);

	pthread_join(t_ctrl, NULL);
	pthread_join(t_trace, NULL);
	pthread_join(t_unix, NULL);
	pthread_join(t_http, NULL);
	if (!no_ui) {
		pthread_join(t_ui, NULL);
		ui_shutdown();
	}

	if (pool != NULL)
		free(pool);

	logmsg("INFO", "exiting");
	return 0;
}

