/*
 mic_amp_agc_limiter.c
 ALSA microphone live amplifier with:
  - robust ALSA I/O (period/buffer config, recover)
  - threaded capture and processing/playback with ring buffer
  - optional SpeexDSP AEC + preprocess (compile with -DUSE_SPEEX)
  - AGC (automatic gain control) with noise gate
  - Adaptive limiter controller that adjusts limiter threshold based on recent peaks

 Build:
   With SpeexDSP:
     gcc -O2 -pthread -DUSE_SPEEX -o mic_amp_agc_limiter mic_amp_agc_limiter.c -lasound -lspeexdsp -lm
   Without SpeexDSP:
     gcc -O2 -pthread -o mic_amp_agc_limiter mic_amp_agc_limiter.c -lasound -lm

 Usage:
   ./mic_amp_agc_limiter [--capture dev] [--monitor dev] [--playback dev] [--rate N] [--ch N]
                        [--frames N] [--gain F] [--aec speex|none] [--bufmult M]
                        [--agc on|off] [--target_db N] [--gate_db N] [--attack_ms N] [--release_ms N]

 Defaults:
   capture=default monitor=(none) playback=default
   rate=48000 ch=1 frames=480 gain=1.5 bufmult=4
   aec=speex (if compiled)
   agc=on target_db=-18 gate_db=6 attack_ms=10 release_ms=200
*/

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <signal.h>
#include <math.h>
#include <pthread.h>
#include <alsa/asoundlib.h>

#ifdef USE_SPEEX
#include <speex/speex_echo.h>
#include <speex/speex_preprocess.h>
#endif

/* Defaults */
#define DEFAULT_RATE 48000
#define DEFAULT_CHANNELS 1
#define DEFAULT_FRAMES 480   /* frames per period (10ms @48k) */
#define DEFAULT_GAIN 1.5f
#define DEFAULT_BUFMULT 4

static volatile int running = 1;
static void sigint_handler(int s) { (void)s; running = 0; }

static void print_usage(const char *p) {
    fprintf(stderr,
        "Usage: %s [--capture dev] [--monitor dev] [--playback dev] [--rate N] [--ch N]\n"
        "          [--frames N] [--gain F] [--aec speex|none] [--bufmult M]\n"
        "          [--agc on|off] [--target_db N] [--gate_db N] [--attack_ms N] [--release_ms N]\n",
        p);
}

/* ---------------- ring buffer ---------------- */

typedef struct {
    int16_t *buf;
    size_t capacity_frames;
    size_t frame_channels;
    size_t head_frames;
    size_t tail_frames;
    size_t used_frames;
    pthread_mutex_t lock;
    pthread_cond_t cond_nonempty;
    pthread_cond_t cond_nonfull;
} ringbuf_t;

