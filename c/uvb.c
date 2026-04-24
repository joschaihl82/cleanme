// uvb_ghost_cam.c
// High-speed V4L2 + SDL2 pipeline with "UV ghost" visualization.
// Note: Real UVB capture requires UV-sensitive sensor + UV-pass optics.
// Compile: gcc uvb_ghost_cam.c -o uvb_ghost_cam $(sdl2-config --cflags --libs)

#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include <SDL2/SDL.h>

#define WIDTH 640
#define HEIGHT 480
#define BUFFER_COUNT 4
#define CLAMP8(x) ((x)<0?0:((x)>255?255:(x)))

typedef struct { void *start; size_t length; } Buffer;

static int xioctl(int fd, int request, void *arg) {
    int r; do { r = ioctl(fd, request, arg); } while (r == -1 && errno == EINTR);
    return r;
}

static void request_fps(int fd, unsigned int fps) {
    struct v4l2_streamparm sp = {0};
    sp.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (xioctl(fd, VIDIOC_G_PARM, &sp) == -1) return;
    sp.parm.capture.timeperframe.numerator = 1;
    sp.parm.capture.timeperframe.denominator = fps;
    xioctl(fd, VIDIOC_S_PARM, &sp); // best-effort
}

// YUYV -> RGB24 (fixed-point BT.601)
static void yuyv_to_rgb(uint8_t *yuyv, uint8_t *rgb, int w, int h) {
    for (int i = 0; i < w*h; i += 2) {
        int y0 = yuyv[2*i+0], u = yuyv[2*i+1], y1 = yuyv[2*i+2], v = yuyv[2*i+3];
        int c0 = y0 - 16, c1 = y1 - 16, d = u - 128, e = v - 128;
        int r0 = (298*c0 + 409*e + 128) >> 8;
        int g0 = (298*c0 - 100*d - 208*e + 128) >> 8;
        int b0 = (298*c0 + 516*d + 128) >> 8;
        int r1 = (298*c1 + 409*e + 128) >> 8;
        int g1 = (298*c1 - 100*d - 208*e + 128) >> 8;
        int b1 = (298*c1 + 516*d + 128) >> 8;
        rgb[3*i+0]     = CLAMP8(r0); rgb[3*i+1]     = CLAMP8(g0); rgb[3*i+2]     = CLAMP8(b0);
        rgb[3*(i+1)+0] = CLAMP8(r1); rgb[3*(i+1)+1] = CLAMP8(g1); rgb[3*(i+1)+2] = CLAMP8(b1);
    }
}

// Luma
static inline int luma3(const uint8_t *p) { return (77*p[0] + 150*p[1] + 29*p[2]) >> 8; }

// Sobel edges (simple)
static void sobel_edges(uint8_t *rgb, uint8_t *edges, int w, int h) {
    memset(edges, 0, w*h);
    for (int y = 1; y < h-1; y++) {
        for (int x = 1; x < w-1; x++) {
            int idx = (y*w + x)*3;
            int Yr = luma3(&rgb[idx+3]), Yl = luma3(&rgb[idx-3]);
            int Yu = luma3(&rgb[idx-3*w]), Yd = luma3(&rgb[idx+3*w]);
            int mag = abs(Yr - Yl) + abs(Yd - Yu);
            edges[y*w + x] = (uint8_t)(mag > 255 ? 255 : mag);
        }
    }
}

// Motion mask from difference on luma
static void motion_mask(uint8_t *cur, uint8_t *prev, uint8_t *mask, int w, int h, int thresh) {
    for (int i = 0; i < w*h; i++) {
        int idx = 3*i;
        int dc = luma3(&cur[idx]) - luma3(&prev[idx]);
        int d = dc < 0 ? -dc : dc;
        mask[i] = (d > thresh) ? (uint8_t)CLAMP8(d*2) : 0;
    }
}

