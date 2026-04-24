// geiger_busyloop_auto.c
// Busy-polling Endlos-Geigerzähler: automatische I2C/SPI Erkennung,
// kontinuierliche µSv/h-Auswertung ohne sleep().
// Die Kalibrierung (k) und das Ausgabeintervall (interval) sind fest codiert.
// Hinweis: erhebliche CPU-Last möglich.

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
#include <linux/spi/spidev.h>
#include <math.h>

// Signalbehandlung für sauberes Beenden mit Ctrl+C
static volatile sig_atomic_t keep_running = 1;
static void on_sig(int s){ (void)s; keep_running = 0; }

// Liefert die aktuelle Zeit in Sekunden (Monotonic Clock)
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
        /* Non-blocking fallback */
        if (write(fd, tx, 1) != 1) return -1;
        if (read(fd, rx, 4) != 4) return -1;
    }
    // Big-Endian zu Host-Endian (Little-Endian) Konvertierung
    *out_be = ((uint32_t)rx[0]<<24)|((uint32_t)rx[1]<<16)|((uint32_t)rx[2]<<8)|((uint32_t)rx[3]);
    return 0;
}

/* Hilfsfunktion: SPI-Lesen eines 32-Bit Big-Endian Zählerwerts (nicht blockierend) */
static int spi_read_reg32_once_nb(int fd, uint8_t cmd, uint32_t *out_be, uint32_t speed_hz){
    uint8_t tx[5]={0}, rx[5]={0}; tx[0]=cmd;
    struct spi_ioc_transfer tr = { .tx_buf=(unsigned long)tx, .rx_buf=(unsigned long)rx, .len=5, .speed_hz=speed_hz, .bits_per_word=8 };
    if (ioctl(fd, SPI_IOC_MESSAGE(1), &tr) < 1) return -1;
    // Big-Endian zu Host-Endian (ohne das erste Byte, das der Befehl war)
    *out_be = ((uint32_t)rx[1]<<24)|((uint32_t)rx[2]<<16)|((uint32_t)rx[3]<<8)|((uint32_t)rx[4]);
    return 0;
}

/* Findet /dev nodes mit einem bestimmten Präfix (z.B. "i2c-", "spidev") */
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

/* Struktur zur Verwaltung eines einzelnen Geigerzähler-Kanals */
typedef struct {
    enum {IF_I2C, IF_SPI} type;
    char devpath[128];
    int fd;
    union { struct { uint8_t addr, reg; } i2c; struct { uint8_t cmd; uint32_t speed; } spi; } cfg;
    uint64_t prev_count;
    int have_prev;
    double last_time;
    double k_usvh_per_cpm; // Kalibrierfaktor µSv/h pro CPM
    int json;
} Channel;

/* Öffnet den Gerätedatei-Deskriptor und konfiguriert den Bus */
static int open_channel(Channel *c){
    c->fd = open(c->devpath, O_RDWR | O_NONBLOCK);
    if (c->fd < 0) return -1;
    if (c->type==IF_I2C){
        // Setzt die I2C-Slave-Adresse
        if (ioctl(c->fd, I2C_SLAVE, c->cfg.i2c.addr) < 0){ close(c->fd); c->fd=-1; return -1; }
    } else {
        // Konfiguriert SPI-Modus, Bits und Geschwindigkeit
        uint8_t mode=0,bits=8; uint32_t speed=c->cfg.spi.speed;
        ioctl(c->fd, SPI_IOC_WR_MODE, &mode);
        ioctl(c->fd, SPI_IOC_WR_BITS_PER_WORD, &bits);
        ioctl(c->fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed);
    }
    c->have_prev=0; c->prev_count=0; c->last_time=now_s();
    return 0;
}
static void close_channel(Channel *c){ if(c->fd>=0) close(c->fd); c->fd=-1; }

/* Fragt einen Kanal ab, berechnet µSv/h und speichert den Zustand */
static int poll_channel(Channel *c, double *out_usvh_h){
    uint32_t raw=0;
    double tnow = now_s();
    int rc = -1;
    if (c->type==IF_I2C) rc = i2c_read_reg32_once_nb(c->fd, c->cfg.i2c.reg, &raw);
    else rc = spi_read_reg32_once_nb(c->fd, c->cfg.spi.cmd, &raw, c->cfg.spi.speed);
    if (rc != 0) return -1;
    uint64_t count = raw;
    double dt = tnow - c->last_time; if (dt <= 0) dt = 1e-9;
    double cps = NAN;

    if (c->have_prev){
        // Überlaufberechnung (von 32-Bit Zähler auf 64-Bit Delta)
        uint64_t delta = (count >= c->prev_count) ? (count - c->prev_count) : ((UINT64_C(0x100000000) - c->prev_count) + count);
        cps = (double)delta / dt; // Counts per Second
    }
    
    // Zustand speichern
    c->prev_count = count; c->have_prev = 1; c->last_time = tnow;
    
    // Berechnung der Dosisleistung
    double cpm = isnan(cps)?NAN:cps*60.0; // Counts per Minute
    double usvh = isnan(cpm)?NAN:cpm * c->k_usvh_per_cpm; // µSv/h
    
    if (out_usvh_h) *out_usvh_h = usvh;
    return 0;
}

