// firmware_dump.c
// Iteration 2 — Expanded monolithic, deterministic firmware dumper (large LOC).
// Purpose: Build on Iteration 1 with real ROM/SMBIOS/VBT dumping, hashing, JSON report,
// robust logging, CLI, progress display, and deterministic workflows.
// Single-file, Linux-only, no external dependencies, console-based.
// Build: gcc -O2 -Wall -Wextra -std=c11 firmware_dump.c -o firmware_dump
// Run examples:
//   sudo ./firmware_dump --scan --verbose
//   sudo ./firmware_dump --dump-rom --dump-smbios --dump-vbt --outdir ./dumps
//   sudo ./firmware_dump --dump-all --outdir ./dumps --verbose
//
// Philosophy:
// - Deterministic, hardcoded paths, controlled IO, no networking.
// - Clear sectioning, audit-friendly logging, JSON manifest with hashes.
// - No flashing. Read-only tooling. Hardware SPI remains stubs for future iterations.
//
// Scope of Iteration 2 (large LOC):
// - Logging (stderr + file) with levels, timestamps.
// - CLI with action flags: dump rom/smbios/vbt/all.
// - Filesystem helpers: dir ensure, atomic writes, size checks.
// - PCI sysfs enumeration with Intel GPU selector policies.
// - ROM dumping via sysfs rom enable/disable, validation, hash.
// - SMBIOS dumping (copy DMI + entry) with hash + metadata extraction (basic).
// - VBT dumping (debugfs path) with hash + header sniff.
// - Hashing: SHA-256 implementation (pure C).
// - JSON report writer with deterministic order.
// - Progress and hexdump utilities.
// - Comprehensive error taxonomy and exit codes.
// - Extensive comments for audit.
//
// Notes:
// - Some ThinkPad models do not expose iGPU PCI ROM; ROM dump may yield 0 bytes.
// - SMBIOS dump copies tables; parsing is minimal here (version/vendor/name).
// - VBT requires debugfs mounted; otherwise fallback messages.
//
// -----------------------------------------------------------------------------
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>

// =============================================================================
// SECTION 0: constants and configuration (hardcoded, deterministic)
// =============================================================================

static const char *APP_NAME = "firmware_dump";
static const char *APP_VERSION = "0.2-iter2-large";
static const char *DEFAULT_OUTPUT_DIR = "./dumps";
static const char *PCI_ROOT = "/sys/bus/pci/devices";
static const char *SMBIOS_TABLES_DIR = "/sys/firmware/dmi/tables";
static const char *SMBIOS_ENTRY = "/sys/firmware/dmi/tables/smbios_entry_point";
static const char *SMBIOS_DMI   = "/sys/firmware/dmi/tables/DMI";
static const char *DEBUGFS_VBT_PATH = "/sys/kernel/debug/dri/0/i915_vbt";
static const char *DEFAULT_LOG_NAME = "dump.log";
static const char *DEFAULT_JSON_MANIFEST = "manifest.json";

// Exit codes
enum {
    EXIT_OK         = 0,
    EXIT_ARGS       = 2,
    EXIT_FS         = 3,
    EXIT_SCAN       = 4,
    EXIT_ROM        = 5,
    EXIT_SMBIOS     = 6,
    EXIT_VBT        = 7,
    EXIT_INTERNAL   = 8
};

// Status codes (internal result reporting)
typedef enum {
    ST_OK = 0,
    ST_FAIL = -1,
    ST_EMPTY = -2,
    ST_NOT_FOUND = -3,
    ST_NO_ACCESS = -4,
    ST_UNSUPPORTED = -5,
    ST_FS = -6,
} Status;

// Dependencies: file_exists(const char *), is_debugfs_mounted(void)

static void vbt_scan(void) {
    log_info("Debugfs mounted: %s", is_debugfs_mounted() ? "yes" : "no");
    log_info("VBT path: %s (%s)", DEBUGFS_VBT_PATH,
             file_exists(DEBUGFS_VBT_PATH) ? "exists" : "missing");
    if (!file_exists(DEBUGFS_VBT_PATH)) {
        log_info("Tip: mount debugfs with: sudo mount -t debugfs none /sys/kernel/debug");
    }
}


// =============================================================================
// SECTION 1: logging (stderr + file), levels, timestamps
// =============================================================================

static FILE *g_log_file = NULL;
static int g_log_level = 2; // 0=quiet,1=error,2=info,3=debug

static void now_str(char *buf, size_t sz) {
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    strftime(buf, sz, "%Y-%m-%d %H:%M:%S", &tm);
}
static void log_open(const char *outdir) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", outdir, DEFAULT_LOG_NAME);
    g_log_file = fopen(path, "a");
    if (!g_log_file) {
        g_log_file = fopen(DEFAULT_LOG_NAME, "a");
    }
}
static void log_close(void) {
    if (g_log_file) { fclose(g_log_file); g_log_file = NULL; }
}
static void vlog_msg(int level, const char *tag, const char *fmt, va_list ap) {
    if (level > g_log_level) return;
    char ts[64]; now_str(ts, sizeof(ts));
    char line[1024];
    vsnprintf(line, sizeof(line), fmt, ap);
    fprintf(stderr, "[%s] [%s] %s\n", ts, tag, line);
    if (g_log_file) fprintf(g_log_file, "[%s] [%s] %s\n", ts, tag, line);
}
static void log_error(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    vlog_msg(1, "ERROR", fmt, ap);
    va_end(ap);
}
void log_info(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    vlog_msg(2, "INFO", fmt, ap);
    va_end(ap);
}
static void log_debug(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    vlog_msg(3, "DEBUG", fmt, ap);
    va_end(ap);
}

