// smtp.c
// Minimal plaintext SMTP client with sensible defaults.
// Connects, sends one message, then quits.

#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define MAX_LINE 2048

typedef struct {
    const char *host;
    const char *port;
    const char *ehlo;
    const char *from;
    const char *to;
    const char *subject;
    const char *body;
} cfg_t;

static void die(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

static int tcp_connect(const char *host, const char *port) {
    struct addrinfo hints = {0}, *res, *rp;
    hints.ai_socktype = SOCK_STREAM;
    int e = getaddrinfo(host, port, &hints, &res);
    if (e != 0) { fprintf(stderr,"getaddrinfo: %s\n", gai_strerror(e)); exit(1); }
    int fd = -1;
    for (rp=res; rp; rp=rp->ai_next) {
        fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd<0) continue;
        if (connect(fd,rp->ai_addr,rp->ai_addrlen)==0) break;
        close(fd); fd=-1;
    }
    freeaddrinfo(res);
    if (fd<0) die("connect");
    return fd;
}

static void sendf(int fd, const char *fmt, ...) {
    char buf[MAX_LINE];
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(buf,sizeof(buf),fmt,ap);
    va_end(ap);
    if (n<0) die("vsnprintf");
    strcat(buf,"\r\n");
    if (write(fd,buf,strlen(buf))<0) die("write");
}

static void read_reply(int fd) {
    char buf[MAX_LINE];
    int n = read(fd,buf,sizeof(buf)-1);
    if (n<=0) die("read");
    buf[n]=0;
    printf("S: %s",buf);
}

static void rfc2822_date(char *buf,size_t sz) {
    time_t t=time(NULL); struct tm tm; gmtime_r(&t,&tm);
    strftime(buf,sz,"%a, %d %b %Y %H:%M:%S +0000",&tm);
}

int main(int argc,char **argv) {
    cfg_t cfg = {
        .host    = "localhost",
        .port    = "25",
        .ehlo    = "mail4.cia.gov",
        .from    = "josh.ricky@cia.gov",
        .to      = "josh.ricky.junior@gmail.com",
        .subject = "CIA Testmail",
        .body    = "Hello World!\r\n\r\n"
    };

    for(int i=1;i<argc;i++){
        if(!strcmp(argv[i],"--host") && i+1<argc) cfg.host=argv[++i];
        else if(!strcmp(argv[i],"--port") && i+1<argc) cfg.port=argv[++i];
        else if(!strcmp(argv[i],"--ehlo") && i+1<argc) cfg.ehlo=argv[++i];
        else if(!strcmp(argv[i],"--from") && i+1<argc) cfg.from=argv[++i];
        else if(!strcmp(argv[i],"--to") && i+1<argc) cfg.to=argv[++i];
        else if(!strcmp(argv[i],"--subject") && i+1<argc) cfg.subject=argv[++i];
        else if(!strcmp(argv[i],"--body") && i+1<argc) cfg.body=argv[++i];
    }

    if(!cfg.to){
        fprintf(stderr,"Recipient (--to) is required\n");
        return 1;
    }

    int fd=tcp_connect(cfg.host,cfg.port);

    read_reply(fd); // banner
    sendf(fd,"EHLO %s",cfg.ehlo); read_reply(fd);

    sendf(fd,"MAIL FROM:<%s>",cfg.from); read_reply(fd);
    sendf(fd,"RCPT TO:<%s>",cfg.to); read_reply(fd);
    sendf(fd,"DATA"); read_reply(fd);

    char datebuf[128]; rfc2822_date(datebuf,sizeof(datebuf));
    sendf(fd,"From: %s",cfg.from);
    sendf(fd,"To: %s",cfg.to);
    sendf(fd,"Subject: %s",cfg.subject);
    sendf(fd,"Date: %s",datebuf);
    sendf(fd,"Message-ID: <%ld@%s>",(long)time(NULL),cfg.ehlo);
    sendf(fd,""); // end headers

    // body lines with dot transparency
    char *body=strdup(cfg.body);
    char *line=strtok(body,"\n");
    while(line){
        if(line[0]=='.') sendf(fd,".%s",line); else sendf(fd,"%s",line);
        line=strtok(NULL,"\n");
    }
    free(body);

    sendf(fd,"."); read_reply(fd);

    sendf(fd,"QUIT"); read_reply(fd);
    close(fd);
    return 0;
}

