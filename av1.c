#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <zlib.h>
#include <archive.h>
#include <archive_entry.h>
#include <ctype.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>

typedef struct {
    unsigned long long files;
    unsigned long long text_files;
    unsigned long long binary_files;
    unsigned long long hdb_sigs;
    unsigned long long ndb_sigs;
    unsigned long long ldb_rules;
    unsigned long long other_lines;
} Summary;

static const char *CVD_FILE = "main.cvd";  
static const char *OUTPUT_DIR = "extracted";  
static const uid_t TARGET_UID = 1000;        
static const gid_t TARGET_GID = 1000;       

//--------------------------------------------------------------
// Helpers for gzip / CVD header
//--------------------------------------------------------------
static long find_header_end(const unsigned char *d, size_t n) {
    for (size_t i=0;i<n;i++) if (d[i]=='\n') return (long)(i+1);
    return -1;
}

static long find_magic(const unsigned char *d, size_t n, const unsigned char *m, size_t mlen, size_t start) {
    if (start >= n) return -1;
    for (size_t i = start; i + mlen <= n; ++i) if (memcmp(d+i, m, mlen) == 0) return (long)i;
    return -1;
}

static unsigned char *inflate_gzip(const unsigned char *src, size_t src_len, size_t off, size_t *out_len, int *zerr) {
    z_stream strm; memset(&strm, 0, sizeof(strm));
    int ret = inflateInit2(&strm, 16 + MAX_WBITS);
    if (ret != Z_OK) { if (zerr) *zerr = ret; return NULL; }
    strm.next_in = (Bytef *)(src + off);
    strm.avail_in = (uInt)(src_len - off);
    size_t cap = 1<<20;
    unsigned char *out = malloc(cap);
    if (!out) { inflateEnd(&strm); if (zerr) *zerr = Z_MEM_ERROR; return NULL; }
    size_t total = 0;
    do {
        if (total + 65536 > cap) {
            size_t ncap = cap * 2;
            unsigned char *p = realloc(out, ncap);
            if (!p) { free(out); inflateEnd(&strm); if (zerr) *zerr = Z_MEM_ERROR; return NULL; }
            out = p; cap = ncap;
        }
        strm.next_out = out + total;
        strm.avail_out = (uInt)(cap - total);
        ret = inflate(&strm, Z_NO_FLUSH);
        if (ret == Z_STREAM_ERROR || ret == Z_DATA_ERROR || ret == Z_MEM_ERROR) {
            free(out); inflateEnd(&strm); if (zerr) *zerr = ret; return NULL;
        }
        total = cap - strm.avail_out;
    } while (ret != Z_STREAM_END);
    inflateEnd(&strm);
    if (out_len) *out_len = total;
    if (zerr) *zerr = Z_OK;
    return out;
}

static int likely_text(const unsigned char *buf, size_t n) {
    if (n==0) return 1;
    size_t bad = 0;
    for (size_t i=0;i<n;i++) {
        unsigned char c = buf[i];
        if (c==9||c==10||c==13) continue;
        if (c>=32 && c<=126) continue;
        if (c >= 0xC2 && c <= 0xF4) continue;
        if (c==0) { bad+=4; continue; }
        bad++;
    }
    return bad*10 <= n;
}

static void print_section_header(const char *title) {
    printf("\n=== %s ===\n", title ? title : "(unnamed)");
}

static void interpret_hdb_line(const char *line, Summary *sum) {
    const char *p = strchr(line, ':');
    if (!p) return;
    const char *q = p + 1;
    const char *r = strchr(q, ':');
    if (!r) return;
    size_t lablen = strlen(r+1);
    if (lablen == 0) return;
    sum->hdb_sigs++;
    print_section_header(r+1); 
    printf("type: hdb\n");
    printf("hash: ");
    fwrite(line, 1, (size_t)(p - line), stdout);
    printf("\nsize: %.*s\n", (int)(r - q), q);
}

static void interpret_ndb_line(const char *line, Summary *sum) {
    char buf[4096]; strncpy(buf, line, sizeof(buf)-1); buf[sizeof(buf)-1] = 0;
    char *saveptr = NULL;
    char *tok = strtok_r(buf, ":", &saveptr);
    const char *name = tok; tok = strtok_r(NULL, ":", &saveptr);
    const char *target = tok; tok = strtok_r(NULL, ":", &saveptr);
    const char *ofs = tok; tok = strtok_r(NULL, ":", &saveptr);
    const char *pattern = tok;
    if (!name) return;
    sum->ndb_sigs++;
    print_section_header(name);
    printf("type: ndb\n");
    if (target) printf("target: %s\n", target);
    if (ofs)    printf("offset: %s\n", ofs);
    if (pattern) {
        printf("pattern: ");
        for (int i=0; i<64 && pattern[i]; i++) putchar(pattern[i]);
        if ((int)strlen(pattern) > 64) printf("...");
        printf("\n");
    }
}