// Dependencies: log_info(const char *, ...), log_error(const char *, ...),
// file_exists(const char *), and constants SMBIOS_TABLES_DIR, SMBIOS_ENTRY, SMBIOS_DMI.

void smbios_scan(void) {
    int any = 0;

    if (file_exists(SMBIOS_TABLES_DIR)) {
        log_info("SMBIOS tables directory present: %s", SMBIOS_TABLES_DIR);
        any++;
    } else {
        log_error("SMBIOS directory missing: %s", SMBIOS_TABLES_DIR);
    }

    log_info("SMBIOS entry: %s (%s)",
             SMBIOS_ENTRY, file_exists(SMBIOS_ENTRY) ? "exists" : "missing");
    log_info("SMBIOS DMI:   %s (%s)",
             SMBIOS_DMI, file_exists(SMBIOS_DMI) ? "exists" : "missing");

    if (file_exists(SMBIOS_ENTRY)) any++;
    if (file_exists(SMBIOS_DMI)) any++;

    if (!any) {
        log_error("No SMBIOS artifacts found; ensure system exposes DMI tables.");
    }
}

// =============================================================================
// SECTION 2: filesystem helpers: dir ensure, exists, atomic write, slurp
// =============================================================================

static int ensure_dir(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) return 0;
        log_error("Path exists but not a directory: %s", path);
        return -1;
    }
    if (mkdir(path, 0755) == 0) return 0;
    log_error("mkdir(%s) failed: %s", path, strerror(errno));
    return -1;
}
int file_exists(const char *path) {
    struct stat st; return stat(path, &st) == 0;
}
int dir_exists(const char *path) {
    struct stat st; return (stat(path, &st) == 0) && S_ISDIR(st.st_mode);
}
off_t file_size(const char *path) {
    struct stat st; if (stat(path, &st) != 0) return -1; return st.st_size;
}
static int atomic_write(const char *dst, const uint8_t *data, size_t len) {
    char tmp[512]; snprintf(tmp, sizeof(tmp), "%s.tmp", dst);
    int fd = open(tmp, O_CREAT | O_TRUNC | O_WRONLY, 0644);
    if (fd < 0) { log_error("open(%s): %s", tmp, strerror(errno)); return -1; }
    size_t off = 0;
    while (off < len) {
        ssize_t w = write(fd, data + off, len - off);
        if (w < 0) { log_error("write(%s): %s", tmp, strerror(errno)); close(fd); return -1; }
        off += (size_t)w;
    }
    if (fsync(fd) != 0) { log_error("fsync(%s): %s", tmp, strerror(errno)); }
    close(fd);
    if (rename(tmp, dst) != 0) { log_error("rename(%s->%s): %s", tmp, dst, strerror(errno)); return -1; }
    return 0;
}
static ssize_t slurp_to_file(const char *src, const char *dst) {
    int in = open(src, O_RDONLY);
    if (in < 0) { log_error("open(%s): %s", src, strerror(errno)); return -1; }
    int out = open(dst, O_CREAT | O_TRUNC | O_WRONLY, 0644);
    if (out < 0) { log_error("open(%s): %s", dst, strerror(errno)); close(in); return -1; }
    unsigned char buf[4096];
    ssize_t total = 0;
    for (;;) {
        ssize_t r = read(in, buf, sizeof(buf));
        if (r < 0) { log_error("read(%s): %s", src, strerror(errno)); break; }
        if (r == 0) break;
        ssize_t w = write(out, buf, r);
        if (w != r) { log_error("write(%s): %s", dst, strerror(errno)); break; }
        total += r;
    }
    fsync(out);
    close(in); close(out);
    return total;
}
static int write_text_file(const char *dst, const char *text) {
    int out = open(dst, O_CREAT | O_TRUNC | O_WRONLY, 0644);
    if (out < 0) { log_error("open(%s): %s", dst, strerror(errno)); return -1; }
    size_t len = strlen(text);
    ssize_t w = write(out, text, len);
    fsync(out);
    close(out);
    if (w != (ssize_t)len) { log_error("write(%s): %s", dst, strerror(errno)); return -1; }
    return 0;
}

// =============================================================================
// SECTION 3: CLI parsing (flags and options)
// =============================================================================

typedef struct {
    const char *outdir;
    int verbose;
    int do_scan;
    int dump_rom;
    int dump_smbios;
    int dump_vbt;
    int dump_all;
    int print_paths;
    int print_versions;
} Options;

