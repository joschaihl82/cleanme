// mp4.c
// Capture from /dev/video0 (YUYV 640x480), encode with x264, write output.h264 and output.mp4.
// Compile: cc -std=c99 -O2 -Wall mp4.c -lx264 -o mp4

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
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

/* --- x264-backed mhd API --- */
typedef struct {
    x264_param_t params;
    x264_t *encoder;
    x264_picture_t pic_in;
    x264_picture_t pic_out;
    int width, height, fps;
    unsigned char *last_buf;
    int last_len;
} mhd_encoder_t;

typedef struct {
    int qp_I;
    int qp_P;
    int lookahead;
} mhd_config_t;

static void mhd_default_config(mhd_config_t *c, int w, int h, int fps) {
    if (!c) return;
    c->qp_I = 28;
    c->qp_P = 28;
    c->lookahead = 0;
    (void)w;(void)h;(void)fps;
}

static int mhd_init(mhd_encoder_t *enc, mhd_config_t *c) {
    if (!enc || !c) return -1;
    memset(enc,0,sizeof(*enc));
    enc->width = WIDTH; enc->height = HEIGHT; enc->fps = FRAME_RATE;

    x264_param_default_preset(&enc->params, "veryfast", "zerolatency");
    enc->params.i_csp = X264_CSP_I420;
    enc->params.i_width = enc->width;
    enc->params.i_height = enc->height;
    enc->params.i_fps_num = enc->fps;
    enc->params.i_fps_den = 1;
    enc->params.b_vfr_input = 0;
    enc->params.i_keyint_max = enc->fps * 2;
    enc->params.i_threads = 1;
    enc->params.i_log_level = X264_LOG_NONE;

    enc->params.rc.i_rc_method = X264_RC_CQP;
    enc->params.rc.i_qp_constant = c->qp_P;
    enc->params.rc.i_qp_min = c->qp_P;
    enc->params.rc.i_qp_max = c->qp_P;
    enc->params.b_repeat_headers = 1; // SPS/PPS before IDR frames
    enc->params.b_annexb = 1;

    if (x264_param_apply_profile(&enc->params, "baseline") < 0) return -1;

    enc->encoder = x264_encoder_open(&enc->params);
    if (!enc->encoder) return -1;

    x264_picture_alloc(&enc->pic_in, X264_CSP_I420, enc->width, enc->height);
    x264_picture_init(&enc->pic_in);
    enc->pic_in.i_pts = 0;

    enc->last_buf = NULL; enc->last_len = 0;
    return 0;
}

static const unsigned char *mhd_encode(mhd_encoder_t *enc, const unsigned char *yuv, int *out_len) {
    if (!enc || !enc->encoder || !out_len) return NULL;
    if (enc->last_buf) { free(enc->last_buf); enc->last_buf = NULL; enc->last_len = 0; }

    int ysz = enc->width * enc->height;
    memcpy(enc->pic_in.img.plane[0], yuv, ysz);
    memcpy(enc->pic_in.img.plane[1], yuv + ysz, ysz/4);
    memcpy(enc->pic_in.img.plane[2], yuv + ysz + ysz/4, ysz/4);

    enc->pic_in.i_pts++;

    x264_nal_t *nals; int i_nals;
    int frame_size = x264_encoder_encode(enc->encoder, &nals, &i_nals, &enc->pic_in, &enc->pic_out);
    if (frame_size <= 0) { *out_len = 0; return NULL; }

    int total = 0;
    for (int i=0;i<i_nals;i++) total += nals[i].i_payload;
    unsigned char *buf = malloc(total);
    if (!buf) return NULL;
    int off = 0;
    for (int i=0;i<i_nals;i++) {
        memcpy(buf + off, nals[i].p_payload, nals[i].i_payload);
        off += nals[i].i_payload;
    }
    enc->last_buf = buf; enc->last_len = total;
    *out_len = total;
    return enc->last_buf;
}

static void mhd_exit(mhd_encoder_t *enc) {
    if (!enc) return;
    if (enc->encoder) {
        x264_nal_t *nals; int i_nals;
        while (x264_encoder_encode(enc->encoder, &nals, &i_nals, NULL, &enc->pic_out) > 0) { /* flush */ }
        x264_encoder_close(enc->encoder);
        enc->encoder = NULL;
    }
    x264_picture_clean(&enc->pic_in);
    if (enc->last_buf) free(enc->last_buf);
    enc->last_buf = NULL; enc->last_len = 0;
}

