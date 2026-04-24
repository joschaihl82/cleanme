// analyze_fft_mp3.c
// Decode MP3 (libmpg123), do frame FFT, pick dominant bin, map to C0..C8.
// Compile: cc -O2 -std=c11 -lmpg123 -lm -o analyze_fft_mp3 analyze_fft_mp3.c
// Usage: ./analyze_fft_mp3 input.mp3 > notes.csv

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <mpg123.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Analysis parameters (tune if needed) */
#define FRAME_SIZE 4096
#define HOP_SIZE 1024
#define FMIN 20.0
#define FMAX 5000.0

/* Note utilities */
static const char *note_names[] = {
 "C0","C#0","D0","D#0","E0","F0","F#0","G0","G#0","A0","A#0","B0",
 "C1","C#1","D1","D#1","E1","F1","F#1","G1","G#1","A1","A#1","B1",
 "C2","C#2","D2","D#2","E2","F2","F#2","G2","G#2","A2","A#2","B2",
 "C3","C#3","D3","D#3","E3","F3","F#3","G3","G#3","A3","A#3","B3",
 "C4","C#4","D4","D#4","E4","F4","F#4","G4","G#4","A4","A#4","B4",
 "C5","C#5","D5","D#5","E5","F5","F#5","G5","G#5","A5","A#5","B5",
 "C6","C#6","D6","D#6","E6","F6","F#6","G6","G#6","A6","A#6","B6",
 "C7","C#7","D7","D#7","E7","F7","F#7","G7","G#7","A7","A#7","B7",
 "C8"
};
static const int MIDI_C0 = 12;

/* Simple in-place iterative radix-2 FFT for real->complex use (complex arrays interleaved: re,im) */
static void fft_inplace(double *buf_re, double *buf_im, int n) {
    int i, j, k, m;
    /* bit reversal */
    j = 0;
    for (i = 1; i < n - 1; ++i) {
        m = n >> 1;
        while (j & m) { j ^= m; m >>= 1; }
        j |= m;
        if (i < j) {
            double tr = buf_re[i], ti = buf_im[i];
            buf_re[i] = buf_re[j]; buf_im[i] = buf_im[j];
            buf_re[j] = tr; buf_im[j] = ti;
        }
    }
    /* Danielson-Lanczos */
    for (int len = 2; len <= n; len <<= 1) {
        double ang = -2.0 * M_PI / (double)len;
        double wlen_re = cos(ang), wlen_im = sin(ang);
        for (i = 0; i < n; i += len) {
            double wr = 1.0, wi = 0.0;
            for (j = 0; j < (len >> 1); ++j) {
                int u = i + j;
                int v = i + j + (len >> 1);
                double tre = wr * buf_re[v] - wi * buf_im[v];
                double tim = wr * buf_im[v] + wi * buf_re[v];
                double ur = buf_re[u], ui = buf_im[u];
                buf_re[u] = ur + tre;
                buf_im[u] = ui + tim;
                buf_re[v] = ur - tre;
                buf_im[v] = ui - tim;
                double nwr = wr * wlen_re - wi * wlen_im;
                double nwi = wr * wlen_im + wi * wlen_re;
                wr = nwr; wi = nwi;
            }
        }
    }
}

/* Hann window */
static void apply_hann(double *x, int N) {
    for (int n = 0; n < N; ++n) x[n] *= 0.5 * (1.0 - cos(2.0 * M_PI * n / (N - 1)));
}

