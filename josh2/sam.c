#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#ifdef USESDL
#include <SDL.h>
#include <SDL_audio.h>
#endif

int debug = 0;
char input[256];
unsigned char speed = 72;
unsigned char pitch = 64;
unsigned char mouth = 128;
unsigned char throat = 128;
int singmode = 0;
unsigned char A, X, Y;
unsigned char mem39, mem44, mem47, mem49, mem50, mem51, mem53, mem56, mem59 = 0;
unsigned char stress[256];
unsigned char phonemeLength[256];
unsigned char phonemeindex[256];
unsigned char phonemeIndexOutput[60];
unsigned char stressOutput[60];
unsigned char phonemeLengthOutput[60];
unsigned char pitches[256];
unsigned char frequency1[256];
unsigned char frequency2[256];
unsigned char frequency3[256];
unsigned char amplitude1[256];
unsigned char amplitude2[256];
unsigned char amplitude3[256];
unsigned char sampledConsonantFlag[256];
int bufferpos = 0;
char *buffer = NULL;

unsigned char signInputTable1[] = " .EH4L  AAYYIYIHOO  UUER  R LW Y M N NX B D G GXCH J S SH Z ZH F TH V DH T K P H ";
unsigned char signInputTable2[] = " .H 4L  AAYYIYIHOO  UUER  R LW Y M N NX B D G GXCH J S SH Z ZH F TH V DH T K P H ";