static int ringbuf_init(ringbuf_t *r, size_t capacity_frames, size_t channels) {
    r->buf = calloc(capacity_frames * channels, sizeof(int16_t));
    if (!r->buf) return -1;
    r->capacity_frames = capacity_frames;
    r->frame_channels = channels;
    r->head_frames = r->tail_frames = r->used_frames = 0;
    pthread_mutex_init(&r->lock, NULL);
    pthread_cond_init(&r->cond_nonempty, NULL);
    pthread_cond_init(&r->cond_nonfull, NULL);
    return 0;
}
static void ringbuf_destroy(ringbuf_t *r) {
    free(r->buf);
    pthread_mutex_destroy(&r->lock);
    pthread_cond_destroy(&r->cond_nonempty);
    pthread_cond_destroy(&r->cond_nonfull);
}
static int ringbuf_push(ringbuf_t *r, const int16_t *frames, size_t nframes) {
    pthread_mutex_lock(&r->lock);
    while (r->used_frames + nframes > r->capacity_frames && running) {
        pthread_cond_wait(&r->cond_nonfull, &r->lock);
    }
    if (!running) { pthread_mutex_unlock(&r->lock); return -1; }
    size_t first = r->capacity_frames - r->head_frames;
    if (nframes <= first) {
        memcpy(r->buf + r->head_frames * r->frame_channels, frames, nframes * r->frame_channels * sizeof(int16_t));
    } else {
        memcpy(r->buf + r->head_frames * r->frame_channels, frames, first * r->frame_channels * sizeof(int16_t));
        memcpy(r->buf, frames + first * r->frame_channels, (nframes - first) * r->frame_channels * sizeof(int16_t));
    }
    r->head_frames = (r->head_frames + nframes) % r->capacity_frames;
    r->used_frames += nframes;
    pthread_cond_signal(&r->cond_nonempty);
    pthread_mutex_unlock(&r->lock);
    return 0;
}
static int ringbuf_pop(ringbuf_t *r, int16_t *out, size_t nframes) {
    pthread_mutex_lock(&r->lock);
    while (r->used_frames < nframes && running) {
        pthread_cond_wait(&r->cond_nonempty, &r->lock);
    }
    if (!running) { pthread_mutex_unlock(&r->lock); return -1; }
    size_t first = r->capacity_frames - r->tail_frames;
    if (nframes <= first) {
        memcpy(out, r->buf + r->tail_frames * r->frame_channels, nframes * r->frame_channels * sizeof(int16_t));
    } else {
        memcpy(out, r->buf + r->tail_frames * r->frame_channels, first * r->frame_channels * sizeof(int16_t));
        memcpy(out + first * r->frame_channels, r->buf, (nframes - first) * r->frame_channels * sizeof(int16_t));
    }
    r->tail_frames = (r->tail_frames + nframes) % r->capacity_frames;
    r->used_frames -= nframes;
    pthread_cond_signal(&r->cond_nonfull);
    pthread_mutex_unlock(&r->lock);
    return 0;
}

/* ---------------- ALSA helpers ---------------- */

static int alsa_open_config(const char *devname, snd_pcm_t **handle, snd_pcm_stream_t stream,
                            unsigned int rate, unsigned int channels,
                            snd_pcm_uframes_t period_frames, unsigned int bufmult) {
    int err;
    snd_pcm_t *pcm;
    snd_pcm_hw_params_t *hw;
    snd_pcm_sw_params_t *sw;
    snd_pcm_uframes_t buffer_frames = period_frames * bufmult;

    if ((err = snd_pcm_open(&pcm, devname, stream, 0)) < 0) {
        fprintf(stderr, "ALSA: cannot open %s (%s)\n", devname, snd_strerror(err));
        return err;
    }

    snd_pcm_hw_params_malloc(&hw);
    snd_pcm_hw_params_any(pcm, hw);
    snd_pcm_hw_params_set_access(pcm, hw, SND_PCM_ACCESS_RW_INTERLEAVED);
    snd_pcm_hw_params_set_format(pcm, hw, SND_PCM_FORMAT_S16_LE);
    snd_pcm_hw_params_set_rate_near(pcm, hw, &rate, 0);
    snd_pcm_hw_params_set_channels(pcm, hw, channels);

    snd_pcm_hw_params_set_period_size_near(pcm, hw, &period_frames, 0);
    snd_pcm_hw_params_set_buffer_size_near(pcm, hw, &buffer_frames);

    if ((err = snd_pcm_hw_params(pcm, hw)) < 0) {
        fprintf(stderr, "ALSA: cannot set hw params (%s)\n", snd_strerror(err));
        snd_pcm_hw_params_free(hw);
        snd_pcm_close(pcm);
        return err;
    }
    snd_pcm_hw_params_free(hw);

    snd_pcm_sw_params_malloc(&sw);
    snd_pcm_sw_params_current(pcm, sw);
    snd_pcm_sw_params_set_start_threshold(pcm, sw, period_frames);
    snd_pcm_sw_params_set_avail_min(pcm, sw, period_frames);
    snd_pcm_sw_params(pcm, sw);
    snd_pcm_sw_params_free(sw);

    *handle = pcm;
    return 0;
}

static snd_pcm_sframes_t robust_read(snd_pcm_t *pcm, int16_t *buf, snd_pcm_uframes_t nframes) {
    snd_pcm_sframes_t total = 0;
    while (total < (snd_pcm_sframes_t)nframes && running) {
        snd_pcm_sframes_t r = snd_pcm_readi(pcm, buf + total, nframes - total);
        if (r == -EPIPE) {
            snd_pcm_prepare(pcm);
            continue;
        }
        if (r < 0) {
            int rr = snd_pcm_recover(pcm, r, 1);
            if (rr < 0) {
                fprintf(stderr, "Capture recover failed: %s\n", snd_strerror(rr));
                return rr;
            }
            continue;
        }
        if (r == 0) continue;
        total += r;
    }
    return total;
}

