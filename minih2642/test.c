#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include <errno.h>

#define MINIH264_IMPLEMENTATION
#include "minih264e.h"

H264E_create_param_t create_param;
H264E_run_param_t run_param;
H264E_io_yuv_t yuv;
uint8_t *buf_in;
uint8_t *coded_data;
FILE *fout;
int sizeof_coded_data, frame_size;

#ifdef _WIN32
#define ALIGNED_ALLOC(n, size) malloc(size)
#else
#define ALIGNED_ALLOC(n, size) aligned_alloc(n, (size + n - 1)/n*n)
#endif

struct buffer {
    void *start;
    size_t length;
};

struct buffer *buffers = NULL;
unsigned int n_buffers = 0;
int actual_width = 640;
int actual_height = 480;

// Query available formats and find the best match
int query_camera_formats(int fd) {
    struct v4l2_fmtdesc fmt;
    struct v4l2_format current_fmt;
    int found_yuyv = 0;
    
    printf("Supported formats:\n");
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    
    for (fmt.index = 0; ioctl(fd, VIDIOC_ENUM_FMT, &fmt) == 0; fmt.index++) {
        printf("  %d: %s (0x%08X)\n", fmt.index, fmt.description, fmt.pixelformat);
        if (fmt.pixelformat == V4L2_PIX_FMT_YUYV) {
            found_yuyv = 1;
        }
    }
    
    // Get current format
    memset(&current_fmt, 0, sizeof(current_fmt));
    current_fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(fd, VIDIOC_G_FMT, &current_fmt) == 0) {
        printf("Current format: %dx%d, pixelformat: 0x%08X\n",
               current_fmt.fmt.pix.width, current_fmt.fmt.pix.height,
               current_fmt.fmt.pix.pixelformat);
        actual_width = current_fmt.fmt.pix.width;
        actual_height = current_fmt.fmt.pix.height;
    }
    
    return found_yuyv;
}

// Video device handling with proper streaming setup
int init_video_device(const char *device)
{
    struct v4l2_format fmt;
    struct v4l2_capability cap;
    struct v4l2_requestbuffers req;
    struct v4l2_buffer buf;
    int fd;
    
    fd = open(device, O_RDWR | O_NONBLOCK);
    if (fd < 0) {
        printf("ERROR: Cannot open video device %s: %s\n", device, strerror(errno));
        return -1;
    }
    
    // Check device capabilities
    if (ioctl(fd, VIDIOC_QUERYCAP, &cap) < 0) {
        printf("ERROR: Cannot query device capabilities: %s\n", strerror(errno));
        close(fd);
        return -1;
    }
    
    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
        printf("ERROR: Device does not support video capture\n");
        close(fd);
        return -1;
    }
    
    if (!(cap.capabilities & V4L2_CAP_STREAMING)) {
        printf("ERROR: Device does not support streaming\n");
        close(fd);
        return -1;
    }
    
    printf("Device: %s (%s)\n", cap.card, cap.driver);
    
    // Query available formats
    if (!query_camera_formats(fd)) {
        printf("WARNING: YUYV format not found, trying current format\n");
    }
    
    // Try to set format to 640x480 YUYV, but accept what's available
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = actual_width;
    fmt.fmt.pix.height = actual_height;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;
    
    if (ioctl(fd, VIDIOC_S_FMT, &fmt) < 0) {
        printf("WARNING: Cannot set desired format: %s\n", strerror(errno));
        // Try to get current format instead
        if (ioctl(fd, VIDIOC_G_FMT, &fmt) == 0) {
            actual_width = fmt.fmt.pix.width;
            actual_height = fmt.fmt.pix.height;
            printf("Using current format: %dx%d, pixelformat: 0x%08X\n",
                   actual_width, actual_height, fmt.fmt.pix.pixelformat);
        } else {
            printf("ERROR: Cannot get current format: %s\n", strerror(errno));
            close(fd);
            return -1;
        }
    } else {
        printf("Video format set to: %dx%d, YUYV\n", actual_width, actual_height);
    }
    
    // Request buffers
    memset(&req, 0, sizeof(req));
    req.count = 4;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;
    
    if (ioctl(fd, VIDIOC_REQBUFS, &req) < 0) {
        printf("ERROR: Cannot request buffers: %s\n", strerror(errno));
        close(fd);
        return -1;
    }
    
    if (req.count < 2) {
        printf("ERROR: Insufficient buffer memory\n");
        close(fd);
        return -1;
    }
    
    buffers = calloc(req.count, sizeof(*buffers));
    if (!buffers) {
        printf("ERROR: Out of memory\n");
        close(fd);
        return -1;
    }
    
    for (n_buffers = 0; n_buffers < req.count; ++n_buffers) {
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = n_buffers;
        
        if (ioctl(fd, VIDIOC_QUERYBUF, &buf) < 0) {
            printf("ERROR: Cannot query buffer: %s\n", strerror(errno));
            close(fd);
            return -1;
        }
        
        buffers[n_buffers].length = buf.length;
        buffers[n_buffers].start = mmap(NULL, buf.length,
                                      PROT_READ | PROT_WRITE, MAP_SHARED,
                                      fd, buf.m.offset);
        
        if (buffers[n_buffers].start == MAP_FAILED) {
            printf("ERROR: Cannot map buffer: %s\n", strerror(errno));
            close(fd);
            return -1;
        }
    }
    
    // Queue all buffers
    for (unsigned int i = 0; i < n_buffers; ++i) {
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;
        
        if (ioctl(fd, VIDIOC_QBUF, &buf) < 0) {
            printf("ERROR: Cannot queue buffer: %s\n", strerror(errno));
            close(fd);
            return -1;
        }
    }
    
    // Start streaming
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(fd, VIDIOC_STREAMON, &type) < 0) {
        printf("ERROR: Cannot start streaming: %s\n", strerror(errno));
        close(fd);
        return -1;
    }
    
    printf("Streaming started with %u buffers\n", n_buffers);
    return fd;
}

