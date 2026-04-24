/*
 mic_amp_megaphone_eq_io.c
 Megaphone live amplifier with input+output EQ matching a modeled frequency response.
 Build:
   gcc -O2 -pthread -o mic_amp_megaphone_eq_io mic_amp_megaphone_eq_io.c -lasound -lm
 Usage:
   ./mic_amp_megaphone_eq_io [--capture dev] [--playback dev] [--rate N] [--ch N] [--frames N] [--gain F] [--mode normal|megaphone]
 Controls on terminal: + - m q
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
#define DEFAULT_CHANNELS 1
#define DEFAULT_FRAMES 480
#define DEFAULT_GAIN 1.5f
#define DEFAULT_BUFMULT 4

static volatile int running = 1;
static void sigint_handler(int s) { (void)s; running = 0; }

static void print_usage(const char *p) {
    fprintf(stderr,
        "Usage: %s [--capture dev] [--playback dev] [--rate N] [--ch N]\n"
        "          [--frames N] [--gain F] [--bufmult M] [--mode normal|megaphone]\n"
        "Controls (stdin): + - m q\n", p);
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
        if (r == -EPIPE) { snd_pcm_prepare(pcm); continue; }
        if (r < 0) {
            int rr = snd_pcm_recover(pcm, r, 1);
            if (rr < 0) { fprintf(stderr, "Capture recover failed: %s\n", snd_strerror(rr)); return rr; }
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
        if (w == -EPIPE) { snd_pcm_prepare(pcm); continue; }
        if (w < 0) {
            int rw = snd_pcm_recover(pcm, w, 1);
            if (rw < 0) { fprintf(stderr, "Playback recover failed: %s\n", snd_strerror(rw)); return rw; }
            continue;
        }
        if (w == 0) continue;
        total += w;
    }
    return total;
}

/* ---------------- audio helpers ---------------- */
static inline float lin_to_db(float x) { if (x <= 1e-12f) return -120.0f; return 20.0f * log10f(x); }
static inline float db_to_lin(float db) { return powf(10.0f, db / 20.0f); }
static inline float tau_to_alpha(float tau_sec, float frame_period) { return expf(-frame_period / tau_sec); }
static float frame_rms_db(const int16_t *frame, size_t samples) {
    double sum = 0.0;
    for (size_t i = 0; i < samples; ++i) { double s = frame[i] / 32768.0; sum += s * s; }
    double mean = sum / (double)samples; double rms = sqrt(mean); return lin_to_db((float)rms);
}
static inline float soft_limiter(float x, float thr) {
    float a = fabsf(x);
    if (a <= thr) return x;
    float sign = (x >= 0.0f) ? 1.0f : -1.0f;
    float excess = (a - thr) / (1.0f - thr);
    float y = thr + (1.0f - expf(-excess)) * (1.0f - thr);
    return sign * y;
}

/* ---------------- biquad peaking (Audio Cookbook) ----------------
   We'll implement peaking EQ sections (per-frequency gain) and apply them in series.
   For each band we design a peaking filter with center freq f0, gain GdB, and Q.
*/
typedef struct {
    float b0,b1,b2,a1,a2;
    float x1,x2,y1,y2;
} biquad_t;
static void biquad_reset(biquad_t *b){ b->x1=b->x2=b->y1=b->y2=0.0f; }
static void biquad_design_peaking(biquad_t *b, float fs, float f0, float Q, float gain_db) {
    float A = powf(10.0f, gain_db/40.0f); /* sqrt of linear gain for filter math */
    float w0 = 2.0f * (float)M_PI * f0 / fs;
    float alpha = sinf(w0)/(2.0f*Q);
    float cosw0 = cosf(w0);

    float b0 = 1.0f + alpha*A;
    float b1 = -2.0f * cosw0;
    float b2 = 1.0f - alpha*A;
    float a0 = 1.0f + alpha/A;
    float a1 = -2.0f * cosw0;
    float a2 = 1.0f - alpha/A;

    b->b0 = b0 / a0;
    b->b1 = b1 / a0;
    b->b2 = b2 / a0;
    b->a1 = a1 / a0;
    b->a2 = a2 / a0;
    biquad_reset(b);
}

/* process one sample */
static inline float biquad_process(biquad_t *b, float x) {
    float y = b->b0 * x + b->b1 * b->x1 + b->b2 * b->x2 - b->a1 * b->y1 - b->a2 * b->y2;
    b->x2 = b->x1; b->x1 = x;
    b->y2 = b->y1; b->y1 = y;
    return y;
}