static snd_pcm_sframes_t robust_write(snd_pcm_t *pcm, int16_t *buf, snd_pcm_uframes_t nframes) {
    snd_pcm_sframes_t total = 0;
    while (total < (snd_pcm_sframes_t)nframes && running) {
        snd_pcm_sframes_t w = snd_pcm_writei(pcm, buf + total, nframes - total);
        if (w == -EPIPE) {
            snd_pcm_prepare(pcm);
            continue;
        }
        if (w < 0) {
            int rw = snd_pcm_recover(pcm, w, 1);
            if (rw < 0) {
                fprintf(stderr, "Playback recover failed: %s\n", snd_strerror(rw));
                return rw;
            }
            continue;
        }
        if (w == 0) continue;
        total += w;
    }
    return total;
}

/* ---------------- audio helpers ---------------- */

static inline float soft_limiter(float x, float thr) {
    float a = fabsf(x);
    if (a <= thr) return x;
    float sign = (x >= 0.0f) ? 1.0f : -1.0f;
    float excess = (a - thr) / (1.0f - thr);
    float y = thr + (1.0f - expf(-excess)) * (1.0f - thr);
    return sign * y;
}

static inline float lin_to_db(float x) {
    if (x <= 1e-12f) return -120.0f;
    return 20.0f * log10f(x);
}
static inline float db_to_lin(float db) {
    return powf(10.0f, db / 20.0f);
}
static float frame_rms_db(const int16_t *frame, size_t samples) {
    double sum = 0.0;
    for (size_t i = 0; i < samples; ++i) {
        double s = frame[i] / 32768.0;
        sum += s * s;
    }
    double mean = sum / (double)samples;
    double rms = sqrt(mean);
    return lin_to_db((float)rms);
}
static inline float tau_to_alpha(float tau_sec, float frame_period) {
    return expf(-frame_period / tau_sec);
}

/* ---------------- adaptive limiter ---------------- */

typedef struct {
    float short_peak;
    float long_peak;
    float thr;
    float short_attack_alpha;
    float short_release_alpha;
    float long_alpha;
    float thr_attack_alpha;
    float thr_release_alpha;
    float target_headroom_db;
    float min_thr;
    float max_thr;
} limiter_ctrl_t;

static void limiter_init(limiter_ctrl_t *lc, float frame_period,
                         float short_attack_ms, float short_release_ms,
                         float long_ms, float thr_attack_ms, float thr_release_ms,
                         float target_headroom_db)
{
    memset(lc, 0, sizeof(*lc));
    float sa = fmaxf(1e-3f, short_attack_ms / 1000.0f);
    float sr = fmaxf(1e-3f, short_release_ms / 1000.0f);
    float la = fmaxf(0.05f, long_ms / 1000.0f);
    float ta = fmaxf(1e-3f, thr_attack_ms / 1000.0f);
    float tr = fmaxf(1e-3f, thr_release_ms / 1000.0f);

    lc->short_attack_alpha = expf(-frame_period / sa);
    lc->short_release_alpha = expf(-frame_period / sr);
    lc->long_alpha = expf(-frame_period / la);
    lc->thr_attack_alpha = expf(-frame_period / ta);
    lc->thr_release_alpha = expf(-frame_period / tr);

    lc->short_peak = 1e-4f;
    lc->long_peak = 1e-4f;
    lc->thr = 0.90f;
    lc->target_headroom_db = target_headroom_db;
    lc->min_thr = 0.5f;
    lc->max_thr = 0.98f;
}

static float compute_frame_peak_linear(const int16_t *samples, size_t nsamples) {
    float peak = 0.0f;
    for (size_t i = 0; i < nsamples; ++i) {
        float v = fabsf(samples[i] / 32768.0f);
        if (v > peak) peak = v;
    }
    return fmaxf(peak, 1e-6f);
}