static void interpret_ldb_block(const unsigned char *buf, size_t n, Summary *sum) {
    sum->ldb_rules++;
    size_t pos = 0;
    size_t start = 0;
    while (pos < n && buf[pos] != '\n') pos++;
    size_t len = pos - start;
    char first[1024]; size_t copy = len < sizeof(first)-1 ? len : sizeof(first)-1;
    memcpy(first, buf + start, copy); first[copy] = 0;
    char *semi = strchr(first, ';');
    const char *rulename = first;
    if (semi) *semi = 0;
    if (!rulename || !*rulename) rulename = "(ldb rule)";
    print_section_header(rulename);
    printf("type: ldb\n");
    int subs = 0;
    const char *needle = "subsig=";
    const unsigned char *p = buf;
    while (p <= buf + n - strlen(needle)) {
        if (memcmp(p, needle, strlen(needle)) == 0) { subs++; p += strlen(needle); }
        else p++;
    }
    printf("subsig_count: %d\n", subs);
    const unsigned char *scan = buf;
    while (scan < buf + n) {
        const unsigned char *ln = memchr(scan, '\n', (size_t)(buf + n - scan));
        size_t l = ln ? (size_t)(ln - scan) : (size_t)(buf + n - scan);
        if (l > 6 && memmem(scan, l, "logic=", 6)) {
            printf("logic: ");
            fwrite(scan, 1, l, stdout);
            printf("\n");
            break;
        }
        if (!ln) break;
        scan = ln + 1;
    }
}

//--------------------------------------------------------------
// Extract TAR files (from CVD payload)
//--------------------------------------------------------------
struct tar_header {
    char name[100]; char mode[8]; char uid[8]; char gid[8]; char size[12]; char mtime[12];
    char checksum[8]; char typeflag; char linkname[100]; char magic[6]; char version[2];
    char uname[32]; char gname[32]; char devmajor[8]; char devminor[8]; char prefix[155]; char padding[12];
};

static size_t oct2int(const char *str, size_t size) {
    size_t v = 0;
    for (size_t i = 0; i < size && str[i]; i++) if (str[i]>='0'&&str[i]<='7') v=(v<<3)+(str[i]-'0');
    return v;
}

static int extract_tar(const unsigned char *tar, size_t len, const char *outdir) {
    size_t offset = 0;
    while (offset + 512 <= len) {
        struct tar_header *h = (struct tar_header *)(tar + offset);
        int zero=1; for(int i=0;i<512;i++) if(tar[offset+i]!=0){zero=0; break;}
        if(zero) break;
        char filename[256]; snprintf(filename,sizeof(filename),"%s/%s",outdir,h->name);
        size_t fsize = oct2int(h->size,sizeof(h->size));
        if(h->typeflag=='5'){ mkdir(filename,0777); chown(filename,TARGET_UID,TARGET_GID); chmod(filename,0777);}
        else if(h->typeflag=='0'||h->typeflag=='\0'){
            char pathbuf[256]; strcpy(pathbuf,filename);
            for(char *p=pathbuf+1;*p;p++){if(*p=='/'){*p=0; mkdir(pathbuf,0777); chown(pathbuf,TARGET_UID,TARGET_GID); chmod(pathbuf,0777); *p='/';}} 
            int fd=open(filename,O_WRONLY|O_CREAT|O_TRUNC,0666); if(fd>=0){write(fd,tar+offset+512,fsize); close(fd); chown(filename,TARGET_UID,TARGET_GID); chmod(filename,0666);}
        }
        size_t blocks=(fsize+511)/512; offset+=512+blocks*512;
    }
    return 0;
}

//--------------------------------------------------------------
// Print other text samples
//--------------------------------------------------------------
static void print_text_samples(const unsigned char *buf, size_t n, size_t max_lines, Summary *sum) {
    size_t pos=0, printed=0;
    while(pos<n && printed<max_lines){
        size_t start=pos;
        while(pos<n && buf[pos]!='\n') pos++;
        size_t len=pos-start;
        if(len){
            sum->other_lines++;
            char title[256]; size_t tlen=0;
            for(size_t i=0;i<len && i<sizeof(title)-1;i++){if(buf[start+i]==':'||isspace(buf[start+i])) break; title[tlen++]=buf[start+i];}
            title[tlen]=0;
            if(tlen) print_section_header(title);
            fwrite(buf+start,1,len,stdout); printf("\n"); printed++;
        }
        if(pos<n && buf[pos]=='\n') pos++;
    }
}

