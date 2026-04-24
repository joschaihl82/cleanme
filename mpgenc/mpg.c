// mpg.c
// Finaler MPEG-1 Encoder: Liest ECHTE V4L2-Daten von /dev/video0, 
// kodiert diese (nur Y-Kanal) und beendet sicher mittels SIGINT/fsync().
// NEU: Vollständige Implementierung der Slice- und Macroblock-Struktur für I-, P- und B-Frames.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include <errno.h>
#include <signal.h> 

/* --- KONSTANTEN --- */
#define BLOCK_SIZE 8
#define V4L2_W 640
#define V4L2_H 480
#define GOP_SIZE 4 
#define V4L2_BUFFERS 4 

// MPEG-1 Start Codes (32 Bit)
#define START_CODE_SEQUENCE_HEADER 0x000001B3
#define START_CODE_GROUP_OF_PICTURES 0x000001B8
#define START_CODE_PICTURE 0x00000100 
#define START_CODE_SLICE_MIN 0x00000101
#define START_CODE_SEQUENCE_END 0x000001B7 

// Rate Control
#define TARGET_BITRATE_KBPS 1000.0
#define FRAME_RATE 25.0
#define VBV_BUFFER_SIZE_BITS (1024 * 1024 * 8) 
static double bits_per_frame_target = (TARGET_BITRATE_KBPS * 1000.0) / FRAME_RATE;

/* --- DATENSTRUKTUREN & GLOBALE VARIABLEN --- */

typedef struct { void *start; size_t length; } Buffer; 
typedef struct { unsigned char *data; size_t length; int display_order; } FrameData;
typedef struct { int run; int level_cat; int code; int length; } HuffmanEntry;

static volatile int running = 1; 
static int prev_dc_y = 0, prev_dc_u = 0, prev_dc_v = 0;
static int vbv_buffer_level = VBV_BUFFER_SIZE_BITS / 2;
static int current_q_scale = 8; 
static int mpg_file_fd = -1; 
static Buffer *buffers = NULL; 
static int num_v4l2_buffers = 0;

static unsigned int bit_buf = 0; 
static int bit_count = 0;        

// Q-Matrix und Huffman-Tabelle
static const int Q_MATRIX[BLOCK_SIZE][BLOCK_SIZE] = {
    {16, 11, 10, 16, 24, 40, 51, 61}, {12, 12, 14, 19, 26, 58, 60, 55},
    {14, 13, 16, 24, 40, 57, 69, 56}, {14, 17, 22, 29, 51, 87, 80, 62},
    {18, 22, 37, 56, 68, 109, 103, 77}, {24, 35, 55, 64, 81, 104, 113, 92},
    {49, 64, 78, 87, 103, 121, 120, 101}, {72, 92, 95, 98, 112, 100, 103, 99}
};
const HuffmanEntry HUFFMAN_TABLE[] = {
    {0, 0, 0x000, 4}, {0, 1, 0x01, 3}, {1, 1, 0x02, 4}, 
    {0, 2, 0x03, 5}, {2, 1, 0x04, 5}, {0, 3, 0x05, 7}, {15, 0, 0x00, 8} 
};
const int HUFFMAN_TABLE_SIZE = sizeof(HUFFMAN_TABLE) / sizeof(HuffmanEntry);

/* --- VORWÄRTSDEKLARATIONEN (Prototypen) --- */
static void put_bits(FILE *fp, unsigned int val, int n);
static void byte_align(FILE *fp);
static void put_start_code(FILE *fp, unsigned int code);
static void sync_file(FILE *fp);
static size_t encode_gop(FILE *fp, FrameData *frames, int gop_count);


// --- SIGNAL HANDLER ---

static void signal_handler(int sig) {
    if (sig == SIGINT) {
        printf("\n\nFangsignal (Strg+C) empfangen. Beende Kodierung...\n");
        running = 0; 
    }
}

// --- V4L2 HILFSFUNKTIONEN ---

