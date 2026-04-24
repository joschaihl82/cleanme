#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <math.h>
#include <alsa/asoundlib.h>

#define SAMPLE_RATE 22050
#define OVERSAMPLE 4
#define OS_RATE (SAMPLE_RATE * OVERSAMPLE)
#define MAX_INPUT 1024
#define BUFFER_SECONDS 20
#define BUFFER_SIZE (SAMPLE_RATE * BUFFER_SECONDS)

static char input[MAX_INPUT] = {0};
static unsigned char speed_param = 72;
static unsigned char pitch_param = 40;
static unsigned char mouth_param = 140;
static unsigned char throat_param = 140;
static unsigned char gender_deep = 1;

static unsigned char *audioBuffer = NULL;
static int bufferPos = 0;

typedef struct {
    double b0, b1, b2;
    double a1, a2;
    double z1, z2;
} Biquad;

static double clampd(double v, double a, double b) { if (v < a) return a; if (v > b) return b; return v; }

static void biquad_init(Biquad *f, double centerHz, double q, double samplerate) {
    double w0 = 2.0 * M_PI * centerHz / samplerate;
    double alpha = sin(w0) / (2.0 * q);
    double cosw0 = cos(w0);
    double b0 = alpha;
    double b1 = 0.0;
    double b2 = -alpha;
    double a0 = 1.0 + alpha;
    double a1 = -2.0 * cosw0;
    double a2 = 1.0 - alpha;
    f->b0 = b0 / a0;
    f->b1 = b1 / a0;
    f->b2 = b2 / a0;
    f->a1 = a1 / a0;
    f->a2 = a2 / a0;
    f->z1 = f->z2 = 0.0;
}

static double biquad_process(Biquad *f, double in) {
    double out = f->b0 * in + f->b1 * f->z1 + f->b2 * f->z2 - f->a1 * f->z1 - f->a2 * f->z2;
    f->z2 = f->z1;
    f->z1 = out;
    return out;
}

static void pushSample(unsigned char sample) {
    if (!audioBuffer) return;
    if (bufferPos >= BUFFER_SIZE) return;
    audioBuffer[bufferPos++] = sample;
}

static double vowel_formants(char v, double mouth, double throat, double *f1, double *f2, double *f3) {
    double m = mouth / 255.0;
    double t = throat / 255.0;
    if (v == 'A') { *f1 = 700.0 * (0.9 + 0.3 * (1.0 - m)); *f2 = 1200.0 * (0.95 + 0.2 * (1.0 - t)); *f3 = 2600.0; return 1.0; }
    if (v == 'E') { *f1 = 500.0 * (0.9 + 0.2 * (1.0 - m)); *f2 = 1900.0 * (0.95 + 0.15 * (1.0 - t)); *f3 = 2500.0; return 1.0; }
    if (v == 'I') { *f1 = 300.0 * (0.9 + 0.15 * (1.0 - m)); *f2 = 2200.0 * (0.95 + 0.15 * (1.0 - t)); *f3 = 3000.0; return 1.0; }
    if (v == 'O') { *f1 = 500.0 * (0.9 + 0.18 * (1.0 - m)); *f2 = 900.0 * (0.95 + 0.12 * (1.0 - t)); *f3 = 2400.0; return 1.0; }
    if (v == 'U') { *f1 = 350.0 * (0.9 + 0.12 * (1.0 - m)); *f2 = 800.0 * (0.95 + 0.12 * (1.0 - t)); *f3 = 2200.0; return 1.0; }
    if (v == 'Y') { *f1 = 400.0; *f2 = 1700.0; *f3 = 2600.0; return 1.0; }
    *f1 = 500.0; *f2 = 1500.0; *f3 = 2500.0; return 0.0;
}

static double char_duration_ms(char c, unsigned char speed) {
    double base = 100.0;
    if (strchr("AEIOUY", c)) base = 140.0;
    else if (strchr("BCDFGHJKLMNPQRSTVWXZ", c)) base = 80.0;
    else if (c == ' ') base = 100.0;
    double sp = clampd((double)speed, 10.0, 200.0);
    double dur = base * (72.0 / sp);
    return dur;
}

static double pitch_hz_for_char(char c, unsigned char pitch, int deep) {
    double base = 110.0;
    if (strchr("AEIOUY", c)) base = 110.0;
    else if (strchr("BCDFGHJKLMNPQRSTVWXZ", c)) base = 90.0;
    else if (c == ' ') base = 70.0;
    double p = clampd((double)pitch, 10.0, 200.0);
    double hz = base * (p / 64.0);
    if (deep) hz *= 0.75;
    return clampd(hz, 50.0, 300.0);
}

static double lf_glottal(double phase, double openPhase) {
    if (phase < openPhase) {
        double t = phase / openPhase;
        return sin(M_PI * t) * (1.0 - 0.5 * t);
    } else {
        double t = (phase - openPhase) / (1.0 - openPhase);
        return (1.0 - t) * 0.2 * cos(M_PI * t);
    }
}

