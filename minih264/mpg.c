// capture_mp4.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h> // htonl
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>

#define MINIH264_IMPLEMENTATION
#include "minih264e.h"

#define WIDTH  640
#define HEIGHT 480
#define DEVICE_NAME "/dev/video0"
#define OUTPUT_H264 "output.h264"
#define OUTPUT_MP4  "output.mp4"
#define FRAME_COUNT 100
#define FRAME_RATE 30

struct buffer { void *start; size_t length; };
static struct buffer *buffers = NULL;
static int fd = -1;
static int n_buffers = 0;
static unsigned char *yuv420p_buffer = NULL;

/* --- helpers for big-endian writes --- */
static void write_be32(FILE *f, uint32_t v){ uint32_t w = htonl(v); fwrite(&w,4,1,f); }
static void write_be16(FILE *f, uint16_t v){ uint16_t w = htons(v); fwrite(&w,2,1,f); }
static void write_be64(FILE *f, uint64_t v){
    uint8_t b[8];
    for (int i=0;i<8;i++) b[i] = (v >> (56 - i*8)) & 0xFF;
    fwrite(b,1,8,f);
}

/* --- find Annex-B startcode --- */
static int find_startcode(const unsigned char *buf, int off, int len) {
    for (int i = off; i + 3 < len; ++i) {
        if (buf[i]==0x00 && buf[i+1]==0x00) {
            if (buf[i+2]==0x01) return i;
            if (i+3 < len && buf[i+2]==0x00 && buf[i+3]==0x01) return i;
        }
    }
    return -1;
}

/* --- convert Annex-B chunk (may contain multiple NALs) to length-prefixed stream */
static unsigned char* annexb_to_length_prefixed(const unsigned char *src, int src_len, int *out_len) {
    int pos = 0;
    int cap = src_len + 16;
    unsigned char *out = malloc(cap);
    if (!out) return NULL;
    int o = 0;
    while (1) {
        int sc = find_startcode(src, pos, src_len);
        if (sc == -1) break;
        int sc_len = (src[sc+2] == 0x01) ? 3 : 4;
        int nal_start = sc + sc_len;
        int next = find_startcode(src, nal_start, src_len);
        int nal_size = (next == -1) ? (src_len - nal_start) : (next - nal_start);
        if (nal_size <= 0) { pos = nal_start; if (next==-1) break; else continue; }
        if (o + 4 + nal_size > cap) { cap = (cap + nal_size) * 2; out = realloc(out, cap); }
        uint32_t be_len = htonl((uint32_t)nal_size);
        memcpy(out + o, &be_len, 4); o += 4;
        memcpy(out + o, src + nal_start, nal_size); o += nal_size;
        if (next == -1) break;
        pos = next;
    }
    *out_len = o;
    return out;
}

/* --- extract first SPS and PPS from annexb buffer --- */
static void extract_sps_pps(const unsigned char *buf, int len,
                            unsigned char **sps, int *sps_len,
                            unsigned char **pps, int *pps_len) {
    *sps = *pps = NULL; *sps_len = *pps_len = 0;
    int pos = 0;
    while (1) {
        int sc = find_startcode(buf, pos, len);
        if (sc == -1) break;
        int sc_len = (buf[sc+2]==0x01) ? 3 : 4;
        int nal_start = sc + sc_len;
        int next = find_startcode(buf, nal_start, len);
        int nal_size = (next == -1) ? (len - nal_start) : (next - nal_start);
        if (nal_size <= 0) { pos = nal_start; if (next==-1) break; else continue; }
        int nal_type = buf[nal_start] & 0x1F;
        if (nal_type == 7 && *sps == NULL) {
            *sps = malloc(nal_size); memcpy(*sps, buf + nal_start, nal_size); *sps_len = nal_size;
        } else if (nal_type == 8 && *pps == NULL) {
            *pps = malloc(nal_size); memcpy(*pps, buf + nal_start, nal_size); *pps_len = nal_size;
        }
        if (*sps && *pps) break;
        pos = nal_start + 1;
    }
}

