// geiger_i2c_only.c
// Reiner I2C-Busy-Polling Geigerzähler.
// Sucht nur nach I2C-Geräten und prüft gezielt bekannte Adressen.

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <math.h>

// Signal- und Zeitfunktionen (unverändert)
static volatile sig_atomic_t keep_running = 1;
static void on_sig(int s){ (void)s; keep_running = 0; }
static inline double now_s(void){
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec/1e9;
}

/* Hilfsfunktion: I2C-Lesen eines 32-Bit Big-Endian Registers (nicht blockierend) */
static int i2c_read_reg32_once_nb(int fd, uint8_t reg, uint32_t *out_be){
    uint8_t tx[1] = { reg }, rx[4];
    struct i2c_rdwr_ioctl_data rdwr;
    struct i2c_msg msgs[2];
    msgs[0].addr=0; msgs[0].flags=0; msgs[0].len=1; msgs[0].buf=tx;
    msgs[1].addr=0; msgs[1].flags=I2C_M_RD; msgs[1].len=4; msgs[1].buf=rx;
    rdwr.msgs = msgs; rdwr.nmsgs=2;
    if (ioctl(fd, I2C_RDWR, &rdwr) < 0){
        /* non-blocking fallback */
        if (write(fd, tx, 1) != 1) return -1;
        if (read(fd, rx, 4) != 4) return -1;
    }
    *out_be = ((uint32_t)rx[0]<<24)|((uint32_t)rx[1]<<16)|((uint32_t)rx[2]<<8)|((uint32_t)rx[3]);
    return 0;
}

/* Findet /dev nodes mit Präfix (für I2C) */
static int list_dev_prefix(const char *prefix, char ***out, int *cnt){
    DIR *d = opendir("/dev"); if(!d) return -1;
    struct dirent *e; int cap=8,n=0; char **arr = calloc(cap,sizeof(char*));
    while((e=readdir(d))){
        if(strncmp(e->d_name,prefix,strlen(prefix))==0){
            if(n>=cap){ cap*=2; arr=realloc(arr,cap*sizeof(char*)); }
            arr[n++]=strdup(e->d_name);
        }
    }
    closedir(d); *out=arr; *cnt=n; return 0;
}

/* Channel struct ist vereinfacht */
typedef struct {
    char devpath[128]; 
    int fd;
    uint8_t addr, reg;
    uint64_t prev_count; 
    int have_prev; 
    double last_time; 
    double k_usvh_per_cpm; 
    int json;
} Channel;

static int open_channel(Channel *c){
    c->fd = open(c->devpath, O_RDWR | O_NONBLOCK);
    if (c->fd < 0) return -1;
    if (ioctl(c->fd, I2C_SLAVE, c->addr) < 0){ close(c->fd); c->fd=-1; return -1; }
    c->have_prev=0; c->prev_count=0; c->last_time=now_s();
    return 0;
}
static void close_channel(Channel *c){ if(c->fd>=0) close(c->fd); c->fd=-1; }

/* Poll one channel once */
static int poll_channel(Channel *c, double *out_usvh_h){
    uint32_t raw=0;
    double tnow = now_s();
    // Nur I2C-Funktion wird aufgerufen
    int rc = i2c_read_reg32_once_nb(c->fd, c->reg, &raw);
    if (rc != 0) return -1;
    
    uint64_t count = raw;
    double dt = tnow - c->last_time; if (dt <= 0) dt = 1e-9;
    double cps = NAN;
    if (c->have_prev){
        uint64_t delta = (count >= c->prev_count) ? (count - c->prev_count) : ((UINT64_C(0x100000000) - c->prev_count) + count);
        cps = (double)delta / dt;
    }
    c->prev_count = count; c->have_prev = 1; c->last_time = tnow;
    double cpm = isnan(cps)?NAN:cps*60.0;
    double usvh = isnan(cpm)?NAN:cpm * c->k_usvh_per_cpm;
    if (out_usvh_h) *out_usvh_h = usvh;
    return 0;
}

