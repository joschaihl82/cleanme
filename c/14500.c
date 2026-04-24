/*
 * aec_boost_14500.c
 *
 * Echtzeit Audio: nur 14500 Hz +/-10% verstärken (FFT-basiert, OLA, ALSA)
 *
 * Kompilieren:
 *   gcc -O3 aec_boost_14500.c -o boost14500 -lasound -lm
 *
 * Hinweise:
 * - Benutzt 32-bit float PCM (SND_PCM_FORMAT_FLOAT_LE).
 * - WIN = 2048 (Potenz von 2), HOP = WIN/2 -> 50% Overlap (Hann COLA-kompatibel).
 * - Boost-Gain: einstellbar (gain_db). gain_db = 0 => keine Verstärkung.
 * - Für Produktion/low-latency weiter optimieren (Threading, real-time scheduling).
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <alsa/asoundlib.h>
#include <math.h>
#include <signal.h>

#define SAMPLE_RATE 48000
#define WIN 2048            /* FFT size, power of two */
#define HOP (WIN/2)
#define EPS 1e-12f

static volatile int running = 1;
void sigint_handler(int _) { (void)_; running = 0; }

/* complex float */
typedef struct { float re, im; } complexf;

/* ---------- simple in-place iterative radix-2 FFT (Cooley–Tukey) ---------- */
/* direction = 1 forward, -1 inverse */
void fft_iterative(complexf *buf, int n, int direction) {
    int i, j, k, len;
    /* bit-reversal */
    j = 0;
    for (i = 1; i < n; i++) {
        int bit = n >> 1;
        while (j & bit) { j ^= bit; bit >>= 1; }
        j ^= bit;
        if (i < j) {
            complexf tmp = buf[i];
            buf[i] = buf[j];
            buf[j] = tmp;
        }
    }
    for (len = 2; len <= n; len <<= 1) {
        double ang = 2.0 * M_PI / (double)len * (direction == 1 ? -1.0 : 1.0);
        float wlen_re = (float)cos(ang);
        float wlen_im = (float)sin(ang);
        for (i = 0; i < n; i += len) {
            float wre = 1.0f, wim = 0.0f;
            for (k = 0; k < len/2; k++) {
                complexf u = buf[i + k];
                complexf v;
                complexf t = buf[i + k + len/2];
                v.re = t.re * wre - t.im * wim;
                v.im = t.re * wim + t.im * wre;
                buf[i + k].re = u.re + v.re;
                buf[i + k].im = u.im + v.im;
                buf[i + k + len/2].re = u.re - v.re;
                buf[i + k + len/2].im = u.im - v.im;
                float tmp_re = wre * wlen_re - wim * wlen_im;
                float tmp_im = wre * wlen_im + wim * wlen_re;
                wre = tmp_re; wim = tmp_im;
            }
        }
    }
    if (direction == -1) {
        for (i = 0; i < n; i++) {
            buf[i].re /= n;
            buf[i].im /= n;
        }
    }
}

/* ---------- Hann window ---------- */
void make_hann(float *w, int n) {
    for (int i = 0; i < n; ++i) w[i] = 0.5f * (1.0f - cosf(2.0f * M_PI * i / (n - 1)));
}