static void synth_vowel(char v, unsigned char duration_ms, unsigned char pitch, unsigned char mouth, unsigned char throat, int deep) {
    int samples = (int)((double)duration_ms * SAMPLE_RATE / 1000.0);
    if (samples < 1) return;
    double f1, f2, f3;
    vowel_formants(v, mouth, throat, &f1, &f2, &f3);
    Biquad b1, b2, b3;
    biquad_init(&b1, f1, 6.0, OS_RATE);
    biquad_init(&b2, f2, 8.0, OS_RATE);
    biquad_init(&b3, f3, 10.0, OS_RATE);
    double phase = 0.0;
    double hz = pitch_hz_for_char(v, pitch, deep);
    double phaseInc = 2.0 * M_PI * hz / OS_RATE;
    int osSamples = samples * OVERSAMPLE;
    for (int i = 0; i < osSamples; ++i) {
        phase += phaseInc;
        if (phase > 2.0 * M_PI) phase -= 2.0 * M_PI;
        double openPhase = 0.6;
        double g = lf_glottal(phase / (2.0 * M_PI), openPhase);
        double breath = ((double)rand() / RAND_MAX) * 0.02;
        double source = g + breath;
        double s1 = biquad_process(&b1, source);
        double s2 = biquad_process(&b2, source);
        double s3 = biquad_process(&b3, source);
        double t = (double)i / (double)osSamples;
        double env;
        if (t < 0.08) env = t / 0.08;
        else if (t > 0.92) env = (1.0 - t) / 0.08;
        else env = 1.0;
        double out = (s1 * 0.65 + s2 * 0.25 + s3 * 0.10) * env;
        out = clampd(out, -1.0, 1.0);
        int downIndex = i / OVERSAMPLE;
        static double accum[BUFFER_SIZE];
        static int accInit = 0;
        if (!accInit) { memset(accum, 0, sizeof(accum)); accInit = 1; }
        accum[downIndex] += out;
        if ((i % OVERSAMPLE) == (OVERSAMPLE - 1)) {
            double avg = accum[downIndex] / OVERSAMPLE;
            accum[downIndex] = 0.0;
            unsigned char sample = (unsigned char)(128 + avg * 120.0);
            pushSample(sample);
        }
        if (bufferPos >= BUFFER_SIZE - 1) break;
    }
}

static void synth_consonant(char c, unsigned char duration_ms, unsigned char pitch, unsigned char mouth, unsigned char throat) {
    int samples = (int)((double)duration_ms * SAMPLE_RATE / 1000.0);
    if (samples < 1) return;
    Biquad b1, b2;
    biquad_init(&b1, 1200.0 + mouth * 2.0, 1.2, OS_RATE);
    biquad_init(&b2, 3000.0 + throat * 2.0, 1.0, OS_RATE);
    int osSamples = samples * OVERSAMPLE;
    for (int i = 0; i < osSamples; ++i) {
        double n = ((double)rand() / RAND_MAX) * 2.0 - 1.0;
        double s1 = biquad_process(&b1, n);
        double s2 = biquad_process(&b2, n);
        double env = 1.0 - ((double)i / (double)osSamples);
        double out = (s1 * 0.6 + s2 * 0.4) * env * 0.9;
        out = clampd(out, -1.0, 1.0);
        static double accum[BUFFER_SIZE];
        static int accInit = 0;
        if (!accInit) { memset(accum, 0, sizeof(accum)); accInit = 1; }
        int downIndex = i / OVERSAMPLE;
        accum[downIndex] += out;
        if ((i % OVERSAMPLE) == (OVERSAMPLE - 1)) {
            double avg = accum[downIndex] / OVERSAMPLE;
            accum[downIndex] = 0.0;
            unsigned char sample = (unsigned char)(128 + avg * 120.0);
            pushSample(sample);
        }
        if (bufferPos >= BUFFER_SIZE - 1) break;
    }
}

static void synth_space(unsigned char duration_ms) {
    int samples = (int)((double)duration_ms * SAMPLE_RATE / 1000.0);
    for (int i = 0; i < samples; ++i) pushSample(128);
}