const unsigned char tab36376[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 130, 0, 0, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 192, 168, 176, 172, 192, 160, 184, 160, 192, 188, 160, 172, 168, 172, 192, 160, 160, 172, 180, 164, 192, 168, 168, 176, 192, 188, 0, 0, 0, 2, 0, 32, 32, 155, 32, 192, 185, 32, 205, 163, 76, 138, 142 };
const unsigned char rules[] = { ']', 'A' | 0x80, ' ', '(', 'A', '.', ')', '=', 'E', 'H', '4', 'Y', '.', ' ' | 0x80, '(', 'A', ')', ' ', '=', 'A', 'H' | 0x80, ' ', '(', 'A', 'R', 'E', ')', ' ', '=', 'A', 'A', 'R' | 0x80, ' ', '(', 'A', 'R', ')', 'O', '=', 'A', 'X', 'R' | 0x80, '(', 'A', 'R', ')', '#', '=', 'E', 'H', '4', 'R' | 0x80, ' ', '^', '(', 'A', 'S', ')', '#', '=', 'E', 'Y', '4', 'S' | 0x80, '(', 'A', ')', 'W', 'A', '=', 'A', 'X' | 0x80, '(', 'A', 'W', ')', '=', 'A', 'O', '5' | 0x80, ' ', ':', '(', 'A', 'N', 'Y', ')', '=', 'E', 'H', '4', 'N', 'I', 'Y' | 0x80, '(', 'A', ')', '^', '+', '#', '=', 'E', 'Y', '5' | 0x80, '#', ':', '(', 'A', 'L', 'L', 'Y', ')', '=', 'U', 'L', 'I', 'Y' | 0x80, ' ', '(', 'A', 'L', ')', '#', '=', 'U', 'L' | 0x80, '(', 'A', 'G', 'A', 'I', 'N', ')', '=', 'A', 'X', 'G', 'E', 'H', '4', 'N' | 0x80, '#', ':', '(', 'A', 'G', ')', 'E', '=', 'I', 'H', 'J' | 0x80, '(', 'A', ')', '^', '%', '=', 'E', 'Y' | 0x80, '(', 'A', ')', '^', '+', ':', '#', '=', 'A', 'E' | 0x80, ' ', ':', '(', 'A', ')', '^', '+', ' ', '=', 'E', 'Y', '4' | 0x80, ' ', '(', 'A', 'R', 'R', ')', '=', 'A', 'X', 'R' | 0x80, '(', 'A', 'R', 'R', ')', '=', 'A', 'E', '4', 'R' | 0x80, ' ', '^', '(', 'A', 'R', ')', ' ', '=', 'A', 'A', '5', 'R' | 0x80, '(', 'A', 'R', ')', '=', 'A', 'A', '5', 'R' | 0x80, '(', 'A', 'I', 'R', ')', '=', 'E', 'H', '4', 'R' | 0x80, '(', 'A', 'I', ')', '=', 'E', 'Y', '4' | 0x80, '(', 'A', 'Y', ')', '=', 'E', 'Y', '5' | 0x80, '(', 'A', 'U', ')', '=', 'A', 'O', '4' | 0x80, '#', ':', '(', 'A', 'L', ')', ' ', '=', 'U', 'L' | 0x80, '#', ':', '(', 'A', 'L', 'S', ')', ' ', '=', 'U', 'L', 'Z' | 0x80, '(', 'A', 'L', 'K', ')', '=', 'A', 'O', '4', 'K' | 0x80, '(', 'A', 'L', ')', '^', '=', 'A', 'O', 'L' | 0x80, ' ', ':', '(', 'A', 'B', 'L', 'E', ')', '=', 'E', 'Y', '4', 'B', 'U', 'L' | 0x80, '(', 'A', 'B', 'L', 'E', ')', '=', 'A', 'X', 'B', 'U', 'L' | 0x80, '(', 'A', ')', 'V', 'O', '=', 'E', 'Y', '4' | 0x80, '(', 'A', 'N', 'G', ')', '+', '=', 'E', 'Y', '4', 'N', 'J' | 0x80, '(', 'A', 'T', 'A', 'R', 'I', ')', '=', 'A', 'H', 'T', 'A', 'A', '4', 'R', 'I', 'Y' | 0x80, '(', 'A', ')', 'T', 'O', 'M', '=', 'A', 'E' | 0x80, '(', 'A', ')', 'T', 'T', 'I', '=', 'A', 'E' | 0x80, ' ', '(', 'A', 'T', ')', ' ', '=', 'A', 'E', 'T' | 0x80, ' ', '(', 'A', ')', 'T', '=', 'A', 'H' | 0x80, '(', 'A', ')', '=', 'A', 'E' | 0x80 };
const unsigned char tab48426[5] = { 0x18, 0x1A, 0x17, 0x17, 0x17 };
const unsigned char amplitudeRescale[] = { 0, 1, 2, 2, 2, 3, 3, 4, 4, 5, 6, 8, 9, 0xB, 0xD, 0xF, 0 };
const unsigned char blendRank[] = { 0, 0x1F, 0x1F, 0x1F, 0x1F, 2, 2, 2, 2, 2, 2, 2, 2, 2, 5, 5, 2, 0xA, 2, 8, 5, 5, 0xB, 0xA, 9, 8, 8, 0xA0, 8, 8, 0x17, 0x1F, 0x12, 0x12, 0x12, 0x12, 0x1E, 0x1E, 0x14, 0x14, 0x14, 0x14, 0x17, 0x17, 0x1A, 0x1A, 0x1D, 0x1D, 2, 2, 2, 2, 2, 2, 0x1A, 0x1D, 0x1B, 0x1A, 0x1D, 0x1B, 0x1A, 0x1D, 0x1B, 0x1A, 0x1D, 0x1B, 0x17, 0x1D, 0x17, 0x17, 0x1D, 0x17, 0x17, 0x1D, 0x17, 0x17, 0x1D, 0x17, 0x17, 0x17 };
const unsigned char outBlendLength[] = { 0, 2, 2, 2, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 3, 2, 4, 4, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 0, 1, 0, 1, 0, 5, 5, 5, 5, 5, 4, 4, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 2, 2, 0, 1, 3, 0, 2, 3, 0, 2, 0xA0, 0xA0 };
const unsigned char inBlendLength[] = { 0, 2, 2, 2, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 4, 4, 3, 3, 3, 3, 3, 1, 2, 3, 2, 1, 3, 3, 3, 3, 1, 1, 3, 3, 3, 2, 2, 3, 2, 3, 0, 0, 5, 5, 5, 5, 4, 4, 2, 0, 2, 2, 0, 3, 2, 0, 4, 2, 0, 3, 2, 0, 2, 2, 0, 2, 3, 0, 3, 3, 0, 3, 0xB0, 0xA0 };

void PrintPhonemes(unsigned char *phonemeindex, unsigned char *phonemeLength, unsigned char *stress) {
    int i = 0;
    printf("===========================================\nInternal Phoneme presentation:\n\n idx    phoneme  length  stress\n------------------------------\n");
    while ((phonemeindex[i] != 255) && (i < 255)) {
        if (phonemeindex[i] < 81) {
            printf(" %3i      %c%c      %3i       %i\n", phonemeindex[i], signInputTable1[phonemeindex[i]], signInputTable2[phonemeindex[i]], phonemeLength[i], stress[i]);
        } else {
            printf(" %3i      ??      %3i       %i\n", phonemeindex[i], phonemeLength[i], stress[i]);
        }
        i++;
    }
    printf("===========================================\n\n");
}