// Bloom: threshold + small spread
static void bloom(uint8_t *rgb, uint8_t *tmp, int w, int h, int threshold, float strength) {
    memset(tmp, 0, w*h*3);
    for (int y = 1; y < h-1; y++) {
        for (int x = 1; x < w-1; x++) {
            int idx = (y*w + x)*3;
            int Y = luma3(&rgb[idx]);
            if (Y > threshold) {
                for (int ky = -1; ky <= 1; ky++) {
                    for (int kx = -1; kx <= 1; kx++) {
                        int nidx = ((y+ky)*w + (x+kx))*3;
                        tmp[nidx+0] = CLAMP8(tmp[nidx+0] + (int)(rgb[idx+0]*strength*0.25f));
                        tmp[nidx+1] = CLAMP8(tmp[nidx+1] + (int)(rgb[idx+1]*strength*0.25f));
                        tmp[nidx+2] = CLAMP8(tmp[nidx+2] + (int)(rgb[idx+2]*strength*0.25f));
                    }
                }
            }
        }
    }
    for (int i = 0; i < w*h; i++) {
        int idx = 3*i;
        rgb[idx]   = CLAMP8(rgb[idx]   + tmp[idx]);
        rgb[idx+1] = CLAMP8(rgb[idx+1] + tmp[idx+1]);
        rgb[idx+2] = CLAMP8(rgb[idx+2] + tmp[idx+2]);
    }
}

// Grain/glitch driven by motion energy
static void grain_and_glitch(uint8_t *rgb, uint8_t *motion, int w, int h, float base_grain) {
    long energy = 0;
    for (int i = 0; i < w*h; i++) energy += motion[i];
    float e = (float)energy / (float)(w*h*255);
    float grain = base_grain + e * 0.25f;
    uint32_t seed = (uint32_t)SDL_GetTicks();
    for (int y = 0; y < h; y++) {
        uint8_t band = ((seed >> (y % 24)) & 1) ? (uint8_t)(e*90) : 0;
        for (int x = 0; x < w; x++) {
            int idx = (y*w + x)*3;
            seed = 1664525u * seed + 1013904223u;
            int n = (int)((((seed >> 24) & 0xFF) - 128) * grain);
            rgb[idx+0] = CLAMP8(rgb[idx+0] + n + band/3);
            rgb[idx+1] = CLAMP8(rgb[idx+1] + n);
            rgb[idx+2] = CLAMP8(rgb[idx+2] + n + band);
        }
    }
}

// Core "UV ghost" visualization
static void uv_ghost(uint8_t *cur, uint8_t *accum, uint8_t *edges, uint8_t *motion,
                     int w, int h, float persist, float edge_intensity,
                     int uv_thresh, int use_motion) {
    for (int i = 0; i < w*h; i++) {
        int idx = 3*i;
        int r = (int)(persist*accum[idx]   + (1.0f - persist)*cur[idx]);
        int g = (int)(persist*accum[idx+1] + (1.0f - persist)*cur[idx+1]);
        int b = (int)(persist*accum[idx+2] + (1.0f - persist)*cur[idx+2]);

        if (use_motion) {
            int m = motion[i];
            r = CLAMP8(r + (m * 3) / 8);
            g = CLAMP8(g + (m * 2) / 8);
            b = CLAMP8(b + (m * 3) / 8);
        }

        int Y = (77*r + 150*g + 29*b) >> 8;
        if (Y > uv_thresh) { // UV "band" — push into eerie magenta/blue
            r = CLAMP8(r + 30);
            g = CLAMP8(g - 10);
            b = CLAMP8(b + 60);
        } else if (Y < 60) { // deep shadow cool-down
            r >>= 1; g = g * 3 / 8; b = (b >> 1) + 18;
        }

        int glow = (int)(edge_intensity * edges[i]);
        r = CLAMP8(r + glow);
        g = CLAMP8(g + glow/2);
        b = CLAMP8(b + glow);

        accum[idx]   = (uint8_t)r;
        accum[idx+1] = (uint8_t)g;
        accum[idx+2] = (uint8_t)b;
    }
}