// Read frame with proper streaming
int read_frame(int fd, uint8_t *buffer, int buffer_size)
{
    struct v4l2_buffer buf;
    fd_set fds;
    struct timeval tv;
    int r;
    
    FD_ZERO(&fds);
    FD_SET(fd, &fds);
    
    tv.tv_sec = 2;
    tv.tv_usec = 0;
    
    r = select(fd + 1, &fds, NULL, NULL, &tv);
    
    if (r == -1) {
        printf("ERROR: select failed: %s\n", strerror(errno));
        return -1;
    }
    
    if (r == 0) {
        printf("ERROR: select timeout\n");
        return -1;
    }
    
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    
    if (ioctl(fd, VIDIOC_DQBUF, &buf) < 0) {
        printf("ERROR: Cannot dequeue buffer: %s\n", strerror(errno));
        return -1;
    }
    
    if (buf.bytesused > buffer_size) {
        printf("WARNING: Buffer too small (%d < %d)\n", buffer_size, buf.bytesused);
    }
    
    // Copy data from mapped buffer
    int bytes_to_copy = buf.bytesused < buffer_size ? buf.bytesused : buffer_size;
    memcpy(buffer, buffers[buf.index].start, bytes_to_copy);
    
    // Requeue the buffer
    if (ioctl(fd, VIDIOC_QBUF, &buf) < 0) {
        printf("ERROR: Cannot requeue buffer: %s\n", strerror(errno));
        return -1;
    }
    
    return bytes_to_copy;
}

// Convert YUYV to YUV420
void yuyv_to_yuv420(uint8_t *yuyv, uint8_t *yuv420, int width, int height)
{
    int i, j;
    uint8_t *y = yuv420;
    uint8_t *u = yuv420 + width * height;
    uint8_t *v = u + (width * height) / 4;
    
    for (i = 0; i < height; i++) {
        for (j = 0; j < width; j += 2) {
            y[i * width + j] = yuyv[i * width * 2 + j * 2];
            y[i * width + j + 1] = yuyv[i * width * 2 + j * 2 + 2];
            
            if (i % 2 == 0 && j % 2 == 0) {
                u[(i/2) * (width/2) + j/2] = yuyv[i * width * 2 + j * 2 + 1];
                v[(i/2) * (width/2) + j/2] = yuyv[i * width * 2 + j * 2 + 3];
            }
        }
    }
}

void cleanup_video_device(int fd)
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    
    if (fd >= 0) {
        ioctl(fd, VIDIOC_STREAMOFF, &type);
        
        if (buffers) {
            for (unsigned int i = 0; i < n_buffers; ++i) {
                if (buffers[i].start != MAP_FAILED) {
                    munmap(buffers[i].start, buffers[i].length);
                }
            }
            free(buffers);
        }
        close(fd);
    }
}

