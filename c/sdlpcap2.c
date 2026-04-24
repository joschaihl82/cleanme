/*
 sdl_pcap_live.c
 Live libpcap capture + SDL2/OpenGL visualization (grayscale texture).
 Default params: iface=wlan0, 1920x1080, htotal=2200, vtotal=1125, refresh=60.0 Hz

 Build: gcc -O2 -std=c11 -o sdl_pcap_live sdl_pcap_live.c -lpcap -lSDL2 -lm -lGL
 Usage: sudo ./sdl_pcap_live
*/

#include <pcap.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <unistd.h>

#define GLW 8
#define GLH 8

/* Defaults */
static const char *DEF_IFACE = "wlan0";
static const int DEF_W = 1920;
static const int DEF_H = 1080;
static const int DEF_HTOTAL = 220;
static const int DEF_VTOTAL = 1125;
static const double DEF_REFRESH = 10.0;

/* Safe little-endian 64-bit read */
static inline uint64_t le64(const uint8_t *b) {
    return (uint64_t)b[0] | ((uint64_t)b[1]<<8) | ((uint64_t)b[2]<<16) | ((uint64_t)b[3]<<24)
         | ((uint64_t)b[4]<<32) | ((uint64_t)b[5]<<40) | ((uint64_t)b[6]<<48) | ((uint64_t)b[7]<<56);
}

/* Minimal Radiotap TSFT extractor: single present-word, TSFT at start.
   Returns 1 if TSFT extracted; sets *rt_len_out to radiotap header length. */
static int extract_radiotap_tsft(const uint8_t *buf, int len, uint64_t *tsft_out, int *rt_len_out) {
    if (len < 8) return 0;
    uint16_t it_len = buf[2] | (buf[3]<<8);
    if (it_len > len || it_len < 8) return 0;
    uint32_t present = buf[4] | (buf[5]<<8) | (buf[6]<<16) | (buf[7]<<24);
    const uint8_t *cur = buf + 8;
    *rt_len_out = it_len;
    if (present & 0x1) { /* TSFT bit */
        if (it_len < 16) return 0;
        *tsft_out = le64(cur);
        return 1;
    }
    return 0;
}

/* Extract 802.11 Beacon/Probe Response timestamp from management body. */
static int extract_beacon_timestamp(const uint8_t *frame, int len, uint64_t *ts_out) {
    if (len < 24 + 8) return 0;
    uint16_t fc = frame[0] | (frame[1]<<8);
    uint16_t type = (fc >> 2) & 0x3;
    uint16_t subtype = (fc >> 4) & 0xF;
    if (type != 0) return 0;            /* not management */
    if (!(subtype == 8 || subtype == 5)) return 0; /* Beacon or Probe Response */
    const uint8_t *body = frame + 24;   /* assume 24-byte mgmt header */
    *ts_out = le64(body);
    return 1;
}

/* Draw an 8x8 glyph of bits (low 64 bits) into acc buffer */
static void draw_glyph(uint8_t *acc, int W, int H, int cx, int cy, uint64_t bits) {
    int gx = cx - GLW/2;
    int gy = cy - GLH/2;
    for (int y = 0; y < GLH; ++y) {
        for (int x = 0; x < GLW; ++x) {
            int bx = x + y*GLW;
            if (!((bits >> bx) & 1ULL)) continue;
            int px = gx + x, py = gy + y;
            if (px < 0 || px >= W || py < 0 || py >= H) continue;
            int idx = py * W + px;
            int v = acc[idx] + 32;
            acc[idx] = (uint8_t)(v > 255 ? 255 : v);
        }
    }
}

/* Map microsecond timestamp to X,Y using modeline (approximate active vs total). */
static void map_time_to_xy(uint64_t ts_us, double refresh, int Hdisp, int Vdisp, int Htotal, int Vtotal, int *outx, int *outy) {
    double t_s = (double)ts_us * 1e-6;
    double frame_period = 1.0 / refresh;
    double t_mod = fmod(t_s, frame_period);
    if (t_mod < 0) t_mod += frame_period;
    double s = t_mod / frame_period;          /* 0..1 within frame */
    double scan_y_total = s * (double)Vtotal; /* vertical phase */
    double scan_line = floor(scan_y_total);
    double frac_h = scan_y_total - scan_line;

    int Ytotal = (int)scan_line;
    double y_norm = (double)Ytotal / (double)Vtotal;
    int y_active = (int)round(y_norm * Vdisp);
    int x_active = (int)round(frac_h * (double)Hdisp);

    if (x_active < 0) x_active = 0; if (x_active >= Hdisp) x_active = Hdisp - 1;
    if (y_active < 0) y_active = 0; if (y_active >= Vdisp) y_active = Vdisp - 1;
    *outx = x_active; *outy = y_active;
}

/* OpenGL helpers */
static GLuint create_texture(int W, int H) {
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, W, H, 0, GL_RED, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
#ifdef GL_CLAMP
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
#else
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
#endif
    return tex;
}

static void upload_texture(GLuint tex, int W, int H, const uint8_t *acc) {
    glBindTexture(GL_TEXTURE_2D, tex);
#ifdef GL_TEXTURE_SWIZZLE_RGBA
    GLint swizzleMask[] = {GL_RED, GL_RED, GL_RED, GL_ONE};
    glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask);
