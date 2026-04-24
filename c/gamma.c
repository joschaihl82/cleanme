// gamma_ghost_viewer.c
// Real-time visualization of gamma-like events with spectral "ghost" effects.
// Ingests events (x,y,energy) from a device or simulates them if none provided.
// Compile: gcc gamma_ghost_viewer.c -o gamma_ghost_viewer $(sdl2-config --cflags --libs)

#define _DEFAULT_SOURCE
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define W 800
#define H 600
#define CLAMP8(x) ((x)<0?0:((x)>255?255:(x)))

typedef struct {
    float x, y;   // normalized 0..1
    float e;      // energy (scaled)
    float life;   // 0..1 fade
    float vx, vy; // drift
} EventSprite;

typedef struct {
    EventSprite *data;
    int count;
    int cap;
} SpritePool;

static void pool_init(SpritePool *p, int cap) {
    p->data = (EventSprite*)malloc(sizeof(EventSprite) * cap);
    p->count = 0; p->cap = cap;
}
static void pool_free(SpritePool *p) { free(p->data); }
static void pool_add(SpritePool *p, float x, float y, float e) {
    if (p->count >= p->cap) return;
    EventSprite s;
    s.x = x; s.y = y;
    s.e = e;
    s.life = 1.0f;
    s.vx = ((rand() % 200) - 100) / 6000.0f;
    s.vy = ((rand() % 200) - 100) / 6000.0f;
    p->data[p->count++] = s;
}

static void draw_bloom(SDL_Renderer *ren, int cx, int cy, int radius, SDL_Color col, float strength) {
    // Simple radial falloff bloom
    int r2 = radius*radius;
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    for (int y = cy - radius; y <= cy + radius; y++) {
        if (y < 0 || y >= H) continue;
        for (int x = cx - radius; x <= cx + radius; x++) {
            if (x < 0 || x >= W) continue;
            int dx = x - cx, dy = y - cy;
            int d2 = dx*dx + dy*dy;
            if (d2 <= r2) {
                float f = 1.0f - (float)d2 / (float)r2;
                Uint8 a = (Uint8)(CLAMP8((int)(255 * strength * f)));
                SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, a);
                SDL_RenderDrawPoint(ren, x, y);
            }
        }
    }
}

static SDL_Color spectral_color(float energy, int use_lut) {
    // Map energy -> color: cooled magenta/blue or toxic green depending on LUT
    float e = energy;
    if (!use_lut) return (SDL_Color){ 220, 220, 220, 255 };
    int r = CLAMP8((int)(120 + 150 * e));
    int g = CLAMP8((int)(60  + 40  * (1.0f - e)));
    int b = CLAMP8((int)(160 + 180 * e));
    return (SDL_Color){ r, g, b, 255 };
}

static void draw_hud(SDL_Renderer *ren, int show_hud, float fps, float persist, float glow, int use_bloom, int use_lut, int use_grain) {
    if (!show_hud) return;
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 20, 20, 30, 170);
    SDL_Rect panel = (SDL_Rect){10, 10, 300, 110};
    SDL_RenderFillRect(ren, &panel);

    SDL_SetRenderDrawColor(ren, 200, 255, 220, 255);
    // FPS bar
    int fpsLen = (int)(fps > 120 ? 120 : fps);
    SDL_Rect fpsBar = (SDL_Rect){20, 20, fpsLen*2, 8};
    SDL_RenderFillRect(ren, &fpsBar);
    // Toggles
    SDL_Rect tBloom = (SDL_Rect){20, 40, use_bloom?20:10, 8}; SDL_RenderFillRect(ren, &tBloom);
    SDL_Rect tLut   = (SDL_Rect){50, 40, use_lut?20:10, 8};   SDL_RenderFillRect(ren, &tLut);
    SDL_Rect tGrain = (SDL_Rect){80, 40, use_grain?20:10, 8}; SDL_RenderFillRect(ren, &tGrain);
    // Sliders
    SDL_Rect sPersist = (SDL_Rect){20, 60, (int)(persist*220), 6}; SDL_RenderFillRect(ren, &sPersist);
    SDL_Rect sGlow    = (SDL_Rect){20, 75, (int)(glow*120), 6};   SDL_RenderFillRect(ren, &sGlow);
}

