// pico.c
// NanoALSA (amalgamiert) + 440 Hz Sinusplayer
// Fixes:
//  - typedef pcm_sync_t (statt pcm_sync) und Funktion pcm_sync(..., pcm_sync_t*, ...)
//  - PCM_ACCESS = RW_INTERLEAVED, SUBFORMAT = STD
//  - Periodische Writes (period_size-ausgerichtet) und explizites START

#include <sound/asound.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <linux/limits.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <math.h>
#include <errno.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ========================================================================
// nanoalsa.h (amalgamiert, minimal-kompatibel)
// ========================================================================
#ifndef NANOALSA_H_INCLUDED
#define NANOALSA_H_INCLUDED

typedef struct snd_pcm_hw_params pcm_hw_params_t;
typedef struct snd_pcm_sw_params pcm_sw_params_t;

typedef struct {
    pcm_hw_params_t hw_params;
    pcm_sw_params_t sw_params;
} pcm_params_t;

// Sync-Wrapper-Struktur: Typalias heißt pcm_sync_t (vermeidet Konflikt mit Funktion)
typedef struct {
    struct snd_pcm_mmap_control control;
    struct snd_pcm_mmap_status  status;
} pcm_sync_t;

typedef enum {
    PCM_ACCESS         = SNDRV_PCM_HW_PARAM_ACCESS,
    PCM_FORMAT         = SNDRV_PCM_HW_PARAM_FORMAT,
    PCM_SUBFORMAT      = SNDRV_PCM_HW_PARAM_SUBFORMAT,
    PCM_SAMPLE_BITS    = SNDRV_PCM_HW_PARAM_SAMPLE_BITS,
    PCM_FRAME_BITS     = SNDRV_PCM_HW_PARAM_FRAME_BITS,
    PCM_CHANNELS       = SNDRV_PCM_HW_PARAM_CHANNELS,
    PCM_RATE           = SNDRV_PCM_HW_PARAM_RATE,
    PCM_PERIOD_TIME    = SNDRV_PCM_HW_PARAM_PERIOD_TIME,
    PCM_PERIOD_SIZE    = SNDRV_PCM_HW_PARAM_PERIOD_SIZE,
    PCM_PERIODS        = SNDRV_PCM_HW_PARAM_PERIODS,
    PCM_BUFFER_TIME    = SNDRV_PCM_HW_PARAM_BUFFER_TIME,
    PCM_BUFFER_SIZE    = SNDRV_PCM_HW_PARAM_BUFFER_SIZE,
    PCM_TICK_TIME      = SNDRV_PCM_HW_PARAM_TICK_TIME,

    PCM_INTERRUPT      = 10000, // Spezialflag

    // SW-Params
    PCM_TSTAMP_TYPE,
    PCM_AVAIL_MIN,
    PCM_START_THRESHOLD,
    PCM_XRUN_THRESHOLD,
    PCM_SILENCE_THRESHOLD,
    PCM_SILENCE_SIZE,

    PCM_LAST_MASK      = SNDRV_PCM_HW_PARAM_LAST_MASK,
    PCM_LAST_INTERVAL  = SNDRV_PCM_HW_PARAM_LAST_INTERVAL
} pcm_param_t;

// Flags für pcm_open()
#define PCM_INPUT    1
#define PCM_OUTPUT   0
#define PCM_NONBLOCK 2

#ifndef PCM_SET_APPL
#define PCM_SET_APPL      SNDRV_PCM_SYNC_PTR_APPL
#endif
#ifndef PCM_SET_AVAIL_MIN
#define PCM_SET_AVAIL_MIN SNDRV_PCM_SYNC_PTR_AVAIL_MIN
#endif

int  pcm_sync(int fd, pcm_sync_t *sync, unsigned int flags);
int  pcm_action_timestamp(int fd, struct timespec *ts);

void pcm_params_init(pcm_params_t *p);
void pcm_set(pcm_params_t *params, pcm_param_t parameter, unsigned long value);
void pcm_set_range(pcm_params_t *params, pcm_param_t parameter,
                   unsigned int min, unsigned int max);

unsigned long pcm_get(pcm_params_t *params, pcm_param_t parameter, unsigned int value);
void pcm_get_range(pcm_params_t *params, pcm_param_t parameter,
                   unsigned int *min, unsigned int *max);

int  pcm_params_refine(int fd, pcm_params_t *params);
int  pcm_params_setup(int fd, pcm_params_t *params);

int  pcm_open(int card, int device, int flags);

#endif // NANOALSA_H_INCLUDED