static void limiter_update(limiter_ctrl_t *lc, const int16_t *frame, size_t samples) {
    float inst = compute_frame_peak_linear(frame, samples);
    if (inst > lc->short_peak) {
        lc->short_peak = lc->short_peak * lc->short_attack_alpha + inst * (1.0f - lc->short_attack_alpha);
    } else {
        lc->short_peak = lc->short_peak * lc->short_release_alpha + inst * (1.0f - lc->short_release_alpha);
    }
    lc->long_peak = lc->long_peak * lc->long_alpha + lc->short_peak * (1.0f - lc->long_alpha);

    float headroom_lin = db_to_lin(-lc->target_headroom_db);
    float desired_thr = lc->long_peak * headroom_lin;
    desired_thr = fmaxf(desired_thr, lc->min_thr);
    desired_thr = fminf(desired_thr, lc->max_thr);

    if (desired_thr > lc->thr) {
        lc->thr = lc->thr * lc->thr_attack_alpha + desired_thr * (1.0f - lc->thr_attack_alpha);
    } else {
        lc->thr = lc->thr * lc->thr_release_alpha + desired_thr * (1.0f - lc->thr_release_alpha);
    }
}

/* ---------------- app context ---------------- */

typedef struct {
    const char *capture_dev;
    const char *monitor_dev;
    const char *playback_dev;
    unsigned int rate;
    unsigned int channels;
    snd_pcm_uframes_t frames;
    float gain;
    unsigned int bufmult;
    int use_speex;
    ringbuf_t ring;
    snd_pcm_t *capture_pcm;
    snd_pcm_t *monitor_pcm;
    snd_pcm_t *playback_pcm;
#ifdef USE_SPEEX
    SpeexEchoState *echo;
    SpeexPreprocessState *preproc;
    int echo_filter_len;
    int16_t *monitor_frame;
#endif
    int use_agc;
    float agc_target_db;
    float gate_db;
    float agc_attack_ms;
    float agc_release_ms;
} app_t;

static app_t app;

/* ---------------- threads ---------------- */

static void *capture_thread_fn(void *arg) {
    app_t *a = (app_t*)arg;
    size_t frame_bytes = a->frames * a->channels * sizeof(int16_t);
    int16_t *inbuf = malloc(frame_bytes);
    int16_t *monbuf = NULL;
    if (!inbuf) { fprintf(stderr, "OOM in capture thread\n"); running = 0; return NULL; }
#ifdef USE_SPEEX
    if (a->monitor_dev) {
        monbuf = malloc(frame_bytes);
        if (!monbuf) { fprintf(stderr, "OOM monitor buf\n"); running = 0; free(inbuf); return NULL; }
    }
#endif

    while (running) {
        snd_pcm_sframes_t r = robust_read(a->capture_pcm, inbuf, a->frames);
        if (r <= 0) break;

#ifdef USE_SPEEX
        if (a->monitor_pcm && monbuf) {
            snd_pcm_sframes_t rm = robust_read(a->monitor_pcm, monbuf, a->frames);
            if (rm > 0) {
                pthread_mutex_lock(&a->ring.lock);
                if (a->monitor_frame) memcpy(a->monitor_frame, monbuf, frame_bytes);
                pthread_mutex_unlock(&a->ring.lock);
            }
        }
#endif

        if (ringbuf_push(&a->ring, inbuf, a->frames) < 0) break;
    }

    free(inbuf);
#ifdef USE_SPEEX
    free(monbuf);
#endif
    return NULL;
}

