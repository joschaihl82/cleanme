#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include <time.h>
#include <errno.h>
#include <string.h>

// minih264e.h muss eingebunden werden
#define MINIH264_IMPLEMENTATION
#include "minih264e.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * High precision timing functions
 */
typedef struct HighPrecisionTimer {
    struct timespec frame_interval;
    struct timespec next_frame_time;
    struct timespec start_time;
    int target_fps;
} HighPrecisionTimer;

static void timer_init(HighPrecisionTimer* timer, int fps) {
    timer->target_fps = fps;
    timer->frame_interval.tv_sec = 0;
    timer->frame_interval.tv_nsec = 1000000000 / fps;
    
    clock_gettime(CLOCK_MONOTONIC, &timer->start_time);
    timer->next_frame_time = timer->start_time;
}

static void timer_wait_next_frame(HighPrecisionTimer* timer) {
    struct timespec current_time, sleep_duration;
    
    clock_gettime(CLOCK_MONOTONIC, &current_time);
    
    if (timer->next_frame_time.tv_nsec >= current_time.tv_nsec) {
        sleep_duration.tv_sec = timer->next_frame_time.tv_sec - current_time.tv_sec;
        sleep_duration.tv_nsec = timer->next_frame_time.tv_nsec - current_time.tv_nsec;
    } else {
        sleep_duration.tv_sec = timer->next_frame_time.tv_sec - current_time.tv_sec - 1;
        sleep_duration.tv_nsec = 1000000000 + timer->next_frame_time.tv_nsec - current_time.tv_nsec;
    }
    
    if (sleep_duration.tv_sec > 0 || (sleep_duration.tv_sec == 0 && sleep_duration.tv_nsec > 0)) {
        nanosleep(&sleep_duration, NULL);
    }
    
    timer->next_frame_time.tv_nsec += timer->frame_interval.tv_nsec;
    if (timer->next_frame_time.tv_nsec >= 1000000000) {
        timer->next_frame_time.tv_nsec -= 1000000000;
        timer->next_frame_time.tv_sec += 1;
    }
}

static double timer_elapsed_seconds(HighPrecisionTimer* timer) {
    struct timespec current_time;
    clock_gettime(CLOCK_MONOTONIC, &current_time);
    
    double elapsed = (current_time.tv_sec - timer->start_time.tv_sec) +
                    (current_time.tv_nsec - timer->start_time.tv_nsec) / 1000000000.0;
    
    return elapsed;
}

/**
 * Video format information
 */
typedef struct VideoFormatInfo {
    unsigned int width;
    unsigned int height;
    unsigned int pixelformat;
    const char* format_name;
    int score;
    int max_fps;
} VideoFormatInfo;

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
    VideoFormatInfo best_format;
    unsigned int frame_count;
    HighPrecisionTimer timer;
    
    struct v4l2_buffer* buffers;
    void** buffer_start;
    unsigned int n_buffers;
} MP4Recorder;

/**
 * Get pixel format name
 */
static const char* get_pixelformat_name(unsigned int pixelformat) {
    static char name[5];
    name[0] = (pixelformat >> 0) & 0xFF;
    name[1] = (pixelformat >> 8) & 0xFF;
    name[2] = (pixelformat >> 16) & 0xFF;
    name[3] = (pixelformat >> 24) & 0xFF;
    name[4] = '\0';
    return name;
}

/**
 * Check if format is supported (exclude MJPG)
 */
static int is_format_supported(unsigned int pixelformat) {
    // Supported formats only - NO MJPG
    switch(pixelformat) {
        case V4L2_PIX_FMT_YUYV:    // 16 bpp - Good quality, direct conversion
        case V4L2_PIX_FMT_YUV420:  // 12 bpp - Best for encoding
        case V4L2_PIX_FMT_RGB24:   // 24 bpp - High quality but needs conversion
        case V4L2_PIX_FMT_BGR24:   // 24 bpp - High quality but needs conversion
        case V4L2_PIX_FMT_NV12:    // 12 bpp - Good for encoding
        case V4L2_PIX_FMT_NV21:    // 12 bpp - Good for encoding
        case V4L2_PIX_FMT_GREY:    // 8 bpp  - Monochrome fallback
            return 1;
        default:
            return 0;
    }
}