int main(int argc, char *argv[])
{
    int i;
    int video_fd = -1;
    const int target_kbps = 1024; // 2MB/min = 16Mb/min = 273 kbps
    
    // Open video device
    video_fd = init_video_device("/dev/video0");
    if (video_fd < 0) {
        printf("ERROR: Failed to initialize video device\n");
        return 1;
    }

    printf("Actual resolution: %dx%d\n", actual_width, actual_height);

    // Open output file
    fout = fopen("out.264", "wb");
    if (!fout) {
        printf("ERROR: cannot open output file out.264\n");
        cleanup_video_device(video_fd);
        return 1;
    }

    // H264 encoder configuration
    create_param.enableNEON = 1;
    create_param.gop = 30;
    create_param.height = actual_height;
    create_param.width  = actual_width;
    create_param.max_long_term_reference_frames = 0;
    create_param.fine_rate_control_flag = 1;
    create_param.const_input_flag = 1;
    create_param.vbv_size_bytes = target_kbps * 1000 / 8 * 2;
    create_param.temporal_denoise_flag = 0;

    frame_size = actual_width * actual_height * 3 / 2;
    int yuyv_size = actual_width * actual_height * 2;
    
    buf_in = (uint8_t*)ALIGNED_ALLOC(64, frame_size);
    uint8_t *yuyv_buffer = (uint8_t*)ALIGNED_ALLOC(64, yuyv_size);

    if (!buf_in || !yuyv_buffer) {
        printf("ERROR: not enough memory\n");
        cleanup_video_device(video_fd);
        fclose(fout);
        return 1;
    }

    int sizeof_persist = 0, sizeof_scratch = 0, error;
    H264E_persist_t *enc = NULL;
    H264E_scratch_t *scratch = NULL;

    error = H264E_sizeof(&create_param, &sizeof_persist, &sizeof_scratch);
    if (error) {
        printf("H264E_sizeof error = %d\n", error);
        cleanup_video_device(video_fd);
        fclose(fout);
        return 1;
    }
    
    printf("Encoding %dx%d from /dev/video0 to out.264\n", actual_width, actual_height);
    printf("Target: 2MB per minute (~273 kbps)\n");
    printf("Encoder memory: persist=%d, scratch=%d\n", sizeof_persist, sizeof_scratch);
    
    enc = (H264E_persist_t *)ALIGNED_ALLOC(64, sizeof_persist);
    scratch = (H264E_scratch_t *)ALIGNED_ALLOC(64, sizeof_scratch);
    error = H264E_init(enc, &create_param);

    if (error) {
        printf("H264E_init error = %d\n", error);
        cleanup_video_device(video_fd);
        fclose(fout);
        return 1;
    }

    // Encode for approximately 1 minute (1800 frames at 30 fps)
    for (i = 0; i < 1800; i++) {
        // Read frame from video device using proper streaming
        int bytes_read = read_frame(video_fd, yuyv_buffer, yuyv_size);
        if (bytes_read <= 0) {
            printf("ERROR: Failed to read frame %d\n", i);
            break;
        }

        printf("Successfully read frame %d, bytes: %d\n", i, bytes_read);

        // Convert YUYV to YUV420
        yuyv_to_yuv420(yuyv_buffer, buf_in, actual_width, actual_height);

        yuv.yuv[0] = buf_in; yuv.stride[0] = actual_width;
        yuv.yuv[1] = buf_in + actual_width * actual_height; yuv.stride[1] = actual_width/2;
        yuv.yuv[2] = buf_in + actual_width * actual_height * 5/4; yuv.stride[2] = actual_width/2;

        run_param.frame_type = 0;
        run_param.encode_speed = 6;
        
        // Rate control for 2MB per minute
        run_param.desired_frame_bytes = target_kbps * 1000 / 8 / 30;
        run_param.qp_min = 20;
        run_param.qp_max = 40;

        error = H264E_encode(enc, scratch, &run_param, &yuv, &coded_data, &sizeof_coded_data);
        if (error) {
            printf("H264E_encode error = %d at frame %d\n", error, i);
            break;
        }

        // Write to file
        if (!fwrite(coded_data, sizeof_coded_data, 1, fout)) {
            printf("ERROR writing output file at frame %d\n", i);
            break;
        }
        
        // Print progress every 30 frames
        if (i % 30 == 0) {
            printf("Encoded frame %d, output bytes: %d\n", i, sizeof_coded_data);
        }
        
        fflush(stdout);
    }

    printf("Encoding completed. %d frames written to out.264\n", i);

    // Cleanup
    cleanup_video_device(video_fd);
    if (enc) free(enc);
    if (scratch) free(scratch);
    free(buf_in);
    free(yuyv_buffer);
    fclose(fout);
    
    return 0;
}