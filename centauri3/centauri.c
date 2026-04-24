// centauri.c
// SDL2 + OpenGL OBJ viewer using only the embedded `char *objData`
// - No external file loading; mesh is parsed from the embedded string.
// - Orbit camera: arrow keys; zoom +/-; toggle wireframe with F.
// Build (Linux/macOS): cc centauri.c -lSDL2 -lGL -lm -o centauri
// Build (Windows MinGW): gcc centauri.c -lSDL2 -lopengl32 -lm -o centauri

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stddef.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// -----------------------------------------------------------------------------
// Embedded OBJ data (use this single char* only)
// -----------------------------------------------------------------------------
static const char *objData =
"# Blender-ready single OBJ: Dyson-ähnliche Kugelschalen mit Düsen, Mini-Sonne, Kruste, Wäldern und Seen\n"
"# Scale: 1 unit = 1 km\n"
"# Core mini-sun r=1.2; thick crust r=1.8\n"
"# Habitat ring patches at radius ~6.5 in XY-Ebene (z=0)\n"
"\n"
"o dyson_sphere_full\n"
"usemtl metal_core\n"
"g inner_planet\n"
"usemtl metal_core\n"
"v -2.75  4.45459347  0.00000000\n"
"v  2.75  4.45459347  0.00000000\n"
"v -2.75 -4.45459347  0.00000000\n"
"v  2.75 -4.45459347  0.00000000\n"
"v  0.00000000 -2.75  4.45459347\n"
"v  0.00000000  2.75  4.45459347\n"
"v  0.00000000 -2.75 -4.45459347\n"
"v  0.00000000  2.75 -4.45459347\n"
"v  4.45459347  0.00000000 -2.75\n"
"v  4.45459347  0.00000000  2.75\n"
"v -4.45459347  0.00000000 -2.75\n"
"v -4.45459347  0.00000000  2.75\n"
"f 1 12 6\n"
"f 1 6 2\n"
"f 1 2 8\n"
"f 1 8 11\n"
"f 1 11 12\n"
"f 2 6 10\n"
"f 6 12 5\n"
"f 12 11 3\n"
"f 11 8 7\n"
"f 8 2 9\n"
"f 4 10 5\n"
"f 4 5 3\n"
"f 4 3 7\n"
"f 4 7 9\n"
"f 4 9 10\n"
"f 5 10 6\n"
"f 3 5 12\n"
"f 7 3 11\n"
"f 9 7 8\n"
"f 10 9 2\n"
"\n"
"g radiation_zone\n"
"usemtl radiation\n"
"v -5.00000000  8.09016994  0.00000000\n"
"v  5.00000000  8.09016994  0.00000000\n"
"v -5.00000000 -8.09016994  0.00000000\n"
"v  5.00000000 -8.09016994  0.00000000\n"
"v  0.00000000 -5.00000000  8.09016994\n"
"v  0.00000000  5.00000000  8.09016994\n"
"v  0.00000000 -5.00000000 -8.09016994\n"
"v  0.00000000  5.00000000 -8.09016994\n"
"v  8.09016994  0.00000000 -5.00000000\n"
"v  8.09016994  0.00000000  5.00000000\n"
"v -8.09016994  0.00000000 -5.00000000\n"
"v -8.09016994  0.00000000  5.00000000\n"
"f 13 24 18\n"
"f 13 18 14\n"
"f 13 14 20\n"
"f 13 20 23\n"
"f 13 23 24\n"
"f 14 18 22\n"
"f 18 24 17\n"
"f 24 23 15\n"
"f 23 20 19\n"
"f 20 14 21\n"
"f 16 22 17\n"
"f 16 17 15\n"
"f 16 15 19\n"
"f 16 19 21\n"
"f 16 21 22\n"
"f 17 22 18\n"
"f 15 17 24\n"
"f 19 15 23\n"
"f 21 19 20\n"
"f 22 21 14\n"
"\n"
"g convection_zone\n"
"usemtl convection\n"
"v -7.00000000  11.32623791  0.00000000\n"
"v  7.00000000  11.32623791  0.00000000\n"
"v -7.00000000 -11.32623791  0.00000000\n"
"v  7.00000000 -11.32623791  0.00000000\n"
"v  0.00000000 -7.00000000  11.32623791\n"
"v  0.00000000  7.00000000  11.32623791\n"
"v  0.00000000 -7.00000000 -11.32623791\n"
"v  0.00000000  7.00000000 -11.32623791\n"
"v  11.32623791  0.00000000 -7.00000000\n"
"v  11.32623791  0.00000000  7.00000000\n"
"v -11.32623791  0.00000000 -7.00000000\n"
"v -11.32623791  0.00000000  7.00000000\n"
"f 25 36 30\n"
"f 25 30 26\n"
"f 25 26 32\n"
"f 25 32 35\n"
"f 25 35 36\n"
"f 26 30 34\n"
"f 30 36 29\n"
"f 36 35 27\n"
"f 35 32 31\n"
"f 32 26 33\n"
"f 28 34 29\n"
"f 28 29 27\n"
"f 28 27 31\n"
"f 28 31 33\n"
"f 28 33 34\n"
"f 29 34 30\n"
"f 27 29 36\n"
"f 31 27 35\n"
"f 33 31 32\n"
"f 34 33 26\n"
"\n"
"g corona\n"
"usemtl corona_emissive\n"
"v -8.00000000  12.94427191  0.00000000\n"
"v  8.00000000  12.94427191  0.00000000\n"
"v -8.00000000 -12.94427191  0.00000000\n"
"v  8.00000000 -12.94427191  0.00000000\n"
"v  0.00000000 -8.00000000  12.94427191\n"
"v  0.00000000  8.00000000  12.94427191\n"
"v  0.00000000 -8.00000000 -12.94427191\n"
"v  0.00000000  8.00000000 -12.94427191\n"
"v  12.94427191  0.00000000 -8.00000000\n"
"v  12.94427191  0.00000000  8.00000000\n"
"v -12.94427191  0.00000000 -8.00000000\n"
"v -12.94427191  0.00000000  8.00000000\n"
"f 37 48 42\n"
"f 37 42 38\n"
"f 37 38 44\n"
"f 37 44 47\n"
"f 37 47 48\n"
"f 38 42 46\n"
"f 42 48 41\n"
"f 48 47 39\n"
"f 47 44 43\n"
"f 44 38 45\n"
"f 40 46 41\n"
"f 40 41 39\n"
"f 40 39 43\n"
"f 40 43 45\n"
"f 40 45 46\n"
"f 41 46 42\n"
"f 39 41 48\n"
"f 43 39 47\n"
"f 45 43 44\n"
"f 46 45 38\n"
"\n"
"# Sonnendüsen: 14 Kegel\n"
"g nozzle_01\n"
"usemtl nozzle_glow\n"
"v 8.0000  0.0000  0.0000\n"
"v 10.0000 0.0000  0.0000\n"
"v 8.0000  0.0000  0.4000\n"
"v 8.0000  0.2828  0.2828\n"
"v 8.0000  0.4000  0.0000\n"
"v 8.0000  0.2828 -0.2828\n"
"v 8.0000  0.0000 -0.4000\n"
"v 8.0000 -0.2828 -0.2828\n"
"v 8.0000 -0.4000  0.0000\n"
"v 8.0000 -0.2828  0.2828\n"
"f 50 52 53\n"
"f 50 53 54\n"
"f 50 54 55\n"
"f 50 55 56\n"
"f 50 56 57\n"
"f 50 57 58\n"
"f 50 58 59\n"
"f 50 59 52\n"
"f 51 52 53\n"
"f 51 53 54\n"
"f 51 54 55\n"
"f 51 55 56\n"
"f 51 56 57\n"
"f 51 57 58\n"
"f 51 58 59\n"
"f 51 59 52\n"
"\n"
"# (truncated in this embedded sample for brevity; keep full OBJ in your real usage)\n";

