// smooth_fade.c
// Smooth color fade demo using SDL2
// Compile with: gcc -O2 -o smooth_fade smooth_fade.c `sdl2-config --cflags --libs`

#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>

int main(void) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        return 1;
    }

    const int winW = 800;
    const int winH = 600;
    SDL_Window *win = SDL_CreateWindow("Smooth Fade Demo", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, winW, winH, 0);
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

    // Target frame time in milliseconds for 500 fps
    const double target_fps = 5200.0;
    const double target_frame_time_ms = 1000.0 / target_fps;

    int running = 1;
    uint64_t perf_freq = SDL_GetPerformanceFrequency();
    uint64_t last_counter = SDL_GetPerformanceCounter();
    double t = 0.0;

    // Use low amplitude and low frequency to keep changes gradual
    const double hue_speed = 0.2;      // cycles per second
    const double brightness = 0.6;     // scale brightness 0..1 to avoid full white flashes

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = 0;
            if (ev.type == SDL_KEYDOWN) {
                if (ev.key.keysym.sym == SDLK_ESCAPE) running = 0;
            }
        }

        // Time delta
        uint64_t now = SDL_GetPerformanceCounter();
        double dt = (double)(now - last_counter) / (double)perf_freq;
        last_counter = now;
        if (dt > 0.05) dt = 0.05; // clamp large frame time jumps
        t += dt;

        // Compute a smooth color using sine waves for R G B
        double phase = t * hue_speed * 2.0 * M_PI;
        double r = 0.5 + 0.5 * sin(phase + 0.0);
        double g = 0.5 + 0.5 * sin(phase + 2.0);
        double b = 0.5 + 0.5 * sin(phase + 4.0);

        // Apply gentle brightness scaling to avoid extreme contrast
        r = r * brightness;
        g = g * brightness;
        b = b * brightness;

        // Convert to 0-255
        uint8_t R = (uint8_t)(r * 255.0);
        uint8_t G = (uint8_t)(g * 255.0);
        uint8_t B = (uint8_t)(b * 255.0);

        // Clear and draw full-screen rectangle
        SDL_SetRenderDrawColor(ren, R, G, B, 255);
        SDL_RenderClear(ren);

        // Example additional content: a soft, semi-transparent moving circle for motion cues
        int cx = (int)(winW * 0.5 + (winW * 0.25) * sin(t * 0.7));
        int cy = (int)(winH * 0.5 + (winH * 0.20) * cos(t * 0.9));
        int radius = 60;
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

        // Frame timing: spin-wait until target frame time elapsed if needed
        // Using high-resolution counter for precise timing
        uint64_t frame_end;
        while (1) {
            frame_end = SDL_GetPerformanceCounter();
            double elapsed_ms = (double)(frame_end - now) * 1000.0 / (double)perf_freq;
            if (elapsed_ms >= target_frame_time_ms) break;
            // small sleep to yield CPU if time remaining is large
            if (target_frame_time_ms - elapsed_ms > 1.0) SDL_Delay(1);
        }
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