static void *process_thread_fn(void *arg) {
    app_t *a = (app_t*)arg;
    size_t frame_samples = a->frames * a->channels;
    size_t frame_bytes = frame_samples * sizeof(int16_t);
    int16_t *in = malloc(frame_bytes);
    int16_t *out = malloc(frame_bytes);
#ifdef USE_SPEEX
    int16_t *aec_out = malloc(frame_bytes);
#endif
    if (!in || !out) { fprintf(stderr, "OOM in process thread\n"); running = 0; free(in); free(out); return NULL; }

    /* AGC params */
    int do_agc = a->use_agc;
    float target_db = a->agc_target_db;
    float gate_db = a->gate_db;
    float attack_ms = a->agc_attack_ms;
    float release_ms = a->agc_release_ms;

    float cur_gain = 1.0f;
    float frame_period = (float)a->frames / (float)a->rate;
    float attack_alpha = tau_to_alpha(fmaxf(0.001f, attack_ms/1000.0f), frame_period);
    float release_alpha = tau_to_alpha(fmaxf(0.05f, release_ms/1000.0f), frame_period);
    float noise_db = -90.0f;

    /* adaptive limiter init */
    limiter_ctrl_t lim;
    limiter_init(&lim, frame_period,
                 3.0f,   /* short attack ms */
                 80.0f,  /* short release ms */
                 800.0f, /* long ms */
                 8.0f,   /* thr attack ms */
                 200.0f, /* thr release ms */
                 6.0f);  /* target headroom dB */

    while (running) {
        if (ringbuf_pop(&a->ring, in, a->frames) < 0) break;

        float rms_db = frame_rms_db(in, frame_samples);
        if (rms_db < noise_db - 1.0f) noise_db = noise_db * 0.7f + rms_db * 0.3f;
        else noise_db = noise_db * 0.98f + rms_db * 0.02f;

#ifdef USE_SPEEX
        if (a->use_speex && a->echo) {
            int16_t *ref = NULL;
            pthread_mutex_lock(&a->ring.lock);
            if (a->monitor_dev && a->monitor_frame) ref = a->monitor_frame;
            pthread_mutex_unlock(&a->ring.lock);

            if (ref) speex_echo_cancellation(a->echo, in, ref, aec_out);
            else speex_echo_cancellation(a->echo, in, in, aec_out);

            if (a->preproc) speex_preprocess_run(a->preproc, aec_out);

            float proc_rms_db = frame_rms_db(aec_out, frame_samples);

            float desired_gain = 1.0f;
            if (do_agc) {
                desired_gain = db_to_lin(target_db - proc_rms_db);
                desired_gain = fmaxf(0.1f, fminf(desired_gain, 10.0f));
            }

            if (desired_gain > cur_gain) cur_gain = cur_gain * attack_alpha + desired_gain * (1.0f - attack_alpha);
            else cur_gain = cur_gain * release_alpha + desired_gain * (1.0f - release_alpha);

            if (proc_rms_db < noise_db + gate_db) {
                memset(aec_out, 0, frame_bytes);
            } else {
                /* update limiter based on pre-limited frame */
                limiter_update(&lim, aec_out, frame_samples);
                for (size_t i = 0; i < frame_samples; ++i) {
                    float s = aec_out[i] / 32768.0f;
                    s *= a->gain * cur_gain;
                    s = soft_limiter(s, lim.thr);
                    int32_t v = (int32_t)lrintf(fmaxf(-1.0f, fminf(1.0f, s)) * 32767.0f);
                    aec_out[i] = (int16_t)v;
                }
            }
            memcpy(out, aec_out, frame_bytes);
        } else
#endif
        {
            float proc_rms_db = rms_db;
            float desired_gain = 1.0f;
            if (do_agc) {
                desired_gain = db_to_lin(target_db - proc_rms_db);
                desired_gain = fmaxf(0.1f, fminf(desired_gain, 10.0f));
            }
            if (desired_gain > cur_gain) cur_gain = cur_gain * attack_alpha + desired_gain * (1.0f - attack_alpha);
            else cur_gain = cur_gain * release_alpha + desired_gain * (1.0f - release_alpha);

            if (proc_rms_db < noise_db + gate_db) {
                memset(out, 0, frame_bytes);
            } else {
                limiter_update(&lim, in, frame_samples);
                for (size_t i = 0; i < frame_samples; ++i) {
                    float s = in[i] / 32768.0f;
                    s *= a->gain * cur_gain;
                    s = soft_limiter(s, lim.thr);
                    int32_t v = (int32_t)lrintf(fmaxf(-1.0f, fminf(1.0f, s)) * 32767.0f);
                    out[i] = (int16_t)v;
                }
            }
        }

        snd_pcm_sframes_t w = robust_write(a->playback_pcm, out, a->frames);
        if (w <= 0) break;

#ifdef USE_SPEEX
        if (a->use_speex && !a->monitor_dev && a->echo) {
            pthread_mutex_lock(&a->ring.lock);
            if (a->monitor_frame) memcpy(a->monitor_frame, out, frame_bytes);
            pthread_mutex_unlock(&a->ring.lock);
        }
#endif
    }

    free(in); free(out);
#ifdef USE_SPEEX
    free(aec_out);
#endif
    return NULL;
}

