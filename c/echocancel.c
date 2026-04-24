/*
 mic_amp_alsa.c
 Live microphone amplifier using ALSA with optional SpeexDSP echo cancellation and noise suppression.

 Build (with speexdsp):
   gcc -O2 -o mic_amp_alsa mic_amp_alsa.c -lasound -lspeexdsp -lm

 Build (without speexdsp):
   gcc -O2 -o mic_amp_alsa mic_amp_alsa.c -lasound -lm

 Notes:
 - Run in a real-time capable session if possible for lowest latency.
 - Choose frames so that frames * channels * 2 (bytes per sample) fits buffer expectations.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <math.h>
#include <alsa/asoundlib.h>

#ifdef USE_SPEEX
/* We'll detect speexdsp at build time via -DUSE_SPEEX if available */
#include <speex/speex_echo.h>
#include <speex/speex_preprocess.h>
#endif

#define DEFAULT_RATE 48000
#define DEFAULT_CHANNELS 1
#define DEFAULT_FRAME_SIZE 160    /* samples per frame (for 48000Hz this is ~3.33ms) */
#define DEFAULT_GAIN 1.5f

static volatile int running = 1;
static void int_handler(int x) { (void)x; running = 0; }

static void print_usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s [--capture <device>] [--playback <device>] [--rate N] [--ch N] [--frames N] [--gain F] [--aec speex|none]\n"
        "Defaults: capture=default playback=default rate=%d ch=%d frames=%d gain=%.2f aec=speex(if compiled)\n",
        prog, DEFAULT_RATE, DEFAULT_CHANNELS, DEFAULT_FRAME_SIZE, DEFAULT_GAIN);
}

/* Simple limiter: soft knee clipping to avoid hard clipping */
static inline float limiter_process(float in, float threshold) {
    float absin = fabsf(in);
    if (absin <= threshold) return in;
    /* soft clip */
    float sign = (in >= 0.0f) ? 1.0f : -1.0f;
    float x = (absin - threshold) / (1.0f - threshold);
    float y = threshold + (1.0f - expf(-x)) * (1.0f - threshold);
    return sign * y;
}

/* ALSA helper: open device for capture or playback */
static int alsa_open(const char *devname, snd_pcm_t **handle, snd_pcm_stream_t stream,
                     unsigned int rate, unsigned int channels, snd_pcm_uframes_t frames) {
    int err;
    snd_pcm_t *pcm;
    snd_pcm_hw_params_t *hw;
    snd_pcm_sw_params_t *sw;

    if ((err = snd_pcm_open(&pcm, devname, stream, 0)) < 0) {
        fprintf(stderr, "ALSA: cannot open device %s (%s)\n", devname, snd_strerror(err));
        return err;
    }

    snd_pcm_hw_params_malloc(&hw);
    snd_pcm_hw_params_any(pcm, hw);
    snd_pcm_hw_params_set_access(pcm, hw, SND_PCM_ACCESS_RW_INTERLEAVED);
    snd_pcm_hw_params_set_format(pcm, hw, SND_PCM_FORMAT_S16_LE);
    snd_pcm_hw_params_set_rate_near(pcm, hw, &rate, 0);
    snd_pcm_hw_params_set_channels(pcm, hw, channels);
    snd_pcm_hw_params_set_period_size_near(pcm, hw, &frames, 0);

    if ((err = snd_pcm_hw_params(pcm, hw)) < 0) {
        fprintf(stderr, "ALSA: cannot set hw params (%s)\n", snd_strerror(err));
        snd_pcm_hw_params_free(hw);
        snd_pcm_close(pcm);
        return err;
    }

    snd_pcm_hw_params_free(hw);

    /* software params */
    snd_pcm_sw_params_malloc(&sw);
    snd_pcm_sw_params_current(pcm, sw);
    snd_pcm_sw_params_set_start_threshold(pcm, sw, 0U);
    snd_pcm_sw_params_set_avail_min(pcm, sw, frames);
    snd_pcm_sw_params(pcm, sw);
    snd_pcm_sw_params_free(sw);

    *handle = pcm;
    return 0;
}