/**
 * Get maximum FPS for a format
 */
static int get_max_fps_for_format(int fd, unsigned int pixelformat, unsigned int width, unsigned int height) {
    struct v4l2_frmivalenum frm_ival = {0};
    frm_ival.pixel_format = pixelformat;
    frm_ival.width = width;
    frm_ival.height = height;
    
    int max_fps = 30;
    
    if (ioctl(fd, VIDIOC_ENUM_FRAMEINTERVALS, &frm_ival) == 0) {
        if (frm_ival.type == V4L2_FRMIVAL_TYPE_DISCRETE) {
            double min_interval = 1.0;
            for (frm_ival.index = 0; ioctl(fd, VIDIOC_ENUM_FRAMEINTERVALS, &frm_ival) == 0; frm_ival.index++) {
                double interval = (double)frm_ival.discrete.numerator / frm_ival.discrete.denominator;
                if (interval < min_interval) {
                    min_interval = interval;
                }
            }
            max_fps = (int)(1.0 / min_interval);
        } else if (frm_ival.type == V4L2_FRMIVAL_TYPE_STEPWISE || frm_ival.type == V4L2_FRMIVAL_TYPE_CONTINUOUS) {
            double min_interval = (double)frm_ival.stepwise.min.numerator / frm_ival.stepwise.min.denominator;
            max_fps = (int)(1.0 / min_interval);
        }
    }
    
    return max_fps;
}

/**
 * Calculate quality score for a video format
 */
static int calculate_quality_score(unsigned int width, unsigned int height, unsigned int pixelformat, int max_fps) {
    // Skip unsupported formats (especially MJPG)
    if (!is_format_supported(pixelformat)) {
        return 0;
    }
    
    int score = 0;
    
    // Resolution score (higher is better)
    score += (width * height) / 1000;
    
    // FPS score (higher FPS is better)
    score += max_fps * 2;
    
    // Format quality scores based on suitability for H.264 encoding
    switch(pixelformat) {
        case V4L2_PIX_FMT_YUV420: // Best for encoding - native H.264 format (12 bpp)
            score += 100;
            break;
        case V4L2_PIX_FMT_NV12:   // Good for encoding (12 bpp)
        case V4L2_PIX_FMT_NV21:   // Good for encoding (12 bpp)
            score += 90;
            break;
        case V4L2_PIX_FMT_YUYV:   // Good quality, easy conversion (16 bpp)
            score += 80;
            break;
        case V4L2_PIX_FMT_RGB24:  // High quality but complex conversion (24 bpp)
        case V4L2_PIX_FMT_BGR24:  // High quality but complex conversion (24 bpp)
            score += 60;
            break;
        case V4L2_PIX_FMT_GREY:   // Monochrome fallback (8 bpp)
            score += 20;
            break;
        default:
            score += 10;
            break;
    }
    
    return score;
}

/**
 * Find the best available video format (excluding MJPG)
 */