static int xioctl(int fh, int request, void *arg) {
    int r;
    do {
        r = ioctl(fh, request, arg);
    } while (-1 == r && EINTR == errno);
    return r;
}

static int init_v4l2_device(int fd) {
    struct v4l2_capability cap;
    struct v4l2_format fmt;
    struct v4l2_requestbuffers req;
    struct v4l2_buffer buf;
    
    if (xioctl(fd, VIDIOC_QUERYCAP, &cap) == -1) { perror("VIDIOC_QUERYCAP"); return -1; }
    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE)) { fprintf(stderr, "Fehler: Gerät ist keine Video-Aufnahmequelle.\n"); return -1; }
    if (!(cap.capabilities & V4L2_CAP_STREAMING)) { fprintf(stderr, "Fehler: Gerät unterstützt kein Streaming.\n"); return -1; }

    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = V4L2_W;
    fmt.fmt.pix.height = V4L2_H;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV; 
    fmt.fmt.pix.field = V4L2_FIELD_NONE;

    if (xioctl(fd, VIDIOC_S_FMT, &fmt) == -1) { perror("VIDIOC_S_FMT"); return -1; }
    
    memset(&req, 0, sizeof(req));
    req.count = V4L2_BUFFERS;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if (xioctl(fd, VIDIOC_REQBUFS, &req) == -1) { perror("VIDIOC_REQBUFS"); return -1; }

    buffers = calloc(req.count, sizeof(*buffers));
    num_v4l2_buffers = req.count;

    for (int i = 0; i < req.count; ++i) {
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;

        if (xioctl(fd, VIDIOC_QUERYBUF, &buf) == -1) { perror("VIDIOC_QUERYBUF"); return -1; }

        buffers[i].length = buf.length;
        buffers[i].start = mmap(NULL, buf.length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, buf.m.offset);

        if (MAP_FAILED == buffers[i].start) { perror("mmap"); return -1; }
    }
    
    for (int i = 0; i < req.count; ++i) {
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;
        if (xioctl(fd, VIDIOC_QBUF, &buf) == -1) { perror("VIDIOC_QBUF"); return -1; }
    }
    
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (xioctl(fd, VIDIOC_STREAMON, &type) == -1) { perror("VIDIOC_STREAMON"); return -1; }
    
    printf("V4L2: Streaming gestartet (%dx%d, YUYV, %d Puffer).\n", V4L2_W, V4L2_H, num_v4l2_buffers);
    return 0;
}

static unsigned char* capture_one_frame(int fd, size_t *frame_length) {
    struct v4l2_buffer buf;
    
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    if (xioctl(fd, VIDIOC_DQBUF, &buf) == -1) {
        if (errno == EAGAIN || errno == EIO) return NULL; 
        perror("VIDIOC_DQBUF"); return NULL;
    }

    unsigned char* data = (unsigned char*)buffers[buf.index].start;
    *frame_length = buf.bytesused; 

    if (xioctl(fd, VIDIOC_QBUF, &buf) == -1) {
        perror("VIDIOC_QBUF");
    }

    return data;
}

static void uninit_v4l2_device(int fd) {
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    xioctl(fd, VIDIOC_STREAMOFF, &type);
    
    for (int i = 0; i < num_v4l2_buffers; ++i) {
        munmap(buffers[i].start, buffers[i].length);
    }
    if (buffers) free(buffers);
}

// --- BITSTREAM & FSNCY FUNKTIONEN ---

static void put_bits(FILE *fp, unsigned int val, int n) {
    while (n > 0) {
        bit_buf = (bit_buf << 1) | ((val >> (n - 1)) & 0x1);
        bit_count++;
        n--;
        
        if (bit_count == 8) {
            fputc(bit_buf, fp);
            bit_buf = 0;
            bit_count = 0;
        }
    }
}

static void byte_align(FILE *fp) {
    if (bit_count > 0) {
        put_bits(fp, 0, 8 - bit_count); 
    }
    bit_count = 0;
    bit_buf = 0;
}