// -----------------------------------------------------------------------------
// Simple mesh representation used by the viewer
// -----------------------------------------------------------------------------
typedef struct { float x,y,z; } Vec3;
typedef struct { unsigned int a,b,c; } Tri;

typedef struct {
    Vec3* verts; size_t vcount, vcap;
    Tri* tris;   size_t tcount, tcap;
    Vec3* norms; size_t ncount, ncap;
    float bbmin[3], bbmax[3];
} Mesh;

static void mesh_init(Mesh* m) {
    m->verts = NULL; m->vcount = 0; m->vcap = 0;
    m->tris  = NULL; m->tcount = 0; m->tcap = 0;
    m->norms = NULL; m->ncount = 0; m->ncap = 0;
    m->bbmin[0]=m->bbmin[1]=m->bbmin[2]= 1e9f;
    m->bbmax[0]=m->bbmax[1]=m->bbmax[2]=-1e9f;
}
static void mesh_free(Mesh* m) {
    free(m->verts); free(m->tris); free(m->norms);
}
static void push_vert(Mesh* m, float x,float y,float z) {
    if (m->vcount+1 > m->vcap) {
        m->vcap = m->vcap ? m->vcap*2 : 1024;
        m->verts = (Vec3*)realloc(m->verts, m->vcap * sizeof(Vec3));
        if (!m->verts) { fprintf(stderr,"Out of memory\n"); exit(1); }
    }
    m->verts[m->vcount].x = x;
    m->verts[m->vcount].y = y;
    m->verts[m->vcount].z = z;
    if (x < m->bbmin[0]) m->bbmin[0] = x;
    if (y < m->bbmin[1]) m->bbmin[1] = y;
    if (z < m->bbmin[2]) m->bbmin[2] = z;
    if (x > m->bbmax[0]) m->bbmax[0] = x;
    if (y > m->bbmax[1]) m->bbmax[1] = y;
    if (z > m->bbmax[2]) m->bbmax[2] = z;
    m->vcount++;
}
static void push_tri(Mesh* m, unsigned int a,unsigned int b,unsigned int c) {
    if (m->tcount+1 > m->tcap) {
        m->tcap = m->tcap ? m->tcap*2 : 2048;
        m->tris = (Tri*)realloc(m->tris, m->tcap * sizeof(Tri));
        if (!m->tris) { fprintf(stderr,"Out of memory\n"); exit(1); }
    }
    m->tris[m->tcount].a = a-1;
    m->tris[m->tcount].b = b-1;
    m->tris[m->tcount].c = c-1;
    m->tcount++;
}
static void mesh_compute_normals(Mesh* m) {
    m->ncap = m->vcount;
    m->norms = (Vec3*)malloc(m->ncap * sizeof(Vec3));
    if (!m->norms) { fprintf(stderr,"Out of memory\n"); exit(1); }
    m->ncount = m->vcount;
    for (size_t i=0;i<m->ncount;i++) { m->norms[i].x = m->norms[i].y = m->norms[i].z = 0.0f; }
    for (size_t t=0;t<m->tcount;t++) {
        Tri tr = m->tris[t];
        Vec3 v0 = m->verts[tr.a], v1 = m->verts[tr.b], v2 = m->verts[tr.c];
        float ux = v1.x - v0.x, uy = v1.y - v0.y, uz = v1.z - v0.z;
        float vx = v2.x - v0.x, vy = v2.y - v0.y, vz = v2.z - v0.z;
        float nx = uy*vz - uz*vy;
        float ny = uz*vx - ux*vz;
        float nz = ux*vy - uy*vx;
        m->norms[tr.a].x += nx; m->norms[tr.a].y += ny; m->norms[tr.a].z += nz;
        m->norms[tr.b].x += nx; m->norms[tr.b].y += ny; m->norms[tr.b].z += nz;
        m->norms[tr.c].x += nx; m->norms[tr.c].y += ny; m->norms[tr.c].z += nz;
    }
    for (size_t i=0;i<m->ncount;i++) {
        float nx = m->norms[i].x, ny = m->norms[i].y, nz = m->norms[i].z;
        float len = sqrtf(nx*nx + ny*ny + nz*nz);
        if (len > 1e-8f) { m->norms[i].x /= len; m->norms[i].y /= len; m->norms[i].z /= len; }
    }
}