/* --- helpers --- */
static void write_be32(FILE *f, uint32_t v){ uint32_t w = htonl(v); fwrite(&w,4,1,f); }
static void write_be16(FILE *f, uint16_t v){ uint16_t w = htons(v); fwrite(&w,2,1,f); }

static int find_startcode(const unsigned char *buf, int off, int len) {
    for (int i = off; i + 3 < len; ++i) {
        if (buf[i]==0x00 && buf[i+1]==0x00) {
            if (buf[i+2]==0x01) return i;
            if (i+3 < len && buf[i+2]==0x00 && buf[i+3]==0x01) return i;
        }
    }
    return -1;
}

/* convert Annex-B chunk (may contain multiple NALs) to length-prefixed stream (4-byte size + NAL payload) */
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
        if (o + 4 + nal_size > cap) { cap = (cap + nal_size) * 2; out = realloc(out, cap); if (!out) return NULL; }
        uint32_t be_len = htonl((uint32_t)nal_size);
        memcpy(out + o, &be_len, 4); o += 4;
        memcpy(out + o, src + nal_start, nal_size); o += nal_size;
        if (next == -1) break;
        pos = next;
    }
    *out_len = o;
    return out;
}

/* extract first SPS and PPS (payload bytes without startcodes) from annex-b buffer */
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

/* --- robust nested moov writer --- */
static long box_start(FILE *f, const char type[4]) {
    long pos = ftell(f);
    write_be32(f, 0);
    fwrite(type,1,4,f);
    return pos;
}
static void box_end(FILE *f, long header_pos) {
    long cur = ftell(f);
    uint32_t size = (uint32_t)(cur - header_pos);
    fseek(f, header_pos, SEEK_SET);
    write_be32(f, size);
    fseek(f, cur, SEEK_SET);
}

