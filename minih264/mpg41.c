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
    
    // V4L2 buffer management
    struct v4l2_buffer* buffers;
    void** buffer_start;
    unsigned int n_buffers;
} MP4Recorder;

/**
 * Initialize video device for capture with proper V4L2 setup
 */
static int init_video_device(MP4Recorder* recorder, const char* device, unsigned int width, unsigned int height) {
    // Open video device
    int fd = open(device, O_RDWR);
    if (fd == -1) {
        fprintf(stderr, "Cannot open device %s: %s\n", device, strerror(errno));
        return -1;
    }

    // Check device capabilities
    struct v4l2_capability cap;
    if (ioctl(fd, VIDIOC_QUERYCAP, &cap) == -1) {
        fprintf(stderr, "Failed to query device capabilities: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
        fprintf(stderr, "Device does not support video capture\n");
        close(fd);
        return -1;
    }

    if (!(cap.capabilities & V4L2_CAP_STREAMING)) {
        fprintf(stderr, "Device does not support streaming\n");
        close(fd);
        return -1;
    }

    // Set video format
    struct v4l2_format fmt = {0};
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = width;
    fmt.fmt.pix.height = height;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV; // Common format, we'll convert to YUV420
    fmt.fmt.pix.field = V4L2_FIELD_NONE;

    if (ioctl(fd, VIDIOC_S_FMT, &fmt) == -1) {
        fprintf(stderr, "Failed to set video format: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    // Verify the format was set correctly
    if (ioctl(fd, VIDIOC_G_FMT, &fmt) == -1) {
        fprintf(stderr, "Failed to get video format: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    printf("Set format: %dx%d, pixelformat: %.4s\n", 
           fmt.fmt.pix.width, fmt.fmt.pix.height,
           (char*)&fmt.fmt.pix.pixelformat);

    // Request buffers
    struct v4l2_requestbuffers req = {0};
    req.count = 4;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if (ioctl(fd, VIDIOC_REQBUFS, &req) == -1) {
        fprintf(stderr, "Failed to request buffers: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    if (req.count < 2) {
        fprintf(stderr, "Insufficient buffer memory\n");
        close(fd);
        return -1;
    }

    // Allocate buffer arrays
    recorder->n_buffers = req.count;
    recorder->buffers = calloc(recorder->n_buffers, sizeof(struct v4l2_buffer));
    recorder->buffer_start = calloc(recorder->n_buffers, sizeof(void*));

    if (!recorder->buffers || !recorder->buffer_start) {
        fprintf(stderr, "Failed to allocate buffer arrays\n");
        close(fd);
        return -1;
    }

    // Map buffers
    for (unsigned int i = 0; i < recorder->n_buffers; ++i) {
        struct v4l2_buffer buf = {0};
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;

        if (ioctl(fd, VIDIOC_QUERYBUF, &buf) == -1) {
            fprintf(stderr, "Failed to query buffer %u: %s\n", i, strerror(errno));
            close(fd);
            return -1;
        }

        recorder->buffer_start[i] = mmap(NULL, buf.length, PROT_READ | PROT_WRITE, 
                                        MAP_SHARED, fd, buf.m.offset);
        
        if (recorder->buffer_start[i] == MAP_FAILED) {
            fprintf(stderr, "Failed to map buffer %u: %s\n", i, strerror(errno));
            close(fd);
            return -1;
        }

        recorder->buffers[i] = buf;

        // Queue the buffer
        if (ioctl(fd, VIDIOC_QBUF, &buf) == -1) {
            fprintf(stderr, "Failed to queue buffer %u: %s\n", i, strerror(errno));
            close(fd);
            return -1;
        }
    }

    // Start streaming
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(fd, VIDIOC_STREAMON, &type) == -1) {
        fprintf(stderr, "Failed to start streaming: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    printf("Video device initialized successfully with %u buffers\n", recorder->n_buffers);
    return fd;
}

/**
 * Convert YUYV to YUV420 (simplified conversion)
 */
static void yuyv_to_yuv420(const unsigned char* yuyv, unsigned char* yuv420, 
                          unsigned int width, unsigned int height) {
    unsigned int y_size = width * height;
    unsigned char* y_plane = yuv420;
    unsigned char* u_plane = yuv420 + y_size;
    unsigned char* v_plane = yuv420 + y_size + y_size / 4;
    
    // Simple conversion - for production use a proper optimized conversion
    for (unsigned int i = 0; i < height; i++) {
        for (unsigned int j = 0; j < width; j += 2) {
            unsigned int idx = i * width * 2 + j * 2;
            *y_plane++ = yuyv[idx];     // Y0
            *y_plane++ = yuyv[idx + 2]; // Y1
            
            if (i % 2 == 0 && j % 4 == 0) {
                *u_plane++ = yuyv[idx + 1]; // U (averaged)
                *v_plane++ = yuyv[idx + 3]; // V (averaged)
            }
        }
    }
}

/**
 * Write MP4 header (simplified - for real use consider libmp4v2)
 */
static void write_mp4_header(int fd, unsigned int width, unsigned int height) {
    // Minimal MP4 header - this is VERY basic
    const char* header = "MP4_HEADER_PLACEHOLDER";
    write(fd, header, strlen(header));
}

/**
 * Write H.264 NAL unit to file
 */
static void write_nal_unit(int fd, const unsigned char* data, int size) {
    if (size <= 0) return;
    
    // For raw H.264 stream, we can write start code + data
    unsigned char start_code[4] = {0x00, 0x00, 0x00, 0x01};
    write(fd, start_code, 4);
    write(fd, data, size);
}

/**
 * Initialize MP4 recorder
 */
MP4Recorder* mp4_recorder_init(const char* video_device, const char* output_file, 
                              unsigned int width, unsigned int height, int fps, int bitrate) {
    MP4Recorder* recorder = malloc(sizeof(MP4Recorder));
    if (!recorder) {
        fprintf(stderr, "Failed to allocate recorder\n");
        return NULL;
    }

    memset(recorder, 0, sizeof(MP4Recorder));
    recorder->width = width;
    recorder->height = height;

    // Initialize video device
    recorder->video_fd = init_video_device(recorder, video_device, width, height);
    if (recorder->video_fd == -1) {
        fprintf(stderr, "Failed to initialize video device\n");
        free(recorder);
        return NULL;
    }

    // Create output file
    recorder->output_fd = open(output_file, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (recorder->output_fd == -1) {
        fprintf(stderr, "Failed to create output file %s: %s\n", output_file, strerror(errno));
        close(recorder->video_fd);
        free(recorder->buffers);
        free(recorder->buffer_start);
        free(recorder);
        return NULL;
    }

    // Write initial header
    write_mp4_header(recorder->output_fd, width, height);

    // Initialize encoder parameters
    memset(&recorder->enc_params, 0, sizeof(H264E_create_param_t));
    recorder->enc_params.width = width;
    recorder->enc_params.height = height;
    recorder->enc_params.gop = fps * 2;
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
    recorder->run_params.frame_type = H264E_FRAME_TYPE_DEFAULT;

    printf("MP4 recorder initialized successfully\n");
    return recorder;

error:
    if (recorder->encoder) free(recorder->encoder);
    if (recorder->scratch) free(recorder->scratch);
    if (recorder->output_fd != -1) close(recorder->output_fd);
    if (recorder->video_fd != -1) {
        // Stop streaming and cleanup
        enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        ioctl(recorder->video_fd, VIDIOC_STREAMOFF, &type);
        
        for (unsigned int i = 0; i < recorder->n_buffers; ++i) {
            if (recorder->buffer_start[i] && recorder->buffer_start[i] != MAP_FAILED) {
                munmap(recorder->buffer_start[i], recorder->buffers[i].length);
            }
        }
        close(recorder->video_fd);
    }
    free(recorder->buffers);
    free(recorder->buffer_start);
    free(recorder);
    return NULL;
}

/**
 * Capture and encode one frame
 */
int mp4_recorder_capture_frame(MP4Recorder* recorder) {
    if (!recorder) return -1;

    struct v4l2_buffer buf = {0};
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    // Dequeue buffer
    if (ioctl(recorder->video_fd, VIDIOC_DQBUF, &buf) == -1) {
        fprintf(stderr, "Failed to dequeue buffer: %s\n", strerror(errno));
        return -1;
    }

    // Allocate buffer for YUV420 data
    size_t yuyv_size = buf.bytesused;
    size_t yuv420_size = recorder->width * recorder->height * 3 / 2;
    unsigned char* yuv420_data = malloc(yuv420_size);
    if (!yuv420_data) {
        fprintf(stderr, "Failed to allocate YUV420 buffer\n");
        // Requeue buffer before returning
        ioctl(recorder->video_fd, VIDIOC_QBUF, &buf);
        return -1;
    }

    // Convert YUYV to YUV420
    yuyv_to_yuv420(recorder->buffer_start[buf.index], yuv420_data, 
                   recorder->width, recorder->height);

    // Prepare frame structure for encoder
    H264E_io_yuv_t frame = {0};
    frame.yuv[0] = yuv420_data;  // Y plane
    frame.yuv[1] = yuv420_data + recorder->width * recorder->height;  // U plane
    frame.yuv[2] = yuv420_data + recorder->width * recorder->height * 5 / 4;  // V plane
    frame.stride[0] = recorder->width;
    frame.stride[1] = recorder->width / 2;
    frame.stride[2] = recorder->width / 2;

    // Encode frame
    unsigned char* coded_data;
    int coded_size;
    int encode_result = H264E_encode(recorder->encoder, recorder->scratch, 
                                    &recorder->run_params, &frame, 
                                    &coded_data, &coded_size);

    // Write encoded frame if successful
    if (encode_result == H264E_STATUS_SUCCESS && coded_size > 0) {
        write_nal_unit(recorder->output_fd, coded_data, coded_size);
        recorder->frame_count++;
    } else {
        fprintf(stderr, "Frame encoding failed or empty frame\n");
    }

    // Cleanup
    free(yuv420_data);

    // Requeue buffer
    if (ioctl(recorder->video_fd, VIDIOC_QBUF, &buf) == -1) {
        fprintf(stderr, "Failed to requeue buffer: %s\n", strerror(errno));
        return -1;
    }

    return (encode_result == H264E_STATUS_SUCCESS) ? 0 : -1;
}

/**
 * Close recorder and cleanup
 */
void mp4_recorder_close(MP4Recorder* recorder) {
    if (!recorder) return;

    printf("Closing recorder, captured %d frames\n", recorder->frame_count);

    // Stop video streaming
    if (recorder->video_fd != -1) {
        enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        ioctl(recorder->video_fd, VIDIOC_STREAMOFF, &type);
        
        // Unmap buffers
        for (unsigned int i = 0; i < recorder->n_buffers; ++i) {
            if (recorder->buffer_start[i] && recorder->buffer_start[i] != MAP_FAILED) {
                munmap(recorder->buffer_start[i], recorder->buffers[i].length);
            }
        }
        close(recorder->video_fd);
    }

    // Close output file
    if (recorder->output_fd != -1) {
        close(recorder->output_fd);
    }

    // Free memory
    if (recorder->encoder) free(recorder->encoder);
    if (recorder->scratch) free(recorder->scratch);
    free(recorder->buffers);
    free(recorder->buffer_start);
    free(recorder);
}

/**
 * List available video formats
 */
void list_video_formats(const char* device) {
    int fd = open(device, O_RDONLY);
    if (fd == -1) {
        fprintf(stderr, "Cannot open device %s: %s\n", device, strerror(errno));
        return;
    }

    struct v4l2_fmtdesc fmt = {0};
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    
    printf("Available formats for %s:\n", device);
    for (fmt.index = 0; ioctl(fd, VIDIOC_ENUM_FMT, &fmt) == 0; fmt.index++) {
        printf("  %.4s - %s\n", (char*)&fmt.pixelformat, fmt.description);
    }
    
    close(fd);
}

/**
 * Example usage function
 */
void record_mp4_from_video0(const char* output_filename, int duration_seconds) {
    printf("Starting MP4 recording from /dev/video0 to %s for %d seconds\n", 
           output_filename, duration_seconds);

    // List available formats first
    list_video_formats("/dev/video0");

    MP4Recorder* recorder = mp4_recorder_init("/dev/video0", output_filename, 
                                             640, 480, 30, 500000);
    if (!recorder) {
        fprintf(stderr, "Failed to initialize MP4 recorder\n");
        return;
    }

    time_t start_time = time(NULL);
    int frames_captured = 0;
    
    while (time(NULL) - start_time < duration_seconds) {
        if (mp4_recorder_capture_frame(recorder) == 0) {
            frames_captured++;
        }
        usleep(33333); // ~30 FPS
    }

    printf("Successfully captured %d frames\n", frames_captured);
    mp4_recorder_close(recorder);
    printf("Recording completed\n");
}

#ifdef __cplusplus
}
#endif

#endif //MINIH264_H