//--------------------------------------------------------------
// MAIN
//--------------------------------------------------------------
int main(void){
    Summary sum={0};
    unsigned long long virus_counter=1;

    printf("Reading CVD file: %s\n",CVD_FILE);
    FILE *f=fopen(CVD_FILE,"rb"); if(!f){perror("open");return 1;}
    fseek(f,0,SEEK_END); long fsz=ftell(f); fseek(f,0,SEEK_SET);
    unsigned char *filebuf=malloc((size_t)fsz); fread(filebuf,1,(size_t)fsz,f); fclose(f);

    long header_end=find_header_end(filebuf,(size_t)fsz); if(header_end<0){fprintf(stderr,"no header\n"); free(filebuf); return 1;}
    size_t hlen=(size_t)header_end; if(hlen>0 && filebuf[hlen-1]=='\n') hlen--; if(hlen>0 && filebuf[hlen-1]=='\r') hlen--;
    printf("CVD header:\n"); fwrite(filebuf,1,hlen,stdout); printf("\n");

    const unsigned char gz_magic[2]={0x1f,0x8b};
    long start=header_end; long gzpos=-1; size_t dec_len=0; unsigned char *dec=NULL; int zerr=Z_OK;
    for(;;){
        long found=find_magic(filebuf,(size_t)fsz,gz_magic,2,(size_t)start);
        if(found<0) break;
        gzpos=found;
        dec=inflate_gzip(filebuf,(size_t)fsz,(size_t)gzpos,&dec_len,&zerr);
        if(dec) break;
        start=gzpos+2;
    }
    if(!dec){fprintf(stderr,"Failed to inflate gzip (zerr=%d)\n",zerr); free(filebuf); return 1;}
    fprintf(stderr,"Inflated gzip at %ld -> %zu bytes\n\n",gzpos,dec_len);

    mkdir(OUTPUT_DIR,0777); chown(OUTPUT_DIR,TARGET_UID,TARGET_GID);

    struct archive *a=archive_read_new(); archive_read_support_filter_none(a); archive_read_support_format_all(a);
    if(archive_read_open_memory(a,dec,dec_len)!=ARCHIVE_OK){fprintf(stderr,"libarchive failed: %s\n",archive_error_string(a)); archive_read_free(a); free(dec); free(filebuf); return 1;}
    struct archive_entry *entry; const size_t CHUNK=128*1024; unsigned char *work=malloc(CHUNK);
    if(!work){archive_read_free(a); free(dec); free(filebuf); return 1;}
    printf("\n--- Interpreted signatures ---\n");

    while(archive_read_next_header(a,&entry)==ARCHIVE_OK){
        sum.files++;
        const char *name=archive_entry_pathname(entry);
        long long size=archive_entry_size(entry);
        printf("\n# File: %s (%lld bytes)\n",name?name:"(no-name)",size);
        size_t read_total=0, cap=0; unsigned char *ent=NULL; la_ssize_t r;
        while((r=archive_read_data(a,work,CHUNK))>0){
            if(read_total+(size_t)r+1>cap){size_t ncap=cap?cap*2:(size_t)r+1; while(ncap<read_total+(size_t)r+1) ncap*=2; unsigned char *p=realloc(ent,ncap); if(!p){free(ent); ent=NULL; break;} ent=p; cap=ncap;}
            if(ent) memcpy(ent+read_total,work,(size_t)r); read_total+=(size_t)r; if(read_total>=(size_t)size && size>=0) break;
        } if(ent) ent[read_total]=0;
        int text=ent?likely_text(ent,read_total):0; if(text) sum.text_files++; else sum.binary_files++;
        printf("type: %s\n",text?"text":"binary");

        if(text && name && strstr(name,".hdb")){
            char *saveptr=NULL; char *line=strtok_r((char*)ent,"\n",&saveptr);
            while(line){ if(*line){printf("\n# Virus %llu\n",virus_counter++); interpret_hdb_line(line,&sum);} line=strtok_r(NULL,"\n",&saveptr);}
        }
        else if(text && name && strstr(name,".ndb")){
            char *saveptr=NULL; char *line=strtok_r((char*)ent,"\n",&saveptr);
            while(line){ if(*line){printf("\n# Virus %llu\n",virus_counter++); interpret_ndb_line(line,&sum);} line=strtok_r(NULL,"\n",&saveptr);}
        }
        else if(text && name && strstr(name,".ldb")){
            printf("\n# Virus %llu\n",virus_counter++);
            interpret_ldb_block(ent,read_total,&sum);
        }
        else if(text){
            print_text_samples(ent,read_total,2,&sum);
        }
        else printf("note: binary content preserved\n");

        if(ent) free(ent);
    }

    printf("\n=== Summary ===\n");
    printf("files: %llu (text=%llu, binary=%llu)\n",sum.files,sum.text_files,sum.binary_files);
    printf("hdb signatures: %llu\n",sum.hdb_sigs);
    printf("ndb signatures: %llu\n",sum.ndb_sigs);
    printf("ldb rules: %llu\n",sum.ldb_rules);
    printf("other text lines: %llu\n",sum.other_lines);

    free(work); archive_read_free(a); free(dec); free(filebuf);

    // Optional: extract TAR to disk
    size_t tar_len=0; unsigned char *tar_data=inflate_gzip(filebuf,(size_t)fsz,header_end,&tar_len,&zerr);
    if(tar_data){ mkdir(OUTPUT_DIR,0777); chown(OUTPUT_DIR,TARGET_UID,TARGET_GID); extract_tar(tar_data,tar_len,OUTPUT_DIR); free(tar_data); }

    return 0;
}