/* ---------------- EQ bands (from user table) ----------------
   Frequencies and target gains (dB) from your provided table:
   100:-20, 250:-10, 500:0, 1000:+3, 2000:+6, 3000:+4, 4000:+2, 5000:-5, 8000:-15
   We'll choose Q values that give moderate bandwidth; Q set lower for low bands (wider).
*/
#define NUM_EQ_BANDS 9
static const float eq_freqs[NUM_EQ_BANDS] = {100.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 3000.0f, 4000.0f, 5000.0f, 8000.0f};
static const float eq_gains_db[NUM_EQ_BANDS] = {-20.0f, -10.0f, 0.0f, 3.0f, 6.0f, 4.0f, 2.0f, -5.0f, -15.0f};
static const float eq_Qs[NUM_EQ_BANDS]     = {0.6f,    0.8f,   1.0f,  1.2f,  1.4f,  1.4f,  1.3f,  1.2f,  0.9f};

/* ---------------- limiter controller (adaptive) ---------------- */
typedef struct {
    float short_peak, long_peak, thr;
    float short_attack_alpha, short_release_alpha, long_alpha, thr_attack_alpha, thr_release_alpha;
    float target_headroom_db, min_thr, max_thr;
} limiter_ctrl_t;
static void limiter_init(limiter_ctrl_t *lc, float frame_period,
                         float sa_ms, float sr_ms, float long_ms, float ta_ms, float tr_ms, float headroom_db) {
    memset(lc, 0, sizeof(*lc));
    float sa = fmaxf(0.5f, sa_ms / 1000.0f);
    float sr = fmaxf(1.0f, sr_ms / 1000.0f);
    float la = fmaxf(10.0f, long_ms / 1000.0f);
    float ta = fmaxf(0.5f, ta_ms / 1000.0f);
    float tr = fmaxf(5.0f, tr_ms / 1000.0f);
    lc->short_attack_alpha = expf(-frame_period / sa);
    lc->short_release_alpha = expf(-frame_period / sr);
    lc->long_alpha = expf(-frame_period / la);
    lc->thr_attack_alpha = expf(-frame_period / ta);
    lc->thr_release_alpha = expf(-frame_period / tr);
    lc->short_peak = lc->long_peak = 1e-4f;
    lc->thr = 0.90f;
    lc->target_headroom_db = headroom_db;
    lc->min_thr = 0.35f; lc->max_thr = 0.995f;
}
static float compute_frame_peak_linear_from_floats(const float *samples, size_t nsamples) {
    float peak = 0.0f;
    for (size_t i = 0; i < nsamples; ++i) { float v = fabsf(samples[i]); if (v > peak) peak = v; }
    return fmaxf(peak, 1e-6f);
}
static void limiter_update_from_floats(limiter_ctrl_t *lc, const float *frame, size_t samples) {
    float inst = compute_frame_peak_linear_from_floats(frame, samples);
    if (inst > lc->short_peak) lc->short_peak = lc->short_peak * lc->short_attack_alpha + inst * (1.0f - lc->short_attack_alpha);
    else lc->short_peak = lc->short_peak * lc->short_release_alpha + inst * (1.0f - lc->short_release_alpha);
    lc->long_peak = lc->long_peak * lc->long_alpha + lc->short_peak * (1.0f - lc->long_alpha);
    float headroom_lin = db_to_lin(-lc->target_headroom_db);
    float desired_thr = lc->long_peak * headroom_lin;
    desired_thr = fmaxf(desired_thr, lc->min_thr);
    desired_thr = fminf(desired_thr, lc->max_thr);
    if (desired_thr > lc->thr) lc->thr = lc->thr * lc->thr_attack_alpha + desired_thr * (1.0f - lc->thr_attack_alpha);
    else lc->thr = lc->thr * lc->thr_release_alpha + desired_thr * (1.0f - lc->thr_release_alpha);
}

/* ---------------- app context ---------------- */
typedef struct {
    const char *capture_dev;
    const char *playback_dev;
    unsigned int rate;
    unsigned int channels;
    snd_pcm_uframes_t frames;
    float gain;
    unsigned int bufmult;
    ringbuf_t ring;
    snd_pcm_t *capture_pcm;
    snd_pcm_t *playback_pcm;
    int use_agc;
    float agc_target_db;
    float gate_db;
    float agc_attack_ms;
    float agc_release_ms;
    int mode_megaphone;
} app_t;
static app_t app;

