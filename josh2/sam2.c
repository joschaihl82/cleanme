#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <alsa/asoundlib.h>

#define SAMPLE_RATE 22050
#define MAX_INPUT 256
#define BUFFER_SECONDS 10
#define BUFFER_SIZE (SAMPLE_RATE * BUFFER_SECONDS)

int debug = 0;
char input[MAX_INPUT] = {0};
unsigned char speed = 72;
unsigned char pitch = 64;
unsigned char mouth = 128;
unsigned char throat = 128;

unsigned char signInputTable1[] = " .EH4L  AAYYIYIHOO  UUER  R LW Y M N NX B D G GXCH J S SH Z ZH F TH V DH T K P H ";
unsigned char signInputTable2[] = " .H 4L  AAYYIYIHOO  UUER  R LW Y M N NX B D G GXCH J S SH Z ZH F TH V DH T K P H ";

const unsigned char tab36376[] = { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,2,2,2,2,130,0,0,2,2,2,2,2,2,3,3,3,3,3,3,3,3,3,3,2,2,2,2,2,2,2,192,168,176,172,192,160,184,160,192,188,160,172,168,172,192,160,160,172,180,164,192,168,168,176,192,188,0,0,0,2,0,32,32,155,32,192,185,32,205,163,76,138,142 };

static unsigned char inputtemp[256];
unsigned char phonemeindex[256];
unsigned char stress[256];
unsigned char phonemeLength[256];

char *audioBuffer = NULL;
int bufferpos = 0;

void PrintPhonemes(unsigned char *phonemeindex, unsigned char *phonemeLength, unsigned char *stress) {
    int i = 0;
    printf("===========================================\nInternal Phoneme presentation:\n\n idx    phoneme  length  stress\n------------------------------\n");
    while ((phonemeindex[i] != 255) && (i < 255)) {
        if (phonemeindex[i] < sizeof(signInputTable1)-1) {
            printf(" %3i      %c%c      %3i       %i\n",
                   phonemeindex[i],
                   signInputTable1[phonemeindex[i]],
                   signInputTable2[phonemeindex[i]],
                   phonemeLength[i],
                   stress[i]);
        } else {
            printf(" %3i      ??      %3i       %i\n", phonemeindex[i], phonemeLength[i], stress[i]);
        }
        i++;
    }
    printf("===========================================\n\n");
}

unsigned char trans(unsigned char a, unsigned char b) {
    unsigned char carry;
    int temp;
    unsigned char result = 0;
    for (int i = 8; i > 0; i--) {
        carry = a & 1;
        a >>= 1;
        if (carry) {
            temp = (int)result + (int)b;
            result = (unsigned char)temp;
        }
        result >>= 1;
    }
    return result;
}

int TextToPhonemes(unsigned char *in) {
    inputtemp[0] = 32;
    unsigned int X = 1, Y = 0;
    do {
        unsigned char A = in[Y] & 127;
        if (A >= 112) A &= 95;
        else if (A >= 96) A &= 79;
        inputtemp[X] = A;
        X++; Y++;
    } while (Y != 255);
    inputtemp[255] = 27;
    return 1;
}

void Render() {
    if (!audioBuffer) return;
    int maxBytes = BUFFER_SIZE;
    for (int i = 0; i < maxBytes; ++i) {
        double t = (double)i / SAMPLE_RATE;
        double val = 128.0 + 60.0 * sin(2.0 * M_PI * 220.0 * t);
        int iv = (int)val;
        if (iv < 0) iv = 0;
        if (iv > 255) iv = 255;
        audioBuffer[i] = (char)iv;
    }
    bufferpos = maxBytes;
}

void WriteWav(const char* filename, const unsigned char* buffer, int bufferlength) {
    FILE *file = fopen(filename, "wb");
    if (!file) {
        fprintf(stderr, "Fehler: Kann %s nicht öffnen zum Schreiben\n", filename);
        return;
    }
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

int PlayAlsa(const unsigned char *buffer, int bytes) {
    snd_pcm_t *handle;
    int err = snd_pcm_open(&handle, "default", SND_PCM_STREAM_PLAYBACK, 0);
    if (err < 0) {
        fprintf(stderr, "ALSA open error: %s\n", snd_strerror(err));
        return -1;
    }
    err = snd_pcm_set_params(handle,
                             SND_PCM_FORMAT_U8,
                             SND_PCM_ACCESS_RW_INTERLEAVED,
                             1,
                             SAMPLE_RATE,
                             1,
                             500000);
    if (err < 0) {
        fprintf(stderr, "ALSA set params error: %s\n", snd_strerror(err));
        snd_pcm_close(handle);
        return -1;
    }
    int frames = bytes;
    int written = 0;
    while (written < frames) {
        int w = snd_pcm_writei(handle, buffer + written, frames - written);
        if (w == -EPIPE) {
            snd_pcm_prepare(handle);
            continue;
        } else if (w < 0) {
            fprintf(stderr, "ALSA write error: %s\n", snd_strerror(w));
            snd_pcm_close(handle);
            return -1;
        }
        written += w;
    }
    snd_pcm_drain(handle);
    snd_pcm_close(handle);
    return 0;
}

void Init() {
    bufferpos = 0;
    audioBuffer = malloc(BUFFER_SIZE);
    if (!audioBuffer) {
        fprintf(stderr, "Fehler: Kein Speicher fuer AudioBuffer\n");
        exit(1);
    }
    memset(stress, 0, sizeof(stress));
    memset(phonemeLength, 0, sizeof(phonemeLength));
    for (int i = 0; i < 256; ++i) phonemeindex[i] = 255;
}

int SAMMain() {
    Init();
    if (!TextToPhonemes((unsigned char*)input)) return 0;
    Render();
    return 1;
}

int main(int argc, char **argv) {
    if (argc <= 1) {
        fprintf(stderr, "Usage: %s \"text to speak\" [-o out.wav] [-p]\n", argv[0]);
        return 1;
    }
    int play = 0;
    const char *outFile = NULL;
    strncpy(input, argv[1], MAX_INPUT-1);
    for (int i = 0; input[i] != 0; i++) input[i] = toupper((int)input[i]);
    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "-p") == 0) play = 1;
        else if (strcmp(argv[i], "-o") == 0 && i+1 < argc) {
            outFile = argv[++i];
        }
    }
    if (!SAMMain()) {
        fprintf(stderr, "Fehler in SAMMain\n");
        free(audioBuffer);
        return 1;
    }
    int bytes = bufferpos;
    if (bytes <= 0) {
        fprintf(stderr, "Keine Audio-Daten erzeugt\n");
        free(audioBuffer);
        return 1;
    }
    if (outFile) {
        WriteWav(outFile, (unsigned char*)audioBuffer, bytes);
        printf("Output written to %s\n", outFile);
    }
    if (play) {
        if (PlayAlsa((unsigned char*)audioBuffer, bytes) == 0) {
            printf("Wiedergabe ueber ALSA erfolgreich\n");
        } else {
            fprintf(stderr, "Wiedergabe ueber ALSA fehlgeschlagen\n");
        }
    }
    free(audioBuffer);
    return 0;
}