static void print_help(void) {
    printf("%s v%s\n", APP_NAME, APP_VERSION);
    printf("Usage: sudo ./firmware_dump [options]\n");
    printf("Options:\n");
    printf("  --outdir PATH     Output directory (default: %s)\n", DEFAULT_OUTPUT_DIR);
    printf("  --verbose         Enable verbose logging\n");
    printf("  --scan            Dry-run: scan PCI/SMBIOS/VBT\n");
    printf("  --dump-rom        Dump Intel GPU PCI option ROM (if exposed)\n");
    printf("  --dump-smbios     Dump SMBIOS tables (entry + DMI)\n");
    printf("  --dump-vbt        Dump Intel VBT (requires debugfs)\n");
    printf("  --dump-all        Perform all supported dumps\n");
    printf("  --paths           Print hardcoded paths\n");
    printf("  --versions        Print tool version\n");
    printf("  --help            Show help\n");
}
static Options parse_args(int argc, char **argv) {
    Options opt = { DEFAULT_OUTPUT_DIR, 0, 0, 0, 0, 0, 0, 0, 0 };
    for (int i=1; i<argc; ++i) {
        if (!strcmp(argv[i], "--outdir") && i+1 < argc) { opt.outdir = argv[++i]; }
        else if (!strcmp(argv[i], "--verbose")) { opt.verbose = 1; }
        else if (!strcmp(argv[i], "--scan")) { opt.do_scan = 1; }
        else if (!strcmp(argv[i], "--dump-rom")) { opt.dump_rom = 1; }
        else if (!strcmp(argv[i], "--dump-smbios")) { opt.dump_smbios = 1; }
        else if (!strcmp(argv[i], "--dump-vbt")) { opt.dump_vbt = 1; }
        else if (!strcmp(argv[i], "--dump-all")) { opt.dump_all = 1; opt.dump_rom=opt.dump_smbios=opt.dump_vbt=1; }
        else if (!strcmp(argv[i], "--paths")) { opt.print_paths = 1; }
        else if (!strcmp(argv[i], "--versions")) { opt.print_versions = 1; }
        else if (!strcmp(argv[i], "--help")) { print_help(); exit(EXIT_OK); }
        else { log_error("Unknown option: %s", argv[i]); print_help(); exit(EXIT_ARGS); }
    }
    return opt;
}

// =============================================================================
// SECTION 4: utilities: progress, hexdump (for validation), time
// =============================================================================

static void progress_print(const char *label, size_t done, size_t total) {
    if (total == 0) { fprintf(stderr, "\r%s: %zu bytes", label, done); return; }
    int pct = (int)((done * 100) / total);
    fprintf(stderr, "\r%-20s %3d%% (%zu/%zu)", label, pct, done, total);
    fflush(stderr);
}
static void hexdump_line(FILE *out, const uint8_t *buf, size_t off, size_t len) {
    fprintf(out, "%08zx  ", off);
    for (size_t i=0; i<16; ++i) {
        if (i < len) fprintf(out, "%02x ", buf[i]);
        else fprintf(out, "   ");
    }
    fprintf(out, " ");
    for (size_t i=0; i<16; ++i) {
        if (i < len) {
            uint8_t c = buf[i];
            fprintf(out, "%c", (c >= 32 && c <= 126) ? c : '.');
        } else fprintf(out, " ");
    }
    fprintf(out, "\n");
}
static void hexdump_file(const char *path, size_t max_lines) {
    FILE *f = fopen(path, "rb"); if (!f) { log_error("hexdump fopen(%s)", path); return; }
    uint8_t buf[16]; size_t off=0; size_t lines=0;
    while (lines < max_lines) {
        size_t r = fread(buf, 1, sizeof(buf), f);
        if (r == 0) break;
        hexdump_line(stdout, buf, off, r);
        off += r; lines++;
    }
    fclose(f);
}

// =============================================================================
// SECTION 5: hashing: SHA-256 implementation (pure C, small, deterministic)
// =============================================================================

typedef struct {
    uint32_t state[8];
    uint64_t bitlen;
    uint8_t data[64];
    size_t datalen;
} SHA256_CTX;

static void sha256_transform(SHA256_CTX *ctx, const uint8_t data[]);
static void sha256_init(SHA256_CTX *ctx) {
    ctx->state[0]=0x6a09e667; ctx->state[1]=0xbb67ae85; ctx->state[2]=0x3c6ef372; ctx->state[3]=0xa54ff53a;
    ctx->state[4]=0x510e527f; ctx->state[5]=0x9b05688c; ctx->state[6]=0x1f83d9ab; ctx->state[7]=0x5be0cd19;
    ctx->bitlen = 0; ctx->datalen = 0;
}
static void sha256_update(SHA256_CTX *ctx, const uint8_t *data, size_t len) {
    for (size_t i=0; i<len; ++i) {
        ctx->data[ctx->datalen++] = data[i];
        if (ctx->datalen == 64) {
            sha256_transform(ctx, ctx->data);
            ctx->bitlen += 512;
            ctx->datalen = 0;
        }
    }
}
static void sha256_final(SHA256_CTX *ctx, uint8_t hash[32]) {
    size_t i = ctx->datalen;
    // Pad
    ctx->data[i++] = 0x80;
    if (i > 56) {
        while (i < 64) ctx->data[i++] = 0x00;
        sha256_transform(ctx, ctx->data);
        i = 0;
    }
    while (i < 56) ctx->data[i++] = 0x00;
    ctx->bitlen += ctx->datalen * 8;
    // Append length
    uint64_t bl = ctx->bitlen;
    for (int j=7; j>=0; --j) ctx->data[i++] = (uint8_t)((bl >> (8*j)) & 0xFF);
    sha256_transform(ctx, ctx->data);
    // Output
    for (i=0; i<4; ++i) {
        hash[i]      = (ctx->state[0] >> (24 - i*8)) & 0xFF;
        hash[i+4]    = (ctx->state[1] >> (24 - i*8)) & 0xFF;
        hash[i+8]    = (ctx->state[2] >> (24 - i*8)) & 0xFF;
        hash[i+12]   = (ctx->state[3] >> (24 - i*8)) & 0xFF;
        hash[i+16]   = (ctx->state[4] >> (24 - i*8)) & 0xFF;
        hash[i+20]   = (ctx->state[5] >> (24 - i*8)) & 0xFF;
        hash[i+24]   = (ctx->state[6] >> (24 - i*8)) & 0xFF;
        hash[i+28]   = (ctx->state[7] >> (24 - i*8)) & 0xFF;
    }
}
#define ROTRIGHT(a,b) (((a) >> (b)) | ((a) << (32-(b))))
#define CH(x,y,z) (((x) & (y)) ^ (~(x) & (z)))
#define MAJ(x,y,z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define EP0(x) (ROTRIGHT(x,2) ^ ROTRIGHT(x,13) ^ ROTRIGHT(x,22))
#define EP1(x) (ROTRIGHT(x,6) ^ ROTRIGHT(x,11) ^ ROTRIGHT(x,25))
#define SIG0(x) (ROTRIGHT(x,7) ^ ROTRIGHT(x,18) ^ ((x) >> 3))
#define SIG1(x) (ROTRIGHT(x,17) ^ ROTRIGHT(x,19) ^ ((x) >> 10))
static const uint32_t k[64] = {
  0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
  0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
  0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
  0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
  0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
  0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
  0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
  0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};