/* ---------------- main ---------------- */

int main(int argc, char **argv) {
    app.capture_dev = "default";
    app.monitor_dev = NULL;
    app.playback_dev = "default";
    app.rate = DEFAULT_RATE;
    app.channels = DEFAULT_CHANNELS;
    app.frames = DEFAULT_FRAMES;
    app.gain = DEFAULT_GAIN;
    app.bufmult = DEFAULT_BUFMULT;
    app.use_speex = 0;
    app.capture_pcm = app.monitor_pcm = app.playback_pcm = NULL;
#ifdef USE_SPEEX
    app.echo = NULL; app.preproc = NULL; app.echo_filter_len = 0; app.monitor_frame = NULL;
#endif
    app.use_agc = 1;
    app.agc_target_db = -18.0f;
    app.gate_db = 6.0f;
    app.agc_attack_ms = 10.0f;
    app.agc_release_ms = 200.0f;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--capture") && i+1<argc) app.capture_dev = argv[++i];
        else if (!strcmp(argv[i], "--monitor") && i+1<argc) app.monitor_dev = argv[++i];
        else if (!strcmp(argv[i], "--playback") && i+1<argc) app.playback_dev = argv[++i];
        else if (!strcmp(argv[i], "--rate") && i+1<argc) app.rate = (unsigned int)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--ch") && i+1<argc) app.channels = (unsigned int)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--frames") && i+1<argc) app.frames = (snd_pcm_uframes_t)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--gain") && i+1<argc) app.gain = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i], "--bufmult") && i+1<argc) app.bufmult = (unsigned int)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--aec") && i+1<argc) {
#ifdef USE_SPEEX
            if (!strcmp(argv[i+1], "speex")) app.use_speex = 1;
            else if (!strcmp(argv[i+1], "none")) app.use_speex = 0;
            else { fprintf(stderr, "Unknown aec: %s\n", argv[i+1]); print_usage(argv[0]); return 1; }
#else
            if (!strcmp(argv[i+1], "none")) app.use_speex = 0;
            else { fprintf(stderr, "Not compiled with SpeexDSP; only 'none' supported\n"); return 1; }
#endif
            i++;
        }
        else if (!strcmp(argv[i], "--agc") && i+1<argc) {
            if (!strcmp(argv[i+1], "on")) app.use_agc = 1;
            else if (!strcmp(argv[i+1], "off")) app.use_agc = 0;
            else { fprintf(stderr, "Unknown agc: %s\n", argv[i+1]); print_usage(argv[0]); return 1; }
            i++;
        }
        else if (!strcmp(argv[i], "--target_db") && i+1<argc) app.agc_target_db = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i], "--gate_db") && i+1<argc) app.gate_db = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i], "--attack_ms") && i+1<argc) app.agc_attack_ms = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i], "--release_ms") && i+1<argc) app.agc_release_ms = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) { print_usage(argv[0]); return 0; }
        else { fprintf(stderr, "Unknown option: %s\n", argv[i]); print_usage(argv[0]); return 1; }
    }

    signal(SIGINT, sigint_handler);
    signal(SIGTERM, sigint_handler);

    size_t ring_capacity = app.frames * (app.bufmult * 4);
    if (ringbuf_init(&app.ring, ring_capacity, app.channels) < 0) {
        fprintf(stderr, "Failed to init ring buffer\n"); return 1;
    }

    if (alsa_open_config(app.capture_dev, &app.capture_pcm, SND_PCM_STREAM_CAPTURE,
                         app.rate, app.channels, app.frames, app.bufmult) < 0) {
        fprintf(stderr, "Failed to open capture device %s\n", app.capture_dev); goto cleanup;
    }

    if (app.monitor_dev) {
#ifdef USE_SPEEX
        if (alsa_open_config(app.monitor_dev, &app.monitor_pcm, SND_PCM_STREAM_CAPTURE,
                             app.rate, app.channels, app.frames, app.bufmult) < 0) {
            fprintf(stderr, "Failed to open monitor device %s (continuing without monitor)\n", app.monitor_dev);
            app.monitor_pcm = NULL;
        }
#else
        fprintf(stderr, "Monitor requested but program not built with Speex; ignoring monitor\n");
#endif
    }

    if (alsa_open_config(app.playback_dev, &app.playback_pcm, SND_PCM_STREAM_PLAYBACK,
                         app.rate, app.channels, app.frames, app.bufmult) < 0) {
        fprintf(stderr, "Failed to open playback device %s\n", app.playback_dev); goto cleanup;
    }