// ========================================================================
// NanoALSA Implementierung
// ========================================================================

// set parameters
static void hw_params_set_mask(struct snd_pcm_hw_params *p, int parameter, unsigned int value);
static void hw_params_set_interval(struct snd_pcm_hw_params *p, int parameter, unsigned int min, unsigned int max);
static void hw_params_set(struct snd_pcm_hw_params *p, int parameter, unsigned int value);

// get parameters
static unsigned int hw_params_get_mask(struct snd_pcm_hw_params *p, int parameter, unsigned int value);
static void hw_params_get_interval(struct snd_pcm_hw_params *p, int parameter, unsigned int *min, unsigned int *max);
static unsigned int hw_params_get(struct snd_pcm_hw_params *p, int parameter, unsigned int value);

// initialize parameters structure
static void hw_params_fill(struct snd_pcm_hw_params *p);

// bit helpers
#define get_index(i)       ((i) / 32)
#define get_mask(i)        (1 << ((i) % 32))

#define is_mask(parameter) \
    (parameter >= SNDRV_PCM_HW_PARAM_FIRST_MASK && \
     parameter <= SNDRV_PCM_HW_PARAM_LAST_MASK)

#define is_interval(parameter) \
    (parameter >= SNDRV_PCM_HW_PARAM_FIRST_INTERVAL && \
     parameter <= SNDRV_PCM_HW_PARAM_LAST_INTERVAL)

static inline struct snd_mask* get_mask_struct(struct snd_pcm_hw_params *p, unsigned int parameter)
{
    return &p->masks[parameter - SNDRV_PCM_HW_PARAM_FIRST_MASK];
}

static inline struct snd_interval* get_interval_struct(struct snd_pcm_hw_params *p, unsigned int parameter)
{
    return &p->intervals[parameter - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL];
}

static void hw_params_set_mask(struct snd_pcm_hw_params *p, int parameter, unsigned int value)
{
    struct snd_mask *m = get_mask_struct(p, parameter);

    if (m->bits[get_index(value)] & get_mask(value))
        memset(m, 0x00, sizeof(*m));

    m->bits[get_index(value)] |= get_mask(value);
}

static void hw_params_set_interval(struct snd_pcm_hw_params *p, int parameter,
                                   unsigned int min, unsigned int max)
{
    struct snd_interval *i = get_interval_struct(p, parameter);

    i->openmin = 0;
    i->openmax = 0;
    i->integer = 1;

    i->min = min;
    i->max = max;
}

static void hw_params_set(struct snd_pcm_hw_params *p, int parameter, unsigned int value)
{
    if (is_mask(parameter))
        hw_params_set_mask(p, parameter, value);
    else if (is_interval(parameter))
        hw_params_set_interval(p, parameter, value, value);
}

static unsigned int hw_params_get_mask(struct snd_pcm_hw_params *p, int parameter, unsigned int value)
{
    struct snd_mask *m = get_mask_struct(p, parameter);
    return m->bits[get_index(value)] & get_mask(value);
}

static void hw_params_get_interval(struct snd_pcm_hw_params *p, int parameter,
                                   unsigned int *min, unsigned int *max)
{
    struct snd_interval *i = get_interval_struct(p, parameter);
    *min = i->min + i->openmin;
    *max = i->max - i->openmax;
}

static unsigned int hw_params_get(struct snd_pcm_hw_params *p, int parameter, unsigned int value)
{
    unsigned int ret, tmp;
    if (is_mask(parameter))
        ret = hw_params_get_mask(p, parameter, value);
    else if (is_interval(parameter))
        hw_params_get_interval(p, parameter, &ret, &tmp);
    else
        return 0;
    return ret;
}

static const int INTERVAL_COUNT = SNDRV_PCM_HW_PARAM_LAST_INTERVAL -
                                  SNDRV_PCM_HW_PARAM_FIRST_INTERVAL;

static void hw_params_fill(struct snd_pcm_hw_params *p)
{
    int i;

    memset(p, 0, sizeof(*p));
    memset(p->masks, 0xff, sizeof(p->masks));

    for (i = 0; i <= INTERVAL_COUNT; i++) {
        p->intervals[i].min = 0;
        p->intervals[i].max = UINT_MAX;
    }

    p->rmask = UINT_MAX;
    p->cmask = 0;
    p->info  = UINT_MAX;

    // deprecated
    p->msbits   = 0;
    p->rate_num = 0;
    p->rate_den = 0;
}