static int find_best_video_format(int fd, VideoFormatInfo* best_format) {
    struct v4l2_fmtdesc fmt_desc = {0};
    fmt_desc.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    
    VideoFormatInfo best = {0};
    int best_score = -1;
    int supported_formats_found = 0;
    
    printf("Scanning for best video format (excluding MJPG)...\n");
    
    // Enumerate all formats
    for (fmt_desc.index = 0; ioctl(fd, VIDIOC_ENUM_FMT, &fmt_desc) == 0; fmt_desc.index++) {
        const char* format_name = get_pixelformat_name(fmt_desc.pixelformat);
        
        // Skip MJPG completely
        if (fmt_desc.pixelformat == V4L2_PIX_FMT_MJPEG) {
            printf("  SKIPPING MJPG - not supported\n");
            continue;
        }
        
        printf("  Format: %.4s - %s\n", format_name, fmt_desc.description);
        
        // Enumerate frame sizes for this format
        struct v4l2_frmsizeenum frm_size = {0};
        frm_size.pixel_format = fmt_desc.pixelformat;
        
        for (frm_size.index = 0; ioctl(fd, VIDIOC_ENUM_FRAMESIZES, &frm_size) == 0; frm_size.index++) {
            if (frm_size.type == V4L2_FRMSIZE_TYPE_DISCRETE) {
                unsigned int width = frm_size.discrete.width;
                unsigned int height = frm_size.discrete.height;
                
                // Get maximum FPS for this resolution and format
                int max_fps = get_max_fps_for_format(fd, fmt_desc.pixelformat, width, height);
                int score = calculate_quality_score(width, height, fmt_desc.pixelformat, max_fps);
                
                // Only consider if score > 0 (supported format)
                if (score > 0) {
                    printf("    Resolution: %ux%u @ %d FPS (Score: %d)\n", width, height, max_fps, score);
                    supported_formats_found = 1;
                    
                    if (score > best_score) {
                        best_score = score;
                        best.width = width;
                        best.height = height;
                        best.pixelformat = fmt_desc.pixelformat;
                        best.format_name = format_name;
                        best.score = score;
                        best.max_fps = max_fps;
                    }
                }
            } else if (frm_size.type == V4L2_FRMSIZE_TYPE_STEPWISE) {
                // Try the maximum resolution for stepwise formats
                unsigned int width = frm_size.stepwise.max_width;
                unsigned int height = frm_size.stepwise.max_height;
                
                int max_fps = get_max_fps_for_format(fd, fmt_desc.pixelformat, width, height);
                int score = calculate_quality_score(width, height, fmt_desc.pixelformat, max_fps);
                
                // Only consider if score > 0 (supported format)
                if (score > 0) {
                    printf("    Resolution: %ux%u @ %d FPS (Stepwise, Score: %d)\n", width, height, max_fps, score);
                    supported_formats_found = 1;
                    
                    if (score > best_score) {
                        best_score = score;
                        best.width = width;
                        best.height = height;
                        best.pixelformat = fmt_desc.pixelformat;
                        best.format_name = format_name;
                        best.score = score;
                        best.max_fps = max_fps;
                    }
                }
            }
        }
    }
    
    if (!supported_formats_found) {
        fprintf(stderr, "No supported video formats found (only MJPG available)\n");
        return -1;
    }
    
    if (best_score == -1) {
        fprintf(stderr, "No suitable video format found\n");
        return -1;
    }
    
    *best_format = best;
    printf("Selected format: %s at %ux%u @ %d FPS (Quality score: %d)\n", 
           best_format->format_name, best_format->width, best_format->height, 
           best_format->max_fps, best_format->score);
    
    return 0;
}

/**
 * Convert various formats to YUV420
 */