static void sha256_transform(SHA256_CTX *ctx, const uint8_t data[]) {
    uint32_t a,b,c,d,e,f,g,h,i,j,t1,t2,m[64];
    for (i=0,j=0; i<16; ++i, j+=4)
        m[i] = (data[j] << 24) | (data[j+1] << 16) | (data[j+2] << 8) | (data[j+3]);
    for (; i<64; ++i)
        m[i] = SIG1(m[i-1]) + m[i-6] + SIG0(m[i-15]) + m[i-16];
    a=ctx->state[0]; b=ctx->state[1]; c=ctx->state[2]; d=ctx->state[3];
    e=ctx->state[4]; f=ctx->state[5]; g=ctx->state[6]; h=ctx->state[7];
    for (i=0; i<64; ++i) {
        t1 = h + EP1(e) + CH(e,f,g) + k[i] + m[i];
        t2 = EP0(a) + MAJ(a,b,c);
        h=g; g=f; f=e; e=d + t1; d=c; c=b; b=a; a=t1 + t2;
    }
    ctx->state[0] += a; ctx->state[1] += b; ctx->state[2] += c; ctx->state[3] += d;
    ctx->state[4] += e; ctx->state[5] += f; ctx->state[6] += g; ctx->state[7] += h;
}
static int sha256_file(const char *path, uint8_t out[32]) {
    FILE *f = fopen(path, "rb");
    if (!f) { log_error("sha256 fopen(%s)", path); return -1; }
    SHA256_CTX ctx; sha256_init(&ctx);
    uint8_t buf[4096];
    size_t r;
    while ((r = fread(buf, 1, sizeof(buf), f)) > 0) sha256_update(&ctx, buf, r);
    fclose(f);
    sha256_final(&ctx, out);
    return 0;
}
static void sha256_to_hex(const uint8_t h[32], char hex[65]) {
    static const char* d="0123456789abcdef";
    for (int i=0;i<32;++i) { hex[2*i]=d[(h[i]>>4)&0xF]; hex[2*i+1]=d[h[i]&0xF]; }
    hex[64]='\0';
}

// =============================================================================
// SECTION 6: PCI sysfs enumeration and Intel GPU selection
// =============================================================================

typedef struct {
    char path[512];     // /sys/bus/pci/devices/0000:00:02.0
    char rom[512];      // /sys/bus/pci/devices/0000:00:02.0/rom
    char vendor[512];   // /sys/bus/pci/devices/.../vendor
    char device[512];   // /sys/bus/pci/devices/.../device
    char classf[512];   // /sys/bus/pci/devices/.../class
    char subsystem_vendor[512];
    char subsystem_device[512];
    char name[128];     // 0000:00:02.0
    unsigned long vendor_id, device_id, class_code, ssv, ssd;
} PciNode;

