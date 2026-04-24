// Füge diese Includes am Anfang der Datei hinzu (nach den existing includes)
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include <time.h>
#define MINIH264_IMPLEMENTATION
#include "minih264e.h"



// Füge diese Funktionen am Ende der Datei hinzu, vor dem #endif //MINIH264_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * MP4 Recording Context Structure
 */
typedef struct MP4Recorder {
    int video_fd;
    int output_fd;
    H264E_persist_t* encoder;
    H264E_scratch_t* scratch;
    H264E_create_param_t enc_params;
    H264E_run_param_t run_params;
    unsigned int width;
    unsigned int height;
    unsigned int frame_count;
} MP4Recorder;

/**
 * Initialize video device for capture
 */
static int init_video_device(const char* device, unsigned int width, unsigned int height) {
    int fd = open(device, O_RDWR);
    if (fd == -1) {
        perror("Failed to open video device");
        return -1;
    }

    struct v4l2_format fmt = {0};
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = width;
    fmt.fmt.pix.height = height;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUV420;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;

    if (ioctl(fd, VIDIOC_S_FMT, &fmt) == -1) {
        perror("Failed to set video format");
        close(fd);
        return -1;
    }

    // Request buffers
    struct v4l2_requestbuffers req = {0};
    req.count = 4;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if (ioctl(fd, VIDIOC_REQBUFS, &req) == -1) {
        perror("Failed to request buffers");
        close(fd);
        return -1;
    }

    return fd;
}

/**
 * Write MP4 header (simplified)
 */
static void write_mp4_header(int fd, unsigned int width, unsigned int height) {
    // Simplified MP4 header - in production you'd want a proper MP4 muxer
    const unsigned char header[] = {
        // Placeholder for MP4 header - this is a minimal implementation
        // A real implementation would use a proper MP4 muxing library
        0x00, 0x00, 0x00, 0x18, 0x66, 0x74, 0x79, 0x70,  // ftyp
        0x6D, 0x70, 0x34, 0x32, 0x00, 0x00, 0x00, 0x00,
        0x6D, 0x70, 0x34, 0x32, 0x6D, 0x70, 0x34, 0x31
    };
    write(fd, header, sizeof(header));
}

/**
 * Write H.264 NAL unit to MP4 file with proper framing
 */
static void write_nal_unit(int fd, const unsigned char* data, int size) {
    // Write size in big endian
    unsigned char size_header[4];
    size_header[0] = (size >> 24) & 0xFF;
    size_header[1] = (size >> 16) & 0xFF;
    size_header[2] = (size >> 8) & 0xFF;
    size_header[3] = size & 0xFF;
    
    write(fd, size_header, 4);
    write(fd, data, size);
}

/**
 * Initialize MP4 recorder
 */