/* ---------- main ---------- */
int main(int argc, char **argv) {
    signal(SIGINT, sigint_handler);

    /* configurable parameters */
    const float center = 14500.0f;
    const float rel = 0.10f; /* +/-10% */
    const float lowf = center * (1.0f - rel);
    const float highf = center * (1.0f + rel);
    const float gain_db = 6.0f; /* boost in dB (change as desired) */
    const float linear_gain = powf(10.0f, gain_db / 20.0f);

    snd_pcm_t *cap, *play;
    snd_pcm_hw_params_t *params;
    int rc;

    const char *cap_dev = "default";
    const char *play_dev = "default";

    /* open capture */
    rc = snd_pcm_open(&cap, cap_dev, SND_PCM_STREAM_CAPTURE, 0);
    if (rc < 0) { fprintf(stderr, "Capture open error: %s\n", snd_strerror(rc)); return 1; }
    rc = snd_pcm_open(&play, play_dev, SND_PCM_STREAM_PLAYBACK, 0);
    if (rc < 0) { fprintf(stderr, "Playback open error: %s\n", snd_strerror(rc)); snd_pcm_close(cap); return 1; }

    snd_pcm_hw_params_alloca(&params);
    snd_pcm_hw_params_any(cap, params);
    snd_pcm_hw_params_set_access(cap, params, SND_PCM_ACCESS_RW_INTERLEAVED);
    snd_pcm_hw_params_set_format(cap, params, SND_PCM_FORMAT_FLOAT_LE);
    snd_pcm_hw_params_set_channels(cap, params, 1);
    snd_pcm_hw_params_set_rate(cap, params, SAMPLE_RATE, 0);
    snd_pcm_hw_params(cap, params);

    snd_pcm_hw_params_any(play, params);
    snd_pcm_hw_params_set_access(play, params, SND_PCM_ACCESS_RW_INTERLEAVED);
    snd_pcm_hw_params_set_format(play, params, SND_PCM_FORMAT_FLOAT_LE);
    snd_pcm_hw_params_set_channels(play, params, 1);
    snd_pcm_hw_params_set_rate(play, params, SAMPLE_RATE, 0);
    snd_pcm_hw_params(play, params);

    /* allocate buffers */
    float *hann = malloc(sizeof(float) * WIN);
    float *norm = malloc(sizeof(float) * WIN);
    make_hann(hann, WIN);
    /* compute norm = win[i] + win[i+HOP] (for 50% overlap) for amplitude compensation */
    for (int i = 0; i < WIN; ++i) {
        norm[i] = hann[i] + hann[(i + WIN - HOP) % WIN];
        if (norm[i] < EPS) norm[i] = 1.0f;
    }

    /* ring OLA accumulator length WIN+HOP */
    int ring_len = WIN + HOP;
    float *acc = calloc(ring_len, sizeof(float));
    float *wsum = calloc(ring_len, sizeof(float));
    int write_pos = 0, read_pos = 0;

    /* frame buffers */
    float *mic_hop = calloc(HOP, sizeof(float));
    float *ref_hop = calloc(HOP, sizeof(float)); /* unused but kept for consistency */
    float *mic_frame = calloc(WIN, sizeof(float));
    float *proc_frame = calloc(WIN, sizeof(float));
    complexf *spec = malloc(sizeof(complexf) * WIN);

    if (!hann || !norm || !acc || !wsum || !mic_hop || !mic_frame || !proc_frame || !spec) {
        fprintf(stderr, "Allocation failed\n"); goto cleanup;
    }

    /* precompute bin indices for low/high */
    int bin_low = (int)floorf(lowf * (float)WIN / (float)SAMPLE_RATE + 0.5f);
    int bin_high = (int)ceilf(highf * (float)WIN / (float)SAMPLE_RATE - 0.5f);
    if (bin_low < 0) bin_low = 0;
    if (bin_high > WIN/2) bin_high = WIN/2;

    fprintf(stderr, "Boost band: %.0f Hz .. %.0f Hz (bins %d .. %d), gain %.2f dB\n",
            lowf, highf, bin_low, bin_high, gain_db);

    /* main loop: read HOP samples, build overlapping frame, process, OLA add, output HOP */
    while (running) {
        rc = snd_pcm_readi(cap, mic_hop, HOP);
        if (rc == -EPIPE) { snd_pcm_prepare(cap); continue; }
        if (rc < 0) { fprintf(stderr, "Capture read error: %s\n", snd_strerror(rc)); break; }

        /* shift frame left by HOP and append new samples */
        memmove(mic_frame, mic_frame + HOP, (WIN - HOP) * sizeof(float));
        memcpy(mic_frame + (WIN - HOP), mic_hop, HOP * sizeof(float));

        /* apply analysis window and copy to complex buffer */
        for (int i = 0; i < WIN; ++i) {
            spec[i].re = mic_frame[i] * hann[i];
            spec[i].im = 0.0f;
        }

        /* forward FFT */
        fft_iterative(spec, WIN, 1);

        /* apply gain on bins in [bin_low .. bin_high], also mirror negative freqs */
        for (int k = 0; k <= WIN/2; ++k) {
            float g = 1.0f;
            if (k >= bin_low && k <= bin_high) g = linear_gain;
            spec[k].re *= g; spec[k].im *= g;
            if (k != 0 && k != WIN/2) {
                int k2 = WIN - k;
                spec[k2].re = spec[k].re;
                spec[k2].im = -spec[k].im;
            }
        }

        /* inverse FFT */
        fft_iterative(spec, WIN, -1);

        /* prepare proc_frame = ifft_re / norm (compensation for analysis overlap) */
        for (int i = 0; i < WIN; ++i) {
            proc_frame[i] = spec[i].re / norm[i];
        }

        /* OLA add proc_frame * synthesis window (we already compensated by norm; still multiply by hann to keep consistency) */
        for (int i = 0; i < WIN; ++i) {
            int pos = write_pos + i;
            if (pos >= ring_len) pos -= ring_len;
            acc[pos] += proc_frame[i] * hann[i];
            wsum[pos] += hann[i];
        }
        write_pos += HOP;
        if (write_pos >= ring_len) write_pos -= ring_len;

        /* produce HOP samples by reading read_pos..read_pos+HOP-1 normalized */
        float out_hop[HOP];
        for (int i = 0; i < HOP; ++i) {
            int pos = read_pos + i;
            if (pos >= ring_len) pos -= ring_len;
            float s = acc[pos];
            float w = wsum[pos];
            out_hop[i] = (w > EPS) ? (s / w) : 0.0f;
            /* clear slots for next use */
            acc[pos] = 0.0f;
            wsum[pos] = 0.0f;
        }
        read_pos += HOP;
        if (read_pos >= ring_len) read_pos -= ring_len;

        /* write out_hop */
        rc = snd_pcm_writei(play, out_hop, HOP);
        if (rc == -EPIPE) { snd_pcm_prepare(play); continue; }
        if (rc < 0) { fprintf(stderr, "Playback write error: %s\n", snd_strerror(rc)); break; }
    }

cleanup:
    if (cap) snd_pcm_close(cap);
    if (play) snd_pcm_close(play);
    free(hann); free(norm);
    free(acc); free(wsum);
    free(mic_hop); free(ref_hop); free(mic_frame); free(proc_frame); free(spec);
    fprintf(stderr, "Exiting\n");
    return 0;
}

