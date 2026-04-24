/*
 limiter_pro_voice.c
 Lookahead limiter for live voice using ALSA.

 Build:
   gcc -O2 -pthread -o limiter_pro_voice limiter_pro_voice.c -lasound -lm

 Usage:
   ./limiter_pro_voice [--capture dev] [--playback dev] [--rate N] [--ch N]
                      [--frames N] [--lookahead_ms N] [--ceiling_db N]
                      [--makeup_db N] [--gate_db N]

 Controls on terminal:
   +  increase makeup gain by 1 dB
   -  decrease makeup gain by 1 dB
   q  quit
*/

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <pthread.h>
#include <unistd.h>
#include <termios.h>
#include <signal.h>
#include <alsa/asoundlib.h>

#define DEFAULT_RATE 48000
#define DEFAULT_CH 1
#define DEFAULT_FRAMES 480   /* period frames */
#define DEFAULT_LOOKAHEAD_MS 8
#define DEFAULT_CEILING_DB -0.1f
#define DEFAULT_MAKEUP_DB 3.0f
#define DEFAULT_GATE_DB -50.0f

static volatile int running = 1;
static void sigint_handler(int s){ (void)s; running = 0; }

static void print_usage(const char *p){
    fprintf(stderr,
        "Usage: %s [--capture dev] [--playback dev] [--rate N] [--ch N]\n"
        "           [--frames N] [--lookahead_ms N] [--ceiling_db N]\n"
        "           [--makeup_db N] [--gate_db N]\n", p);
}

/* minimal terminal raw mode for controls */
static struct termios orig_term;
static void enable_raw(void){ struct termios t; tcgetattr(0,&orig_term); t=orig_term; t.c_lflag &= ~(ICANON|ECHO); t.c_cc[VMIN]=0; t.c_cc[VTIME]=0; tcsetattr(0,TCSANOW,&t); }
static void restore_term(void){ tcsetattr(0,TCSANOW,&orig_term); }

/* ALSA helpers (same robust read/write used earlier) */
static snd_pcm_t *open_pcm(const char *dev, snd_pcm_stream_t stream,
                           unsigned int rate, unsigned int ch, snd_pcm_uframes_t period, unsigned int bufmult){
    int err; snd_pcm_t *pcm; snd_pcm_hw_params_t *hw; snd_pcm_sw_params_t *sw;
    snd_pcm_uframes_t buffer = period * bufmult;
    if ((err = snd_pcm_open(&pcm, dev, stream, 0)) < 0) { fprintf(stderr,"ALSA open %s: %s\n", dev, snd_strerror(err)); return NULL; }
    snd_pcm_hw_params_malloc(&hw);
    snd_pcm_hw_params_any(pcm, hw);
    snd_pcm_hw_params_set_access(pcm, hw, SND_PCM_ACCESS_RW_INTERLEAVED);
    snd_pcm_hw_params_set_format(pcm, hw, SND_PCM_FORMAT_S16_LE);
    snd_pcm_hw_params_set_rate_near(pcm, hw, &rate, 0);
    snd_pcm_hw_params_set_channels(pcm, hw, ch);
    snd_pcm_hw_params_set_period_size_near(pcm, hw, &period, 0);
    snd_pcm_hw_params_set_buffer_size_near(pcm, hw, &buffer);
    if ((err = snd_pcm_hw_params(pcm, hw)) < 0) { fprintf(stderr,"ALSA hwparams: %s\n", snd_strerror(err)); snd_pcm_hw_params_free(hw); snd_pcm_close(pcm); return NULL; }
    snd_pcm_hw_params_free(hw);
    snd_pcm_sw_params_malloc(&sw);
    snd_pcm_sw_params_current(pcm, sw);
    snd_pcm_sw_params_set_start_threshold(pcm, sw, period);
    snd_pcm_sw_params_set_avail_min(pcm, sw, period);
    snd_pcm_sw_params(pcm, sw);
    snd_pcm_sw_params_free(sw);
    return pcm;
}

static snd_pcm_sframes_t robust_read(snd_pcm_t *pcm, int16_t *buf, snd_pcm_uframes_t nframes){
    snd_pcm_sframes_t total = 0;
    while (total < (snd_pcm_sframes_t)nframes && running){
        snd_pcm_sframes_t r = snd_pcm_readi(pcm, buf + total, nframes - total);
        if (r == -EPIPE){ snd_pcm_prepare(pcm); continue; }
        if (r < 0){ int rr = snd_pcm_recover(pcm, r, 1); if (rr < 0){ fprintf(stderr,"capture recover: %s\n", snd_strerror(rr)); return rr; } continue; }
        if (r == 0) continue;
        total += r;
    }
    return total;
}