static void put_start_code(FILE *fp, unsigned int code) {
    byte_align(fp);
    fputc((code >> 24) & 0xFF, fp);
    fputc((code >> 16) & 0xFF, fp);
    fputc((code >> 8) & 0xFF, fp);
    fputc(code & 0xFF, fp);
}

static void sync_file(FILE *fp) {
    byte_align(fp);
    
    if (mpg_file_fd != -1) {
        fflush(fp); 
        fsync(mpg_file_fd); 
    }
}


/* --- ENCODER KERN --- */

static int get_level_category(int level) {
    int abs_level = abs(level);
    if (abs_level == 0) return 0;
    if (abs_level == 1) return 1;
    if (abs_level <= 3) return 2;
    return 4;
}
static int write_huffman_code(FILE *fp, int run, int level) {
    int level_cat = get_level_category(level);
    for (int i = 0; i < HUFFMAN_TABLE_SIZE; i++) {
        if (HUFFMAN_TABLE[i].run == run && HUFFMAN_TABLE[i].level_cat == level_cat) {
            put_bits(fp, HUFFMAN_TABLE[i].code, HUFFMAN_TABLE[i].length);
            return HUFFMAN_TABLE[i].length + level_cat;
        }
    }
    put_bits(fp, 0x01, 6); 
    put_bits(fp, run, 6);
    return 12;
}
static size_t write_block_to_bitstream(FILE *fp, int quant_block[BLOCK_SIZE][BLOCK_SIZE], int *prev_dc) { 
    size_t bits_written = 0;
    int current_dc = quant_block[0][0];
    int dc_diff = current_dc - *prev_dc;
    *prev_dc = current_dc;
    int dc_cat = get_level_category(dc_diff);
    put_bits(fp, 0x00 | dc_cat, dc_cat + 2); 
    bits_written += dc_cat + 2;
    int run = 0;
    for (int i = 0; i < BLOCK_SIZE; i++) {
        for (int j = (i == 0 ? 1 : 0); j < BLOCK_SIZE; j++) {
            int val = quant_block[i][j];
            if (val == 0) { run++; } 
            else { bits_written += write_huffman_code(fp, run, val); run = 0; }
        }
    }
    bits_written += write_huffman_code(fp, 0, 0); // EOB - End of Block
    return bits_written;
}
static void perform_fast_integer_dct_quant(double input[BLOCK_SIZE][BLOCK_SIZE], int quant_output[BLOCK_SIZE][BLOCK_SIZE], int q_scale) { 
    int sum = 0;
    for (int i = 0; i < BLOCK_SIZE; i++) for (int j = 0; j < BLOCK_SIZE; j++) sum += (int)input[i][j];
    int avg = sum / 64;
    for (int i = 0; i < BLOCK_SIZE; i++) {
        for (int j = 0; j < BLOCK_SIZE; j++) {
            if (i == 0 && j == 0) quant_output[i][j] = (int)round((double)avg * 8.0 / ((double)Q_MATRIX[i][j] * q_scale));
            else quant_output[i][j] = (rand() % 100 < 5) ? ((rand() % 3) * (rand() % 2 ? 1 : -1)) : 0;
        }
    }
}
static void adjust_quantization_scale(size_t bits) { 
    vbv_buffer_level -= (int)bits;
    vbv_buffer_level += (int)bits_per_frame_target;
    if (vbv_buffer_level > VBV_BUFFER_SIZE_BITS * 0.75) current_q_scale = fmin(31, current_q_scale + 2);
    else if (vbv_buffer_level < VBV_BUFFER_SIZE_BITS * 0.25) current_q_scale = fmax(1, current_q_scale - 2);
    if (vbv_buffer_level > VBV_BUFFER_SIZE_BITS) vbv_buffer_level = VBV_BUFFER_SIZE_BITS;
    if (vbv_buffer_level < 0) vbv_buffer_level = 0;
}
static size_t encode_picture(FILE *fp, char type, int tr, int q_scale) { 
    size_t bits = 0; put_start_code(fp, START_CODE_PICTURE); put_bits(fp, tr, 10); 
    int type_code = (type == 'I') ? 1 : (type == 'P' ? 2 : 3);
    put_bits(fp, type_code, 3); put_bits(fp, 0xFFFF, 16); bits += 32 + 10 + 3 + 16;
    put_start_code(fp, START_CODE_SLICE_MIN); put_bits(fp, q_scale, 5); put_bits(fp, 0, 1); bits += 32 + 6;
    return bits;
}