/* stdin raw control */
static struct termios orig_term;
static void enable_raw_stdin(void) { struct termios t; tcgetattr(STDIN_FILENO, &orig_term); t = orig_term; t.c_lflag &= ~(ICANON | ECHO); t.c_cc[VMIN] = 0; t.c_cc[VTIME] = 0; tcsetattr(STDIN_FILENO, TCSANOW, &t); }
static void restore_stdin(void) { tcsetattr(STDIN_FILENO, TCSANOW, &orig_term); }

static void *stdin_thread_fn(void *arg) {
    (void)arg;
    enable_raw_stdin();
    while (running) {
        char c = 0; ssize_t r = read(STDIN_FILENO, &c, 1);
        if (r > 0) {
            if (c == '+') { app.gain *= 1.10f; fprintf(stderr, "gain -> %.2f\n", app.gain); }
            else if (c == '-') { app.gain *= 0.90f; fprintf(stderr, "gain -> %.2f\n", app.gain); }
            else if (c == 'm' || c == 'M') { app.mode_megaphone = !app.mode_megaphone; fprintf(stderr, "megaphone -> %s\n", app.mode_megaphone ? "ON" : "OFF"); }
            else if (c == 'q' || c == 'Q') { running = 0; break; }
        } else usleep(10000);
    }
    restore_stdin();
    return NULL;
}

/* capture thread */
static void *capture_thread_fn(void *arg) {
    app_t *a = (app_t*)arg;
    size_t frame_bytes = a->frames * a->channels * sizeof(int16_t);
    int16_t *inbuf = malloc(frame_bytes);
    if (!inbuf) { fprintf(stderr, "OOM capture\n"); running = 0; return NULL; }
    while (running) {
        snd_pcm_sframes_t r = robust_read(a->capture_pcm, inbuf, a->frames);
        if (r <= 0) break;
        if (ringbuf_push(&a->ring, inbuf, a->frames) < 0) break;
    }
    free(inbuf);
    return NULL;
}