static void convert_to_yuv420(const unsigned char* src, unsigned char* dst, 
                             unsigned int width, unsigned int height, 
                             unsigned int src_format) {
    unsigned int y_size = width * height;
    unsigned char* y_plane = dst;
    unsigned char* u_plane = dst + y_size;
    unsigned char* v_plane = dst + y_size + y_size / 4;
    
    switch(src_format) {
        case V4L2_PIX_FMT_YUYV:
            // YUYV to YUV420 conversion (16 bpp to 12 bpp)
            for (unsigned int i = 0; i < height; i++) {
                for (unsigned int j = 0; j < width; j += 2) {
                    unsigned int idx = i * width * 2 + j * 2;
                    y_plane[i * width + j] = src[idx];     // Y0
                    y_plane[i * width + j + 1] = src[idx + 2]; // Y1
                    
                    if (i % 2 == 0 && j % 4 == 0) {
                        unsigned int uv_idx = (i/2) * (width/2) + (j/2);
                        u_plane[uv_idx] = src[idx + 1]; // U
                        v_plane[uv_idx] = src[idx + 3]; // V
                    }
                }
            }
            break;
            
        case V4L2_PIX_FMT_RGB24:
        case V4L2_PIX_FMT_BGR24:
            // RGB24/BGR24 to YUV420 conversion (24 bpp to 12 bpp)
            for (unsigned int i = 0; i < height; i++) {
                for (unsigned int j = 0; j < width; j++) {
                    unsigned int idx = (i * width + j) * 3;
                    unsigned char r, g, b;
                    
                    if (src_format == V4L2_PIX_FMT_BGR24) {
                        b = src[idx];
                        g = src[idx + 1];
                        r = src[idx + 2];
                    } else { // RGB24
                        r = src[idx];
                        g = src[idx + 1];
                        b = src[idx + 2];
                    }
                    
                    // RGB to YUV conversion
                    y_plane[i * width + j] = (unsigned char)(0.299 * r + 0.587 * g + 0.114 * b);
                    
                    if (i % 2 == 0 && j % 2 == 0) {
                        unsigned int uv_idx = (i/2) * (width/2) + (j/2);
                        u_plane[uv_idx] = (unsigned char)(-0.147 * r - 0.289 * g + 0.436 * b + 128);
                        v_plane[uv_idx] = (unsigned char)(0.615 * r - 0.515 * g - 0.100 * b + 128);
                    }
                }
            }
            break;
            
        case V4L2_PIX_FMT_YUV420:
            // Already in correct format (12 bpp), just copy
            memcpy(dst, src, y_size * 3 / 2);
            break;
            
        case V4L2_PIX_FMT_NV12:
        case V4L2_PIX_FMT_NV21:
            // NV12/NV21 to YUV420 conversion (12 bpp to 12 bpp, different layout)
            // Copy Y plane
            memcpy(y_plane, src, y_size);
            
            // Convert interleaved UV to planar UV
            const unsigned char* uv_src = src + y_size;
            for (unsigned int i = 0; i < height / 2; i++) {
                for (unsigned int j = 0; j < width / 2; j++) {
                    unsigned int uv_src_idx = i * width + j * 2;
                    unsigned int uv_dst_idx = i * (width / 2) + j;
                    
                    if (src_format == V4L2_PIX_FMT_NV12) {
                        u_plane[uv_dst_idx] = uv_src[uv_src_idx];     // U
                        v_plane[uv_dst_idx] = uv_src[uv_src_idx + 1]; // V
                    } else { // NV21
                        v_plane[uv_dst_idx] = uv_src[uv_src_idx];     // V
                        u_plane[uv_dst_idx] = uv_src[uv_src_idx + 1]; // U
                    }
                }
            }
            break;
            
        case V4L2_PIX_FMT_GREY:
            // Monochrome to YUV420 (8 bpp to 12 bpp)
            memcpy(y_plane, src, y_size);
            memset(u_plane, 128, y_size / 4);
            memset(v_plane, 128, y_size / 4);
            break;
            
        default:
            fprintf(stderr, "Unsupported format: %.4s\n", (char*)&src_format);
            memset(dst, 128, y_size * 3 / 2); // Gray fallback
            break;
    }
}

/**
 * Initialize video device with best available format
 */