int main(int argc, char **argv) {
    const char *capture_dev = "default";
    const char *playback_dev = "default";
    unsigned int rate = DEFAULT_RATE;
    unsigned int channels = DEFAULT_CHANNELS;
    snd_pcm_uframes_t frames = DEFAULT_FRAME_SIZE;
    float gain = DEFAULT_GAIN;
    int use_speex = 0;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--capture") && i+1<argc) { capture_dev = argv[++i]; continue; }
        if (!strcmp(argv[i], "--playback") && i+1<argc) { playback_dev = argv[++i]; continue; }
        if (!strcmp(argv[i], "--rate") && i+1<argc) { rate = (unsigned int)atoi(argv[++i]); continue; }
        if (!strcmp(argv[i], "--ch") && i+1<argc) { channels = (unsigned int)atoi(argv[++i]); continue; }
        if (!strcmp(argv[i], "--frames") && i+1<argc) { frames = (snd_pcm_uframes_t)atoi(argv[++i]); continue; }
        if (!strcmp(argv[i], "--gain") && i+1<argc) { gain = strtof(argv[++i], NULL); continue; }
        if (!strcmp(argv[i], "--aec") && i+1<argc) {
            const char *m = argv[++i];
#ifdef USE_SPEEX
            if (!strcmp(m, "speex")) use_speex = 1;
            else if (!strcmp(m, "none")) use_speex = 0;
            else { fprintf(stderr, "Unknown aec: %s\n", m); print_usage(argv[0]); return 1; }
#else
            if (!strcmp(m, "none")) use_speex = 0;
            else {
                fprintf(stderr, "Program not compiled with SpeexDSP; only 'none' supported\n");
                return 1;
            }
#endif
            continue;
        }
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) { print_usage(argv[0]); return 0; }
        fprintf(stderr, "Unknown option: %s\n", argv[i]); print_usage(argv[0]); return 1;
    }

    signal(SIGINT, int_handler);
    signal(SIGTERM, int_handler);

    snd_pcm_t *capture = NULL, *playback = NULL;
    int err;

    if ((err = alsa_open(capture_dev, &capture, SND_PCM_STREAM_CAPTURE, rate, channels, frames)) < 0) return 1;
    if ((err = alsa_open(playback_dev, &playback, SND_PCM_STREAM_PLAYBACK, rate, channels, frames)) < 0) {
        snd_pcm_close(capture);
        return 1;
    }

    size_t frame_bytes = frames * channels * 2; /* 16-bit */
    int16_t *inbuf = malloc(frame_bytes);
    int16_t *outbuf = malloc(frame_bytes);
    if (!inbuf || !outbuf) { fprintf(stderr, "Out of memory\n"); goto cleanup; }

#ifdef USE_SPEEX
    SpeexEchoState *echo = NULL;
    SpeexPreprocessState *preproc = NULL;
    int echo_frame_size = frames;
    int echo_filter_len = rate / 2; /* filter length in samples, e.g., 0.5s of tail */
    if (use_speex) {
        echo = speex_echo_state_init(echo_frame_size, echo_filter_len);
        if (!echo) { fprintf(stderr, "Failed to init Speex echo\n"); use_speex = 0; }
        else {
            speex_echo_ctl(echo, SPEEX_ECHO_SET_SAMPLING_RATE, &rate);
            preproc = speex_preprocess_state_init(echo_frame_size, rate);
            if (preproc) {
                int denoise = 1;
                int noiseSuppress = -30; /* dB */
                speex_preprocess_ctl(preproc, SPEEX_PREPROCESS_SET_DENOISE, &denoise);
                speex_preprocess_ctl(preproc, SPEEX_PREPROCESS_SET_NOISE_SUPPRESS, &noiseSuppress);
                /* attach echo state */
                speex_preprocess_ctl(preproc, SPEEX_PREPROCESS_SET_ECHO_STATE, echo);
            }
            fprintf(stderr, "Speex AEC enabled: frame=%d filter=%d samples rate=%u\n", echo_frame_size, echo_filter_len, rate);
        }
    }