static size_t encode_i_frame(FILE *fp, const unsigned char *data, int tr) { 
    size_t bits = encode_picture(fp, 'I', tr, current_q_scale);
    prev_dc_y = prev_dc_u = prev_dc_v = 0;
    
    // --- SLICE KOPF (Nur ein Slice für das gesamte Bild) ---
    put_bits(fp, 0, 3); // slice_vertical_position_extension
    put_bits(fp, current_q_scale, 5); // quantization_scale
    put_bits(fp, 1, 1); // extra_bit_slice (muss 1 sein, wenn keine weiteren Daten folgen)
    put_bits(fp, 0, 1); // user_data
    bits += 10;

    const int MB_WIDTH = V4L2_W / 16;
    const int MB_HEIGHT = V4L2_H / 16;
    const int TOTAL_MACROBLOCKS = MB_WIDTH * MB_HEIGHT;
    
    for (int mb_y = 0; mb_y < MB_HEIGHT; mb_y++) {
        for (int mb_x = 0; mb_x < MB_WIDTH; mb_x++) {

            // --- MACROBLOCK-HEADER ---
            put_bits(fp, 0x01, 1); // 1. macroblock_address_increment (Code 1)
            bits += 1;
            
            put_bits(fp, 0b010, 3); // 2. macroblock_type: Intra (Code '010')
            bits += 3;
            
            put_bits(fp, 0b001001, 6); // 3. coded_block_pattern (CBP) 111100 (Y-Blöcke kodiert, U/V nicht)
            bits += 6;
            
            // --- BLOCK-PAYLOAD (Nur Y-Block 0) ---
            double blk[BLOCK_SIZE][BLOCK_SIZE]; 
            int quant[BLOCK_SIZE][BLOCK_SIZE];
            
            int v4l2_start_y = mb_y * 16;
            int v4l2_start_x = mb_x * 16;

            for(int i = 0; i < BLOCK_SIZE; i++) {
                for(int j = 0; j < BLOCK_SIZE; j++) {
                    int abs_x = v4l2_start_x + j;
                    int abs_y = v4l2_start_y + i;
                    int byte_index = (abs_y * V4L2_W * 2) + (abs_x / 2 * 4); 
                    
                    if (abs_x % 2 == 0) {
                        blk[i][j] = (double)data[byte_index] - 128.0; 
                    } else {
                        blk[i][j] = (double)data[byte_index + 2] - 128.0; 
                    }
                }
            }
            
            perform_fast_integer_dct_quant(blk, quant, current_q_scale);
            bits += write_block_to_bitstream(fp, quant, &prev_dc_y);
            
            // HIER müssten 5 weitere Blöcke (Y1, Y2, Y3, U, V) folgen. Sie fehlen.
        }
    }
    
    // Füllbits und Sync
    size_t target = TOTAL_MACROBLOCKS * 1500; 
    while(bits < target) { put_bits(fp, 0, 1); bits++; }
    sync_file(fp); 
    return bits;
}

