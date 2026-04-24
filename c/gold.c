// SDL2 Edge Detector + Highlight Filters
// Fictional overlays: Dark Energy (UV edge accent) and Gold Au Quantum Rays (golden gradient glow).
// Controls: E toggle edges, D toggle dark-energy UV, A toggle gold rays, N normal view, Space cycle, Esc/Q quit.

#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>

#define W 960
#define H 540

typedef struct {
    bool showEdges;
    bool showDark;
    bool showGold;
    int mode; // 0 normal, 1 edges, 2 dark, 3 gold, 4 mixed
} Flags;

static unsigned int rng_state = 123456789u;
static inline float frand(void) {
    rng_state = rng_state * 1664525u + 1013904223u;
    return (rng_state & 0xFFFFFF) / (float)0xFFFFFF;
}

// Simple scene: procedural gradients + blobs to feed the filter
static void draw_scene(SDL_Surface *surf, float t) {
    Uint8 *pix = (Uint8 *)surf->pixels;
    for (int y = 0; y < surf->h; y++) {
        Uint32 *row = (Uint32 *)(pix + y * surf->pitch);
        for (int x = 0; x < surf->w; x++) {
            float fx = (float)x / surf->w;
            float fy = (float)y / surf->h;
            float band = 0.5f + 0.5f * sinf(8.0f * fx + 6.0f * fy + t * 0.8f);
            float swirl = 0.5f + 0.5f * sinf(10.0f * (fx*fx + fy*fy) + t * 1.3f);
            Uint8 r = (Uint8)(30 + 160 * band);
            Uint8 g = (Uint8)(20 + 140 * swirl);
            Uint8 b = (Uint8)(40 + 180 * (0.5f + 0.5f * sinf(6.0f * fx - 7.0f * fy + t)));
            row[x] = SDL_MapRGB(surf->format, r, g, b);
        }
    }
    // Add a few moving blobs
    for (int i = 0; i < 5; i++) {
        float cx = fmodf((float)(i*173) + t * (40.0f + 12.0f*i), (float)W);
        float cy = fmodf((float)(i*97) + t * (30.0f + 18.0f*i), (float)H);
        int radius = 30 + i*8;
        for (int y = (int)fmaxf(0, cy - radius - 2); y < (int)fminf(H, cy + radius + 2); y++) {
            Uint32 *row = (Uint32 *)(pix + y * surf->pitch);
            for (int x = (int)fmaxf(0, cx - radius - 2); x < (int)fminf(W, cx + radius + 2); x++) {
                float dx = x - cx, dy = y - cy;
                float d = sqrtf(dx*dx + dy*dy);
                if (d < radius) {
                    float fall = 1.0f - d / radius;
                    Uint8 r, g, b;
                    SDL_GetRGB(row[x], surf->format, &r, &g, &b);
                    int nr = (int)fminf(255.0f, r + 60 * fall);
                    int ng = (int)fminf(255.0f, g + 30 * fall);
                    int nb = (int)fminf(255.0f, b + 20 * fall);
                    row[x] = SDL_MapRGB(surf->format, (Uint8)nr, (Uint8)ng, (Uint8)nb);
                }
            }
        }
    }
}