static int read_hex_file(const char *path, unsigned long *out) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    unsigned long v=0; int rc = fscanf(f, "%lx", &v);
    fclose(f);
    if (rc != 1) return -1;
    *out = v; return 0;
}
static void pci_node_init(PciNode *n, const char *base, const char *name) {
    snprintf(n->name, sizeof(n->name), "%s", name);
    snprintf(n->path, sizeof(n->path), "%s", base);
    snprintf(n->rom, sizeof(n->rom), "%s/rom", base);
    snprintf(n->vendor, sizeof(n->vendor), "%s/vendor", base);
    snprintf(n->device, sizeof(n->device), "%s/device", base);
    snprintf(n->classf, sizeof(n->classf), "%s/class", base);
    snprintf(n->subsystem_vendor, sizeof(n->subsystem_vendor), "%s/subsystem_vendor", base);
    snprintf(n->subsystem_device, sizeof(n->subsystem_device), "%s/subsystem_device", base);
}
static int scan_pci(PciNode *nodes, int max_nodes) {
    DIR *d = opendir(PCI_ROOT);
    if (!d) { log_error("opendir(%s): %s", PCI_ROOT, strerror(errno)); return -1; }
    struct dirent *ent;
    int count = 0;
    while ((ent = readdir(d)) != NULL) {
        if (ent->d_name[0] == '.') continue;
        char base[512]; snprintf(base, sizeof(base), "%s/%s", PCI_ROOT, ent->d_name);
        PciNode n; pci_node_init(&n, base, ent->d_name);
        if (read_hex_file(n.vendor, &n.vendor_id) != 0) continue;
        if (read_hex_file(n.device, &n.device_id) != 0) continue;
        if (read_hex_file(n.classf, &n.class_code) != 0) continue;
        read_hex_file(n.subsystem_vendor, &n.ssv);
        read_hex_file(n.subsystem_device, &n.ssd);
        log_info("PCI %s ven=0x%04lx dev=0x%04lx class=0x%06lx rom=%s%s",
                 n.name, n.vendor_id, n.device_id, n.class_code,
                 file_exists(n.rom) ? "present" : "absent",
                 "");
        if (count < max_nodes) nodes[count++] = n;
    }
    closedir(d);
    return count;
}
static int find_intel_gpu(PciNode *nodes, int nnodes, PciNode *out) {
    const unsigned long INTEL = 0x8086;
    const unsigned long VGA_CLASS = 0x030000;
    const unsigned long _3D_CLASS = 0x030200;
    int found = 0;
    for (int i=0;i<nnodes;++i) {
        if (nodes[i].vendor_id == INTEL &&
           (nodes[i].class_code == VGA_CLASS || nodes[i].class_code == _3D_CLASS)) {
            *out = nodes[i]; found = 1;
            log_info("Intel GPU candidate: %s", nodes[i].name);
            // Prefer 00:02.0 if multiple
            if (strcmp(nodes[i].name, "0000:00:02.0") == 0) return 1;
        }
    }
    return found;
}

// =============================================================================
// SECTION 7: ROM dumping via sysfs (enable, read, disable)
// =============================================================================

static Status dump_pci_rom(const PciNode *gpu, const char *outdir, char *out_path, size_t out_path_sz, size_t *bytes_written) {
    snprintf(out_path, out_path_sz, "%s/intel_vbios_rom.bin", outdir);
    const char *rom_path = gpu->rom;
    if (!file_exists(rom_path)) {
        log_error("GPU ROM not exposed at %s", rom_path);
        return ST_NOT_FOUND;
    }
    int fd = open(rom_path, O_RDWR);
    if (fd < 0) { log_error("open(%s): %s", rom_path, strerror(errno)); return ST_NO_ACCESS; }
    // Enable ROM read
    if (write(fd, "1", 1) != 1) {
        log_error("Enabling ROM failed: %s", strerror(errno));
        close(fd); return ST_FAIL;
    }
    // Rewind
    if (lseek(fd, 0, SEEK_SET) < 0) {
        log_error("lseek ROM failed: %s", strerror(errno));
        (void)lseek(fd, 0, SEEK_SET); (void)write(fd, "0", 1); close(fd); return ST_FAIL;
    }
    int outfd = open(out_path, O_CREAT | O_TRUNC | O_WRONLY, 0644);
    if (outfd < 0) {
        log_error("open(%s): %s", out_path, strerror(errno));
        (void)write(fd, "0", 1); close(fd); return ST_FS;
    }
    unsigned char buf[4096];
    ssize_t total = 0;
    for (;;) {
        ssize_t r = read(fd, buf, sizeof(buf));
        if (r < 0) { log_error("ROM read error: %s", strerror(errno)); break; }
        if (r == 0) break;
        ssize_t w = write(outfd, buf, r);
        if (w != r) { log_error("ROM write error: %s", strerror(errno)); break; }
        total += r; if ((total & 0x3FFFF) == 0) progress_print("ROM", (size_t)total, 0);
    }
    fsync(outfd);
    // Disable ROM read
    (void)lseek(fd, 0, SEEK_SET); (void)write(fd, "0", 1);
    close(outfd); close(fd);
    fprintf(stderr, "\n");
    if (total == 0) { log_error("ROM dump yielded 0 bytes (hidden by firmware?)"); *bytes_written = 0; return ST_EMPTY; }
    *bytes_written = (size_t)total;
    log_info("ROM dump complete: %s (%zd bytes)", out_path, (ssize_t)total);
    return ST_OK;
}
static int validate_pci_rom_header(const char *path) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    uint8_t hdr[4];
    ssize_t r = read(fd, hdr, sizeof(hdr));
    close(fd);
    if (r != 4) return -1;
    // PCI option ROM header usually starts with 0x55 0xAA
    if (hdr[0] == 0x55 && hdr[1] == 0xAA) return 0;
    log_info("Note: ROM header does not start with 55 AA (UEFI images may vary).");
    return 0;
}

// =============================================================================
// SECTION 8: SMBIOS dumping (entry + DMI), basic metadata extraction
// =============================================================================

typedef struct {
    char vendor[64];
    char version[64];
    uint8_t major, minor;
    int present;
} SMBIOS_Meta;