MP4Recorder* mp4_recorder_init(const char* video_device, const char* output_file, 
                              unsigned int width, unsigned int height, int fps, int bitrate) {
    MP4Recorder* recorder = malloc(sizeof(MP4Recorder));
    if (!recorder) return NULL;

    memset(recorder, 0, sizeof(MP4Recorder));
    recorder->width = width;
    recorder->height = height;

    // Initialize video device
    recorder->video_fd = init_video_device(video_device, width, height);
    if (recorder->video_fd == -1) {
        free(recorder);
        return NULL;
    }

    // Create output file
    recorder->output_fd = open(output_file, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (recorder->output_fd == -1) {
        perror("Failed to create output file");
        close(recorder->video_fd);
        free(recorder);
        return NULL;
    }

    // Write initial MP4 header
    write_mp4_header(recorder->output_fd, width, height);

    // Initialize encoder parameters
    memset(&recorder->enc_params, 0, sizeof(H264E_create_param_t));
    recorder->enc_params.width = width;
    recorder->enc_params.height = height;
    recorder->enc_params.gop = fps * 2; // 2-second GOP
    recorder->enc_params.vbv_size_bytes = bitrate / 8;
    recorder->enc_params.fine_rate_control_flag = 1;
    recorder->enc_params.const_input_flag = 1;

    // Calculate memory requirements
    int sizeof_persist, sizeof_scratch;
    if (H264E_sizeof(&recorder->enc_params, &sizeof_persist, &sizeof_scratch) != H264E_STATUS_SUCCESS) {
        fprintf(stderr, "Failed to get encoder size requirements\n");
        goto error;
    }

    // Allocate encoder memory
    recorder->encoder = malloc(sizeof_persist);
    recorder->scratch = malloc(sizeof_scratch);
    if (!recorder->encoder || !recorder->scratch) {
        fprintf(stderr, "Failed to allocate encoder memory\n");
        goto error;
    }

    // Initialize encoder
    if (H264E_init(recorder->encoder, &recorder->enc_params) != H264E_STATUS_SUCCESS) {
        fprintf(stderr, "Failed to initialize encoder\n");
        goto error;
    }

    // Initialize run parameters
    memset(&recorder->run_params, 0, sizeof(H264E_run_param_t));
    recorder->run_params.desired_frame_bytes = bitrate / 8 / fps;
    recorder->run_params.qp_min = 20;
    recorder->run_params.qp_max = 40;
    recorder->run_params.encode_speed = H264E_SPEED_BALANCED;

    return recorder;

error:
    if (recorder->encoder) free(recorder->encoder);
    if (recorder->scratch) free(recorder->scratch);
    if (recorder->output_fd != -1) close(recorder->output_fd);
    if (recorder->video_fd != -1) close(recorder->video_fd);
    free(recorder);
    return NULL;
}

/**
 * Capture and encode one frame
 */
int mp4_recorder_capture_frame(MP4Recorder* recorder) {
    if (!recorder) return -1;

    // Allocate buffer for YUV data
    size_t yuv_size = recorder->width * recorder->height * 3 / 2;
    unsigned char* yuv_data = malloc(yuv_size);
    if (!yuv_data) return -1;

    // Read frame from video device (simplified - you'd use proper V4L2 streaming)
    struct v4l2_buffer buf = {0};
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    
    if (ioctl(recorder->video_fd, VIDIOC_DQBUF, &buf) == -1) {
        perror("Failed to dequeue buffer");
        free(yuv_data);
        return -1;
    }

    // Copy data (simplified)
    void* device_buffer = mmap(NULL, buf.length, PROT_READ, MAP_SHARED, recorder->video_fd, buf.m.offset);
    if (device_buffer == MAP_FAILED) {
        perror("Failed to mmap buffer");
        free(yuv_data);
        return -1;
    }

    memcpy(yuv_data, device_buffer, yuv_size);
    munmap(device_buffer, buf.length);

    // Requeue buffer
    if (ioctl(recorder->video_fd, VIDIOC_QBUF, &buf) == -1) {
        perror("Failed to queue buffer");
        free(yuv_data);
        return -1;
    }

    // Prepare frame structure for encoder
    H264E_io_yuv_t frame = {0};
    frame.yuv[0] = yuv_data;  // Y plane
    frame.yuv[1] = yuv_data + recorder->width * recorder->height;  // U plane
    frame.yuv[2] = yuv_data + recorder->width * recorder->height * 5 / 4;  // V plane
    frame.stride[0] = recorder->width;
    frame.stride[1] = recorder->width / 2;
    frame.stride[2] = recorder->width / 2;

    // Encode frame
    unsigned char* coded_data;
    int coded_size;
    if (H264E_encode(recorder->encoder, recorder->scratch, &recorder->run_params, 
                     &frame, &coded_data, &coded_size) == H264E_STATUS_SUCCESS) {
        // Write encoded frame to file
        write_nal_unit(recorder->output_fd, coded_data, coded_size);
        recorder->frame_count++;
    } else {
        fprintf(stderr, "Frame encoding failed\n");
        free(yuv_data);
        return -1;
    }

    free(yuv_data);
    return 0;
}

/**
 * Close recorder and finalize MP4 file
 */
void mp4_recorder_close(MP4Recorder* recorder) {
    if (!recorder) return;

    // Write MP4 footer (simplified)
    if (recorder->output_fd != -1) {
        // In a real implementation, you'd write proper MP4 moov atom here
        close(recorder->output_fd);
    }

    if (recorder->video_fd != -1) {
        close(recorder->video_fd);
    }

    if (recorder->encoder) {
        free(recorder->encoder);
    }

    if (recorder->scratch) {
        free(recorder->scratch);
    }

    free(recorder);
}

/**
 * Example usage function
 */
void record_mp4_from_video0(const char* output_filename, int duration_seconds) {
    printf("Starting MP4 recording from /dev/video0 to %s for %d seconds\n", 
           output_filename, duration_seconds);

    MP4Recorder* recorder = mp4_recorder_init("/dev/video0", output_filename, 
                                             640, 480, 10, 500000);
    if (!recorder) {
        fprintf(stderr, "Failed to initialize MP4 recorder\n");
        return;
    }

    time_t start_time = time(NULL);
    while (time(NULL) - start_time < duration_seconds) {
        if (mp4_recorder_capture_frame(recorder) != 0) {
            fprintf(stderr, "Frame capture failed\n");
            break;
        }
        usleep(33333); // ~30 FPS
    }

    printf("Recorded %d frames\n", recorder->frame_count);
    mp4_recorder_close(recorder);
    printf("Recording completed\n");
}

// Beispiel-Programm
int main() {
    // 10 Sekunden Video aufnehmen
    record_mp4_from_video0("output.mp4", 10);
    return 0;
}

#ifdef __cplusplus
}
#endif