static void draw_overlay(SDL_Renderer *ren, int show_hud, float fps,
                         int e, int p, int m, int b, int g, int uv_thresh,
                         float persist, float edge_intensity, float bloom_strength) {
    if (!show_hud) return;
    SDL_SetRenderDrawColor(ren, 20, 20, 20, 160);
    SDL_Rect panel = {10, 10, 330, 120};
    SDL_RenderFillRect(ren, &panel);

    SDL_SetRenderDrawColor(ren, 200, 255, 220, 255);
    // FPS
    int fpsLen = (int)(fps > 120 ? 120 : fps);
    SDL_Rect fpsBar = {20, 20, fpsLen*2, 8};
    SDL_RenderFillRect(ren, &fpsBar);
    // Toggles
    SDL_Rect tE = {20, 40, e?20:10, 8}; SDL_RenderFillRect(ren, &tE);
    SDL_Rect tP = {50, 40, p?20:10, 8}; SDL_RenderFillRect(ren, &tP);
    SDL_Rect tM = {80, 40, m?20:10, 8}; SDL_RenderFillRect(ren, &tM);
    SDL_Rect tB = {110,40, b?20:10, 8}; SDL_RenderFillRect(ren, &tB);
    SDL_Rect tG = {140,40, g?20:10, 8}; SDL_RenderFillRect(ren, &tG);
    // Sliders
    SDL_Rect sPersist = {20, 60, (int)(persist*220), 6}; SDL_RenderFillRect(ren, &sPersist);
    SDL_Rect sEdge    = {20, 75, (int)(edge_intensity*70), 6}; SDL_RenderFillRect(ren, &sEdge);
    SDL_Rect sBloom   = {20, 90, (int)(bloom_strength*140), 6}; SDL_RenderFillRect(ren, &sBloom);
    // UV threshold bar
    SDL_Rect sUV = {20, 105, uv_thresh, 6}; SDL_RenderFillRect(ren, &sUV);
}