int main(int argc, char **argv){
    signal(SIGINT, on_sig);
    
    // Feste Standardparameter
    static const double interval = 1.0;  // Standard-Ausgabeintervall in Sekunden
    static const double k = 0.0057;      // Standard-Kalibrierfaktor (µSv/h pro CPM)
    int json = 0;                        // JSON-Modus (Aktivierung über Argument)

    // Optionale Erkennung des --json Arguments
    if (argc >= 2 && strcmp(argv[1],"--json")==0) json=1;
    
    printf("Busy-loop detection: interval=%.3f s, k=%.6f µSv/h per CPM\n", interval, k);

    // I2C und SPI Gerätedateien finden
    char **i2c_nodes=NULL; int i2c_n=0; list_dev_prefix("i2c-", &i2c_nodes, &i2c_n);
    char **spi_nodes=NULL; int spi_n=0; list_dev_prefix("spidev", &spi_nodes, &spi_n);

    Channel *ch = NULL; int nch=0, cap=32;
    ch = calloc(cap, sizeof(Channel));

    // I2C-Geräte erkennen und hinzufügen
    for(int i=0;i<i2c_n;i++){
        char dev[128]; snprintf(dev,sizeof(dev),"/dev/%s", i2c_nodes[i]);
        int fd = open(dev, O_RDWR | O_NONBLOCK);
        if (fd < 0) continue;
        // Probiert konservativ Adressen von 0x10 bis 0x77
        for(int a=0x10;a<=0x77;a++){
            if (ioctl(fd, I2C_SLAVE, a) < 0) continue;
            uint32_t tmp; 
            // Prüft, ob ein 32-Bit Wert von Register 0x00 gelesen werden kann
            if (i2c_read_reg32_once_nb(fd, 0x00, &tmp) == 0){
                if (nch>=cap){ cap*=2; ch=realloc(ch,cap*sizeof(Channel)); }
                Channel *c = &ch[nch++];
                c->type = IF_I2C; strncpy(c->devpath, dev, sizeof(c->devpath)-1);
                c->cfg.i2c.addr = (uint8_t)a; c->cfg.i2c.reg = 0x00;
                c->k_usvh_per_cpm = k; c->json = json; c->fd = -1;
                if (open_channel(c) == 0){ if(!json) printf("I2C channel %s addr=0x%02x\n", dev, a); }
                else { if(!json) fprintf(stderr,"open fail %s@0x%02x\n",dev,a); }
            }
            usleep(1000); // Kurze Pause während der Suche
        }
        close(fd);
    }

    // SPI-Geräte hinzufügen (mit Standard-Kommando 0x00)
    for(int i=0;i<spi_n;i++){
        char dev[128]; snprintf(dev,sizeof(dev),"/dev/%s", spi_nodes[i]);
        if (nch>=cap){ cap*=2; ch=realloc(ch,cap*sizeof(Channel)); }
        Channel *c = &ch[nch++]; c->type = IF_SPI; strncpy(c->devpath, dev, sizeof(c->devpath)-1);
        c->cfg.spi.cmd = 0x00; c->cfg.spi.speed = 1000000; c->k_usvh_per_cpm = k; c->json = json; c->fd=-1;
        if (open_channel(c) == 0){ if(!json) printf("SPI channel %s cmd=0x00\n", dev); }
        else { if(!json) fprintf(stderr,"open fail %s\n", dev); }
    }

    // Speicher freigeben
    for(int i=0;i<i2c_n;i++) free(i2c_nodes[i]); free(i2c_nodes);
    for(int i=0;i<spi_n;i++) free(spi_nodes[i]); free(spi_nodes);

    if (nch==0){ fprintf(stderr,"No channels\n"); free(ch); return 1; }

    /* Die Busy-Polling Hauptschleife */
    double *last_print = calloc(nch, sizeof(double));
    int *printed_once = calloc(nch, sizeof(int));
    const double min_print_interval = interval; // 1.0 Sekunden

    while (keep_running){
        for (int i=0;i<nch && keep_running;i++){
            if (ch[i].fd < 0) continue;
            double usvh_h = NAN;
            int rc = poll_channel(&ch[i], &usvh_h);
            double tnow = now_s();
            
            if (rc == 0){
                // Ausgabe, wenn das Mindestintervall verstrichen ist oder es die erste Messung ist
                if (!printed_once[i] || (tnow - last_print[i]) >= min_print_interval){
                    if (ch[i].json){
                        printf("{\"t\":%.6f,\"iface\":\"%s\",\"type\":\"%s\",\"count\":%llu,\"usvh\":%.9f}\n",
                               tnow, ch[i].devpath, ch[i].type==IF_I2C?"i2c":"spi",
                               (unsigned long long)ch[i].prev_count, isnan(usvh_h)?NAN:usvh_h);
                    } else {
                        printf("[%.6f] %s %s count=%llu  µSv/h=%.9f\n",
                               tnow, ch[i].devpath, ch[i].type==IF_I2C?"i2c":"spi",
                               (unsigned long long)ch[i].prev_count, isnan(usvh_h)?0.0:usvh_h);
                    }
                    fflush(stdout);
                    last_print[i] = tnow;
                    printed_once[i] = 1;
                }
            }
            if (!keep_running) break;
        }
        /* Reine Busy-Loop, daher keine Sleep-Funktion */
    }

    // Aufräumen beim Beenden
    for (int i=0;i<nch;i++) close_channel(&ch[i]);
    free(ch); free(last_print); free(printed_once);
    printf("Exiting\n");
    return 0;
}