static void write_moov_fixed(FILE *out,
    int width, int height, int timescale, int frame_count,
    unsigned char *sps, int sps_len, unsigned char *pps, int pps_len,
    uint32_t *sample_sizes, int sample_count, uint32_t first_sample_offset)
{
    FILE *m = tmpfile();
    if (!m) return;

    long moov = box_start(m, "moov");

    long mvhd = box_start(m, "mvhd");
    write_be32(m,0); // version+flags
    write_be32(m,0); write_be32(m,0);
    write_be32(m, timescale);
    write_be32(m, (timescale / FRAME_RATE) * frame_count);
    write_be32(m, 0x00010000);
    write_be16(m, 0x0100); write_be16(m, 0);
    write_be32(m,0); write_be32(m,0);
    // matrix
    write_be32(m, 0x00010000); write_be32(m,0); write_be32(m,0);
    write_be32(m,0); write_be32(m,0x00010000); write_be32(m,0);
    write_be32(m,0); write_be32(m,0); write_be32(m,0x40000000);
    for (int i=0;i<6;i++) write_be32(m,0);
    write_be32(m, 2);
    box_end(m, mvhd);

    long trak = box_start(m, "trak");
      long tkhd = box_start(m, "tkhd");
      write_be32(m, 0x00000007);
      write_be32(m,0); write_be32(m,0);
      write_be32(m,1); write_be32(m,0);
      write_be32(m, (timescale / FRAME_RATE) * frame_count);
      write_be32(m,0); write_be32(m,0);
      write_be16(m,0); write_be16(m,0);
      write_be16(m,0); write_be16(m,0);
      // matrix
      write_be32(m, 0x00010000); write_be32(m,0); write_be32(m,0);
      write_be32(m,0); write_be32(m,0x00010000); write_be32(m,0);
      write_be32(m,0); write_be32(m,0); write_be32(m,0x40000000);
      write_be32(m, width << 16);
      write_be32(m, height << 16);
      box_end(m, tkhd);

      long mdia = box_start(m, "mdia");
        long mdhd = box_start(m, "mdhd");
        write_be32(m,0); write_be32(m,0); write_be32(m,0);
        write_be32(m, timescale);
        write_be32(m, (timescale / FRAME_RATE) * frame_count);
        write_be32(m,0);
        box_end(m, mdhd);

        long hdlr = box_start(m, "hdlr");
        write_be32(m,0); write_be32(m,0);
        fwrite("vide",1,4,m);
        write_be32(m,0); write_be32(m,0); write_be32(m,0);
        fputc(0,m);
        box_end(m, hdlr);

        long minf = box_start(m, "minf");
          long vmhd = box_start(m, "vmhd");
          write_be32(m, 0x00000001);
          write_be16(m,0); write_be16(m,0);
          write_be32(m,0); write_be32(m,0); write_be32(m,0);
          box_end(m, vmhd);

          long dinf = box_start(m, "dinf");
            long dref = box_start(m, "dref");
            write_be32(m,0); write_be32(m,1);
            long url = box_start(m, "url ");
            write_be32(m,1);
            box_end(m, url);
            box_end(m, dref);
          box_end(m, dinf);

          long stbl = box_start(m, "stbl");
            long stsd = box_start(m, "stsd");
            write_be32(m,0); write_be32(m,1);

            long avc1 = box_start(m, "avc1");
            write_be32(m,0); write_be32(m,0);
            write_be16(m,0); write_be16(m,0); write_be16(m,0);
            fwrite("    ",1,4,m);
            write_be16(m,0); write_be16(m,0x0018);
            write_be32(m,0);
            write_be16(m,1);
            write_be16(m, width); write_be16(m, height);
            write_be32(m, 0x00480000); write_be32(m,0x00480000);
            write_be32(m,0); write_be16(m,1); write_be16(m,0);
            char comp[32]; memset(comp,0,32); strncpy(comp,"x264",31);
            fwrite(comp,1,32,m);
            write_be16(m,0x0018); write_be16(m,(uint16_t)-1);

            long avcC = box_start(m, "avcC");
            fputc(1,m);
            unsigned char profile=0,compat=0,level=0;
            if (sps && sps_len >= 4) { profile = sps[1]; compat = sps[2]; level = sps[3]; }
            fputc(profile,m); fputc(compat,m); fputc(level,m);
            fputc(0xFF,m); // lengthSizeMinusOne
            fputc(0xE1,m); // num SPS
            write_be16(m, sps_len); fwrite(sps,1,sps_len,m);
            fputc(1,m); write_be16(m, pps_len); fwrite(pps,1,pps_len,m);
            box_end(m, avcC);

            box_end(m, avc1);
            box_end(m, stsd);

            long stts = box_start(m, "stts");
            write_be32(m,0); write_be32(m,1);
            write_be32(m, sample_count);
            write_be32(m, timescale / FRAME_RATE);
            box_end(m, stts);

            long stsc = box_start(m, "stsc");
            write_be32(m,0); write_be32(m,1);
            write_be32(m,1); write_be32(m,1); write_be32(m,1);
            box_end(m, stsc);

            long stsz = box_start(m, "stsz");
            write_be32(m,0); write_be32(m,0); write_be32(m, sample_count);
            for (int i=0;i<sample_count;i++) write_be32(m, sample_sizes[i]);
            box_end(m, stsz);

            long stco = box_start(m, "stco");
            write_be32(m,0); write_be32(m, sample_count);
            uint32_t offset = first_sample_offset;
            for (int i=0;i<sample_count;i++){ write_be32(m, offset); offset += sample_sizes[i]; }
            box_end(m, stco);

          box_end(m, stbl);
        box_end(m, minf);
      box_end(m, mdia);
    box_end(m, trak);
    box_end(m, moov);

    long cur = ftell(m);
    fseek(m, 0, SEEK_SET);
    char tmp[4096];
    size_t r;
    while ((r = fread(tmp,1,sizeof(tmp),m)) > 0) fwrite(tmp,1,r,out);
    fclose(m);
}