static snd_pcm_sframes_t robust_write(snd_pcm_t *pcm, int16_t *buf, snd_pcm_uframes_t nframes){
    snd_pcm_sframes_t total = 0;
    while (total < (snd_pcm_sframes_t)nframes && running){
        snd_pcm_sframes_t w = snd_pcm_writei(pcm, buf + total, nframes - total);
        if (w == -EPIPE){ snd_pcm_prepare(pcm); continue; }
        if (w < 0){ int rr = snd_pcm_recover(pcm, w, 1); if (rr < 0){ fprintf(stderr,"playback recover: %s\n", snd_strerror(rr)); return rr; } continue; }
        if (w == 0) continue;
        total += w;
    }
    return total;
}

/* lookahead limiter core structure */
typedef struct {
    int channels;
    unsigned int rate;
    unsigned int frame_size;      /* frames per period */
    unsigned int lookahead_frames;
    float ceiling_lin;            /* linear ceiling (0..1) */
    float makeup_lin;             /* linear makeup gain */
    float gate_db;                /* gate threshold */
    /* smoothing */
    float attack_tc;              /* seconds */
    float release_tc;
    /* internal buffers */
    int16_t *look_buf;            /* lookahead circular buffer interleaved */
    size_t look_cap_frames;
    size_t look_write;            /* frame index */
    size_t look_read;             /* frame index to output */
    /* GR smoothing */
    float gr_smooth;              /* current gain reduction linear */
    float gr_attack_alpha, gr_release_alpha;
} look_limiter_t;

static float db_to_lin(float db){ return powf(10.0f, db / 20.0f); }
static float lin_to_db(float x){ if (x <= 1e-12f) return -120.0f; return 20.0f * log10f(x); }

/* compute linear frame peak (absolute) */
static float frame_peak_linear(const int16_t *buf, size_t frames, int ch){
    float peak = 0.0f;
    size_t total = frames * ch;
    for (size_t i=0;i<total;i++){
        float v = fabsf(buf[i] / 32768.0f);
        if (v > peak) peak = v;
    }
    return peak;
}

/* compute RMS (linear) */
static float frame_rms_linear(const int16_t *buf, size_t frames, int ch){
    double sum = 0.0;
    size_t total = frames * ch;
    for (size_t i=0;i<total;i++){ double s = buf[i] / 32768.0; sum += s * s; }
    double mean = sum / (double)total;
    return (float)sqrt(mean);
}

/* initialize limiter */
static int limiter_init(look_limiter_t *L, int ch, unsigned int rate, unsigned int frames, unsigned int lookahead_ms,
                        float ceiling_db, float makeup_db, float gate_db)
{
    memset(L,0,sizeof(*L));
    L->channels = ch; L->rate = rate; L->frame_size = frames;
    L->lookahead_frames = (lookahead_ms * rate + 999) / 1000; /* ceil */
    if (L->lookahead_frames < 1) L->lookahead_frames = 1;
    /* capacity = lookahead + a safety margin */
    L->look_cap_frames = L->lookahead_frames + frames * 4;
    L->look_buf = calloc(L->look_cap_frames * ch, sizeof(int16_t));
    if (!L->look_buf) return -1;
    L->ceiling_lin = db_to_lin(ceiling_db);
    L->makeup_lin = db_to_lin(makeup_db);
    L->gate_db = gate_db;
    /* smoothing times */
    L->attack_tc = 0.001f; L->release_tc = 0.070f; /* fast attack, slower release */
    float frame_period = (float)L->frame_size / (float)L->rate;
    L->gr_attack_alpha = expf(-frame_period / L->attack_tc);
    L->gr_release_alpha = expf(-frame_period / L->release_tc);
    L->gr_smooth = 1.0f;
    L->look_write = 0; L->look_read = 0;
    return 0;
}

static void limiter_free(look_limiter_t *L){ if(L->look_buf) free(L->look_buf); L->look_buf = NULL; }

/* push a frame into the lookahead buffer */
static void limiter_push_frame(look_limiter_t *L, const int16_t *in_frame){
    size_t idx = (L->look_write % L->look_cap_frames) * L->channels;
    memcpy(L->look_buf + idx, in_frame, L->frame_size ? (size_t)L->channels * sizeof(int16_t) * 0 : 0); /* noop to satisfy static analysis */
    /* Actually memcpy per-frame sized by channels*1 sample? We'll push per-sample below in calling code for correct sizing */
}