/* processing thread */
static void *process_thread_fn(void *arg) {
    app_t *a = (app_t*)arg;
    size_t frame_samples = a->frames * a->channels;
    size_t frame_bytes = frame_samples * sizeof(int16_t);
    int16_t *in_int = malloc(frame_bytes);
    int16_t *out_int = malloc(frame_bytes);
    float *work = malloc(frame_samples * sizeof(float)); /* float buffer for processing */
    float *proc_for_limiter = malloc(frame_samples * sizeof(float)); /* pre-limiter float buffer */
    if (!in_int || !out_int || !work || !proc_for_limiter) { fprintf(stderr, "OOM process\n"); running = 0; free(in_int); free(out_int); free(work); free(proc_for_limiter); return NULL; }

    /* design EQ biquads for input and output paths.
       We will create per-channel copies of each band for input and output filters. */
    biquad_t **eq_in = calloc(a->channels, sizeof(biquad_t*));
    biquad_t **eq_out = calloc(a->channels, sizeof(biquad_t*));
    if (!eq_in || !eq_out) { fprintf(stderr, "OOM eq arrays\n"); running = 0; free(eq_in); free(eq_out); free(in_int); free(out_int); free(work); free(proc_for_limiter); return NULL; }

    for (unsigned int ch = 0; ch < a->channels; ++ch) {
        eq_in[ch] = calloc(NUM_EQ_BANDS, sizeof(biquad_t));
        eq_out[ch] = calloc(NUM_EQ_BANDS, sizeof(biquad_t));
        if (!eq_in[ch] || !eq_out[ch]) { fprintf(stderr, "OOM eq band states\n"); running = 0; return NULL; }
        for (int b = 0; b < NUM_EQ_BANDS; ++b) {
            biquad_design_peaking(&eq_in[ch][b], (float)a->rate, eq_freqs[b], eq_Qs[b], eq_gains_db[b]);
            biquad_design_peaking(&eq_out[ch][b], (float)a->rate, eq_freqs[b], eq_Qs[b], eq_gains_db[b]);
        }
    }

    /* limiter init */
    float frame_period = (float)a->frames / (float)a->rate;
    limiter_ctrl_t lim;
    limiter_init(&lim, frame_period, 1.0f, 20.0f, 400.0f, 2.0f, 80.0f, 4.0f);

    /* AGC state */
    float cur_gain = 1.0f;
    float noise_db = -90.0f;

    while (running) {
        if (ringbuf_pop(&a->ring, in_int, a->frames) < 0) break;

        /* Convert input int16 -> float (-1..1) and apply input EQ chain per channel */
        for (size_t n = 0; n < a->frames; ++n) {
            for (unsigned int ch = 0; ch < a->channels; ++ch) {
                size_t idx = n * a->channels + ch;
                float x = in_int[idx] / 32768.0f;
                /* pass through each peaking band in series */
                for (int b = 0; b < NUM_EQ_BANDS; ++b) x = biquad_process(&eq_in[ch][b], x);
                work[idx] = x; /* filtered input float */
            }
        }

        /* compute RMS and update noise floor on filtered input */
        for (size_t i = 0; i < frame_samples; ++i) proc_for_limiter[i] = work[i]; /* copy for limiter measurement */
        double sum = 0.0;
        for (size_t i = 0; i < frame_samples; ++i) { double s = proc_for_limiter[i]; sum += s*s; }
        double mean = sum / (double)frame_samples;
        float rms_db = lin_to_db((float)sqrt(mean));
        if (rms_db < noise_db - 1.0f) noise_db = noise_db * 0.6f + rms_db * 0.4f;
        else noise_db = noise_db * 0.95f + rms_db * 0.05f;

        /* Megaphone mode adjustments */
        float target_db = a->agc_target_db;
        float attack_alpha = tau_to_alpha(fmaxf(0.001f, a->agc_attack_ms/1000.0f), frame_period);
        float release_alpha = tau_to_alpha(fmaxf(0.01f, a->agc_release_ms/1000.0f), frame_period);
        float gate_db = a->gate_db;
        if (a->mode_megaphone) {
            attack_alpha = tau_to_alpha(0.005f, frame_period);
            release_alpha = tau_to_alpha(0.05f, frame_period);
            target_db = -12.0f;
            gate_db = -60.0f;
            limiter_init(&lim, frame_period, 0.5f, 10.0f, 200.0f, 1.0f, 40.0f, 3.0f);
        }

        /* AGC based on filtered input */
        float proc_rms_db = rms_db;
        float desired_gain = 1.0f;
        if (a->use_agc) {
            desired_gain = db_to_lin(target_db - proc_rms_db);
            desired_gain = fmaxf(0.05f, fminf(desired_gain, a->mode_megaphone ? 30.0f : 10.0f));
        }
        if (desired_gain > cur_gain) cur_gain = cur_gain * attack_alpha + desired_gain * (1.0f - attack_alpha);
        else cur_gain = cur_gain * release_alpha + desired_gain * (1.0f - release_alpha);

        /* Prepare pre-limiter buffer (floats) by applying global gain and makeup */
        for (size_t i = 0; i < frame_samples; ++i) {
            proc_for_limiter[i] = work[i] * (a->gain * cur_gain);
        }

        /* Update limiter using float pre-limiter buffer */
        limiter_update_from_floats(&lim, proc_for_limiter, frame_samples);

        /* Gate: if below noise threshold and not megaphone, zero */
        if (proc_rms_db < noise_db + gate_db && !a->mode_megaphone) {
            memset(out_int, 0, frame_bytes);
        } else {
            /* Apply soft limiter and produce int16 output (before output EQ) */
            for (size_t i = 0; i < frame_samples; ++i) {
                float s = proc_for_limiter[i];
                s = soft_limiter(s, lim.thr);
                /* clamp safety */
                if (s > 0.9999f) s = 0.9999f;
                if (s < -0.9999f) s = -0.9999f;
                /* temporarily store as float in work (reuse) for output EQ pass */
                work[i] = s;
            }

            /* Now apply output EQ chain (same target curve) per channel and quantize to int16 */
            for (size_t n = 0; n < a->frames; ++n) {
                for (unsigned int ch = 0; ch < a->channels; ++ch) {
                    size_t idx = n * a->channels + ch;
                    float x = work[idx];
                    for (int b = 0; b < NUM_EQ_BANDS; ++b) x = biquad_process(&eq_out[ch][b], x);
                    /* clip and convert */
                    float clipped = fmaxf(-0.9999f, fminf(0.9999f, x));
                    out_int[idx] = (int16_t)lrintf(clipped * 32767.0f);
                }
            }
        }

        /* write to playback */
        snd_pcm_sframes_t w = robust_write(a->playback_pcm, out_int, a->frames);
        if (w <= 0) break;
    }

    /* free */
    for (unsigned int ch = 0; ch < a->channels; ++ch) {
        free(eq_in[ch]); free(eq_out[ch]);
    }
    free(eq_in); free(eq_out);
    free(in_int); free(out_int); free(work); free(proc_for_limiter);
    return NULL;
}