/* --- V4L2 capture init --- */
static int init_v4l2_capture() {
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

/* YUYV -> YUV420P */
static void YUYVtoYUV420P(const unsigned char *yuyv, unsigned char *yuv420p, int w, int h) {
    long i, j;
    long y_size = w * h;
    unsigned char *y = yuv420p;
    unsigned char *u = yuv420p + y_size;
    unsigned char *v = yuv420p + y_size + (y_size / 4);
    for (i = 0, j = 0; i < y_size; ++i, j += 2) y[i] = yuyv[j];
    for (i = 0, j = 0; i < y_size / 4; ++i, j += 4) {
        int row = (i / (w/2));
        int base = w * 2 * row;
        u[i] = yuyv[base + j + 1];
        v[i] = yuyv[base + j + 3];
    }
}

/* ftyp writer */
static void write_ftyp(FILE *f) {
    write_be32(f, 24);
    fwrite("ftyp",1,4,f);
    fwrite("isom",1,4,f);
    write_be32(f, 0x200);
    fwrite("isom",1,4,f);
    fwrite("avc1",1,4,f);
}

/* ---------------- main ---------------- */
int main() {
    FILE *rawout = fopen(OUTPUT_H264, "wb");
    if (!rawout) { perror("fopen raw"); return -1; }

    yuv420p_buffer = malloc(WIDTH * HEIGHT * 3 / 2);
    if (!yuv420p_buffer) { fprintf(stderr,"malloc fail\n"); return -1; }

    if (init_v4l2_capture() != 0) goto cleanup;

    mhd_encoder_t enc;
    mhd_config_t conf;
    mhd_default_config(&conf, WIDTH, HEIGHT, FRAME_RATE);
    conf.qp_I = 28; conf.qp_P = 28; conf.lookahead = 0;
    if (mhd_init(&enc, &conf) != 0) { fprintf(stderr,"mhd_init fail\n"); goto cleanup; }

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
        if (ioctl(fd, VIDIOC_DQBUF, &buf) == -1) { usleep(2000); continue; }
        unsigned char *yuyv = buffers[buf.index].start;
        YUYVtoYUV420P(yuyv, yuv420p_buffer, WIDTH, HEIGHT);

        int nal_len = 0;
        const unsigned char *nal = mhd_encode(&enc, yuv420p_buffer, &nal_len);
        if (nal && nal_len > 0) {
            long off = ftell(rawout);
            fwrite(nal,1,nal_len,rawout);
            annex_offsets[captured] = (uint64_t)off;
            annex_sizes[captured] = (uint32_t)nal_len;
            captured++;
            printf("\rFrame %d/%d", captured, FRAME_COUNT); fflush(stdout);
        }
        if (ioctl(fd, VIDIOC_QBUF, &buf) == -1) { perror("QBUF"); break; }
    }
    printf("\nCapture done\n");
    fclose(rawout);

    /* read raw file */
    FILE *r = fopen(OUTPUT_H264, "rb");
    if (!r) goto cleanup;
    fseek(r, 0, SEEK_END);
    long raw_len = ftell(r);
    fseek(r, 0, SEEK_SET);
    unsigned char *raw_buf = malloc(raw_len ? raw_len : 1);
    if (!raw_buf) { fclose(r); goto cleanup; }
    if (raw_len) fread(raw_buf,1,raw_len,r);
    fclose(r);

    unsigned char *sps = NULL, *pps = NULL; int sps_len=0, pps_len=0;
    extract_sps_pps(raw_buf, (int)raw_len, &sps, &sps_len, &pps, &pps_len);
    if (!sps || !pps) { fprintf(stderr,"SPS/PPS not found\n"); goto cleanup; }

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

    FILE *mp4 = fopen(OUTPUT_MP4, "wb");
    if (!mp4) goto cleanup;
    write_ftyp(mp4);

    long mdat_pos = ftell(mp4);
    write_be32(mp4, 0); fwrite("mdat",1,4,mp4);
    uint32_t first_sample_offset = (uint32_t)(mdat_pos + 8);
    for (int i=0;i<captured;i++) {
        fwrite(sample_lp[i],1,sample_lp_len[i], mp4);
    }
    long mdat_end = ftell(mp4);
    uint32_t mdat_size = (uint32_t)(mdat_end - mdat_pos);
    fseek(mp4, mdat_pos, SEEK_SET);
    write_be32(mp4, mdat_size);
    fseek(mp4, mdat_end, SEEK_SET);

    write_moov_fixed(mp4, WIDTH, HEIGHT, 90000, captured, sps, sps_len, pps, pps_len, sample_sizes, captured, first_sample_offset);
    fclose(mp4);

    printf("Wrote %s\n", OUTPUT_MP4);

cleanup:
    if (yuv420p_buffer) free(yuv420p_buffer);
    if (raw_buf) free(raw_buf);
    if (sps) free(sps);
    if (pps) free(pps);
    if (sample_lp) { for (int i=0;i<captured;i++) if (sample_lp[i]) free(sample_lp[i]); free(sample_lp); }
    if (sample_sizes) free(sample_sizes);
    if (sample_lp_len) free(sample_lp_len);
    if (annex_sizes) free(annex_sizes);
    if (annex_offsets) free(annex_offsets);
    if (buffers) { for (int i=0;i<n_buffers;i++) if (buffers[i].start) munmap(buffers[i].start, buffers[i].length); free(buffers); }
    if (fd != -1) { enum v4l2_buf_type t = V4L2_BUF_TYPE_VIDEO_CAPTURE; ioctl(fd, VIDIOC_STREAMOFF, &t); close(fd); }
    mhd_exit(&enc);
    return 0;
}