static Status dump_smbios(const char *outdir, char *entry_out, char *dmi_out, size_t *entry_sz, size_t *dmi_sz, SMBIOS_Meta *meta) {
    snprintf(entry_out, 512, "%s/smbios_entry_point.bin", outdir);
    snprintf(dmi_out,   512, "%s/smbios_dmi.bin", outdir);
    if (!file_exists(SMBIOS_TABLES_DIR)) {
        log_error("SMBIOS tables dir missing: %s", SMBIOS_TABLES_DIR);
        return ST_NOT_FOUND;
    }
    ssize_t e = slurp_to_file(SMBIOS_ENTRY, entry_out);
    ssize_t d = slurp_to_file(SMBIOS_DMI,   dmi_out);
    *entry_sz = (e < 0 ? 0 : (size_t)e);
    *dmi_sz   = (d < 0 ? 0 : (size_t)d);
    if (e <= 0 && d <= 0) { log_error("No SMBIOS data copied."); return ST_FAIL; }
    log_info("SMBIOS copied: entry=%zu bytes, dmi=%zu bytes", *entry_sz, *dmi_sz);
    // Minimal metadata extraction: read vendor/version strings via dmidecode-like parsing (best-effort)
    memset(meta, 0, sizeof(*meta));
    meta->present = 1;
    // Attempt to parse entry structure for version (anchor "_SM3_" or "_SM_")
    FILE *f = fopen(entry_out, "rb");
    if (f) {
        uint8_t buf[32]; size_t r = fread(buf,1,sizeof(buf),f); fclose(f);
        if (r >= 24) {
            if (memcmp(buf, "_SM3_",5)==0) {
                meta->major = buf[0x08]; meta->minor = buf[0x09];
            } else if (memcmp(buf, "_SM_",4)==0) {
                meta->major = buf[0x1E]; meta->minor = buf[0x1F];
            }
        }
    }
    // Vendor/version from DMI: naive scan for strings "Version"/"Vendor" (heuristic only)
    FILE *fdmi = fopen(dmi_out, "rb");
    if (fdmi) {
        char text[4096]; size_t r = fread(text,1,sizeof(text),fdmi); fclose(fdmi);
        // Very naive: search ASCII substrings; if found, extract nearby
        const char *vpos = strstr(text, "Version");
        const char *npos = strstr(text, "Vendor");
        if (vpos) {
            size_t rem = r - (size_t)(vpos - text);
            size_t copy = rem > 32 ? 32 : rem;
            strncpy(meta->version, vpos, copy);
            meta->version[copy] = 0;
        }
        if (npos) {
            size_t rem = r - (size_t)(npos - text);
            size_t copy = rem > 32 ? 32 : rem;
            strncpy(meta->vendor, npos, copy);
            meta->vendor[copy] = 0;
        }
    }
    return ST_OK;
}

// =============================================================================
// SECTION 9: VBT dumping (debugfs path), minimal header sniff
// =============================================================================

typedef struct {
    int present;
    uint32_t size;
    char sig[16];
} VBT_Meta;

int is_debugfs_mounted(void) { return dir_exists("/sys/kernel/debug"); }
Status dump_vbt(const char *outdir, char *vbt_out, size_t *vbt_sz, VBT_Meta *meta) {
    snprintf(vbt_out, 512, "%s/intel_vbt.bin", outdir);
    if (!file_exists(DEBUGFS_VBT_PATH)) {
        log_error("VBT not found. Mount debugfs: sudo mount -t debugfs none /sys/kernel/debug");
        return ST_NOT_FOUND;
    }
    ssize_t s = slurp_to_file(DEBUGFS_VBT_PATH, vbt_out);
    *vbt_sz = (s < 0 ? 0 : (size_t)s);
    if (s <= 0) { log_error("VBT copy failed or empty"); return ST_FAIL; }
    log_info("VBT copied: %zu bytes", *vbt_sz);
    // Sniff header
    memset(meta, 0, sizeof(*meta));
    meta->present = 1;
    FILE *f = fopen(vbt_out, "rb");
    if (f) {
        uint8_t hdr[32]; size_t r=fread(hdr,1,sizeof(hdr),f); fclose(f);
        meta->size = (r>=4) ? (uint32_t)(hdr[0] | (hdr[1]<<8) | (hdr[2]<<16) | (hdr[3]<<24)) : 0;
        snprintf(meta->sig, sizeof(meta->sig), "%c%c%c%c", hdr[0], hdr[1], hdr[2], hdr[3]); // not real sig, placeholder
    }
    return ST_OK;
}

// =============================================================================
// SECTION 10: JSON report writer (deterministic plain C emitter)
// =============================================================================