// System call wrappers
int pcm_sync(int fd, pcm_sync_t *sync, unsigned int flags)
{
    struct snd_pcm_sync_ptr tmp;

    flags ^= PCM_SET_APPL | PCM_SET_AVAIL_MIN;

    tmp.flags = flags;
    if (ioctl(fd, SNDRV_PCM_IOCTL_SYNC_PTR, &tmp) == -1)
        return -1;

    sync->control = tmp.c.control;
    sync->status  = tmp.s.status;

    return 0;
}

int pcm_action_timestamp(int fd, struct timespec *ts)
{
    struct snd_pcm_status status;

    if (ioctl(fd, SNDRV_PCM_IOCTL_STATUS, &status) == -1)
        return -1;

    *ts = status.trigger_tstamp;
    return 0;
}

// Helpers for setting up the PCM device
#define PCM_NO_INTERRUPTS SNDRV_PCM_HW_PARAMS_NO_PERIOD_WAKEUP

void pcm_params_init(pcm_params_t *p)
{
    hw_params_fill(&p->hw_params);

    pcm_sw_params_t *sw = &p->sw_params;
    memset(sw, 0, sizeof(*sw));
    sw->start_threshold = 1;
    sw->period_step     = 1; // deprecated?
}

void pcm_set(pcm_params_t *params, pcm_param_t parameter, unsigned long value)
{
    pcm_hw_params_t *hw = &params->hw_params;
    pcm_sw_params_t *sw = &params->sw_params;
    switch (parameter) {
    default:
        hw_params_set(hw, parameter, (unsigned int)value);
        break;
    case PCM_INTERRUPT:
        hw->flags = value ? hw->flags |  PCM_NO_INTERRUPTS
                          : hw->flags & ~PCM_NO_INTERRUPTS;
        break;

    case PCM_TSTAMP_TYPE:
        sw->tstamp_mode = SNDRV_PCM_TSTAMP_ENABLE;
        sw->tstamp_type = (unsigned int)value;
        break;
    case PCM_AVAIL_MIN:         sw->avail_min         = (unsigned int)value; break;
    case PCM_START_THRESHOLD:   sw->start_threshold   = (unsigned int)value; break;
    case PCM_XRUN_THRESHOLD:    sw->stop_threshold    = (unsigned int)value; break;
    case PCM_SILENCE_THRESHOLD: sw->silence_threshold = (unsigned int)value; break;
    case PCM_SILENCE_SIZE:      sw->silence_size      = (unsigned int)value; break;
    }
}

void pcm_set_range(pcm_params_t *params, pcm_param_t parameter,
                   unsigned int min, unsigned int max)
{
    if (parameter <= PCM_LAST_MASK || parameter > PCM_LAST_INTERVAL)
        pcm_set(params, parameter, min);
    else
        hw_params_set_interval(&params->hw_params, parameter, min, max);
}

unsigned long pcm_get(pcm_params_t *params, pcm_param_t parameter, unsigned int value)
{
    pcm_hw_params_t *hw = &params->hw_params;
    pcm_sw_params_t *sw = &params->sw_params;
    switch (parameter) {
    default:                    return hw_params_get(hw, parameter, value);
    case PCM_INTERRUPT:         return hw->flags & PCM_NO_INTERRUPTS;
    case PCM_TSTAMP_TYPE:       return sw->tstamp_mode ? sw->tstamp_type : UINT_MAX;
    case PCM_AVAIL_MIN:         return sw->avail_min;
    case PCM_START_THRESHOLD:   return sw->start_threshold;
    case PCM_XRUN_THRESHOLD:    return sw->stop_threshold;
    case PCM_SILENCE_THRESHOLD: return sw->silence_threshold;
    case PCM_SILENCE_SIZE:      return sw->silence_size;
    }
}

void pcm_get_range(pcm_params_t *params, pcm_param_t parameter,
                   unsigned int *min, unsigned int *max)
{
    hw_params_get_interval(&params->hw_params, parameter, min, max);
}

int pcm_params_refine(int fd, pcm_params_t *params)
{
    return ioctl(fd, SNDRV_PCM_IOCTL_HW_REFINE, &params->hw_params);
}