// ------------------------------------------------------------------
// Bekannte I2C-Adressen für gezielte Suche
// Bitte die Adresse Ihres Geigerzählers hier einfügen.
// ------------------------------------------------------------------
static const uint8_t known_i2c_addresses[] = {
    0x30, 0x31, 0x3C, 0x40, 0x77 // Fünf gängige Adressen
};
const size_t num_known_addresses = sizeof(known_i2c_addresses) / sizeof(known_i2c_addresses[0]);
// ------------------------------------------------------------------

int main(int argc, char **argv){
    signal(SIGINT, on_sig);
    
    static const double interval = 1.0;
    static const double k = 0.0057;
    int json = 0;                        

    if (argc >= 2 && strcmp(argv[1],"--json")==0) json=1;
    
    printf("Busy-loop I2C detection: interval=%.3f s, k=%.6f µSv/h per CPM\n", interval, k);

    // I2C-Geräte-Dateien finden
    char **i2c_nodes=NULL; int i2c_n=0; list_dev_prefix("i2c-", &i2c_nodes, &i2c_n);

    Channel *ch = NULL; int nch=0, cap=32;
    ch = calloc(cap, sizeof(Channel));
    
    // I2C-Erkennung: Gezielte Prüfung der bekannten Adressen
    for(int i=0;i<i2c_n;i++){
        char dev[128]; snprintf(dev,sizeof(dev),"/dev/%s", i2c_nodes[i]);
        int fd = open(dev, O_RDWR | O_NONBLOCK);
        if (fd < 0) continue;
        
        // Prüfung der bekannten Adressen (maximal schnell)
        for(size_t j=0; j < num_known_addresses; j++){ 
            uint8_t a = known_i2c_addresses[j];
            
            if (ioctl(fd, I2C_SLAVE, a) < 0) continue;
            uint32_t tmp; 
            // Prüft, ob ein 32-Bit Wert von Register 0x00 gelesen werden kann
            if (i2c_read_reg32_once_nb(fd, 0x00, &tmp) == 0){
                if (nch>=cap){ cap*=2; ch=realloc(ch,cap*sizeof(Channel)); }
                Channel *c = &ch[nch++];
                strncpy(c->devpath, dev, sizeof(c->devpath)-1);
                c->addr = a; c->reg = 0x00;
                c->k_usvh_per_cpm = k; c->json = json; c->fd = -1;
                if (open_channel(c) == 0){ if(!json) printf("I2C channel %s addr=0x%02x\n", dev, a); }
                else { if(!json) fprintf(stderr,"open fail %s@0x%02x\n",dev,a); }
            }
        }
        close(fd);
    }

    // Aufräumen
    for(int i=0;i<i2c_n;i++) free(i2c_nodes[i]); free(i2c_nodes);

    if (nch==0){ fprintf(stderr,"No channels found.\n"); free(ch); return 1; }
    
    printf("I2C detection complete. Starting measurement.\n");

    /* Reine Busy-Polling Hauptschleife */
    double *last_print = calloc(nch, sizeof(double));
    int *printed_once = calloc(nch, sizeof(int));
    const double min_print_interval = interval; 

    while (keep_running){
        for (int i=0;i<nch && keep_running;i++){
            if (ch[i].fd < 0) continue;
            double usvh_h = NAN;
            
            int rc = poll_channel(&ch[i], &usvh_h);
            double tnow = now_s();
            
            if (rc == 0){
                if (!printed_once[i] || (tnow - last_print[i]) >= min_print_interval){
                    if (ch[i].json){
                        printf("{\"t\":%.6f,\"iface\":\"%s\",\"addr\":\"0x%02x\",\"count\":%llu,\"usvh\":%.9f}\n",
                               tnow, ch[i].devpath, ch[i].addr,
                               (unsigned long long)ch[i].prev_count, isnan(usvh_h)?NAN:usvh_h);
                    } else {
                        printf("[%.6f] %s (0x%02x) count=%llu  µSv/h=%.9f\n",
                               tnow, ch[i].devpath, ch[i].addr,
                               (unsigned long long)ch[i].prev_count, isnan(usvh_h)?0.0:usvh_h);
                    }
                    fflush(stdout);
                    last_print[i] = tnow;
                    printed_once[i] = 1;
                }
            }
            if (!keep_running) break;
        }
    }

    for (int i=0;i<nch;i++) close_channel(&ch[i]);
    free(ch); free(last_print); free(printed_once);
    printf("Exiting\n");
    return 0;
}