static int json_escape(const char *in, char *out, size_t outsz) {
    size_t j=0;
    for (size_t i=0; in[i] && j+2 < outsz; ++i) {
        unsigned char c = (unsigned char)in[i];
        if (c == '\\' || c == '\"') { out[j++]='\\'; out[j++]=c; }
        else if (c >= 32 && c <= 126) { out[j++]=c; }
        else { out[j++]='?'; }
    }
    out[j]=0; return 0;
}
static int write_manifest(const char *outdir,
                          const char *rom_path, size_t rom_sz, const char *rom_sha,
                          const char *entry_path, size_t entry_sz, const char *entry_sha,
                          const char *dmi_path, size_t dmi_sz, const char *dmi_sha,
                          const char *vbt_path, size_t vbt_sz, const char *vbt_sha,
                          const SMBIOS_Meta *smb, const VBT_Meta *vbtm) {
    char path[512]; snprintf(path, sizeof(path), "%s/%s", outdir, DEFAULT_JSON_MANIFEST);
    FILE *f = fopen(path, "w");
    if (!f) { log_error("open manifest (%s): %s", path, strerror(errno)); return -1; }
    char vendor_e[128]={0}, version_e[128]={0};
    json_escape(smb->vendor, vendor_e, sizeof(vendor_e));
    json_escape(smb->version, version_e, sizeof(version_e));
    fprintf(f, "{\n");
    fprintf(f, "  \"tool\": \"%s\",\n", APP_NAME);
    fprintf(f, "  \"version\": \"%s\",\n", APP_VERSION);
    fprintf(f, "  \"artifacts\": {\n");
    fprintf(f, "    \"rom\": { \"path\": \"%s\", \"size\": %zu, \"sha256\": \"%s\" },\n", rom_path ? rom_path : "", rom_sz, rom_sha ? rom_sha : "");
    fprintf(f, "    \"smbios_entry\": { \"path\": \"%s\", \"size\": %zu, \"sha256\": \"%s\" },\n", entry_path ? entry_path : "", entry_sz, entry_sha ? entry_sha : "");
    fprintf(f, "    \"smbios_dmi\": { \"path\": \"%s\", \"size\": %zu, \"sha256\": \"%s\" },\n", dmi_path ? dmi_path : "", dmi_sz, dmi_sha ? dmi_sha : "");
    fprintf(f, "    \"vbt\": { \"path\": \"%s\", \"size\": %zu, \"sha256\": \"%s\" }\n", vbt_path ? vbt_path : "", vbt_sz, vbt_sha ? vbt_sha : "");
    fprintf(f, "  },\n");
    fprintf(f, "  \"smbios\": { \"present\": %d, \"vendor\": \"%s\", \"version\": \"%s\", \"major\": %u, \"minor\": %u },\n",
            smb->present, vendor_e, version_e, smb->major, smb->minor);
    fprintf(f, "  \"vbt_meta\": { \"present\": %d, \"size_field\": %u, \"sig\": \"%s\" }\n", vbtm->present, vbtm->size, vbtm->sig);
    fprintf(f, "}\n");
    fclose(f);
    log_info("Manifest written: %s", path);
    return 0;
}

// =============================================================================
// SECTION 11: banner, path/version printers
// =============================================================================

static void print_paths(void) {
    printf("Paths:\n");
    printf("  PCI_ROOT            = %s\n", PCI_ROOT);
    printf("  SMBIOS_TABLES_DIR   = %s\n", SMBIOS_TABLES_DIR);
    printf("  SMBIOS_ENTRY        = %s\n", SMBIOS_ENTRY);
    printf("  SMBIOS_DMI          = %s\n", SMBIOS_DMI);
    printf("  DEBUGFS_VBT_PATH    = %s\n", DEBUGFS_VBT_PATH);
    printf("  DEFAULT_OUTPUT_DIR  = %s\n", DEFAULT_OUTPUT_DIR);
    printf("  DEFAULT_LOG_NAME    = %s\n", DEFAULT_LOG_NAME);
    printf("  DEFAULT_JSON_MANIFEST = %s\n", DEFAULT_JSON_MANIFEST);
}
static void print_versions(void) {
    printf("%s %s\n", APP_NAME, APP_VERSION);
    printf("Linux-only single-file tool (Iteration 2 large)\n");
    printf("C11; compile flags: -O2 -Wall -Wextra -std=c11\n");
}
static void banner(void) {
    printf("%s v%s — deterministic, audit-friendly firmware dumper\n", APP_NAME, APP_VERSION);
    printf("Linux-only. Root recommended for ROM/VBT access. No external dependencies.\n");
    printf("This iteration performs ROM/SMBIOS/VBT dumps with hashing and manifest.\n");
}

// =============================================================================
// SECTION 12: orchestration: dump flows and reporting
// =============================================================================

typedef struct {
    // paths
    char rom_path[512];
    char smbios_entry_path[512];
    char smbios_dmi_path[512];
    char vbt_path[512];
    // sizes
    size_t rom_sz;
    size_t smbios_entry_sz;
    size_t smbios_dmi_sz;
    size_t vbt_sz;
    // hashes
    char rom_sha_hex[65];
    char smbios_entry_sha_hex[65];
    char smbios_dmi_sha_hex[65];
    char vbt_sha_hex[65];
    // meta
    SMBIOS_Meta smbios_meta;
    VBT_Meta vbt_meta;
} ResultSet;

