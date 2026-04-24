// smooth_fade_fullscreen.c
// Smooth color fade fullscreen demo using SDL2
// Targets ~500 FPS, ESC quits, transients 10x faster
// Compile with: gcc -O2 -o smooth_fade_fullscreen smooth_fade_fullscreen.c `sdl2-config --cflags --libs`

#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>

int main(void) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        return 1;
    }

    SDL_DisplayMode dm;
    if (SDL_GetCurrentDisplayMode(0, &dm) != 0) {
        fprintf(stderr, "SDL_GetCurrentDisplayMode Error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    int winW = dm.w;
    int winH = dm.h;

    SDL_Window *win = SDL_CreateWindow("Smooth Fade Fullscreen",
                                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       winW, winH, SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!ren) {
        fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    const double target_fps = 500.0;
    const double target_frame_time_ms = 1000.0 / target_fps;

    int running = 1;
    uint64_t perf_freq = SDL_GetPerformanceFrequency();
    uint64_t last_counter = SDL_GetPerformanceCounter();
    double t = 0.0;

    // Original hue_speed was 0.2 cycles/sec; make transients 10x faster -> 2.0
    const double hue_speed = 2.0;
    const double brightness = 0.6;

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = 0;
            if (ev.type == SDL_KEYDOWN) {
                if (ev.key.keysym.sym == SDLK_ESCAPE) running = 0;
            }
        }

        uint64_t now = SDL_GetPerformanceCounter();
        double dt = (double)(now - last_counter) / (double)perf_freq;
        last_counter = now;
        if (dt > 0.05) dt = 0.05;
        t += dt;

        double phase = t * hue_speed * 2.0 * M_PI;
        double r = 0.5 + 0.5 * sin(phase + 0.0);
        double g = 0.5 + 0.5 * sin(phase + 2.0);
        double b = 0.5 + 0.5 * sin(phase + 4.0);

        r *= brightness;
        g *= brightness;
        b *= brightness;

        uint8_t R = (uint8_t)(r * 255.0);
        uint8_t G = (uint8_t)(g * 255.0);
        uint8_t B = (uint8_t)(b * 255.0);

        SDL_SetRenderDrawColor(ren, R, G, B, 255);
        SDL_RenderClear(ren);

        // Semi-transparent moving circle for additional motion cues
        int cx = (int)(winW * 0.5 + (winW * 0.25) * sin(t * 0.7));
        int cy = (int)(winH * 0.5 + (winH * 0.20) * cos(t * 0.9));
        int radius = (winW < winH ? winW : winH) / 12;
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 255 - R, 255 - G, 255 - B, 80);
        for (int w = 0; w < radius; ++w) {
            int x0 = cx - w;
            int x1 = cx + w;
            for (int y = cy - w; y <= cy + w; ++y) {
                int dx = x0 - cx;
                int dy = y - cy;
                if (dx*dx + dy*dy <= w*w) {
                    SDL_RenderDrawPoint(ren, x0, y);
                    SDL_RenderDrawPoint(ren, x1, y);
                }
            }
        }

        SDL_RenderPresent(ren);

    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