int main(int argc, char **argv) {
    const char *devname = (argc > 1) ? argv[1] : "/dev/video0";
    int fd = open(devname, O_RDWR | O_NONBLOCK);
    if (fd < 0) { perror("open video"); return 1; }

    struct v4l2_capability cap;
    if (xioctl(fd, VIDIOC_QUERYCAP, &cap) == -1) { perror("VIDIOC_QUERYCAP"); return 1; }
    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE) || !(cap.capabilities & V4L2_CAP_STREAMING)) {
        fprintf(stderr, "Device not suitable\n"); return 1;
    }

    // Format
    struct v4l2_format fmt = {0};
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = WIDTH;
    fmt.fmt.pix.height = HEIGHT;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;
    if (xioctl(fd, VIDIOC_S_FMT, &fmt) == -1) { perror("VIDIOC_S_FMT"); return 1; }

    // Request high FPS (best-effort)
    request_fps(fd, 60);

    // Buffers
    struct v4l2_requestbuffers req = {0};
    req.count = BUFFER_COUNT;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;
    if (xioctl(fd, VIDIOC_REQBUFS, &req) == -1 || req.count < 2) { perror("VIDIOC_REQBUFS"); return 1; }

    Buffer buffers[BUFFER_COUNT];
    for (unsigned int i = 0; i < req.count; i++) {
        struct v4l2_buffer buf = {0};
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;
        if (xioctl(fd, VIDIOC_QUERYBUF, &buf) == -1) { perror("VIDIOC_QUERYBUF"); return 1; }
        buffers[i].length = buf.length;
        buffers[i].start = mmap(NULL, buf.length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, buf.m.offset);
        if (buffers[i].start == MAP_FAILED) { perror("mmap"); return 1; }
    }

    for (unsigned int i = 0; i < req.count; i++) {
        struct v4l2_buffer buf = {0};
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;
        if (xioctl(fd, VIDIOC_QBUF, &buf) == -1) { perror("VIDIOC_QBUF"); return 1; }
    }

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (xioctl(fd, VIDIOC_STREAMON, &type) == -1) { perror("VIDIOC_STREAMON"); return 1; }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) { fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }
    SDL_Window *win = SDL_CreateWindow("UVB Ghost Camera (Visualization)",
                                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       WIDTH, HEIGHT, SDL_WINDOW_SHOWN);
    if (!win) { fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); return 1; }
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) { fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError()); return 1; }
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);
    if (!tex) { fprintf(stderr, "SDL_CreateTexture: %s\n", SDL_GetError()); return 1; }

    uint8_t *rgb     = (uint8_t*)malloc(WIDTH*HEIGHT*3);
    uint8_t *accum   = (uint8_t*)malloc(WIDTH*HEIGHT*3);
    uint8_t *prev    = (uint8_t*)malloc(WIDTH*HEIGHT*3);
    uint8_t *edges   = (uint8_t*)malloc(WIDTH*HEIGHT);
    uint8_t *motion  = (uint8_t*)malloc(WIDTH*HEIGHT);
    uint8_t *tmp3    = (uint8_t*)malloc(WIDTH*HEIGHT*3);
    memset(accum, 0, WIDTH*HEIGHT*3);
    memset(prev,  0, WIDTH*HEIGHT*3);

    int quit = 0, show_edges = 1, show_persist = 1, show_motion = 1, use_bloom = 1, use_grain = 1, show_hud = 1;
    float persist = 0.80f, edge_intensity = 1.20f, bloom_strength = 0.9f;
    int uv_thresh = 180;
    int motion_thresh = 8;

    uint32_t lastTicks = SDL_GetTicks();
    float fps = 0.0f;

    while (!quit) {
        struct v4l2_buffer buf = {0};
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;

        if (xioctl(fd, VIDIOC_DQBUF, &buf) == -1) {
            if (errno == EAGAIN) { SDL_Delay(1); }
            else { perror("VIDIOC_DQBUF"); break; }
        } else {
            yuyv_to_rgb((uint8_t*)buffers[buf.index].start, rgb, WIDTH, HEIGHT);

            if (show_edges) sobel_edges(rgb, edges, WIDTH, HEIGHT);
            else memset(edges, 0, WIDTH*HEIGHT);

            motion_mask(rgb, prev, motion, WIDTH, HEIGHT, motion_thresh);

            uv_ghost(rgb, accum, edges, motion, WIDTH, HEIGHT,
                     show_persist ? persist : 0.0f, edge_intensity, uv_thresh, show_motion);

            if (use_bloom) bloom(accum, tmp3, WIDTH, HEIGHT, uv_thresh, bloom_strength);
            if (use_grain) grain_and_glitch(accum, motion, WIDTH, HEIGHT, 0.06f);

            SDL_UpdateTexture(tex, NULL, accum, WIDTH*3);
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
            SDL_RenderClear(ren);
            SDL_RenderCopy(ren, tex, NULL, NULL);

            uint32_t now = SDL_GetTicks();
            uint32_t dt = now - lastTicks;
            lastTicks = now;
            fps = dt ? (1000.0f / (float)dt) : fps;

            draw_overlay(ren, show_hud, fps, show_edges, show_persist, show_motion,
                         use_bloom, use_grain, uv_thresh, persist, edge_intensity, bloom_strength);

            SDL_RenderPresent(ren);

            if (xioctl(fd, VIDIOC_QBUF, &buf) == -1) { perror("VIDIOC_QBUF"); break; }

            memcpy(prev, rgb, WIDTH*HEIGHT*3); // keep raw for motion mask
        }

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) quit = 1;
            else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE: quit = 1; break;
                    case SDLK_e: show_edges = !show_edges; break;
                    case SDLK_p: show_persist = !show_persist; break;
                    case SDLK_m: show_motion = !show_motion; break;
                    case SDLK_b: use_bloom = !use_bloom; break;
                    case SDLK_g: use_grain = !use_grain; break;
                    case SDLK_h: show_hud = !show_hud; break;

                    case SDLK_u: persist = (persist < 0.98f) ? persist + 0.02f : 0.98f; break;
                    case SDLK_j: persist = (persist > 0.0f) ? persist - 0.02f : 0.0f; break;
                    case SDLK_i: edge_intensity += 0.1f; break;
                    case SDLK_k: edge_intensity = (edge_intensity > 0.1f) ? edge_intensity - 0.1f : 0.1f; break;
                    case SDLK_o: bloom_strength += 0.1f; break;
                    case SDLK_l: bloom_strength = (bloom_strength > 0.1f) ? bloom_strength - 0.1f : 0.1f; break;
                    case SDLK_t: uv_thresh = (uv_thresh < 240) ? uv_thresh + 5 : 240; break;
                    case SDLK_y: uv_thresh = (uv_thresh > 40) ? uv_thresh - 5 : 40; break;
                }
            }
        }
    }

    free(rgb); free(accum); free(prev); free(edges); free(motion); free(tmp3);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();

    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    xioctl(fd, VIDIOC_STREAMOFF, &type);
    for (unsigned int i = 0; i < req.count; i++) munmap(buffers[i].start, buffers[i].length);
    close(fd);
    return 0;
}