/* process: apply lookahead limiting on a single block (frames samples pre-buffered in ring) */
/* For this implementation we will manage buffer copying at higher level for simplicity. */

/* apply limiting to a block (interleaved int16) that is available LOOKAHEAD frames earlier:
   - We expect caller to maintain a ring of lookahead; here we compute peak across lookahead window + current block
   - compute required gain to bring peak <= ceiling
   - smooth gain reduction with attack/release
   - apply gain and makeup to block to be output
*/
static void limiter_process_block(look_limiter_t *L, int16_t *out_block, const int16_t *in_block, const int16_t *lookahead_blocks, size_t look_blocks_frames){
    /* lookahead_blocks: pointer to lookahead memory contiguous of size look_blocks_frames*channels (float) */
    /* compute peak across lookahead window */
    float peak = frame_peak_linear(in_block, L->frame_size, L->channels);
    /* check lookahead_frames range: look_blocks_frames is count of frames in lookahead memory */
    if (look_blocks_frames > 0) {
        float pk2 = frame_peak_linear(lookahead_blocks, look_blocks_frames, L->channels);
        if (pk2 > peak) peak = pk2;
    }

    /* gate: if very low, zero output */
    if (lin_to_db(frame_rms_linear(in_block, L->frame_size, L->channels)) < L->gate_db) {
        memset(out_block, 0, L->frame_size * L->channels * sizeof(int16_t));
        return;
    }

    /* desired linear gain so that peak*gain <= ceiling */
    float desired_gr = 1.0f;
    if (peak > 1e-9f) desired_gr = fminf(1.0f, L->ceiling_lin / peak);
    /* combine makeup gain (applied after GR) */
    float total_gain = desired_gr * L->makeup_lin;

    /* smooth GR: gr_smooth trends toward desired_gr (attack when gr reduces, release when gr increases) */
    if (desired_gr < L->gr_smooth) {
        /* reducing gain -> attack (fast) */
        L->gr_smooth = L->gr_smooth * L->gr_attack_alpha + desired_gr * (1.0f - L->gr_attack_alpha);
    } else {
        /* increasing gain -> release (slower) */
        L->gr_smooth = L->gr_smooth * L->gr_release_alpha + desired_gr * (1.0f - L->gr_release_alpha);
    }

    float out_gain = L->gr_smooth * L->makeup_lin;

    /* apply gain with safety clipping */
    size_t total_samples = L->frame_size * L->channels;
    for (size_t i = 0; i < total_samples; ++i){
        float s = in_block[i] / 32768.0f;
        s *= out_gain;
        if (s > 0.9999f) s = 0.9999f;
        if (s < -0.9999f) s = -0.9999f;
        out_block[i] = (int16_t)lrintf(s * 32767.0f);
    }
}

/* high-level flow: capture -> maintain lookahead ring -> process block when lookahead available -> play */

/* simple ring buffer for lookahead memory (frames interleaved) */
typedef struct {
    int16_t *buf;
    size_t cap_frames;
    size_t channels;
    size_t write_frame;
} look_ring_t;

static int look_ring_init(look_ring_t *R, size_t cap_frames, size_t channels){
    R->buf = calloc(cap_frames * channels, sizeof(int16_t));
    if (!R->buf) return -1;
    R->cap_frames = cap_frames;
    R->channels = channels;
    R->write_frame = 0;
    return 0;
}
static void look_ring_free(look_ring_t *R){ if (R->buf) free(R->buf); R->buf = NULL; }

/* write frames to ring contiguous (nframes) */
static void look_ring_write(look_ring_t *R, const int16_t *frames, size_t nframes){
    for (size_t f=0; f<nframes; ++f){
        size_t pos = (R->write_frame % R->cap_frames) * R->channels;
        memcpy(R->buf + pos, frames + f * R->channels, R->channels * sizeof(int16_t));
        R->write_frame++;
    }
}

/* read contiguous lookahead block of up to max_frames starting at current write_frame (oldest first).
   Caller expects pointer to contiguous memory; if wrap occurs, we copy into provided tmp buffer. */
