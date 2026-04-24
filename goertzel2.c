// analyze_notes_mp3.c
// Decode MP3 (libmpg123) and map dominant frequencies to piano notes C0..C8.
// Compile: cc -O2 -std=c11 -lmpg123 -lm -o analyze_notes_mp3 analyze_notes_mp3.c
// Usage: ./analyze_notes_mp3 input.mp3 > notes.csv

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <mpg123.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Analysis params */
#define FRAME_SIZE 4096
#define HOP_SIZE 1024
#define FMIN 20.0
#define FMAX 5000.0
#define FSTEP 1.0

/* Note table for C0..C8 (equal temperament, A4=440Hz) */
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
static const int midi_C0 = 12; /* MIDI number for C0 */

/* Hamming window */
static void apply_hamming(double *x, size_t N) {
    for (size_t n = 0; n < N; ++n) x[n] *= 0.54 - 0.46 * cos(2.0 * M_PI * (double)n / (double)(N - 1));
}

/* Goertzel power for a target frequency */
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

/* MP3 decode to mono normalized [-1..1], returns allocated buffer and sets sr & frames */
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

    if (out) {
        *out_sr = rate;
        *out_frames = out_samples;
    }
    return out;
}

/* Map a frequency to nearest note (C0..C8). Returns note index (0..96 for C0..C8 inclusive), midi number and cents error. */
static int freq_to_nearest_note(double freq, int *midi_out, double *cents_out) {
    if (freq <= 0.0) return -1;
    /* compute MIDI note number (float) */
    double n = 69.0 + 12.0 * log2(freq / 440.0); /* A4=440 -> MIDI 69 */
    int midi = (int)lrint(n);
    if (midi < midi_C0) { *midi_out = midi; *cents_out = (n - midi) * 100.0; return -1; }
    if (midi > 108) { *midi_out = midi; *cents_out = (n - midi) * 100.0; return -1; } /* above C8 */
    *midi_out = midi;
    *cents_out = (n - midi) * 100.0;
    int index = midi - midi_C0; /* 0-based for C0..C8 (C8 is index 96) */
    if (index < 0 || index > 96) return -1;
    return index;
}

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "Usage: %s input.mp3 > notes.csv\n", argv[0]); return 1; }

    long sr = 0;
    size_t frames = 0;
    double *signal = decode_mp3_to_mono(argv[1], &sr, &frames);
    if (!signal) { fprintf(stderr, "MP3 decode failed\n"); return 1; }
    if (frames < FRAME_SIZE) { fprintf(stderr, "Input too short (< frame size)\n"); free(signal); return 1; }

    size_t nfreq = (size_t)floor((FMAX - FMIN) / FSTEP) + 1;
    double *freqs = malloc(sizeof(double) * nfreq);
    if (!freqs) { free(signal); return 1; }
    for (size_t k = 0; k < nfreq; ++k) freqs[k] = FMIN + k * FSTEP;

    printf("time_s,dominant_hz,note_name,midi,cents_error,power\n");

    double *frame = malloc(sizeof(double) * FRAME_SIZE);
    if (!frame) { free(signal); free(freqs); return 1; }

    size_t pos = 0;
    while (pos + FRAME_SIZE <= frames) {
        for (size_t i = 0; i < FRAME_SIZE; ++i) frame[i] = signal[pos + i];
        apply_hamming(frame, FRAME_SIZE);

        double best_p = 0.0;
        double best_f = 0.0;
        for (size_t fi = 0; fi < nfreq; ++fi) {
            double p = goertzel_power(frame, FRAME_SIZE, (double)sr, freqs[fi]);
            if (p > best_p) { best_p = p; best_f = freqs[fi]; }
        }

        int midi = 0; double cents = 0.0;
        int idx = freq_to_nearest_note(best_f, &midi, &cents);
        const char *note = "-";
        if (idx >= 0 && idx <= 96) {
            /* idx 0..96 maps to notes from C0..C8; compute note name for safety */
            /* note_names array includes sharps; we map midi->index: note_index = midi-midi_C0 */
            int note_idx = midi - midi_C0;
            if (note_idx >= 0 && note_idx <= 96) {
                /* note_names has 97 entries (C0..B7 plus C8); handle C8 separately */
                if (note_idx == 96) note = "C8";
                else note = note_names[note_idx];
            }
        }

        double time_s = (double)pos / (double)sr;
        printf("%.6f,%.2f,%s,%d,%.2f,%.9e\n", time_s, best_f, note, midi, cents, best_p);

        pos += HOP_SIZE;
    }

    free(frame);
    free(freqs);
    free(signal);
    return 0;
}