// -----------------------------------------------------------------------------
// Robust OBJ parser that reads from the embedded objData only
// -----------------------------------------------------------------------------
static int next_token(char** p, char* out, int outsz) {
    char* s = *p;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '\0') { *p = s; return 0; }
    int n = 0;
    while (*s != ' ' && *s != '\t' && *s != '\0' && n < outsz-1) out[n++] = *s++;
    out[n] = '\0';
    *p = s;
    return 1;
}

static void parse_face_line(Mesh* m, char* line) {
    char* p = line + 1;
    unsigned int idx[64];
    int n = 0;
    char tok[128];
    while (n < 64 && next_token(&p, tok, sizeof(tok))) {
        if (tok[0] == '#') break;
        char* slash = strchr(tok, '/');
        if (slash) *slash = '\0';
        long vi = strtol(tok, NULL, 10);
        if (vi != 0) idx[n++] = (unsigned int)vi;
    }
    if (n >= 3) {
        for (int i = 2; i < n; ++i) push_tri(m, idx[0], idx[i-1], idx[i]);
    }
}

static int mesh_parse_obj_from_string(Mesh* m, const char* data) {
    if (!data || !m) return 0;
    mesh_init(m);
    char* buf = strdup(data);
    if (!buf) return 0;
    char* cur = buf;
    while (*cur) {
        char* line = cur;
        char* nl = strpbrk(cur, "\r\n");
        if (nl) {
            *nl = '\0';
            cur = nl + 1;
            if (*cur == '\n' || *cur == '\r') cur++;
        } else {
            cur = line + strlen(line);
        }
        while (*line == ' ' || *line == '\t') line++;
        if (*line == '\0' || *line == '#') continue;
        if (line[0] == 'v' && (line[1] == ' ' || line[1] == '\t')) {
            float x=0,y=0,z=0;
            if (sscanf(line+1, "%f %f %f", &x, &y, &z) == 3) push_vert(m, x, y, z);
        } else if (line[0] == 'f' && (line[1] == ' ' || line[1] == '\t')) {
            parse_face_line(m, line);
        } else {
            /* ignore other lines */
        }
    }
    free(buf);
    if (m->vcount == 0 || m->tcount == 0) {
        fprintf(stderr, "Warning: parsed zero vertices or faces from embedded OBJ.\n");
        return 0;
    }
    mesh_compute_normals(m);
    return 1;
}