int pcm_params_setup(int fd, pcm_params_t *params)
{
    if (ioctl(fd, SNDRV_PCM_IOCTL_HW_PARAMS, &params->hw_params) == -1)
        return -1;

    if (!pcm_get(params, PCM_AVAIL_MIN, 0))
        pcm_set(params, PCM_AVAIL_MIN, pcm_get(params, PCM_PERIOD_SIZE, 0));
    if (!pcm_get(params, PCM_XRUN_THRESHOLD, 0))
        pcm_set(params, PCM_XRUN_THRESHOLD, pcm_get(params, PCM_BUFFER_SIZE, 0));

#ifdef SNDRV_PCM_IOCTL_TTSTAMP
    if (ioctl(fd, SNDRV_PCM_IOCTL_TTSTAMP, &params->sw_params.tstamp_type) == -1)
        return -1;
#endif

    if (ioctl(fd, SNDRV_PCM_IOCTL_SW_PARAMS, &params->sw_params) == -1)
        return -1;

    return ioctl(fd, SNDRV_PCM_IOCTL_PREPARE);
}

// Helper für Öffnen des PCM-Geräts
int pcm_open(int card, int device, int flags)
{
    char path[PATH_MAX];

    snprintf(path, sizeof(path), "/dev/snd/pcmC%uD%u%c", card, device,
             (flags & 1) == PCM_INPUT ? 'c' : 'p');

    return open(path, O_RDWR | (flags & PCM_NONBLOCK ? O_NONBLOCK : 0));
}

// ========================================================================
// 440 Hz Sinusplayer (2 Sekunden, 44.1 kHz, Stereo, S16_LE) mit periodischen Writes
// ========================================================================

static int write_all_periodic(int fd, const unsigned char *buf, size_t total_bytes,
                              size_t period_bytes, size_t frame_bytes)
{
    size_t off = 0;
    while (off < total_bytes) {
        size_t chunk = period_bytes;
        size_t left  = total_bytes - off;
        if (chunk > left) {
            // auf ganze Frames runden
            size_t frames_left = left / frame_bytes;
            frames_left -= frames_left % (period_bytes / frame_bytes);
            chunk = frames_left * frame_bytes;
            if (chunk == 0) break;
        }
        ssize_t w = write(fd, buf + off, chunk);
        if (w < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        off += (size_t)w;
    }
    return 0;
}

int main(void)
{
    int fd = pcm_open(0, 0,
#ifdef PCM_OUTPUT
        PCM_OUTPUT
#else
        0
#endif
    );
    if (fd < 0) {
        perror("pcm_open");
        return 1;
    }

    pcm_params_t params;
    pcm_params_init(&params);

    // Wichtige HW-Parameter
    pcm_set(&params, PCM_ACCESS,       SNDRV_PCM_ACCESS_RW_INTERLEAVED);
    pcm_set(&params, PCM_SUBFORMAT,    SNDRV_PCM_SUBFORMAT_STD);
    pcm_set(&params, PCM_FORMAT,       SNDRV_PCM_FORMAT_S16_LE);
    pcm_set(&params, PCM_CHANNELS,     2);
    pcm_set(&params, PCM_RATE,         44100);
    pcm_set(&params, PCM_PERIOD_SIZE,  1024);
    pcm_set(&params, PCM_BUFFER_SIZE,  4096);

    if (pcm_params_setup(fd, &params) < 0) {
        perror("pcm_params_setup");
        close(fd);
        return 1;
    }

    const int rate     = 44100;
    const double freq  = 440.0;
    const int seconds  = 2;
    const int frames   = rate * seconds;
    const int channels = 2;
    const size_t frame_bytes = channels * sizeof(int16_t);

    int16_t *buffer = (int16_t *)malloc((size_t)frames * channels * sizeof(int16_t));
    if (!buffer) {
        perror("malloc");
        close(fd);
        return 1;
    }

    for (int i = 0; i < frames; i++) {
        double t = (double)i / (double)rate;
        int16_t s = (int16_t)(sin(2.0 * M_PI * freq * t) * 32767.0);
        buffer[channels * i + 0] = s; // L
        buffer[channels * i + 1] = s; // R
    }

    size_t bytes        = (size_t)frames * frame_bytes;
    unsigned int period = (unsigned int)pcm_get(&params, PCM_PERIOD_SIZE, 0);
    size_t period_bytes = (size_t)period * frame_bytes;

    // explizit starten (falls Startschwelle nicht triggert)
    if (ioctl(fd, SNDRV_PCM_IOCTL_START) == -1) {
        // einige Treiber starten erst nach dem ersten Write; ignorierbar
    }

    if (write_all_periodic(fd, (const unsigned char *)buffer, bytes, period_bytes, frame_bytes) < 0) {
        perror("write");
        free(buffer);
        close(fd);
        return 1;
    }

    free(buffer);
    close(fd);
    return 0;
}