/* MP3 decode to mono normalized [-1..1] */
static double *decode_mp3_to_mono(const char *fn, long *out_sr, size_t *out_frames) {
    int err = MPG123_OK;
    mpg123_handle *mh = NULL;
    if (mpg123_init() != MPG123_OK) return NULL;
    mh = mpg123_new(NULL, &err);
    if (!mh) { mpg123_exit(); return NULL; }
    if (mpg123_open(mh, fn) != MPG123_OK) { mpg123_delete(mh); mpg123_exit(); return NULL; }

    long rate; int channels, encoding;
    if (mpg123_getformat(mh, &rate, &channels, &encoding) != MPG123_OK) { mpg123_close(mh); mpg123_delete(mh); mpg123_exit(); return NULL; }

    mpg123_format_none(mh);
    mpg123_format(mh, rate, channels, MPG123_ENC_SIGNED_16);

    const size_t READSIZE = 16384;
    unsigned char *rbuf = malloc(READSIZE);
    if (!rbuf) { mpg123_close(mh); mpg123_delete(mh); mpg123_exit(); return NULL; }
    double *out = NULL;
    size_t out_samples = 0;
    size_t done = 0;
    while (1) {
        int r = mpg123_read(mh, rbuf, READSIZE, &done);
        if ((r == MPG123_ERR) || (r == MPG123_NEED_MORE && done==0)) break;
        if (done == 0 && r == MPG123_DONE) break;
        if (done > 0) {
            size_t new_samples = done / 2;
            int16_t *s16 = (int16_t*)rbuf;
            size_t new_frames = new_samples / (size_t)channels;
            double *tmp = realloc(out, sizeof(double) * (out_samples + new_frames));
            if (!tmp) { free(out); out = NULL; break; }
            out = tmp;
            for (size_t i = 0; i < new_frames; ++i) {
                long acc = 0;
                for (int ch = 0; ch < channels; ++ch) acc += s16[i * channels + ch];
                out[out_samples + i] = (double)acc / (double)(channels * 32768.0);
            }
            out_samples += new_frames;
        }
        if (r == MPG123_DONE) break;
    }

    free(rbuf);
    mpg123_close(mh);
    mpg123_delete(mh);
    mpg123_exit();

    if (out) { *out_sr = rate; *out_frames = out_samples; }
    return out;
}

/* Map frequency to nearest note name (C0..C8). Returns index or -1 if outside. Also sets midi and cents error. */
static int freq_to_nearest_note(double freq, int *midi_out, double *cents_out) {
    if (freq <= 0.0) return -1;
    double n = 69.0 + 12.0 * log2(freq / 440.0);
    int midi = (int)lrint(n);
    *midi_out = midi;
    *cents_out = (n - midi) * 100.0;
    if (midi < MIDI_C0 || midi > 108) return -1;
    return midi - MIDI_C0; /* 0..96 */
}

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "Usage: %s input.mp3 > notes.csv\n", argv[0]); return 1; }

    long sr = 0;
    size_t frames = 0;
    double *signal = decode_mp3_to_mono(argv[1], &sr, &frames);
    if (!signal) { fprintf(stderr, "MP3 decode failed\n"); return 1; }
    if (frames < FRAME_SIZE) { fprintf(stderr, "Input too short (< frame size)\n"); free(signal); return 1; }

    /* output header */
    printf("time_s,dominant_hz,note_name,midi,cents_error,power\n");

    /* buffers for FFT */
    int N = FRAME_SIZE;
    double *in = malloc(sizeof(double) * N);
    double *re = malloc(sizeof(double) * N);
    double *im = malloc(sizeof(double) * N);
    if (!in || !re || !im) { fprintf(stderr, "OOM\n"); free(signal); free(in); free(re); free(im); return 1; }

    for (size_t pos = 0; pos + (size_t)N <= frames; pos += HOP_SIZE) {
        /* copy frame and apply window */
        for (int i = 0; i < N; ++i) in[i] = signal[pos + i];
        apply_hann(in, N);

        /* prepare complex arrays (real input) */
        for (int i = 0; i < N; ++i) { re[i] = in[i]; im[i] = 0.0; }

        /* FFT */
        fft_inplace(re, im, N);

        /* search bins from bin corresponding to FMIN up to FMAX */
        int bin_min = (int)floor(FMIN * (double)N / (double)sr);
        int bin_max = (int)ceil (FMAX * (double)N / (double)sr);
        if (bin_min < 1) bin_min = 1;
        if (bin_max > N/2) bin_max = N/2;

        double best_power = 0.0;
        int best_bin = -1;
        for (int b = bin_min; b <= bin_max; ++b) {
            double mag2 = re[b]*re[b] + im[b]*im[b];
            if (mag2 > best_power) { best_power = mag2; best_bin = b; }
        }

        double dom_hz = 0.0;
        int midi = 0; double cents = 0.0; const char *note = "-";
        if (best_bin > 0) {
            dom_hz = (double)best_bin * (double)sr / (double)N;
            int idx = freq_to_nearest_note(dom_hz, &midi, &cents);
            if (idx >= 0 && idx <= 96) {
                if (idx == 96) note = "C8";
                else note = note_names[idx];
            } else {
                note = "-";
            }
        }

        double time_s = (double)pos / (double)sr;
        printf("%.6f,%.2f,%s,%d,%.2f,%.9e\n", time_s, dom_hz, note, midi, cents, best_power);
    }

    free(in); free(re); free(im); free(signal);
    return 0;
}

