// UV Camera simulation with SDL2
// Fictional “radionullon ghosts” and “invisible romululans” visualization.
// Controls: U toggle UV, G ghosts, R romululans, Esc/Q quit.

#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include <time.h>

#define W 960
#define H 540

typedef struct {
    float x, y;
    float vx, vy;
    float phase;
    float radius;
    float intensity; // base brightness
} Ghost;

typedef struct {
    float x, y;
    float vx, vy;
    float cloakPhase;
    float outlineStrength; // visible only in UV
} Romululan;

static unsigned int rng_state = 1u;
static inline float frand() {
    rng_state = rng_state * 1664525u + 1013904223u;
    return (rng_state & 0xFFFFFF) / (float)0xFFFFFF;
}

static inline float clampf(float v, float a, float b) {
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

static inline Uint32 pack_rgb(SDL_PixelFormat *fmt, Uint8 r, Uint8 g, Uint8 b) {
    return SDL_MapRGB(fmt, r, g, b);
}

static float smoothstep(float edge0, float edge1, float x) {
    float t = clampf((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Cheap 2D value noise
static float noise2(float x, float y) {
    int xi = (int)floorf(x);
    int yi = (int)floorf(y);
    float xf = x - xi;
    float yf = y - yi;
    unsigned int h00 = (unsigned int)(xi * 374761393u + yi * 668265263u);
    unsigned int h10 = (unsigned int)((xi+1) * 374761393u + yi * 668265263u);
    unsigned int h01 = (unsigned int)(xi * 374761393u + (yi+1) * 668265263u);
    unsigned int h11 = (unsigned int)((xi+1) * 374761393u + (yi+1) * 668265263u);
    float n00 = (float)((h00 ^ (h00 >> 13)) & 0xFFFF) / 65535.0f;
    float n10 = (float)((h10 ^ (h10 >> 13)) & 0xFFFF) / 65535.0f;
    float n01 = (float)((h01 ^ (h01 >> 13)) & 0xFFFF) / 65535.0f;
    float n11 = (float)((h11 ^ (h11 >> 13)) & 0xFFFF) / 65535.0f;
    float u = xf * xf * (3.0f - 2.0f * xf);
    float v = yf * yf * (3.0f - 2.0f * yf);
    float nx0 = n00 * (1.0f - u) + n10 * u;
    float nx1 = n01 * (1.0f - u) + n11 * u;
    return nx0 * (1.0f - v) + nx1 * v;
}

// Draw a soft circular glow into pixel buffer
static void draw_glow(SDL_Surface *surf, float cx, float cy, float radius, float strength, SDL_Color col) {
    int xmin = (int)fmaxf(0.0f, floorf(cx - radius - 1));
    int xmax = (int)fminf((float)surf->w-1, ceilf(cx + radius + 1));
    int ymin = (int)fmaxf(0.0f, floorf(cy - radius - 1));
    int ymax = (int)fminf((float)surf->h-1, ceilf(cy + radius + 1));

    Uint8 *pixels = (Uint8 *)surf->pixels;
    for (int y = ymin; y <= ymax; y++) {
        Uint32 *row = (Uint32 *)(pixels + y * surf->pitch);
        for (int x = xmin; x <= xmax; x++) {
            float dx = x - cx;
            float dy = y - cy;
            float d = sqrtf(dx*dx + dy*dy);
            if (d <= radius) {
                float falloff = smoothstep(radius, 0.0f, d); // 1 at center -> 0 at edge
                float a = strength * falloff;
                Uint8 *p = (Uint8 *)&row[x];
                Uint8 r = p[surf->format->Rshift/8];
                Uint8 g = p[surf->format->Gshift/8];
                Uint8 b = p[surf->format->Bshift/8];
                // Simple additive blend, clamped
                int nr = (int)clampf(r + col.r * a, 0, 255);
                int ng = (int)clampf(g + col.g * a, 0, 255);
                int nb = (int)clampf(b + col.b * a, 0, 255);
                row[x] = SDL_MapRGB(surf->format, (Uint8)nr, (Uint8)ng, (Uint8)nb);
            }
        }
    }
}

// Draw an outline shimmer (only visible in UV)
static void draw_shimmer_outline(SDL_Surface *surf, float cx, float cy, float radius, float time, float gain) {
    int xmin = (int)fmaxf(0.0f, floorf(cx - radius - 2));
    int xmax = (int)fminf((float)surf->w-1, ceilf(cx + radius + 2));
    int ymin = (int)fmaxf(0.0f, floorf(cy - radius - 2));
    int ymax = (int)fminf((float)surf->h-1, ceilf(cy + radius + 2));

    Uint8 *pixels = (Uint8 *)surf->pixels;
    for (int y = ymin; y <= ymax; y++) {
        Uint32 *row = (Uint32 *)(pixels + y * surf->pitch);
        for (int x = xmin; x <= xmax; x++) {
            float dx = x - cx;
            float dy = y - cy;
            float d = sqrtf(dx*dx + dy*dy);
            float band = fabsf(d - radius);
            if (band < 1.5f) {
                float n = noise2(x * 0.06f + time * 0.7f, y * 0.06f - time * 0.5f);
                float s = (0.6f + 0.4f * sinf(time*3.0f + d*0.25f)) * (0.5f + 0.5f * n);
                s *= gain;
                Uint8 *p = (Uint8 *)&row[x];
                Uint8 r = p[surf->format->Rshift/8];
                Uint8 g = p[surf->format->Gshift/8];
                Uint8 b = p[surf->format->Bshift/8];
                int nr = (int)clampf(r + 100 * s, 0, 255);
                int ng = (int)clampf(g + 160 * s, 0, 255);
                int nb = (int)clampf(b + 255 * s, 0, 255); // UV bias towards blue
                row[x] = SDL_MapRGB(surf->format, (Uint8)nr, (Uint8)ng, (Uint8)nb);
            }
        }
    }
}

// Apply UV post-processing: grain, scanlines, tint, mild bloom approximation
static void apply_uv_post(SDL_Surface *surf, float time) {
    Uint8 *pixels = (Uint8 *)surf->pixels;
    for (int y = 0; y < surf->h; y++) {
        Uint32 *row = (Uint32 *)(pixels + y * surf->pitch);
        float scan = 0.94f + 0.06f * sinf((float)y * 0.2f + time * 12.0f);
        for (int x = 0; x < surf->w; x++) {
            Uint8 *p = (Uint8 *)&row[x];
            Uint8 r = p[surf->format->Rshift/8];
            Uint8 g = p[surf->format->Gshift/8];
            Uint8 b = p[surf->format->Bshift/8];

            float grain = noise2(x * 0.4f + time * 30.0f, y * 0.4f - time * 25.0f);
            float tintB = 1.10f, tintG = 1.02f, tintR = 0.95f;

            float fr = clampf(r * tintR * scan + 12.0f * (grain - 0.5f), 0.0f, 255.0f);
            float fg = clampf(g * tintG * scan + 9.0f  * (grain - 0.5f), 0.0f, 255.0f);
            float fb = clampf(b * tintB * scan + 16.0f * (grain - 0.5f), 0.0f, 255.0f);

            row[x] = SDL_MapRGB(surf->format, (Uint8)fr, (Uint8)fg, (Uint8)fb);
        }
    }
}

// Draw simple footprints (appear only in UV)
static void draw_footprints(SDL_Surface *surf, float baseX, float baseY, float time) {
    for (int i = 0; i < 8; i++) {
        float t = time * 0.8f + i * 0.7f;
        float x = baseX + sinf(t) * 30.0f + i * 18.0f;
        float y = baseY + cosf(t * 0.7f) * 6.0f + i * 12.0f;
        draw_glow(surf, x, y, 6.0f, 0.6f, (SDL_Color){60, 120, 220, 255});
    }
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow("UV Camera — Radionullon ghosts & Romululans",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, SDL_WINDOW_SHOWN);
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
    if (!tex) {
        fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    // Offscreen surface for pixel effects
    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surf) {
        fprintf(stderr, "SDL_CreateRGBSurface failed: %s\n", SDL_GetError());
        SDL_DestroyTexture(tex);
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    // Entities
    const int GHOST_COUNT = 6;
    Ghost ghosts[GHOST_COUNT];
    for (int i = 0; i < GHOST_COUNT; i++) {
        ghosts[i].x = frand() * W;
        ghosts[i].y = frand() * H;
        ghosts[i].vx = (frand() - 0.5f) * 40.0f;
        ghosts[i].vy = (frand() - 0.5f) * 40.0f;
        ghosts[i].phase = frand() * 6.28318f;
        ghosts[i].radius = 30.0f + frand() * 50.0f;
        ghosts[i].intensity = 0.35f + frand() * 0.45f;
    }

    const int ROM_COUNT = 3;
    Romululan roms[ROM_COUNT];
    for (int i = 0; i < ROM_COUNT; i++) {
        roms[i].x = frand() * W;
        roms[i].y = frand() * H;
        roms[i].vx = (frand() - 0.5f) * 50.0f;
        roms[i].vy = (frand() - 0.5f) * 50.0f;
        roms[i].cloakPhase = frand() * 6.28318f;
        roms[i].outlineStrength = 0.6f + frand() * 0.6f;
    }

    bool running = true;
    bool uvMode = true;
    bool showGhosts = true;
    bool showRoms = true;

    Uint64 t0 = SDL_GetPerformanceCounter();
    double freq = (double)SDL_GetPerformanceFrequency();
    float globalTime = 0.0f;

    while (running) {
        // Timekeeping
        Uint64 t1 = SDL_GetPerformanceCounter();
        float dt = (float)((t1 - t0) / freq);
        t0 = t1;
        if (dt > 0.05f) dt = 0.05f; // clamp for stability
        globalTime += dt;

        // Input
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            else if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_ESCAPE || k == SDLK_q) running = false;
                else if (k == SDLK_u) uvMode = !uvMode;
                else if (k == SDLK_g) showGhosts = !showGhosts;
                else if (k == SDLK_r) showRoms = !showRoms;
            }
        }

        // Update entities
        for (int i = 0; i < GHOST_COUNT; i++) {
            Ghost *g = &ghosts[i];
            g->x += g->vx * dt;
            g->y += g->vy * dt;
            g->phase += dt * (0.6f + 0.4f * sinf(i + globalTime * 0.7f));
            if (g->x < 0) { g->x = 0; g->vx = -g->vx; }
            if (g->x > W) { g->x = W; g->vx = -g->vx; }
            if (g->y < 0) { g->y = 0; g->vy = -g->vy; }
            if (g->y > H) { g->y = H; g->vy = -g->vy; }
        }
        for (int i = 0; i < ROM_COUNT; i++) {
            Romululan *r = &roms[i];
            r->x += r->vx * dt;
            r->y += r->vy * dt;
            r->cloakPhase += dt * (1.0f + 0.5f * sinf(globalTime + i));
            if (r->x < 10) { r->x = 10; r->vx = fabsf(r->vx); }
            if (r->x > W-10) { r->x = W-10; r->vx = -fabsf(r->vx); }
            if (r->y < 10) { r->y = 10; r->vy = fabsf(r->vy); }
            if (r->y > H-10) { r->y = H-10; r->vy = -fabsf(r->vy); }
        }

        // Clear to dark gray or bluish depending on mode
        SDL_FillRect(surf, NULL, SDL_MapRGB(surf->format,
            uvMode ? 6 : 12,
            uvMode ? 10 : 14,
            uvMode ? 16 : 18));

        // Background faint texture
        for (int y = 0; y < H; y += 4) {
            float t = 0.4f + 0.6f * fabsf(sinf((float)y * 0.01f + globalTime * 0.8f));
            SDL_Rect line = {0, y, W, 1};
            Uint8 c = (Uint8)(uvMode ? 8 + 18 * t : 12 + 10 * t);
            SDL_FillRect(surf, &line, SDL_MapRGB(surf->format, c, c, c));
        }

        // Draw ghosts
        if (showGhosts) {
            for (int i = 0; i < GHOST_COUNT; i++) {
                Ghost *g = &ghosts[i];
                float pulse = 0.7f + 0.3f * sinf(globalTime * 2.0f + g->phase);
                float n = noise2(g->x * 0.03f + globalTime, g->y * 0.03f - globalTime);
                float variability = 0.6f + 0.4f * n;
                float strength = g->intensity * pulse * variability;
                SDL_Color colorNormal = {180, 160, 100, 255}; // warm glow
                SDL_Color colorUV     = {60, 130, 255, 255};  // UV bias
                draw_glow(surf, g->x, g->y, g->radius, strength, uvMode ? colorUV : colorNormal);
            }
        }

        // Draw romululans
        if (showRoms) {
            for (int i = 0; i < ROM_COUNT; i++) {
                Romululan *r = &roms[i];
                float radius = 28.0f + 4.0f * sinf(r->cloakPhase * 1.7f);
                if (uvMode) {
                    // Shimmer outline and subtle internal swirl
                    draw_shimmer_outline(surf, r->x, r->y, radius, globalTime, r->outlineStrength);
                    float inner = 0.25f + 0.2f * sinf(globalTime * 3.0f + r->x * 0.1f);
                    draw_glow(surf, r->x, r->y, radius * 0.6f, inner, (SDL_Color){30, 100, 220, 255});
                    // Footprints as a hint trail
                    draw_footprints(surf, r->x - 80.0f, r->y + 12.0f, globalTime + i);
                } else {
                    // In normal view, romululans are effectively cloaked—very faint refraction hint
                    float hint = 0.06f + 0.04f * sinf(globalTime * 4.0f + i);
                    draw_glow(surf, r->x + 2.0f, r->y + 1.0f, radius, hint, (SDL_Color){20, 22, 24, 255});
                }
            }
        }

        // UV post-process
        if (uvMode) {
            apply_uv_post(surf, globalTime);
        }

        // Upload to texture and present
        void *pixels;
        int pitch;
        if (SDL_LockTexture(tex, NULL, &pixels, &pitch) == 0) {
            Uint8 *src = (Uint8 *)surf->pixels;
            Uint8 *dst = (Uint8 *)pixels;
            for (int y = 0; y < H; y++) {
                memcpy(dst + y * pitch, src + y * surf->pitch, W * 4);
            }
            SDL_UnlockTexture(tex);
        }

        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
    }

    SDL_FreeSurface(surf);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