static void RenderImproved() {
    if (!audioBuffer) return;
    bufferPos = 0;
    int len = (int)strlen(input);
    for (int i = 0; i < len; ++i) {
        char c = toupper((unsigned char)input[i]);
        if (c == 0) break;
        double durd = char_duration_ms(c, speed_param);
        unsigned char dur = (unsigned char)clampd(durd, 20.0, 2000.0);
        if (strchr("AEIOUY", c)) {
            unsigned char p = (unsigned char)clampd(pitch_param + ((i % 3) - 1) * 2, 10, 200);
            synth_vowel(c, dur, p, mouth_param, throat_param, gender_deep);
        } else if (c == ' ') {
            synth_space(dur);
        } else if (isalpha((unsigned char)c)) {
            synth_consonant(c, dur, pitch_param, mouth_param, throat_param);
        } else {
            synth_space(dur / 2);
        }
        if (bufferPos >= BUFFER_SIZE - SAMPLE_RATE) break;
    }
    int peak = 0;
    for (int i = 0; i < bufferPos; ++i) {
        int v = abs((int)audioBuffer[i] - 128);
        if (v > peak) peak = v;
    }
    if (peak > 0) {
        double gain = 110.0 / (double)peak;
        for (int i = 0; i < bufferPos; ++i) {
            double v = ((double)audioBuffer[i] - 128.0) * gain;
            int iv = (int)clampd(v + 128.0, 0.0, 255.0);
            audioBuffer[i] = (unsigned char)iv;
        }
    }
}

static void WriteWav(const char* filename, const unsigned char* buffer, int bufferlength) {
    FILE *file = fopen(filename, "wb");
    if (!file) return;
    fwrite("RIFF", 4, 1, file);
    uint32_t filesize = (uint32_t)(bufferlength + 36);
    fwrite(&filesize, 4, 1, file);
    fwrite("WAVEfmt ", 8, 1, file);
    uint32_t fmtlength = 16;
    fwrite(&fmtlength, 4, 1, file);
    uint16_t format = 1, channels = 1;
    fwrite(&format, 2, 1, file);
    fwrite(&channels, 2, 1, file);
    uint32_t samplerate = SAMPLE_RATE;
    fwrite(&samplerate, 4, 1, file);
    uint32_t byterate = SAMPLE_RATE * channels * 1;
    fwrite(&byterate, 4, 1, file);
    uint16_t blockalign = 1, bitspersample = 8;
    fwrite(&blockalign, 2, 1, file);
    fwrite(&bitspersample, 2, 1, file);
    fwrite("data", 4, 1, file);
    uint32_t dataLength = bufferlength;
    fwrite(&dataLength, 4, 1, file);
    fwrite(buffer, bufferlength, 1, file);
    fclose(file);
}

static int PlayAlsa(const unsigned char *buffer, int bytes) {
    snd_pcm_t *handle;
    int err = snd_pcm_open(&handle, "default", SND_PCM_STREAM_PLAYBACK, 0);
    if (err < 0) return -1;
    err = snd_pcm_set_params(handle, SND_PCM_FORMAT_U8, SND_PCM_ACCESS_RW_INTERLEAVED, 1, SAMPLE_RATE, 1, 500000);
    if (err < 0) { snd_pcm_close(handle); return -1; }
    int frames = bytes;
    int written = 0;
    while (written < frames) {
        int w = snd_pcm_writei(handle, buffer + written, frames - written);
        if (w == -EPIPE) { snd_pcm_prepare(handle); continue; }
        if (w < 0) { snd_pcm_close(handle); return -1; }
        written += w;
    }
    snd_pcm_drain(handle);
    snd_pcm_close(handle);
    return 0;
}

static void usage(const char *prog) {
    fprintf(stderr, "Usage: %s \"text to speak\" [-o out.wav] [-p] [-speed N] [-pitch N] [-mouth N] [-throat N] [-male]\n", prog);
}

int main(int argc, char **argv) {
    if (argc <= 1) { usage(argv[0]); return 1; }
    int play = 0;
    const char *outFile = NULL;
    strncpy(input, argv[1], MAX_INPUT - 1);
    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "-p") == 0) play = 1;
        else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) outFile = argv[++i];
        else if (strcmp(argv[i], "-speed") == 0 && i + 1 < argc) speed_param = (unsigned char)atoi(argv[++i]);
        else if (strcmp(argv[i], "-pitch") == 0 && i + 1 < argc) pitch_param = (unsigned char)atoi(argv[++i]);
        else if (strcmp(argv[i], "-mouth") == 0 && i + 1 < argc) mouth_param = (unsigned char)atoi(argv[++i]);
        else if (strcmp(argv[i], "-throat") == 0 && i + 1 < argc) throat_param = (unsigned char)atoi(argv[++i]);
        else if (strcmp(argv[i], "-male") == 0) { gender_deep = 1; pitch_param = clampd(pitch_param, 10, 80); }
    }
    audioBuffer = malloc(BUFFER_SIZE);
    if (!audioBuffer) return 1;
    memset(audioBuffer, 128, BUFFER_SIZE);
    bufferPos = 0;
    RenderImproved();
    int bytes = bufferPos;
    if (bytes <= 0) { free(audioBuffer); return 1; }
    if (outFile) WriteWav(outFile, audioBuffer, bytes);
    if (play) PlayAlsa(audioBuffer, bytes);
    free(audioBuffer);
    return 0;
}