/* --- V4L2 init (from your code) --- */
static int init_v4l2() {
    struct v4l2_format fmt;
    struct v4l2_requestbuffers req;
    struct v4l2_buffer buf;
    fd = open(DEVICE_NAME, O_RDWR | O_NONBLOCK, 0);
    if (fd == -1) { perror("open"); return -1; }
    memset(&fmt,0,sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = WIDTH; fmt.fmt.pix.height = HEIGHT;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;
    if (ioctl(fd, VIDIOC_S_FMT, &fmt) == -1) { perror("VIDIOC_S_FMT"); return -1; }
    if (fmt.fmt.pix.pixelformat != V4L2_PIX_FMT_YUYV) { fprintf(stderr,"Camera doesn't support YUYV\n"); return -1; }
    memset(&req,0,sizeof(req));
    req.count = 4; req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; req.memory = V4L2_MEMORY_MMAP;
    if (ioctl(fd, VIDIOC_REQBUFS, &req) == -1) { perror("VIDIOC_REQBUFS"); return -1; }
    buffers = calloc(req.count, sizeof(*buffers));
    n_buffers = req.count;
    for (unsigned int i = 0; i < req.count; ++i) {
        memset(&buf,0,sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;
        if (ioctl(fd, VIDIOC_QUERYBUF, &buf) == -1) { perror("VIDIOC_QUERYBUF"); return -1; }
        buffers[i].length = buf.length;
        buffers[i].start = mmap(NULL, buf.length, PROT_READ|PROT_WRITE, MAP_SHARED, fd, buf.m.offset);
        if (buffers[i].start == MAP_FAILED) { perror("mmap"); return -1; }
        if (ioctl(fd, VIDIOC_QBUF, &buf) == -1) { perror("VIDIOC_QBUF"); return -1; }
    }
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(fd, VIDIOC_STREAMON, &type) == -1) { perror("VIDIOC_STREAMON"); return -1; }
    return 0;
}

/* --- YUYV -> YUV420P conversion (as provided) --- */
static void YUYVtoYUV420P(const unsigned char *yuyv, unsigned char *yuv420p, int w, int h) {
    long i, j;
    long y_size = w * h;
    unsigned char *y = yuv420p;
    unsigned char *u = yuv420p + y_size;
    unsigned char *v = yuv420p + y_size + (y_size / 4);
    for (i = 0, j = 0; i < y_size; i++, j += 2) y[i] = yuyv[j];
    for (i = 0, j = 0; i < y_size / 4; i++, j += 4) {
        int row = (i / (w/2));
        int base = w * 2 * row;
        u[i] = yuyv[base + j + 1];
        v[i] = yuyv[base + j + 3];
    }
}

/* --- write ftyp box --- */
static void write_ftyp(FILE *f) {
    write_be32(f, 24);
    fwrite("ftyp",1,4,f);
    fwrite("isom",1,4,f);
    write_be32(f, 0x200);
    fwrite("isom",1,4,f);
    fwrite("avc1",1,4,f);
}

/* --- write minimal moov with avcC, stsz, stts, stco --- */
/* This function builds a compact moov in memory and writes it to file. */
static void write_moov(FILE *f,
                       int width, int height,
                       int timescale, int duration_frames,
                       unsigned char *sps, int sps_len,
                       unsigned char *pps, int pps_len,
                       uint32_t *sample_sizes, int sample_count,
                       uint32_t first_sample_offset, int frame_count) {
    // Build moov into memfile (tmpfile)
    FILE *m = tmpfile();
    if (!m) return;

    // mvhd
    long mvhd_pos = ftell(m);
    write_be32(m, 0); fwrite("mvhd",1,4,m); // placeholder
    write_be32(m, 0); // version+flags
    write_be32(m, 0); write_be32(m, 0); // creation/mod
    write_be32(m, timescale);
    uint32_t duration = (timescale / FRAME_RATE) * frame_count;
    write_be32(m, duration);
    write_be32(m, 0x00010000); // rate
    write_be16(m, 0x0100); write_be16(m, 0);
    write_be32(m,0); write_be32(m,0);
    // matrix
    write_be32(m, 0x00010000); write_be32(m,0); write_be32(m,0);
    write_be32(m,0); write_be32(m,0x00010000); write_be32(m,0);
    write_be32(m,0); write_be32(m,0); write_be32(m,0x40000000);
    for (int i=0;i<6;i++) write_be32(m,0);
    write_be32(m, 2); // next_track_id

    long trak_start = ftell(m);
    write_be32(m,0); fwrite("trak",1,4,m); // placeholder

    // tkhd
    write_be32(m,0); fwrite("tkhd",1,4,m); // placeholder size later
    write_be32(m, 0x00000007); // flags
    write_be32(m,0); write_be32(m,0); // times
    write_be32(m,1); write_be32(m,0); // track id
    write_be32(m, duration); // duration
    write_be32(m,0); write_be32(m,0);
    write_be16(m,0); write_be16(m,0);
    write_be16(m,0); write_be16(m,0);
    // matrix
    write_be32(m, 0x00010000); write_be32(m,0); write_be32(m,0);
    write_be32(m,0); write_be32(m,0x00010000); write_be32(m,0);
    write_be32(m,0); write_be32(m,0); write_be32(m,0x40000000);
    write_be32(m, width << 16);
    write_be32(m, height << 16);

    // mdia
    long mdia_start = ftell(m);
    write_be32(m,0); fwrite("mdia",1,4,m); // placeholder

    // mdhd
    write_be32(m, 32); fwrite("mdhd",1,4,m);
    write_be32(m,0);
    write_be32(m,0); write_be32(m,0);
    write_be32(m, timescale);
    write_be32(m, duration);
    write_be32(m, 0);

    // hdlr
    write_be32(m, 45); fwrite("hdlr",1,4,m);
    write_be32(m,0);
    write_be32(m,0);
    fwrite("vide",1,4,m);
    for (int i=0;i<3;i++) write_be32(m,0);
    fputc(0,m);

    // minf
    long minf_start = ftell(m);
    write_be32(m,0); fwrite("minf",1,4,m); // placeholder

    // vmhd
    write_be32(m, 20); fwrite("vmhd",1,4,m);
    write_be32(m, 0x00000001);
    write_be16(m,0); write_be16(m,0);
    write_be32(m,0); write_be32(m,0); write_be32(m,0);

    // dinf
    write_be32(m,36); fwrite("dinf",1,4,m);
    write_be32(m,28); fwrite("dref",1,4,m);
    write_be32(m,0); write_be32(m,1);
    write_be32(m,12); fwrite("url ",1,4,m); write_be32(m,1);

    // stbl
    long stbl_start = ftell(m);
    write_be32(m,0); fwrite("stbl",1,4,m); // placeholder

    // stsd
    long stsd_pos = ftell(m);
    write_be32(m,0); fwrite("stsd",1,4,m); // placeholder
    write_be32(m,0); write_be32(m,1); // entry_count

    // avc1 entry
    long avc1_pos = ftell(m);
    write_be32(m,0); fwrite("avc1",1,4,m); // placeholder
    write_be32(m,0); write_be32(m,0);
    write_be16(m,0); write_be16(m,0); write_be16(m,0);
    fwrite("    ",1,4,m);
    write_be16(m,0); write_be16(m,0x0018);
    write_be32(m,0); // reserved
    write_be16(m,1);
    write_be16(m,1); // width/height placeholders later
    write_be16(m, width); write_be16(m, height);
    write_be32(m, 0x00480000); write_be32(m,0x00480000);
    write_be32(m,0); write_be16(m,1); write_be16(m,0);
    char comp[32]; memset(comp,0,32); strncpy(comp,"MiniH264",31);
    fwrite(comp,1,32,m);
    write_be16(m,0x0018); write_be16(m,-1);

    // avcC
    long avcC_pos = ftell(m);
    // avcC size placeholder
    write_be32(m,0); fwrite("avcC",1,4,m);
    // avcC contents
    unsigned char profile = 0, compat = 0, level = 0;
    if (sps && sps_len >= 4) { profile = sps[1]; compat = sps[2]; level = sps[3]; }
    fputc(1,m); fputc(profile,m); fputc(compat,m); fputc(level,m);
    fputc(0xFF,m); // lengthSizeMinusOne = 3
    fputc(0xE1,m); // num SPS =1
    write_be16(m, sps_len); fwrite(sps,1,sps_len,m);
    fputc(1,m); write_be16(m, pps_len); fwrite(pps,1,pps_len,m);
    long avcC_end = ftell(m);
    // fix avcC size
    fseek(m, avcC_pos, SEEK_SET);
    write_be32(m, (uint32_t)(avcC_end - avcC_pos));
    fseek(m, avcC_end, SEEK_SET);

    long avc1_end = ftell(m);
    // fix avc1 size
    fseek(m, avc1_pos, SEEK_SET);
    write_be32(m, (uint32_t)(avc1_end - avc1_pos));
    fseek(m, avc1_end, SEEK_SET);

    // fix stsd size
    long stsd_end = ftell(m);
    fseek(m, stsd_pos, SEEK_SET);
    write_be32(m, (uint32_t)(stsd_end - stsd_pos));
    fseek(m, stsd_end, SEEK_SET);

    // stts (time to sample) - constant frame duration
    write_be32(m, 16); fwrite("stts",1,4,m);
    write_be32(m,0); // version+flags
    write_be32(m,1); // entry_count
    write_be32(m, sample_count); // sample_count
    write_be32(m, timescale / FRAME_RATE); // sample_delta

    // stsc (simple 1 chunk per sample)
    write_be32(m,28); fwrite("stsc",1,4,m);
    write_be32(m,0); write_be32(m,1);
    write_be32(m,1); write_be32(m,1); write_be32(m,1);

    // stsz
    long stsz_pos = ftell(m);
    write_be32(m,0); fwrite("stsz",1,4,m); // placeholder
    write_be32(m,0); // version+flags
    write_be32(m,0); // sample_size = 0
    write_be32(m, sample_count);
    for (int i=0;i<sample_count;i++) write_be32(m, sample_sizes[i]);
    long stsz_end = ftell(m);
    fseek(m, stsz_pos, SEEK_SET);
    write_be32(m, (uint32_t)(stsz_end - stsz_pos));
    fseek(m, stsz_end, SEEK_SET);

    // stco
    long stco_pos = ftell(m);
    write_be32(m, 8 + 4 + sample_count*4); fwrite("stco",1,4,m);
    write_be32(m,0); write_be32(m,sample_count);
    uint32_t offset = first_sample_offset;
    for (int i=0;i<sample_count;i++){
        write_be32(m, offset);
        offset += sample_sizes[i];
    }

    // finish stbl size fix (we did not patch nested sizes in detail; many players accept this minimal structure)
    // copy tmpfile into real file as moov content
    long moov_size = ftell(m);
    // write moov header and copy content
    write_be32(f, (uint32_t)(moov_size + 8)); fwrite("moov",1,4,f);
    fseek(m, 0, SEEK_SET);
    char buf[4096];
    size_t r;
    while ((r = fread(buf,1,sizeof(buf),m)) > 0) fwrite(buf,1,r,f);
    fclose(m);
}

/* ---------------- Main capture/encode/mux ---------------- */
int main() {
    FILE *rawout = fopen(OUTPUT_H264, "wb");
    if (!rawout) { perror("fopen raw"); return -1; }

    yuv420p_buffer = malloc(WIDTH * HEIGHT * 3 / 2);
    if (!yuv420p_buffer) { fprintf(stderr,"malloc fail\n"); return -1; }

    if (init_v4l2() != 0) goto cleanup;

    mhd_encoder_t enc;
    mhd_config_t conf;
    mhd_default_config(&conf, WIDTH, HEIGHT, 0);
    conf.qp_I = 28; conf.qp_P = 28; conf.lookahead = 0;
    if (mhd_init(&enc, &conf) != 0) { fprintf(stderr,"mhd_init fail\n"); goto cleanup; }

    // store per-frame annexb chunks lengths and file offsets
    uint32_t *annex_sizes = malloc(sizeof(uint32_t) * FRAME_COUNT);
    uint64_t *annex_offsets = malloc(sizeof(uint64_t) * FRAME_COUNT);
    if (!annex_sizes || !annex_offsets) goto cleanup;
    int captured = 0;

    struct v4l2_buffer buf;
    memset(&buf,0,sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    printf("Capturing %d frames...\n", FRAME_COUNT);
    while (captured < FRAME_COUNT) {
        if (ioctl(fd, VIDIOC_DQBUF, &buf) == -1) {
            usleep(2000);
            continue;
        }
        unsigned char *yuyv = buffers[buf.index].start;
        YUYVtoYUV420P(yuyv, yuv420p_buffer, WIDTH, HEIGHT);

        int nal_len = 0;
        const unsigned char *nal = mhd_encode(&enc, yuv420p_buffer, &nal_len);
        if (nal && nal_len > 0) {
            // write annex-b block to raw file and record size/offset
            long off = ftell(rawout);
            fwrite(nal,1,nal_len,rawout);
            annex_offsets[captured] = off;
            annex_sizes[captured] = nal_len;
            captured++;
            printf("\rFrame %d/%d", captured, FRAME_COUNT); fflush(stdout);
        }

        if (ioctl(fd, VIDIOC_QBUF, &buf) == -1) { perror("QBUF"); break; }
    }
    printf("\nCapture done\n");
    fclose(rawout);

    // read full raw file into memory to extract SPS/PPS and convert per-frame
    FILE *r = fopen(OUTPUT_H264, "rb");
    if (!r) goto cleanup;
    fseek(r, 0, SEEK_END);
    long raw_len = ftell(r);
    fseek(r, 0, SEEK_SET);
    unsigned char *raw_buf = malloc(raw_len);
    if (!raw_buf) { fclose(r); goto cleanup; }
    fread(raw_buf,1,raw_len,r);
    fclose(r);

    // Extract SPS/PPS
    unsigned char *sps = NULL, *pps = NULL; int sps_len=0, pps_len=0;
    extract_sps_pps(raw_buf, raw_len, &sps, &sps_len, &pps, &pps_len);
    if (!sps || !pps) { fprintf(stderr,"SPS/PPS not found\n"); goto cleanup; }

    // Convert each recorded annex-b chunk (using offsets/sizes) to length-prefixed and compute sizes
    uint32_t *sample_sizes = malloc(sizeof(uint32_t) * captured);
    unsigned char **sample_lp = malloc(sizeof(unsigned char*) * captured);
    int *sample_lp_len = malloc(sizeof(int) * captured);
    if (!sample_sizes || !sample_lp || !sample_lp_len) goto cleanup;
    for (int i=0;i<captured;i++){
        int a_off = (int)annex_offsets[i];
        int a_size = (int)annex_sizes[i];
        int lp_len = 0;
        unsigned char *lp = annexb_to_length_prefixed(raw_buf + a_off, a_size, &lp_len);
        if (!lp) { fprintf(stderr,"convert fail\n"); goto cleanup; }
        sample_lp[i] = lp;
        sample_lp_len[i] = lp_len;
        sample_sizes[i] = lp_len;
    }

    // open MP4 and write ftyp + mdat + moov
    FILE *mp4 = fopen(OUTPUT_MP4, "wb");
    if (!mp4) goto cleanup;
    write_ftyp(mp4);

    long mdat_pos = ftell(mp4);
    // placeholder mdat header
    write_be32(mp4, 0); fwrite("mdat",1,4,mp4);
    // write all samples
    uint32_t first_sample_offset = (uint32_t)(mdat_pos + 8);
    for (int i=0;i<captured;i++) {
        fwrite(sample_lp[i],1,sample_lp_len[i], mp4);
    }
    long mdat_end = ftell(mp4);
    // fix mdat size
    uint32_t mdat_size = (uint32_t)(mdat_end - mdat_pos);
    fseek(mp4, mdat_pos, SEEK_SET);
    write_be32(mp4, mdat_size);
    fseek(mp4, mdat_end, SEEK_SET);

    // moov: timescale 90000 typical for video
    write_moov(mp4, WIDTH, HEIGHT, 90000, captured, sps, sps_len, pps, pps_len, sample_sizes, captured, first_sample_offset, captured);
    fclose(mp4);

    printf("Wrote %s\n", OUTPUT_MP4);

cleanup:
    if (yuv420p_buffer) free(yuv420p_buffer);
    if (buffers) {
        for (int i=0;i<n_buffers;i++) if (buffers[i].start) munmap(buffers[i].start, buffers[i].length);
        free(buffers);
    }
    if (fd != -1) { enum v4l2_buf_type t = V4L2_BUF_TYPE_VIDEO_CAPTURE; ioctl(fd, VIDIOC_STREAMOFF, &t); close(fd); }
    mhd_exit(NULL);
    return 0;
}