#endif

    /* Playback reference buffer for echo canceller (what is being played) */
    int16_t *playback_ref = malloc(frame_bytes);
    if (!playback_ref) { fprintf(stderr, "Out of memory\n"); goto cleanup; }
    memset(playback_ref, 0, frame_bytes);

    /* Set limiter threshold (after gain) */
    const float limiter_threshold = 0.90f;

    /* Prime ALSA: start capture and playback with zeroed buffers to avoid xruns */
    memset(inbuf, 0, frame_bytes);
    memset(outbuf, 0, frame_bytes);
    /* Attempt to prime playback with silence */
    snd_pcm_writei(playback, outbuf, frames);

    fprintf(stderr, "Starting capture/playback loop. Press Ctrl+C to stop.\n");

    while (running) {
        snd_pcm_sframes_t rc = snd_pcm_readi(capture, inbuf, frames);
        if (rc == -EPIPE) {
            snd_pcm_prepare(capture);
            continue;
        } else if (rc < 0) {
            fprintf(stderr, "Capture read error: %s\n", snd_strerror(rc));
            break;
        } else if ((snd_pcm_uframes_t)rc != frames) {
            /* partial read — continue */
        }

        /* Convert int16 input to float, apply gain, limiter, and optionally echo cancel */
#ifdef USE_SPEEX
        if (use_speex && echo) {
            /* Speex echo expects separate play (reference) and capture buffers of type int16 */
            /* feed echo canceller with current playback_ref and captured input */
            speex_echo_cancellation(echo, inbuf, playback_ref, outbuf);
            /* outbuf now contains AEC output as int16; run preprocess (denoise) */
            if (preproc) {
                /* preprocess expects short* in place */
                speex_preprocess_run(preproc, outbuf);
            }
            /* Apply gain and limiter on outbuf */
            for (unsigned int i = 0; i < frames * channels; ++i) {
                float s = outbuf[i] / 32768.0f;
                s *= gain;
                s = limiter_process(s, limiter_threshold);
                int16_t o = (int16_t)lrintf(fmaxf(-1.0f, fminf(1.0f, s)) * 32767.0f);
                outbuf[i] = o;
            }
        } else
#endif
        {
            /* No AEC path: apply gain and limiter directly to captured data */
            for (unsigned int i = 0; i < frames * channels; ++i) {
                float s = inbuf[i] / 32768.0f;
                s *= gain;
                s = limiter_process(s, limiter_threshold);
                int16_t o = (int16_t)lrintf(fmaxf(-1.0f, fminf(1.0f, s)) * 32767.0f);
                outbuf[i] = o;
            }
        }

        /* Write processed data to playback */
        snd_pcm_sframes_t wr = snd_pcm_writei(playback, outbuf, frames);
        if (wr == -EPIPE) {
            snd_pcm_prepare(playback);
            continue;
        } else if (wr < 0) {
            fprintf(stderr, "Playback write error: %s\n", snd_strerror(wr));
            break;
        }

        /* Save what we wrote as playback_ref for next AEC frame (copy int16 raw) */
        memcpy(playback_ref, outbuf, frame_bytes);
    }

    fprintf(stderr, "Stopping...\n");

cleanup:
#ifdef USE_SPEEX
    if (preproc) speex_preprocess_state_destroy(preproc);
    if (echo) speex_echo_state_destroy(echo);
#endif
    if (capture) { snd_pcm_close(capture); capture = NULL; }
    if (playback) { snd_pcm_close(playback); playback = NULL; }
    free(inbuf); free(outbuf); free(playback_ref);

    return 0;
}