/* main */
int main(int argc, char **argv) {
    app.capture_dev = "default";
    app.playback_dev = "default";
    app.rate = DEFAULT_RATE;
    app.channels = DEFAULT_CHANNELS;
    app.frames = DEFAULT_FRAMES;
    app.gain = DEFAULT_GAIN;
    app.bufmult = DEFAULT_BUFMULT;
    app.use_agc = 1;
    app.agc_target_db = -18.0f;
    app.gate_db = 6.0f;
    app.agc_attack_ms = 10.0f;
    app.agc_release_ms = 200.0f;
    app.mode_megaphone = 0;
    app.capture_pcm = app.playback_pcm = NULL;

    const char *mode = "normal";
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--capture") && i+1<argc) app.capture_dev = argv[++i];
        else if (!strcmp(argv[i], "--playback") && i+1<argc) app.playback_dev = argv[++i];
        else if (!strcmp(argv[i], "--rate") && i+1<argc) app.rate = (unsigned int)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--ch") && i+1<argc) app.channels = (unsigned int)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--frames") && i+1<argc) app.frames = (snd_pcm_uframes_t)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--gain") && i+1<argc) app.gain = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i], "--bufmult") && i+1<argc) app.bufmult = (unsigned int)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--mode") && i+1<argc) mode = argv[++i];
        else if (!strcmp(argv[i], "--agc") && i+1<argc) { if (!strcmp(argv[i+1], "on")) app.use_agc = 1; else if (!strcmp(argv[i+1], "off")) app.use_agc = 0; i++; }
        else if (!strcmp(argv[i], "--target_db") && i+1<argc) app.agc_target_db = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i], "--gate_db") && i+1<argc) app.gate_db = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i], "--attack_ms") && i+1<argc) app.agc_attack_ms = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i], "--release_ms") && i+1<argc) app.agc_release_ms = strtof(argv[++i], NULL);
        else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) { print_usage(argv[0]); return 0; }
        else { fprintf(stderr, "Unknown option: %s\n", argv[i]); print_usage(argv[0]); return 1; }
    }

    if (!strcmp(mode, "megaphone")) app.mode_megaphone = 1;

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
    if (alsa_open_config(app.playback_dev, &app.playback_pcm, SND_PCM_STREAM_PLAYBACK,
                         app.rate, app.channels, app.frames, app.bufmult) < 0) {
        fprintf(stderr, "Failed to open playback device %s\n", app.playback_dev); goto cleanup;
    }

    int16_t *silence = calloc(app.frames * app.channels, sizeof(int16_t));
    if (silence) { robust_write(app.playback_pcm, silence, app.frames); free(silence); }

    pthread_t cap_th, proc_th, kb_th;
    if (pthread_create(&cap_th, NULL, capture_thread_fn, &app) != 0) { fprintf(stderr, "Failed to create capture thread\n"); goto cleanup; }
    if (pthread_create(&proc_th, NULL, process_thread_fn, &app) != 0) { fprintf(stderr, "Failed to create process thread\n"); running = 0; pthread_join(cap_th, NULL); goto cleanup; }
    if (pthread_create(&kb_th, NULL, stdin_thread_fn, NULL) != 0) { fprintf(stderr, "Failed to create stdin thread\n"); }

    fprintf(stderr, "Running: capture=%s playback=%s rate=%u ch=%u frames=%u gain=%.2f mode=%s\n",
            app.capture_dev, app.playback_dev, app.rate, app.channels, (unsigned)app.frames, app.gain,
            app.mode_megaphone ? "megaphone" : "normal");

    pthread_join(cap_th, NULL);
    pthread_join(proc_th, NULL);
    running = 0;
    pthread_join(kb_th, NULL);

cleanup:
    if (app.capture_pcm) { snd_pcm_close(app.capture_pcm); app.capture_pcm = NULL; }
    if (app.playback_pcm) { snd_pcm_close(app.playback_pcm); app.playback_pcm = NULL; }
    ringbuf_destroy(&app.ring);
    fprintf(stderr, "Exited cleanly\n");
    return 0;
}