#endif
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, W, H, GL_RED, GL_UNSIGNED_BYTE, acc);
}

/* Draw full-screen textured quad */
static void draw_fullscreen(GLuint tex) {
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, tex);

    glBegin(GL_QUADS);
        glTexCoord2f(0.f, 0.f); glVertex2f(-1.f, -1.f);
        glTexCoord2f(1.f, 0.f); glVertex2f( 1.f, -1.f);
        glTexCoord2f(1.f, 1.f); glVertex2f( 1.f,  1.f);
        glTexCoord2f(0.f, 1.f); glVertex2f(-1.f,  1.f);
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

/* Initialize SDL2 + OpenGL */
static int init_sdl_gl(SDL_Window **win_out, SDL_GLContext *ctx_out, int W, int H) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init error: %s\n", SDL_GetError());
        return 0;
    }
    /* Request compatibility profile for immediate-mode GL */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window *win = SDL_CreateWindow("Live Packet Timestamp Visualization",
                                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow error: %s\n", SDL_GetError());
        SDL_Quit();
        return 0;
    }
    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) {
        fprintf(stderr, "SDL_GL_CreateContext error: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 0;
    }
    SDL_GL_SetSwapInterval(1); /* vsync if available */

    *win_out = win;
    *ctx_out = ctx;

    /* Basic GL state */
    glViewport(0, 0, W, H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glClearColor(0.f, 0.f, 0.f, 1.f);

    return 1;
}

int main(void) {
    /* Defaults */
    const char *iface = DEF_IFACE;
    int W = DEF_W, H = DEF_H, Htotal = DEF_HTOTAL, Vtotal = DEF_VTOTAL;
    double refresh = DEF_REFRESH;

    /* SDL2 + OpenGL init */
    SDL_Window *win = NULL;
    SDL_GLContext ctx;
    if (!init_sdl_gl(&win, &ctx, W, H)) return 1;

    /* Create GL texture and accumulator buffer */
    GLuint tex = create_texture(W, H);
    uint8_t *acc = (uint8_t*)calloc((size_t)W * H, 1);
    if (!acc) {
        fprintf(stderr, "alloc failed\n");
        SDL_GL_DeleteContext(ctx); SDL_DestroyWindow(win); SDL_Quit();
        return 1;
    }

    /* libpcap live capture */
    char errbuf[PCAP_ERRBUF_SIZE];
    pcap_t *pc = pcap_open_live(iface, 65535, 1, 10, errbuf);
    if (!pc) {
        fprintf(stderr, "pcap_open_live failed: %s\n", errbuf);
        free(acc);
        SDL_GL_DeleteContext(ctx); SDL_DestroyWindow(win); SDL_Quit();
        return 1;
    }

    /* Optional: set a filter for beacons (commented out by default) */
    /* struct bpf_program fp;
    if (pcap_compile(pc, &fp, "type mgt subtype beacon", 1, PCAP_NETMASK_UNKNOWN) != -1) {
        pcap_setfilter(pc, &fp); pcap_freecode(&fp);
    } */

    int running = 1;
    time_t last_upload = 0;

    while (running) {
        /* Handle SDL events */
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) running = 0;
        }

        /* Capture one packet */
        struct pcap_pkthdr hdr;
        const u_char *pkt = pcap_next(pc, &hdr);
        if (pkt) {
            int caplen = hdr.caplen;
            uint64_t tsft = 0;
            int got_ts = 0, rt_len = 0;

            /* Try radiotap TSFT */
            if (caplen >= 8) got_ts = extract_radiotap_tsft(pkt, caplen, &tsft, &rt_len);

            /* Fallback to beacon/probe response timestamp */
            if (!got_ts) {
                const uint8_t *frame = pkt;
                int flen = caplen;
                if (caplen >= 4) {
                    uint16_t rtlen_guess = pkt[2] | (pkt[3] << 8);
                    if (rtlen_guess > 0 && rtlen_guess < caplen) {
                        frame = pkt + rtlen_guess;
                        flen = caplen - rtlen_guess;
                    }
                }
                if (extract_beacon_timestamp(frame, flen, &tsft)) got_ts = 1;
            }

            /* If still no timestamp, use capture ts (microseconds) */
            if (!got_ts) {
                tsft = (uint64_t)hdr.ts.tv_sec * 1000000ULL + (uint64_t)hdr.ts.tv_usec;
            }

            /* Map and draw */
            int x, y;
            map_time_to_xy(tsft, refresh, W, H, Htotal, Vtotal, &x, &y);
            draw_glyph(acc, W, H, x, y, tsft);
        } else {
            /* Brief sleep to avoid busy loop if no packet */
            usleep(2000);
        }

        /* Upload texture and render once per second (or when enough updates) */
        time_t now = time(NULL);
        if (now != last_upload) {
            upload_texture(tex, W, H, acc);
            draw_fullscreen(tex);
            SDL_GL_SwapWindow(win);
            last_upload = now;
        }
    }

    /* Final frame */
    upload_texture(tex, W, H, acc);
    draw_fullscreen(tex);
    SDL_GL_SwapWindow(win);

    /* Cleanup */
    pcap_close(pc);
    free(acc);
    glDeleteTextures(1, &tex);
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

