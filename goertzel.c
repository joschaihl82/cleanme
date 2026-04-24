// analyze_mp3.c
// Decode MP3 via libmpg123 and run per-frame dominant-frequency analysis (Goertzel).
// Compile: cc -O2 -std=c11 -lmpg123 -lm -o analyze_mp3 analyze_mp3.c
// Usage: ./analyze_mp3 input.mp3 > freqs.csv

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <mpg123.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Analysis params (tune as needed) */
#define FRAME_SIZE 4096
#define HOP_SIZE 1024
#define FMIN 50.0
#define FMAX 2000.0
#define FSTEP 1.0

/* Hamming window */
static void apply_hamming(double *x, size_t N) {
    for (size_t n = 0; n < N; ++n) x[n] *= 0.54 - 0.46 * cos(2.0 * M_PI * (double)n / (double)(N - 1));
}

/* Goertzel single-bin power for real input */
static double goertzel_power(const double *x, size_t N, double sr, double target_freq) {
    double k = (double)N * target_freq / sr;
    double omega = 2.0 * M_PI * k / (double)N;
    double coeff = 2.0 * cos(omega);
    double q0 = 0.0, q1 = 0.0, q2 = 0.0;
    for (size_t i = 0; i < N; ++i) {
        q0 = coeff * q1 - q2 + x[i];
        q2 = q1;
        q1 = q0;
    }
    double real = q1 - q2 * cos(omega);
    double imag = q2 * sin(omega);
    return real * real + imag * imag;
}

/* Decode entire MP3 file into a mono double array (normalized -1..1).
   Uses libmpg123 (must link -lmpg123).
   Returns allocated buffer (caller frees) and sets out_sr and out_frames.
*/
static double *decode_mp3_to_mono(const char *fn, long *out_sr, size_t *out_frames) {
    int err = MPG123_OK;
    mpg123_handle *mh = NULL;
    if (mpg123_init() != MPG123_OK) return NULL;
    mh = mpg123_new(NULL, &err);
    if (!mh) { mpg123_exit(); return NULL; }
    if (mpg123_open(mh, fn) != MPG123_OK) { mpg123_delete(mh); mpg123_exit(); return NULL; }

    long rate; int channels, encoding;
    if (mpg123_getformat(mh, &rate, &channels, &encoding) != MPG123_OK) { mpg123_close(mh); mpg123_delete(mh); mpg123_exit(); return NULL; }

    /* force output format: signed 16-bit little-endian */
    mpg123_format_none(mh);
    mpg123_format(mh, rate, channels, MPG123_ENC_SIGNED_16);

    /* read in blocks and accumulate into dynamic buffer */
    const size_t READSIZE = 4096 * channels * 2; /* bytes */
    unsigned char *rbuf = malloc(READSIZE);
    if (!rbuf) { mpg123_close(mh); mpg123_delete(mh); mpg123_exit(); return NULL; }
    double *out = NULL;
    size_t out_samples = 0;

    size_t done = 0;
    while (1) {
        int r = mpg123_read(mh, rbuf, READSIZE, &done);
        if (r == MPG123_ERR || r == MPG123_NEED_MORE) break;
        if (done == 0) {
            if (r == MPG123_DONE) break;
        }
        /* done bytes of signed 16-bit little-endian samples interleaved */
        size_t new_samples = done / 2; /* int16 samples */
        int16_t *s16 = (int16_t*)rbuf;
        /* convert to double mono by averaging channels */
        size_t new_frames = new_samples / (size_t)channels;
        double *tmp = realloc(out, sizeof(double) * (out_samples + new_frames));
        if (!tmp) { free(out); out = NULL; goto cleanup; }
        out = tmp;
        for (size_t i = 0; i < new_frames; ++i) {
            long acc = 0;
            for (int ch = 0; ch < channels; ++ch) acc += s16[i * channels + ch];
            out[out_samples + i] = (double)acc / (double)(channels * 32768.0);
        }
        out_samples += new_frames;
        if (r == MPG123_DONE) break;
    }

cleanup:
    free(rbuf);
    mpg123_close(mh);
    mpg123_delete(mh);
    mpg123_exit();
    if (out) {
        *out_sr = rate;
        *out_frames = out_samples;
    }
    return out;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s input.mp3 > freqs.csv\n", argv[0]);
        return 1;
    }

    long sr = 0;
    size_t frames = 0;
    double *signal = decode_mp3_to_mono(argv[1], &sr, &frames);
    if (!signal) { fprintf(stderr, "MP3 decode failed\n"); return 1; }
    if (frames < FRAME_SIZE) { fprintf(stderr, "Input too short (< frame size)\n"); free(signal); return 1; }

    /* prepare frequency list */
    size_t nfreq = (size_t)floor((FMAX - FMIN) / FSTEP) + 1;
    double *freqs = malloc(sizeof(double) * nfreq);
    if (!freqs) { free(signal); return 1; }
    for (size_t k = 0; k < nfreq; ++k) freqs[k] = FMIN + k * FSTEP;

    printf("time_s,dominant_hz,power\n");

    size_t pos = 0;
    double *frame = malloc(sizeof(double) * FRAME_SIZE);
    if (!frame) { free(signal); free(freqs); return 1; }

    while (pos + FRAME_SIZE <= frames) {
        for (size_t i = 0; i < FRAME_SIZE; ++i) frame[i] = signal[pos + i];
        apply_hamming(frame, FRAME_SIZE);

        double best_p = 0.0;
        double best_f = 0.0;
        for (size_t fi = 0; fi < nfreq; ++fi) {
            double p = goertzel_power(frame, FRAME_SIZE, (double)sr, freqs[fi]);
            if (p > best_p) { best_p = p; best_f = freqs[fi]; }
        }

        double time_s = (double)pos / (double)sr;
        printf("%.6f,%.2f,%.9e\n", time_s, best_f, best_p);

        pos += HOP_SIZE;
    }

    free(frame);
    free(freqs);
    free(signal);
    return 0;
}