// Sobel edge detection on ARGB8888 surface -> magnitude in [0,255]
static void sobel_edges(SDL_Surface *src, SDL_Surface *dst) {
    Uint8 *sp = (Uint8 *)src->pixels;
    Uint8 *dp = (Uint8 *)dst->pixels;
    int w = src->w, h = src->h;

    // Precompute grayscale
    Uint8 *gray = (Uint8 *)malloc(w * h);
    if (!gray) return;
    for (int y = 0; y < h; y++) {
        Uint32 *row = (Uint32 *)(sp + y * src->pitch);
        for (int x = 0; x < w; x++) {
            Uint8 r, g, b;
            SDL_GetRGB(row[x], src->format, &r, &g, &b);
            gray[y*w + x] = (Uint8)(0.2126f*r + 0.7152f*g + 0.0722f*b);
        }
    }

    for (int y = 1; y < h-1; y++) {
        Uint32 *drow = (Uint32 *)(dp + y * dst->pitch);
        for (int x = 1; x < w-1; x++) {
            int g00 = gray[(y-1)*w + (x-1)], g01 = gray[(y-1)*w + x], g02 = gray[(y-1)*w + (x+1)];
            int g10 = gray[y*w + (x-1)],     g11 = gray[y*w + x],     g12 = gray[y*w + (x+1)];
            int g20 = gray[(y+1)*w + (x-1)], g21 = gray[(y+1)*w + x], g22 = gray[(y+1)*w + (x+1)];

            int gx = -g00 + g02 - 2*g10 + 2*g12 - g20 + g22;
            int gy = -g00 - 2*g01 - g02 + g20 + 2*g21 + g22;
            float mag = fminf(255.0f, sqrtf((float)(gx*gx + gy*gy)) / 2.0f);

            drow[x] = SDL_MapRGB(dst->format, (Uint8)mag, (Uint8)mag, (Uint8)mag);
        }
    }

    // Borders: copy from src grayscale
    for (int x = 0; x < w; x++) {
        ((Uint32 *)(dp + 0 * dst->pitch))[x] = SDL_MapRGB(dst->format, gray[x], gray[x], gray[x]);
        ((Uint32 *)(dp + (h-1) * dst->pitch))[x] = SDL_MapRGB(dst->format, gray[(h-1)*w + x], gray[(h-1)*w + x], gray[(h-1)*w + x]);
    }
    for (int y = 0; y < h; y++) {
        ((Uint32 *)(dp + y * dst->pitch))[0] = SDL_MapRGB(dst->format, gray[y*w], gray[y*w], gray[y*w]);
        ((Uint32 *)(dp + y * dst->pitch))[w-1] = SDL_MapRGB(dst->format, gray[y*w + (w-1)], gray[y*w + (w-1)], gray[y*w + (w-1)]);
    }

    free(gray);
}

// “Dark energy” overlay: accentuate strong edges with UV-blue hue and scan shimmer
static void overlay_dark_energy(SDL_Surface *base, SDL_Surface *edges, float t, float gain) {
    Uint8 *bp = (Uint8 *)base->pixels;
    Uint8 *ep = (Uint8 *)edges->pixels;
    for (int y = 0; y < base->h; y++) {
        Uint32 *brow = (Uint32 *)(bp + y * base->pitch);
        Uint32 *erow = (Uint32 *)(ep + y * edges->pitch);
        float scan = 0.92f + 0.08f * sinf(y * 0.25f + t * 10.0f);
        for (int x = 0; x < base->w; x++) {
            Uint8 br, bg, bb, er, eg, eb;
            SDL_GetRGB(brow[x], base->format, &br, &bg, &bb);
            SDL_GetRGB(erow[x], edges->format, &er, &eg, &eb);
            float e = er / 255.0f; // edge strength
            float glow = gain * e * scan;
            int nr = (int)fminf(255.0f, br + 40 * glow);
            int ng = (int)fminf(255.0f, bg + 80 * glow);
            int nb = (int)fminf(255.0f, bb + 160 * glow);
            brow[x] = SDL_MapRGB(base->format, (Uint8)nr, (Uint8)ng, (Uint8)nb);
        }
    }
}