static int read_event(FILE *f, float *x, float *y, float *e) {
    char line[128];
    if (!f) return 0;
    if (!fgets(line, sizeof(line), f)) return 0;
    float fx=0, fy=0, fe=0;
    if (sscanf(line, "%f %f %f", &fx, &fy, &fe) == 3) {
        if (fx < 0) fx = 0; if (fx > 1) fx = 1;
        if (fy < 0) fy = 0; if (fy > 1) fy = 1;
        if (fe < 0) fe = 0; if (fe > 1) fe = 1;
        *x = fx; *y = fy; *e = fe;
        return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    srand((unsigned)time(NULL));

    FILE *dev = NULL;
    if (argc > 1) {
        dev = fopen(argv[1], "r");
        if (!dev) {
            fprintf(stderr, "Warning: could not open device stream '%s'; using simulation.\n", argv[1]);
        }
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *win = SDL_CreateWindow("Gamma Ghost Viewer",
                                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       W, H, SDL_WINDOW_SHOWN);
    if (!win) { fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); return 1; }
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) { fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError()); return 1; }

    SpritePool pool; pool_init(&pool, 4096);

    int quit = 0;
    float persist = 0.85f;   // trail decay
    float glow = 0.9f;       // bloom strength
    int use_bloom = 1;
    int use_lut = 1;
    int use_grain = 1;
    int show_hud = 1;

    Uint32 last = SDL_GetTicks();
    float fps = 0.0f;

    while (!quit) {
        // Input events
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) quit = 1;
            else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE: quit = 1; break;
                    case SDLK_UP:    persist = (persist < 0.98f) ? persist + 0.02f : 0.98f; break;
                    case SDLK_DOWN:  persist = (persist > 0.40f) ? persist - 0.02f : 0.40f; break;
                    case SDLK_RIGHT: glow = glow + 0.1f; break;
                    case SDLK_LEFT:  glow = (glow > 0.2f) ? glow - 0.1f : 0.2f; break;
                    case SDLK_e:     use_lut = !use_lut; break;
                    case SDLK_b:     use_bloom = !use_bloom; break;
                    case SDLK_g:     use_grain = !use_grain; break;
                    case SDLK_c:     SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren); pool.count = 0; break;
                    case SDLK_h:     show_hud = !show_hud; break;
                }
            }
        }

        // Read real device event if available
        float ex=0, ey=0, ee=0;
        int got = 0;
        if (dev) { got = read_event(dev, &ex, &ey, &ee); }
        if (!got) {
            // Simulate: random bursts with varying energy
            int burst = (rand() % 100) < 12; // occasional cluster
            int n = burst ? (3 + rand() % 8) : (rand() % 2);
            for (int i = 0; i < n; i++) {
                ex = (float)(rand() % W) / (float)W;
                ey = (float)(rand() % H) / (float)H;
                ee = (float)(rand() % 100) / 100.0f;
                pool_add(&pool, ex, ey, ee);
            }
        } else {
            pool_add(&pool, ex, ey, ee);
        }

        // Fade background slightly for trails (persistence)
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, (Uint8)(255 * (1.0f - persist)));
        SDL_Rect full = {0, 0, W, H};
        SDL_RenderFillRect(ren, &full);

        // Update and draw sprites
        for (int i = 0; i < pool.count; i++) {
            EventSprite *s = &pool.data[i];
            s->x += s->vx; s->y += s->vy;
            if (s->x < 0) s->x = 0; if (s->x > 1) s->x = 1;
            if (s->y < 0) s->y = 0; if (s->y > 1) s->y = 1;
            s->life *= 0.98f; // decay
            if (s->life < 0.02f) { // remove by swapping with last
                pool.data[i] = pool.data[pool.count-1];
                pool.count--;
                i--;
                continue;
            }

            int cx = (int)(s->x * (float)W);
            int cy = (int)(s->y * (float)H);
            float energy = s->e;
            SDL_Color col = spectral_color(energy, use_lut);

            // core hit
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, (Uint8)(CLAMP8((int)(220 * s->life))));
            SDL_Rect dot = { cx - 1, cy - 1, 3, 3 };
            SDL_RenderFillRect(ren, &dot);

            // bloom
            if (use_bloom) {
                float strength = glow * (0.5f + energy * 0.8f) * s->life;
                int radius = 6 + (int)(energy * 16);
                draw_bloom(ren, cx, cy, radius, col, strength);
            }

            // grain pulses (subtle)
            if (use_grain) {
                Uint32 t = SDL_GetTicks();
                int pulse = ((t/33 + cy) % 5 == 0) ? 1 : 0;
                if (pulse) {
                    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 24);
                    SDL_RenderDrawLine(ren, 0, cy, W-1, cy);
                }
            }
        }

        // HUD and present
        Uint32 now = SDL_GetTicks();
        Uint32 dt = now - last; last = now;
        fps = dt ? (1000.0f / (float)dt) : fps;

        draw_hud(ren, show_hud, fps, persist, glow, use_bloom, use_lut, use_grain);
        SDL_RenderPresent(ren);
    }

    pool_free(&pool);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    if (dev) fclose(dev);
    return 0;
}