#ifdef USE_SPEEX
    if (app.use_speex) {
        int echo_frame = (int)app.frames;
        app.echo_filter_len = app.rate / 2;
        app.echo = speex_echo_state_init(echo_frame, app.echo_filter_len);
        if (!app.echo) { fprintf(stderr, "Speex echo init failed\n"); app.use_speex = 0; }
        else {
            speex_echo_ctl(app.echo, SPEEX_ECHO_SET_SAMPLING_RATE, &app.rate);
            app.preproc = speex_preprocess_state_init(echo_frame, app.rate);
            if (app.preproc) {
                int denoise = 1; int noiseSuppress = -30;
                speex_preprocess_ctl(app.preproc, SPEEX_PREPROCESS_SET_DENOISE, &denoise);
                speex_preprocess_ctl(app.preproc, SPEEX_PREPROCESS_SET_NOISE_SUPPRESS, &noiseSuppress);
                speex_preprocess_ctl(app.preproc, SPEEX_PREPROCESS_SET_ECHO_STATE, app.echo);
            }
            app.monitor_frame = malloc(app.frames * app.channels * sizeof(int16_t));
            if (app.monitor_frame) memset(app.monitor_frame, 0, app.frames * app.channels * sizeof(int16_t));
            fprintf(stderr, "Speex AEC enabled: frames=%d filter=%d\n", echo_frame, app.echo_filter_len);
        }
    }
#endif

    int16_t *silence = calloc(app.frames * app.channels, sizeof(int16_t));
    if (silence) { robust_write(app.playback_pcm, silence, app.frames); free(silence); }

    pthread_t cap_th, proc_th;
    if (pthread_create(&cap_th, NULL, capture_thread_fn, &app) != 0) {
        fprintf(stderr, "Failed to create capture thread\n"); goto cleanup;
    }
    if (pthread_create(&proc_th, NULL, process_thread_fn, &app) != 0) {
        fprintf(stderr, "Failed to create process thread\n"); running = 0; pthread_join(cap_th, NULL); goto cleanup;
    }

    fprintf(stderr, "Running: capture=%s playback=%s rate=%u ch=%u frames=%u gain=%.2f aec=%s agc=%s target_db=%.1f gate_db=%.1f attack=%.1fms release=%.1fms\n",
            app.capture_dev, app.playback_dev, app.rate, app.channels, (unsigned)app.frames, app.gain,
#ifdef USE_SPEEX
            app.use_speex ? "speex" : "none",
#else
            "none",
#endif
            app.use_agc ? "on" : "off", app.agc_target_db, app.gate_db, app.agc_attack_ms, app.agc_release_ms);

    pthread_join(cap_th, NULL);
    pthread_join(proc_th, NULL);

cleanup:
#ifdef USE_SPEEX
    if (app.preproc) speex_preprocess_state_destroy(app.preproc);
    if (app.echo) speex_echo_state_destroy(app.echo);
    if (app.monitor_frame) free(app.monitor_frame);
#endif
    if (app.capture_pcm) { snd_pcm_close(app.capture_pcm); app.capture_pcm = NULL; }
    if (app.monitor_pcm) { snd_pcm_close(app.monitor_pcm); app.monitor_pcm = NULL; }
    if (app.playback_pcm) { snd_pcm_close(app.playback_pcm); app.playback_pcm = NULL; }
    ringbuf_destroy(&app.ring);
    fprintf(stderr, "Exited cleanly\n");
    return 0;
}