unsigned char trans(unsigned char mem39212, unsigned char mem39213) {
    unsigned char carry;
    int temp;
    unsigned char mem39215 = 0;
    for(int i=8; i>0; i--) {
        carry = mem39212 & 1;
        mem39212 >>= 1;
        if (carry != 0) {
            temp = (int)mem39215 + (int)mem39213;
            mem39215 = (unsigned char)temp;
        }
        mem39215 >>= 1;
    }
    return mem39215;
}

static unsigned char inputtemp[256];
void Code37055(unsigned char mem59) { X = mem59; X--; A = inputtemp[X]; Y = A; A = tab36376[Y]; }
void Code37066(unsigned char mem58) { X = mem58; X++; A = inputtemp[X]; Y = A; A = tab36376[Y]; }

int TextToPhonemes(unsigned char *input) {
    inputtemp[0] = 32;
    X = 1; Y = 0;
    do {
        A = input[Y] & 127;
        if (A >= 112) A = A & 95;
        else if (A >= 96) A = A & 79;
        inputtemp[X] = A;
        X++; Y++;
    } while (Y != 255);
    inputtemp[255] = 27;
    return 1;
}

int timetable[5][5] = { {162, 167, 167, 127, 128}, {226, 60, 60, 0, 0}, {225, 60, 59, 0, 0}, {200, 0, 0, 54, 55}, {199, 0, 0, 54, 54} };
static unsigned oldtimetableindex = 0;
void Output8BitAry(int index, unsigned char ary[5]) {
    int k;
    bufferpos += timetable[oldtimetableindex][index];
    oldtimetableindex = index;
    if (buffer) for (k = 0; k < 5; k++) buffer[bufferpos / 50 + k] = ary[k];
}

void Render() {}
void SetMouthThroat(unsigned char mouth, unsigned char throat) {}

void Init() {
    int i;
    bufferpos = 0;
    buffer = malloc(22050 * 10);
    for (i = 0; i < 256; i++) { stress[i] = 0; phonemeLength[i] = 0; }
    for (i = 0; i < 60; i++) { phonemeIndexOutput[i] = 0; stressOutput[i] = 0; phonemeLengthOutput[i] = 0; }
    phonemeindex[255] = 255;
}

int SAMMain() {
    Init();
    if (!TextToPhonemes((unsigned char *)input)) return 0;
    Render();
    return 1;
}

void WriteWav(char* filename, char* buffer, int bufferlength) {
    FILE *file = fopen(filename, "wb");
    if (file == NULL) return;
    fwrite("RIFF", 4, 1, file);
    unsigned int filesize = bufferlength + 36;
    fwrite(&filesize, 4, 1, file);
    fwrite("WAVEfmt ", 8, 1, file);
    unsigned int fmtlength = 16;
    fwrite(&fmtlength, 4, 1, file);
    unsigned short int format = 1, channels = 1;
    fwrite(&format, 2, 1, file);
    fwrite(&channels, 2, 1, file);
    unsigned int samplerate = 22050;
    fwrite(&samplerate, 4, 1, file);
    fwrite(&samplerate, 4, 1, file);
    unsigned short int blockalign = 1, bitspersample = 8;
    fwrite(&blockalign, 2, 1, file);
    fwrite(&bitspersample, 2, 1, file);
    fwrite("data", 4, 1, file);
    fwrite(&bufferlength, 4, 1, file);
    fwrite(buffer, bufferlength, 1, file);
    fclose(file);
}

int main(int argc, char **argv) {
    int i;
    if (argc <= 1) return 1;
    for (i = 1; i < argc; i++) {
        if (argv[i][0] != '-') strncpy(input, argv[i], 255);
    }
    for (i = 0; input[i] != 0; i++) input[i] = toupper((int)input[i]);
    if (SAMMain()) {
        WriteWav("out.wav", buffer, bufferpos / 50);
        printf("Output written to out.wav\n");
    }
    free(buffer);
    return 0;
}