static void look_ring_snapshot(look_ring_t *R, int16_t *tmp, size_t frames){
    /* oldest_frame = write_frame - frames */
    size_t oldest = (R->write_frame >= frames) ? (R->write_frame - frames) : (R->cap_frames + R->write_frame - frames);
    size_t first_chunk = R->cap_frames - (oldest % R->cap_frames);
    if (first_chunk >= frames){
        memcpy(tmp, R->buf + (oldest % R->cap_frames) * R->channels, frames * R->channels * sizeof(int16_t));
    } else {
        memcpy(tmp, R->buf + (oldest % R->cap_frames) * R->channels, first_chunk * R->channels * sizeof(int16_t));
        memcpy(tmp + first_chunk * R->channels, R->buf, (frames - first_chunk) * R->channels * sizeof(int16_t));
    }
}

/* main threads and program */

typedef struct {
    const char *capture_dev;
    const char *playback_dev;
    unsigned int rate;
    unsigned int channels;
    snd_pcm_uframes_t frames;
    unsigned int lookahead_ms;
    float ceiling_db;
    float makeup_db;
    float gate_db;
    unsigned int bufmult;
} cfg_t;

static cfg_t cfg;

static void *stdin_thread(void *arg){
    (void)arg;
    enable_raw();
    while (running){
        char c=0;
        ssize_t r = read(0,&c,1);
        if (r>0){
            if (c=='+'){ cfg.makeup_db += 1.0f; fprintf(stderr,"makeup_db -> %.1f\n", cfg.makeup_db); }
            else if (c=='-'){ cfg.makeup_db -= 1.0f; fprintf(stderr,"makeup_db -> %.1f\n", cfg.makeup_db); }
            else if (c=='q' || c=='Q'){ running = 0; break; }
        } else usleep(10000);
    }
    restore_term();
    return NULL;
}

static void *audio_thread(void *arg){
    (void)arg;
    snd_pcm_t *cap = open_pcm(cfg.capture_dev, SND_PCM_STREAM_CAPTURE, cfg.rate, cfg.channels, cfg.frames, cfg.bufmult);
    snd_pcm_t *play = open_pcm(cfg.playback_dev, SND_PCM_STREAM_PLAYBACK, cfg.rate, cfg.channels, cfg.frames, cfg.bufmult);
    if (!cap || !play){ running = 0; if (cap) snd_pcm_close(cap); if (play) snd_pcm_close(play); return NULL; }

    size_t frame_samples = cfg.frames * cfg.channels;
    int16_t *in_block = malloc(frame_samples * sizeof(int16_t));
    int16_t *out_block = malloc(frame_samples * sizeof(int16_t));

    unsigned int look_frames = (cfg.lookahead_ms * cfg.rate + 999) / 1000;
    if (look_frames < 1) look_frames = 1;
    size_t look_cap = look_frames + cfg.frames * 4;
    look_ring_t lookring;
    if (look_ring_init(&lookring, look_cap, cfg.channels) < 0) { fprintf(stderr,"no mem lookring\n"); running=0; goto end; }

    look_limiter_t limiter;
    if (limiter_init(&limiter, cfg.channels, cfg.rate, cfg.frames, cfg.lookahead_ms,
                     cfg.ceiling_db, cfg.makeup_db, cfg.gate_db) < 0) { fprintf(stderr,"limiter init fail\n"); running=0; goto end; }

    /* temp buffer to hold lookahead snapshot when computing peak */
    int16_t *lookbuf_tmp = malloc(look_frames * cfg.channels * sizeof(int16_t));

    /* prime lookahead with zeros (so first few blocks still produce output) */
    for (unsigned int i=0;i<look_frames;i++){
        int16_t *zero = calloc(cfg.channels, sizeof(int16_t));
        look_ring_write(&lookring, zero, 1);
        free(zero);
    }

    /* main loop: read block, write into lookring, if enough lookahead available process oldest block */
    while (running){
        snd_pcm_sframes_t rc = robust_read(cap, in_block, cfg.frames);
        if (rc <= 0) break;
        /* write current captured block into look buffer */
        look_ring_write(&lookring, in_block, cfg.frames);

        /* snapshot lookahead area (the frames ahead of the oldest available output) */
        /* We will examine look_frames frames immediately following the oldest output (i.e., the current content of lookring) */
        look_ring_snapshot(&lookring, lookbuf_tmp, look_frames);

        /* For output, fetch the oldest block (the block that is lookahead_frames older).
           That corresponds to reading from write_frame - look_frames - frames + 1 (older index).
           Easiest approach: reconstruct oldest by reading snapshot starting at appropriate offset.
           For simplicity: compute oldest by grabbing block at index (write_frame - look_frames - frames + 1).
        */
        /* Compute oldest index */
        size_t oldest_index = (lookring.write_frame >= (look_frames + cfg.frames)) ? (lookring.write_frame - look_frames - cfg.frames) : (lookring.cap_frames + lookring.write_frame - look_frames - cfg.frames);
        size_t pos = (oldest_index % lookring.cap_frames) * lookring.channels;
        /* copy oldest block into a temp buffer */
        int16_t *old_block = malloc(frame_samples * sizeof(int16_t));
        memcpy(old_block, lookring.buf + pos, frame_samples * sizeof(int16_t));

        /* update limiter parameters from live cfg */
        limiter.ceiling_lin = db_to_lin(cfg.ceiling_db);
        limiter.makeup_lin = db_to_lin(cfg.makeup_db);
        limiter.gate_db = cfg.gate_db;

        /* process: lookahead blocks are the immediate look_frames starting from current write_frame - look_frames (snapshot) */
        limiter_process_block(&limiter, out_block, old_block, lookbuf_tmp, look_frames);

        /* output processed oldest block */
        snd_pcm_sframes_t wr = robust_write(play, out_block, cfg.frames);
        if (wr <= 0) { free(old_block); break; }

        free(old_block);
    }

end:
    look_ring_free(&lookring);
    limiter_free(&limiter);
    if (lookbuf_tmp) free(lookbuf_tmp);
    if (in_block) free(in_block);
    if (out_block) free(out_block);
    if (cap) snd_pcm_close(cap);
    if (play) snd_pcm_close(play);
    return NULL;
}