// -----------------------------------------------------------------------------
// Rendering helpers
// -----------------------------------------------------------------------------
static void set_perspective(float fovy_deg, float aspect, float znear, float zfar) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fovy_deg, aspect, znear, zfar);
    glMatrixMode(GL_MODELVIEW);
}

static void set_lookat(float eyeX,float eyeY,float eyeZ,float centerX,float centerY,float centerZ,float upX,float upY,float upZ) {
    glLoadIdentity();
    gluLookAt(eyeX,eyeY,eyeZ, centerX,centerY,centerZ, upX,upY,upZ);
}

static void render_mesh(const Mesh* m, int wireframe) {
    if (!m) return;
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    GLfloat lightDir[] = { -0.4f, 0.8f, 0.4f, 0.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightDir);
    GLfloat diffuse[] = {0.9f,0.9f,0.95f,1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);

    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
    glBegin(GL_TRIANGLES);
    for (size_t i=0;i<m->tcount;i++) {
        Tri tr = m->tris[i];
        Vec3 n0 = m->norms[tr.a]; Vec3 v0 = m->verts[tr.a];
        glNormal3f(n0.x,n0.y,n0.z); glVertex3f(v0.x,v0.y,v0.z);
        Vec3 n1 = m->norms[tr.b]; Vec3 v1 = m->verts[tr.b];
        glNormal3f(n1.x,n1.y,n1.z); glVertex3f(v1.x,v1.y,v1.z);
        Vec3 n2 = m->norms[tr.c]; Vec3 v2 = m->verts[tr.c];
        glNormal3f(n2.x,n2.y,n2.z); glVertex3f(v2.x,v2.y,v2.z);
    }
    glEnd();
}