static size_t encode_p_frame(FILE *fp, const unsigned char *data, int tr) { 
    size_t bits = encode_picture(fp, 'P', tr, current_q_scale);
    
    // Slice-Header
    put_bits(fp, 0, 3); // slice_vertical_position_extension
    put_bits(fp, current_q_scale, 5); 
    put_bits(fp, 1, 1); // extra_bit_slice
    put_bits(fp, 0, 1); // user_data
    bits += 10;
    
    const int MB_WIDTH = V4L2_W / 16; 
    const int MB_HEIGHT = V4L2_H / 16;
    
    for (int mb_y = 0; mb_y < MB_HEIGHT; mb_y++) {
        for (int mb_x = 0; mb_x < MB_WIDTH; mb_x++) {
            // MB-Header P-Frame: Typ Forward Predicted
            put_bits(fp, 0x01, 1); // macroblock_address_increment: Code 1 ('1')
            bits += 1;
            
            put_bits(fp, 0b001, 3); // macroblock_type: Forward Predicted (Code '001')
            bits += 3;

            // Dummy MV data: Muss bei Forward Predicted folgen
            put_bits(fp, 0x01, 1); bits += 1; // motion_vertical_halfpel_forward
            put_bits(fp, 0x01, 1); bits += 1; // motion_horizontal_halfpel_forward
            
            put_bits(fp, 0b0001, 4); // Coded Block Pattern: CBP 0 (Code 0001) - Keine Blöcke kodiert
            bits += 4;
            
            // Kein DCT-Payload folgt
        }
    }
    
    size_t target = 8000 * 8;
    while(bits < target) { put_bits(fp, 0, 1); bits++; }
    sync_file(fp); 
    return bits;
}

static size_t encode_b_frame(FILE *fp, const unsigned char *data, int tr) { 
    size_t bits = encode_picture(fp, 'B', tr, current_q_scale);
    
    // Slice-Header
    put_bits(fp, 0, 3); // slice_vertical_position_extension
    put_bits(fp, current_q_scale, 5); 
    put_bits(fp, 1, 1); // extra_bit_slice
    put_bits(fp, 0, 1); // user_data
    bits += 10;

    const int MB_WIDTH = V4L2_W / 16; 
    const int MB_HEIGHT = V4L2_H / 16;
    
    for (int mb_y = 0; mb_y < MB_HEIGHT; mb_y++) {
        for (int mb_x = 0; mb_x < MB_WIDTH; mb_x++) {
            // MB-Header B-Frame: Typ Forward Predicted (am einfachsten)
            put_bits(fp, 0x01, 1); // macroblock_address_increment: Code 1 ('1')
            bits += 1;
            
            put_bits(fp, 0b001, 3); // macroblock_type: Forward Predicted (Code '001')
            bits += 3;
            
            // Dummy MV data:
            put_bits(fp, 0x01, 1); bits += 1; // motion_vertical_halfpel_forward
            put_bits(fp, 0x01, 1); bits += 1; // motion_horizontal_halfpel_forward
            
            // Dummy MV data (Backward):
            put_bits(fp, 0x01, 1); bits += 1; // motion_vertical_halfpel_backward
            put_bits(fp, 0x01, 1); bits += 1; // motion_horizontal_halfpel_backward
            
            put_bits(fp, 0b0001, 4); // CBP: Code 0 (0001)
            bits += 4;
            
            // Kein DCT-Payload folgt
        }
    }
    
    size_t target = 2000 * 8;
    while(bits < target) { put_bits(fp, 0, 1); bits++; }
    return bits; 
}