// “Gold Au quantum rays” overlay: emphasize smooth gradients with golden hue
static void overlay_gold_rays(SDL_Surface *base, float t, float gain) {
    Uint8 *bp = (Uint8 *)base->pixels;
    for (int y = 0; y < base->h; y++) {
        Uint32 *brow = (Uint32 *)(bp + y * base->pitch);
        float wave = 0.5f + 0.5f * sinf(t * 2.5f + y * 0.015f);
        for (int x = 0; x < base->w; x++) {
            Uint8 r, g, b;
            SDL_GetRGB(brow[x], base->format, &r, &g, &b);
            // Gradient proxy: local luminance variance via tiny offsets (cheap)
            int xm = x > 0 ? x - 1 : x;
            int xp = x < base->w-1 ? x + 1 : x;
            Uint8 rL, gL, bL, rR, gR, bR;
            SDL_GetRGB(((Uint32 *)(bp + y * base->pitch))[xm], base->format, &rL, &gL, &bL);
            SDL_GetRGB(((Uint32 *)(bp + y * base->pitch))[xp], base->format, &rR, &gR, &bR);
            float lum = 0.2126f*r + 0.7152f*g + 0.0722f*b;
            float lumL = 0.2126f*rL + 0.7152f*gL + 0.0722f*bL;
            float lumR = 0.2126f*rR + 0.7152f*gR + 0.0722f*bR;
            float grad = fmaxf(0.0f, 1.0f - fabsf(lumR - lumL) / 255.0f); // smoother areas -> stronger gold
            float glow = gain * grad * (0.7f + 0.3f * wave);
            int nr = (int)fminf(255.0f, r + (int)(180 * glow));
            int ng = (int)fminf(255.0f, g + (int)(120 * glow));
            int nb = (int)fminf(255.0f, b + (int)(40  * glow));
            brow[x] = SDL_MapRGB(base->format, (Uint8)nr, (Uint8)ng, (Uint8)nb);
        }
    }
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow("Edge Highlighter — Dark Energy & Gold Au Rays",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, SDL_WINDOW_SHOWN);
    if (!win) { fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError()); SDL_Quit(); return 1; }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) { fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError()); SDL_DestroyWindow(win); SDL_Quit(); return 1; }

    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
    if (!tex) { fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError()); SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); SDL_Quit(); return 1; }

    SDL_Surface *scene = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Surface *edges = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!scene || !edges) {
        fprintf(stderr, "SDL_CreateRGBSurface failed: %s\n", SDL_GetError());
        if (scene) SDL_FreeSurface(scene);
        if (edges) SDL_FreeSurface(edges);
        SDL_DestroyTexture(tex); SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); SDL_Quit(); return 1;
    }

    Flags flags = { .showEdges = true, .showDark = true, .showGold = true, .mode = 4 };
    Uint64 t0 = SDL_GetPerformanceCounter();
    double freq = (double)SDL_GetPerformanceFrequency();
    float time = 0.0f;
    bool running = true;

    while (running) {
        Uint64 t1 = SDL_GetPerformanceCounter();
        float dt = (float)((t1 - t0) / freq);
        t0 = t1;
        if (dt > 0.05f) dt = 0.05f;
        time += dt;

        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            else if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_ESCAPE || k == SDLK_q) running = false;
                else if (k == SDLK_e) flags.showEdges = !flags.showEdges;
                else if (k == SDLK_d) flags.showDark = !flags.showDark;
                else if (k == SDLK_a) flags.showGold = !flags.showGold;
                else if (k == SDLK_n) flags.mode = 0;
                else if (k == SDLK_SPACE) flags.mode = (flags.mode + 1) % 5;
            }
        }

        // 1) Draw base scene
        draw_scene(scene, time);

        // 2) Compute edges
        sobel_edges(scene, edges);

        // 3) Compose according to flags/mode
        // Start from a copy of scene
        SDL_Surface *frame = scene;

        bool wantEdges = flags.showEdges || flags.mode == 1 || flags.mode == 4;
        bool wantDark  = flags.showDark  || flags.mode == 2 || flags.mode == 4;
        bool wantGold  = flags.showGold  || flags.mode == 3 || flags.mode == 4;

        if (wantEdges) {
            // Blend edges as neutral overlay to visualize structure
            Uint8 *bp = (Uint8 *)frame->pixels;
            Uint8 *ep = (Uint8 *)edges->pixels;
            for (int y = 0; y < frame->h; y++) {
                Uint32 *brow = (Uint32 *)(bp + y * frame->pitch);
                Uint32 *erow = (Uint32 *)(ep + y * edges->pitch);
                for (int x = 0; x < frame->w; x++) {
                    Uint8 br, bg, bb, er, eg, eb;
                    SDL_GetRGB(brow[x], frame->format, &br, &bg, &bb);
                    SDL_GetRGB(erow[x], edges->format, &er, &eg, &eb);
                    float e = er / 255.0f;
                    int nr = (int)fminf(255.0f, br + 50 * e);
                    int ng = (int)fminf(255.0f, bg + 50 * e);
                    int nb = (int)fminf(255.0f, bb + 50 * e);
                    brow[x] = SDL_MapRGB(frame->format, (Uint8)nr, (Uint8)ng, (Uint8)nb);
                }
            }
        }

        if (wantDark) {
            overlay_dark_energy(frame, edges, time, 1.0f);
        }

        if (wantGold) {
            overlay_gold_rays(frame, time, 0.9f);
        }

        // Upload to texture
        void *pixels; int pitch;
        if (SDL_LockTexture(tex, NULL, &pixels, &pitch) == 0) {
            Uint8 *src = (Uint8 *)frame->pixels;
            Uint8 *dst = (Uint8 *)pixels;
            for (int y = 0; y < H; y++) {
                memcpy(dst + y * pitch, src + y * frame->pitch, W * 4);
            }
            SDL_UnlockTexture(tex);
        }

        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
    }

    SDL_FreeSurface(scene);
    SDL_FreeSurface(edges);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