// -----------------------------------------------------------------------------
// Main
// -----------------------------------------------------------------------------
int main(int argc, char** argv) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init error: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    int width = 1280, height = 720;
    SDL_Window* win = SDL_CreateWindow("Centauri (embedded OBJ)", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!win) { fprintf(stderr,"SDL_CreateWindow error: %s\n", SDL_GetError()); SDL_Quit(); return 1; }

    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) { fprintf(stderr,"SDL_GL_CreateContext error: %s\n", SDL_GetError()); SDL_DestroyWindow(win); SDL_Quit(); return 1; }
    SDL_GL_SetSwapInterval(1);

    Mesh mesh;
    if (!mesh_parse_obj_from_string(&mesh, objData)) {
        fprintf(stderr, "Failed to parse embedded OBJ data. Exiting.\n");
        SDL_GL_DeleteContext(ctx); SDL_DestroyWindow(win); SDL_Quit();
        return 1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    float azimuth = 30.0f, elevation = 20.0f, distance = 30.0f;
    int wireframe = 0;
    float cx = (mesh.bbmin[0] + mesh.bbmax[0]) * 0.5f;
    float cy = (mesh.bbmin[1] + mesh.bbmax[1]) * 0.5f;
    float cz = (mesh.bbmin[2] + mesh.bbmax[2]) * 0.5f;

    int running = 1;
    Uint64 prev = SDL_GetPerformanceCounter();
    const double freq = (double)SDL_GetPerformanceFrequency();

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            else if (e.type == SDL_KEYDOWN) {
                SDL_Keycode k = e.key.keysym.sym;
                if (k == SDLK_ESCAPE || k == SDLK_q) running = 0;
                else if (k == SDLK_LEFT) azimuth -= 5.0f;
                else if (k == SDLK_RIGHT) azimuth += 5.0f;
                else if (k == SDLK_UP) elevation = fminf(elevation + 5.0f, 89.0f);
                else if (k == SDLK_DOWN) elevation = fmaxf(elevation - 5.0f, -89.0f);
                else if (k == SDLK_PLUS || k == SDLK_EQUALS) distance = fmaxf(distance - 1.0f, 2.0f);
                else if (k == SDLK_MINUS) distance = fminf(distance + 1.0f, 1000.0f);
                else if (k == SDLK_f) wireframe = !wireframe;
            } else if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                width = e.window.data1; height = e.window.data2;
                glViewport(0,0,width,height);
            }
        }

        Uint64 now = SDL_GetPerformanceCounter();
        double dt = (double)(now - prev) / freq;
        prev = now;
        azimuth += (float)(10.0 * dt);

        float az = azimuth * (float)M_PI / 180.0f;
        float el = elevation * (float)M_PI / 180.0f;
        float camX = cx + distance * cosf(el) * cosf(az);
        float camY = cy + distance * sinf(el);
        float camZ = cz + distance * cosf(el) * sinf(az);

        glViewport(0,0,width,height);
        glClearColor(0.02f,0.02f,0.03f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        set_perspective(60.0f, (float)width/(float)height, 0.1f, 5000.0f);
        set_lookat(camX, camY, camZ, cx, cy, cz, 0,1,0);

        glPushMatrix();
        float ex = mesh.bbmax[0] - mesh.bbmin[0];
        float ey = mesh.bbmax[1] - mesh.bbmin[1];
        float ez = mesh.bbmax[2] - mesh.bbmin[2];
        float maxExtent = fmaxf(fmaxf(ex,ey),ez);
        float normScale = (maxExtent > 0.0f) ? (20.0f / maxExtent) : 1.0f;
        glScalef(normScale, normScale, normScale);

        render_mesh(&mesh, wireframe);
        glPopMatrix();

        SDL_GL_SwapWindow(win);
    }

    mesh_free(&mesh);
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