static void compute_hashes(ResultSet *res) {
    uint8_t h[32];
    if (file_exists(res->rom_path) && res->rom_sz > 0) { if (sha256_file(res->rom_path, h)==0) sha256_to_hex(h, res->rom_sha_hex); }
    if (file_exists(res->smbios_entry_path) && res->smbios_entry_sz > 0) { if (sha256_file(res->smbios_entry_path, h)==0) sha256_to_hex(h, res->smbios_entry_sha_hex); }
    if (file_exists(res->smbios_dmi_path) && res->smbios_dmi_sz > 0) { if (sha256_file(res->smbios_dmi_path, h)==0) sha256_to_hex(h, res->smbios_dmi_sha_hex); }
    if (file_exists(res->vbt_path) && res->vbt_sz > 0) { if (sha256_file(res->vbt_path, h)==0) sha256_to_hex(h, res->vbt_sha_hex); }
}
static void print_summary(const ResultSet *res) {
    printf("\nSummary:\n");
    printf("  ROM:    %s (%zu bytes) sha256=%s\n", res->rom_path, res->rom_sz, res->rom_sha_hex);
    printf("  SMBIOS entry: %s (%zu bytes) sha256=%s\n", res->smbios_entry_path, res->smbios_entry_sz, res->smbios_entry_sha_hex);
    printf("  SMBIOS DMI:   %s (%zu bytes) sha256=%s\n", res->smbios_dmi_path, res->smbios_dmi_sz, res->smbios_dmi_sha_hex);
    printf("  VBT:    %s (%zu bytes) sha256=%s\n", res->vbt_path, res->vbt_sz, res->vbt_sha_hex);
    printf("SMBIOS vendor=\"%s\" version=\"%s\" v%u.%u\n",
           res->smbios_meta.vendor, res->smbios_meta.version, res->smbios_meta.major, res->smbios_meta.minor);
    printf("VBT meta: present=%d size_field=%u sig=\"%s\"\n",
           res->vbt_meta.present, res->vbt_meta.size, res->vbt_meta.sig);
}
static int run_dump_flow(const Options *opt, ResultSet *res) {
    memset(res, 0, sizeof(*res));
    // Prepare output directory and log
    if (ensure_dir(opt->outdir) != 0) return EXIT_FS;
    log_open(opt->outdir);

    // Scan mode
    if (opt->do_scan) {
        PciNode nodes[128]; int nn = scan_pci(nodes, 128);
        smbios_scan();
        vbt_scan();
        if (nn < 0) { log_close(); return EXIT_SCAN; }
        log_info("Scan complete. Devices observed: %d", nn);
        log_close();
        return EXIT_OK;
    }

    // Dumps requested?
    PciNode nodes[64]; int nnodes = scan_pci(nodes, 64);
    PciNode gpu; int have_gpu = find_intel_gpu(nodes, nnodes, &gpu);
    size_t bw=0;
    char tmp[512];

    // ROM
    if (opt->dump_rom) {
        if (!have_gpu) { log_error("No Intel GPU found for ROM dump."); }
        else {
            Status st = dump_pci_rom(&gpu, opt->outdir, res->rom_path, sizeof(res->rom_path), &bw);
            res->rom_sz = bw;
            if (st == ST_OK) validate_pci_rom_header(res->rom_path);
            if (st != ST_OK && st != ST_EMPTY) { log_close(); return EXIT_ROM; }
        }
    }

    // SMBIOS
    if (opt->dump_smbios) {
        size_t e=0, d=0;
        Status st = dump_smbios(opt->outdir, res->smbios_entry_path, res->smbios_dmi_path, &e, &d, &res->smbios_meta);
        res->smbios_entry_sz = e; res->smbios_dmi_sz = d;
        if (st != ST_OK) { log_close(); return EXIT_SMBIOS; }
    }

    // VBT
    if (opt->dump_vbt) {
        size_t v=0;
        Status st = dump_vbt(opt->outdir, res->vbt_path, &v, &res->vbt_meta);
        res->vbt_sz = v;
        if (st != ST_OK) { log_close(); return EXIT_VBT; }
    }

    // Compute hashes if files exist
    compute_hashes(res);

    // Manifest
    const char *romp = (res->rom_sz > 0) ? res->rom_path : NULL;
    const char *entryp = (res->smbios_entry_sz > 0) ? res->smbios_entry_path : NULL;
    const char *dmip = (res->smbios_dmi_sz > 0) ? res->smbios_dmi_path : NULL;
    const char *vbtp = (res->vbt_sz > 0) ? res->vbt_path : NULL;
    write_manifest(opt->outdir,
                   romp, res->rom_sz, res->rom_sha_hex,
                   entryp, res->smbios_entry_sz, res->smbios_entry_sha_hex,
                   dmip, res->smbios_dmi_sz, res->smbios_dmi_sha_hex,
                   vbtp, res->vbt_sz, res->vbt_sha_hex,
                   &res->smbios_meta, &res->vbt_meta);

    // Optional: hexdump first few lines for human validation
    if (romp) { printf("\nROM hexdump (first 16 lines):\n"); hexdump_file(romp, 16); }
    if (entryp) { printf("\nSMBIOS entry hexdump (first 8 lines):\n"); hexdump_file(entryp, 8); }
    if (dmip) { printf("\nSMBIOS DMI hexdump (first 8 lines):\n"); hexdump_file(dmip, 8); }
    if (vbtp) { printf("\nVBT hexdump (first 8 lines):\n"); hexdump_file(vbtp, 8); }

    print_summary(res);

    log_close();
    return EXIT_OK;
}

// =============================================================================
// SECTION 13: main()
// =============================================================================

int main(int argc, char **argv) {
    Options opt = parse_args(argc, argv);
    if (opt.verbose) g_log_level = 3;

    if (opt.print_versions) { print_versions(); return EXIT_OK; }
    if (opt.print_paths) { print_paths(); return EXIT_OK; }

    banner();

    // If no action flags set, hint usage
    if (!opt.do_scan && !opt.dump_all && !opt.dump_rom && !opt.dump_smbios && !opt.dump_vbt) {
        log_info("No actions requested. Use --scan or --dump-* flags. Example:");
        log_info("  sudo ./firmware_dump --dump-all --outdir ./dumps --verbose");
        return EXIT_ARGS;
    }

    ResultSet res;
    int rc = run_dump_flow(&opt, &res);
    return rc;
}