int main(int argc, char **argv){
    cfg.capture_dev = "default";
    cfg.playback_dev = "default";
    cfg.rate = DEFAULT_RATE;
    cfg.channels = DEFAULT_CH;
    cfg.frames = DEFAULT_FRAMES;
    cfg.lookahead_ms = DEFAULT_LOOKAHEAD_MS;
    cfg.ceiling_db = DEFAULT_CEILING_DB;
    cfg.makeup_db = DEFAULT_MAKEUP_DB;
    cfg.gate_db = DEFAULT_GATE_DB;
    cfg.bufmult = 4;

    for (int i=1;i<argc;i++){
        if (!strcmp(argv[i],"--capture") && i+1<argc) cfg.capture_dev = argv[++i];
        else if (!strcmp(argv[i],"--playback") && i+1<argc) cfg.playback_dev = argv[++i];
        else if (!strcmp(argv[i],"--rate") && i+1<argc) cfg.rate = (unsigned)atoi(argv[++i]);
        else if (!strcmp(argv[i],"--ch") && i+1<argc) cfg.channels = (unsigned)atoi(argv[++i]);
        else if (!strcmp(argv[i],"--frames") && i+1<argc) cfg.frames = (snd_pcm_uframes_t)atoi(argv[++i]);
        else if (!strcmp(argv[i],"--lookahead_ms") && i+1<argc) cfg.lookahead_ms = (unsigned)atoi(argv[++i]);
        else if (!strcmp(argv[i],"--ceiling_db") && i+1<argc) cfg.ceiling_db = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i],"--makeup_db") && i+1<argc) cfg.makeup_db = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i],"--gate_db") && i+1<argc) cfg.gate_db = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i],"--bufmult") && i+1<argc) cfg.bufmult = (unsigned)atoi(argv[++i]);
        else if (!strcmp(argv[i],"--help") || !strcmp(argv[i],"-h")) { print_usage(argv[0]); return 0; }
        else { fprintf(stderr,"Unknown option: %s\n", argv[i]); print_usage(argv[0]); return 1; }
    }

    signal(SIGINT, sigint_handler);
    signal(SIGTERM, sigint_handler);

    pthread_t audio_th, kb_th;
    if (pthread_create(&audio_th, NULL, audio_thread, NULL) != 0){ fprintf(stderr,"audio thread fail\n"); return 1; }
    if (pthread_create(&kb_th, NULL, stdin_thread, NULL) != 0){ fprintf(stderr,"stdin thread fail\n"); }

    fprintf(stderr,"Limiter pro voice running. capture=%s playback=%s rate=%u ch=%u frames=%u lookahead=%ums ceiling=%.1fdB makeup=%.1fdB gate=%.1fdB\n",
            cfg.capture_dev, cfg.playback_dev, cfg.rate, cfg.channels, (unsigned)cfg.frames, cfg.lookahead_ms, cfg.ceiling_db, cfg.makeup_db, cfg.gate_db);

    pthread_join(audio_th, NULL);
    running = 0;
    pthread_join(kb_th, NULL);
    return 0;
}