static int init_video_device_with_best_format(MP4Recorder* recorder, const char* device) {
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

    // Find the best video format
    if (find_best_video_format(fd, &recorder->best_format) == -1) {
        fprintf(stderr, "Failed to find suitable video format\n");
        close(fd);
        return -1;
    }

    // Set the best format
    struct v4l2_format fmt = {0};
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = recorder->best_format.width;
    fmt.fmt.pix.height = recorder->best_format.height;
    fmt.fmt.pix.pixelformat = recorder->best_format.pixelformat;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;

    if (ioctl(fd, VIDIOC_S_FMT, &fmt) == -1) {
        fprintf(stderr, "Failed to set video format %s at %ux%u: %s\n",
                recorder->best_format.format_name, 
                recorder->best_format.width,
                recorder->best_format.height,
                strerror(errno));
        close(fd);
        return -1;
    }

    // Verify the format was set correctly
    if (ioctl(fd, VIDIOC_G_FMT, &fmt) == -1) {
        fprintf(stderr, "Failed to get video format: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    printf("Successfully set format: %s at %ux%u\n", 
           recorder->best_format.format_name,
           fmt.fmt.pix.width, fmt.fmt.pix.height);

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
 * Calculate optimal bitrate based on resolution and quality
 */
static int calculate_optimal_bitrate(unsigned int width, unsigned int height, int quality_level, int fps) {
    // Base bitrate calculation: bits per pixel * fps
    double bpp;
    switch(quality_level) {
        case 0: // Low quality
            bpp = 0.05;
            break;
        case 1: // Medium quality
            bpp = 0.1;
            break;
        case 2: // High quality (default)
            bpp = 0.15;
            break;
        case 3: // Very high quality
            bpp = 0.25;
            break;
        case 4: // Ultra quality
            bpp = 0.4;
            break;
        default:
            bpp = 0.15;
            break;
    }
    
    int bitrate = (int)(width * height * fps * bpp);
    return bitrate;
}

/**
 * Write H.264 NAL unit to file with proper framing
 */
static void write_nal_unit(int fd, const unsigned char* data, int size) {
    if (size <= 0) return;
    
    // For raw H.264 stream, use start code prefix
    unsigned char start_code[4] = {0x00, 0x00, 0x00, 0x01};
    write(fd, start_code, 4);
    write(fd, data, size);
}

/**
 * Initialize MP4 recorder with best quality settings
 */
MP4Recorder* mp4_recorder_init_best_quality(const char* video_device, const char* output_file) {
    MP4Recorder* recorder = malloc(sizeof(MP4Recorder));
    if (!recorder) {
        fprintf(stderr, "Failed to allocate recorder\n");
        return NULL;
    }

    memset(recorder, 0, sizeof(MP4Recorder));

    // Initialize video device with best format
    recorder->video_fd = init_video_device_with_best_format(recorder, video_device);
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

    // Use the maximum FPS for this format, but cap at 60 for stability
    int target_fps = recorder->best_format.max_fps;
    if (target_fps > 60) target_fps = 60;
    if (target_fps < 1) target_fps = 30; // Fallback
    
    printf("Using resolution: %ux%u, format: %s, target FPS: %d\n", 
           recorder->best_format.width, recorder->best_format.height,
           recorder->best_format.format_name, target_fps);

    // Initialize high precision timer
    timer_init(&recorder->timer, target_fps);

    // Calculate optimal bitrate for high quality
    int optimal_bitrate = calculate_optimal_bitrate(recorder->best_format.width, 
                                                   recorder->best_format.height, 4, target_fps);
    
    printf("Optimal bitrate for %ux%u @ %d FPS: %d bps\n", 
           recorder->best_format.width, recorder->best_format.height, target_fps, optimal_bitrate);

    // Initialize encoder parameters for maximum quality
    memset(&recorder->enc_params, 0, sizeof(H264E_create_param_t));
    recorder->enc_params.width = recorder->best_format.width;
    recorder->enc_params.height = recorder->best_format.height;
    recorder->enc_params.gop = target_fps * 2; // Keyframe every 2 seconds
    recorder->enc_params.vbv_size_bytes = optimal_bitrate / 8;
    recorder->enc_params.fine_rate_control_flag = 1;
    recorder->enc_params.const_input_flag = 1;
    recorder->enc_params.max_long_term_reference_frames = 2;
    recorder->enc_params.temporal_denoise_flag = 0; // Disable for maximum sharpness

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

    // Initialize run parameters for maximum quality
    memset(&recorder->run_params, 0, sizeof(H264E_run_param_t));
    recorder->run_params.desired_frame_bytes = optimal_bitrate / 8 / target_fps;
    recorder->run_params.qp_min = 10;  // Very high quality (lower QP = better quality)
    recorder->run_params.qp_max = 30;  // Reasonable upper limit
    recorder->run_params.encode_speed = H264E_SPEED_SLOWEST; // Best quality, slowest speed
    recorder->run_params.frame_type = H264E_FRAME_TYPE_DEFAULT;

    printf("Encoder configured for maximum quality:\n");
    printf("  Resolution: %dx%d\n", recorder->enc_params.width, recorder->enc_params.height);
    printf("  Target FPS: %d\n", target_fps);
    printf("  Bitrate: %d bps\n", optimal_bitrate);
    printf("  QP Range: %d-%d\n", recorder->run_params.qp_min, recorder->run_params.qp_max);
    printf("  Encoding speed: Slowest (best quality)\n");

    return recorder;

error:
    if (recorder->encoder) free(recorder->encoder);
    if (recorder->scratch) free(recorder->scratch);
    if (recorder->output_fd != -1) close(recorder->output_fd);
    if (recorder->video_fd != -1) {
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
 * Capture and encode one frame with quality conversion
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
    size_t yuv420_size = recorder->best_format.width * recorder->best_format.height * 3 / 2;
    unsigned char* yuv420_data = malloc(yuv420_size);
    if (!yuv420_data) {
        fprintf(stderr, "Failed to allocate YUV420 buffer\n");
        ioctl(recorder->video_fd, VIDIOC_QBUF, &buf);
        return -1;
    }

    // Convert to YUV420
    convert_to_yuv420(recorder->buffer_start[buf.index], yuv420_data, 
                     recorder->best_format.width, recorder->best_format.height,
                     recorder->best_format.pixelformat);

    // Prepare frame structure for encoder
    H264E_io_yuv_t frame = {0};
    frame.yuv[0] = yuv420_data;  // Y plane
    frame.yuv[1] = yuv420_data + recorder->best_format.width * recorder->best_format.height;  // U plane
    frame.yuv[2] = yuv420_data + recorder->best_format.width * recorder->best_format.height * 5 / 4;  // V plane
    frame.stride[0] = recorder->best_format.width;
    frame.stride[1] = recorder->best_format.width / 2;
    frame.stride[2] = recorder->best_format.width / 2;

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
        
        if (recorder->frame_count % 30 == 0) {
            double elapsed = timer_elapsed_seconds(&recorder->timer);
            double fps = recorder->frame_count / elapsed;
            printf("Encoded %d frames (%.1f FPS)...\n", recorder->frame_count, fps);
        }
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

    double total_elapsed = timer_elapsed_seconds(&recorder->timer);
    double avg_fps = recorder->frame_count / total_elapsed;

    printf("Closing recorder: %d frames at %ux%u in %.1f seconds (%.1f FPS)\n", 
           recorder->frame_count, recorder->best_format.width, recorder->best_format.height,
           total_elapsed, avg_fps);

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
 * Record with best possible quality and precise timing (without MJPG)
 */
void record_highest_quality_no_mjpg(const char* output_filename, int duration_seconds) {
    printf("=== HIGHEST QUALITY RECORDING (NO MJPG) WITH PRECISE TIMING ===\n");
    printf("Starting recording from /dev/video0 to %s for %d seconds\n", 
           output_filename, duration_seconds);

    MP4Recorder* recorder = mp4_recorder_init_best_quality("/dev/video0", output_filename);
    if (!recorder) {
        fprintf(stderr, "Failed to initialize high-quality recorder\n");
        return;
    }

    int frames_captured = 0;
    int failed_frames = 0;
    const int max_failed_frames = 10;
    
    printf("Recording started...\n");
    
    while (timer_elapsed_seconds(&recorder->timer) < duration_seconds && failed_frames < max_failed_frames) {
        if (mp4_recorder_capture_frame(recorder) == 0) {
            frames_captured++;
        } else {
            failed_frames++;
        }
        
        timer_wait_next_frame(&recorder->timer);
    }

    if (failed_frames >= max_failed_frames) {
        printf("Stopping due to too many failed frames (%d)\n", failed_frames);
    }

    double total_elapsed = timer_elapsed_seconds(&recorder->timer);
    printf("Recording completed:\n");
    printf("  Frames captured: %d\n", frames_captured);
    printf("  Total time: %.2f seconds\n", total_elapsed);
    printf("  Average FPS: %.2f\n", frames_captured / total_elapsed);
    printf("  Failed frames: %d\n", failed_frames);
    
    mp4_recorder_close(recorder);
    printf("High-quality recording (no MJPG) with precise timing completed\n");
}

int main() {
	record_highest_quality_no_mjpg("out.mp4", 30);
	return 0;
}

#ifdef __cplusplus
}
#endif
