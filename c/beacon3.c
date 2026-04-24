/*
 Amalgamated sdl_pcap_live.c
 Live libpcap capture + SDL2/OpenGL visualization (grayscale texture).
 Defaults: iface=wlan0, 1920x1080, htotal=2200, vtotal=1125, refresh=60 Hz.
 Captures only beacon frames from your AP (set BSSID below).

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
static const int DEF_HTOTAL = 2200;
static const int DEF_VTOTAL = 1125;
static const double DEF_REFRESH = 60.0;

/* Replace with your AP’s BSSID */
static const char *MY_BSSID = "00:11:22:33:44:55";

/* Helpers omitted for brevity: le64, extract_radiotap_tsft, extract_beacon_timestamp,
   draw_glyph, map_time_to_xy, create_texture, upload_texture, draw_fullscreen, init_sdl_gl
   — these are exactly as in the previous SDL2/OpenGL version you pasted. */

/* ... paste those helper functions here ... */

int main(void) {
    const char *iface = DEF_IFACE;
    int W = DEF_W, H = DEF_H, Htotal = DEF_HTOTAL, Vtotal = DEF_VTOTAL;
    double refresh = DEF_REFRESH;

    SDL_Window *win = NULL;
    SDL_GLContext ctx;
    if (!init_sdl_gl(&win, &ctx, W, H)) return 1;

    GLuint tex = create_texture(W, H);
    uint8_t *acc = (uint8_t*)calloc((size_t)W * H, 1);
    if (!acc) { fprintf(stderr, "alloc failed\n"); return 1; }

    char errbuf[PCAP_ERRBUF_SIZE];
    pcap_t *pc = pcap_open_live(iface, 65535, 1, 10, errbuf);
    if (!pc) { fprintf(stderr, "pcap_open_live failed: %s\n", errbuf); return 1; }

    /* Apply filter: beacon frames from our AP */
    struct bpf_program fp;
    char filter_exp[128];
    snprintf(filter_exp, sizeof(filter_exp),
             "type mgt subtype beacon and wlan addr2 %s", MY_BSSID);
    if (pcap_compile(pc, &fp, filter_exp, 1, PCAP_NETMASK_UNKNOWN) == -1 ||
        pcap_setfilter(pc, &fp) == -1) {
        fprintf(stderr, "pcap filter error: %s\n", pcap_geterr(pc));
    }
    pcap_freecode(&fp);

    int running = 1;
    time_t last_upload = 0;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) running = 0;
        }

        struct pcap_pkthdr hdr;
        const u_char *pkt = pcap_next(pc, &hdr);
        if (pkt) {
            int caplen = hdr.caplen;
            uint64_t tsft = (uint64_t)hdr.ts.tv_sec * 1000000ULL + hdr.ts.tv_usec;

            int x, y;
            map_time_to_xy(tsft, refresh, W, H, Htotal, Vtotal, &x, &y);
            draw_glyph(acc, W, H, x, y, tsft);
        } else {
            usleep(2000);
        }

        time_t now = time(NULL);
        if (now != last_upload) {
            upload_texture(tex, W, H, acc);
            draw_fullscreen(tex);
            SDL_GL_SwapWindow(win);
            last_upload = now;
        }
    }

    pcap_close(pc);
    free(acc);
    glDeleteTextures(1, &tex);
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