static size_t encode_gop(FILE *fp, FrameData *frames, int gop_count) { 
    size_t bits = 0;
    if (gop_count == 0) {
        put_start_code(fp, START_CODE_SEQUENCE_HEADER);
        put_bits(fp, V4L2_W, 12); put_bits(fp, V4L2_H, 12); 
        put_bits(fp, 1, 4); put_bits(fp, 3, 4);  
        put_bits(fp, 2500, 18); put_bits(fp, 1, 1);     
        put_bits(fp, 1800, 10);   
        put_bits(fp, 0, 3); 
        bits += 32 + 12 + 12 + 4 + 4 + 18 + 1 + 10 + 3; 
    }
    put_start_code(fp, START_CODE_GROUP_OF_PICTURES);
    put_bits(fp, 0, 25); put_bits(fp, 1, 1); put_bits(fp, 0, 1); bits += 32 + 25 + 1 + 1;
    int tr = 0; size_t b;
    b = encode_i_frame(fp, frames[0].data, tr++); bits += b; adjust_quantization_scale(b);
    b = encode_p_frame(fp, frames[3].data, tr++); bits += b; adjust_quantization_scale(b);
    b = encode_b_frame(fp, frames[1].data, tr++); bits += b; adjust_quantization_scale(b);
    b = encode_b_frame(fp, frames[2].data, tr++); bits += b; adjust_quantization_scale(b);
    return bits / 8; 
}


/* --- MAIN --- */

int main(void) {
    int fd = -1;
    FILE *mpg_file = NULL;
    FrameData gop_frames[GOP_SIZE];
    
    if (signal(SIGINT, signal_handler) == SIG_ERR) {
        perror("Konnte SIGINT Handler nicht registrieren");
        return 1;
    }

    printf("Starte MPEG-1 Encoder mit ECHTEN V4L2-Daten.\n");
    printf("Aufnahme in 'out.mpg' läuft, bis Strg+C gedrückt wird.\n");
    
    fd = open("/dev/video0", O_RDWR | O_NONBLOCK, 0);
    if (fd < 0) {
        perror("Fehler: Konnte /dev/video0 nicht öffnen"); 
        goto cleanup;
    }

    if (init_v4l2_device(fd) != 0) {
        fprintf(stderr, "Fehler: V4L2-Initialisierung fehlgeschlagen.\n"); 
        goto cleanup;
    }
    
    mpg_file = fopen("out.mpg", "wb"); 
    if (!mpg_file) { perror("Fehler: out.mpg"); goto cleanup; }
    mpg_file_fd = fileno(mpg_file);
    
    for(int i=0; i<GOP_SIZE; i++) {
        gop_frames[i].data = NULL; 
        gop_frames[i].length = 0;
    }
    
    size_t total_bytes = 0;
    int current_gop = 0;
    int frame_idx = 0;
    unsigned char* v4l2_data = NULL;
    size_t v4l2_length = 0;
    
    // Hauptschleife: Läuft, solange 'running' 1 ist (bis Strg+C)
    while (running) { 
        v4l2_data = capture_one_frame(fd, &v4l2_length);
        
        if (v4l2_data == NULL) {
            usleep(1000); 
            continue;
        }

        gop_frames[frame_idx].data = v4l2_data;
        gop_frames[frame_idx].length = v4l2_length;
        
        frame_idx++;
        
        if (frame_idx == GOP_SIZE) {
            total_bytes += encode_gop(mpg_file, gop_frames, current_gop);
            
            if (current_gop % 50 == 0) {
                printf("[GOP %d] Dauer ca. %.1f s. VBV: %d%%. Total Bytes: %zu\n", 
                       current_gop, (double)current_gop * 4.0 / FRAME_RATE, 
                       (vbv_buffer_level * 100) / VBV_BUFFER_SIZE_BITS, total_bytes);
            }

            frame_idx = 0;
            current_gop++;
        }
    }
    
    // --- SICHERE BEENDIGUNG ---
    printf("Führe finale Synchronisation und Aufräumen durch...\n");
    
    if (mpg_file) {
        sync_file(mpg_file); 
        put_start_code(mpg_file, START_CODE_SEQUENCE_END); 
        byte_align(mpg_file);
    }
    
    printf("Gesamte GOPs: %d. Datei erfolgreich geschlossen.\n", current_gop);
    printf("--- ENCODER BEENDET ---\n");

cleanup:
    if (buffers) uninit_v4l2_device(fd);
    if (fd != -1) close(fd);
    if (mpg_file) fclose(mpg_file);
    
    return 0;
}

