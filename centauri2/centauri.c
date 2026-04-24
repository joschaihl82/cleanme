// centauri.c
// SDL2 + OpenGL OBJ Viewer mit eingebettetem Dyson-Modell, robustem OBJ-Parser,
// Orbit-Kamera (Pfeiltasten), Zoom (+/-), optional Wireframe (F).
// Build:
//  - Linux/macOS: cc centauri.c -lSDL2 -lGL -lm -o viewer
//  - Windows (MinGW): gcc centauri.c -lSDL2 -lopengl32 -lm -o viewer
// Controls:
//  - Links/Rechts: Azimut
//  - Hoch/Runter: Elevation
//  - +/-: Zoom
//  - F: Wireframe umschalten
//  - Esc/Q: Beenden

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ------------------------------------------------------------
// Eingebettetes OBJ (amalgamiertes Modell aus vorheriger Antwort)
// ------------------------------------------------------------
static const char* objData =
"# Blender-ready single OBJ: Dyson-ähnliche Kugelschalen mit Düsen, Mini-Sonne, Kruste, Wäldern und Seen\n"
"# Scale: 1 unit = 1 km\n"
"# Core mini-sun r=1.2; thick crust r=1.8\n"
"# Habitat ring patches at radius ~6.5 in XY-Ebene (z=0)\n"
"\n"
"o dyson_sphere_full\n"
"\n"
"usemtl metal_core\n"
"\n"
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
"g nozzle_02\n"
"usemtl nozzle_glow\n"
"v -8.0000  0.0000  0.0000\n"
"v -10.0000 0.0000  0.0000\n"
"v -8.0000  0.0000  0.4000\n"
"v -8.0000  0.2828  0.2828\n"
"v -8.0000  0.4000  0.0000\n"
"v -8.0000  0.2828 -0.2828\n"
"v -8.0000  0.0000 -0.4000\n"
"v -8.0000 -0.2828 -0.2828\n"
"v -8.0000 -0.4000  0.0000\n"
"v -8.0000 -0.2828  0.2828\n"
"f 60 62 63\n"
"f 60 63 64\n"
"f 60 64 65\n"
"f 60 65 66\n"
"f 60 66 67\n"
"f 60 67 68\n"
"f 60 68 69\n"
"f 60 69 62\n"
"f 61 62 63\n"
"f 61 63 64\n"
"f 61 64 65\n"
"f 61 65 66\n"
"f 61 66 67\n"
"f 61 67 68\n"
"f 61 68 69\n"
"f 61 69 62\n"
"\n"
"g nozzle_03\n"
"usemtl nozzle_glow\n"
"v 0.0000  8.0000  0.0000\n"
"v 0.0000 10.0000  0.0000\n"
"v 0.0000  8.0000  0.4000\n"
"v 0.2828  8.0000  0.2828\n"
"v 0.4000  8.0000  0.0000\n"
"v 0.2828  8.0000 -0.2828\n"
"v 0.0000  8.0000 -0.4000\n"
"v -0.2828 8.0000 -0.2828\n"
"v -0.4000 8.0000  0.0000\n"
"v -0.2828 8.0000  0.2828\n"
"f 70 72 73\n"
"f 70 73 74\n"
"f 70 74 75\n"
"f 70 75 76\n"
"f 70 76 77\n"
"f 70 77 78\n"
"f 70 78 79\n"
"f 70 79 72\n"
"f 71 72 73\n"
"f 71 73 74\n"
"f 71 74 75\n"
"f 71 75 76\n"
"f 71 76 77\n"
"f 71 77 78\n"
"f 71 78 79\n"
"f 71 79 72\n"
"\n"
"g nozzle_04\n"
"usemtl nozzle_glow\n"
"v 0.0000 -8.0000  0.0000\n"
"v 0.0000 -10.0000  0.0000\n"
"v 0.0000 -8.0000  0.4000\n"
"v 0.2828 -8.0000  0.2828\n"
"v 0.4000 -8.0000  0.0000\n"
"v 0.2828 -8.0000 -0.2828\n"
"v 0.0000 -8.0000 -0.4000\n"
"v -0.2828 -8.0000 -0.2828\n"
"v -0.4000 -8.0000  0.0000\n"
"v -0.2828 -8.0000  0.2828\n"
"f 80 82 83\n"
"f 80 83 84\n"
"f 80 84 85\n"
"f 80 85 86\n"
"f 80 86 87\n"
"f 80 87 88\n"
"f 80 88 89\n"
"f 80 89 82\n"
"f 81 82 83\n"
"f 81 83 84\n"
"f 81 84 85\n"
"f 81 85 86\n"
"f 81 86 87\n"
"f 81 87 88\n"
"f 81 88 89\n"
"f 81 89 82\n"
"\n"
"g nozzle_05\n"
"usemtl nozzle_glow\n"
"v 0.0000  0.0000  8.0000\n"
"v 0.0000  0.0000 10.0000\n"
"v 0.4000  0.0000  8.0000\n"
"v 0.2828  0.2828  8.0000\n"
"v 0.0000  0.4000  8.0000\n"
"v -0.2828 0.2828  8.0000\n"
"v -0.4000 0.0000  8.0000\n"
"v -0.2828 -0.2828 8.0000\n"
"v 0.0000 -0.4000  8.0000\n"
"v 0.2828 -0.2828 8.0000\n"
"f 90 92 93\n"
"f 90 93 94\n"
"f 90 94 95\n"
"f 90 95 96\n"
"f 90 96 97\n"
"f 90 97 98\n"
"f 90 98 99\n"
"f 90 99 92\n"
"f 91 92 93\n"
"f 91 93 94\n"
"f 91 94 95\n"
"f 91 95 96\n"
"f 91 96 97\n"
"f 91 97 98\n"
"f 91 98 99\n"
"f 91 99 92\n"
"\n"
"g nozzle_06\n"
"usemtl nozzle_glow\n"
"v 0.0000  0.0000 -8.0000\n"
"v 0.0000  0.0000 -10.0000\n"
"v 0.4000  0.0000 -8.0000\n"
"v 0.2828  0.2828 -8.0000\n"
"v 0.0000  0.4000 -8.0000\n"
"v -0.2828 0.2828 -8.0000\n"
"v -0.4000 0.0000 -8.0000\n"
"v -0.2828 -0.2828 -8.0000\n"
"v 0.0000 -0.4000 -8.0000\n"
"v 0.2828 -0.2828 -8.0000\n"
"f 100 102 103\n"
"f 100 103 104\n"
"f 100 104 105\n"
"f 100 105 106\n"
"f 100 106 107\n"
"f 100 107 108\n"
"f 100 108 109\n"
"f 100 109 102\n"
"f 101 102 103\n"
"f 101 103 104\n"
"f 101 104 105\n"
"f 101 105 106\n"
"f 101 106 107\n"
"f 101 107 108\n"
"f 101 108 109\n"
"f 101 109 102\n"
"\n"
"g nozzle_07\n"
"usemtl nozzle_glow\n"
"v 4.6188 4.6188 4.6188\n"
"v 5.7709 5.7709 5.7709\n"
"v 4.6188 4.6188 5.0188\n"
"v 4.6188 4.9016 4.9016\n"
"v 4.6188 5.0188 4.6188\n"
"v 4.9016 4.9016 4.6188\n"
"v 5.0188 4.6188 4.6188\n"
"v 4.9016 4.3359 4.6188\n"
"v 4.6188 4.2188 4.6188\n"
"v 4.3359 4.3359 4.9016\n"
"f 110 112 113\n"
"f 110 113 114\n"
"f 110 114 115\n"
"f 110 115 116\n"
"f 110 116 117\n"
"f 110 117 118\n"
"f 110 118 119\n"
"f 110 119 112\n"
"f 111 112 113\n"
"f 111 113 114\n"
"f 111 114 115\n"
"f 111 115 116\n"
"f 111 116 117\n"
"f 111 117 118\n"
"f 111 118 119\n"
"f 111 119 112\n"
"\n"
"g nozzle_08\n"
"usemtl nozzle_glow\n"
"v 4.6188 4.6188 -4.6188\n"
"v 5.7709 5.7709 -5.7709\n"
"v 4.6188 4.6188 -4.2188\n"
"v 4.6188 4.9016 -4.3359\n"
"v 4.6188 5.0188 -4.6188\n"
"v 4.9016 4.9016 -4.6188\n"
"v 5.0188 4.6188 -4.6188\n"
"v 4.9016 4.3359 -4.6188\n"
"v 4.6188 4.2188 -4.6188\n"
"v 4.3359 4.3359 -4.3359\n"
"f 120 122 123\n"
"f 120 123 124\n"
"f 120 124 125\n"
"f 120 125 126\n"
"f 120 126 127\n"
"f 120 127 128\n"
"f 120 128 129\n"
"f 120 129 122\n"
"f 121 122 123\n"
"f 121 123 124\n"
"f 121 124 125\n"
"f 121 125 126\n"
"f 121 126 127\n"
"f 121 127 128\n"
"f 121 128 129\n"
"f 121 129 122\n"
"\n"
"g nozzle_09\n"
"usemtl nozzle_glow\n"
"v 4.6188 -4.6188 4.6188\n"
"v 5.7709 -5.7709 5.7709\n"
"v 4.6188 -4.6188 5.0188\n"
"v 4.6188 -4.3359 4.9016\n"
"v 4.6188 -4.2188 4.6188\n"
"v 4.9016 -4.3359 4.6188\n"
"v 5.0188 -4.6188 4.6188\n"
"v 4.9016 -4.9016 4.6188\n"
"v 4.6188 -5.0188 4.6188\n"
"v 4.3359 -4.9016 4.9016\n"
"f 130 132 133\n"
"f 130 133 134\n"
"f 130 134 135\n"
"f 130 135 136\n"
"f 130 136 137\n"
"f 130 137 138\n"
"f 130 138 139\n"
"f 130 139 132\n"
"f 131 132 133\n"
"f 131 133 134\n"
"f 131 134 135\n"
"f 131 135 136\n"
"f 131 136 137\n"
"f 131 137 138\n"
"f 131 138 139\n"
"f 131 139 132\n"
"\n"
"g nozzle_10\n"
"usemtl nozzle_glow\n"
"v 4.6188 -4.6188 -4.6188\n"
"v 5.7709 -5.7709 -5.7709\n"
"v 4.6188 -4.6188 -4.2188\n"
"v 4.6188 -4.3359 -4.3359\n"
"v 4.6188 -4.2188 -4.6188\n"
"v 4.9016 -4.3359 -4.6188\n"
"v 5.0188 -4.6188 -4.6188\n"
"v 4.9016 -4.9016 -4.6188\n"
"v 4.6188 -5.0188 -4.6188\n"
"v 4.3359 -4.9016 -4.3359\n"
"f 140 142 143\n"
"f 140 143 144\n"
"f 140 144 145\n"
"f 140 145 146\n"
"f 140 146 147\n"
"f 140 147 148\n"
"f 140 148 149\n"
"f 140 149 142\n"
"f 141 142 143\n"
"f 141 143 144\n"
"f 141 144 145\n"
"f 141 145 146\n"
"f 141 146 147\n"
"f 141 147 148\n"
"f 141 148 149\n"
"f 141 149 142\n"
"\n"
"g nozzle_11\n"
"usemtl nozzle_glow\n"
"v -4.6188 4.6188 4.6188\n"
"v -5.7709 5.7709 5.7709\n"
"v -4.6188 4.6188 5.0188\n"
"v -4.6188 4.9016 4.9016\n"
"v -4.6188 5.0188 4.6188\n"
"v -4.9016 4.9016 4.6188\n"
"v -5.0188 4.6188 4.6188\n"
"v -4.9016 4.3359 4.6188\n"
"v -4.6188 4.2188 4.6188\n"
"v -4.3359 4.3359 4.9016\n"
"f 150 152 153\n"
"f 150 153 154\n"
"f 150 154 155\n"
"f 150 155 156\n"
"f 150 156 157\n"
"f 150 157 158\n"
"f 150 158 159\n"
"f 150 159 152\n"
"f 151 152 153\n"
"f 151 153 154\n"
"f 151 154 155\n"
"f 151 155 156\n"
"f 151 156 157\n"
"f 151 157 158\n"
"f 151 158 159\n"
"f 151 159 152\n"
"\n"
"g nozzle_12\n"
"usemtl nozzle_glow\n"
"v -4.6188 4.6188 -4.6188\n"
"v -5.7709 5.7709 -5.7709\n"
"v -4.6188 4.6188 -4.2188\n"
"v -4.6188 4.9016 -4.3359\n"
"v -4.6188 5.0188 -4.6188\n"
"v -4.9016 4.9016 -4.6188\n"
"v -5.0188 4.6188 -4.6188\n"
"v -4.9016 4.3359 -4.6188\n"
"v -4.6188 4.2188 -4.6188\n"
"v -4.3359 4.3359 -4.3359\n"
"f 160 162 163\n"
"f 160 163 164\n"
"f 160 164 165\n"
"f 160 165 166\n"
"f 160 166 167\n"
"f 160 167 168\n"
"f 160 168 169\n"
"f 160 169 162\n"
"f 161 162 163\n"
"f 161 163 164\n"
"f 161 164 165\n"
"f 161 165 166\n"
"f 161 166 167\n"
"f 161 167 168\n"
"f 161 168 169\n"
"f 161 169 162\n"
"\n"
"g nozzle_13\n"
"usemtl nozzle_glow\n"
"v -4.6188 -4.6188 4.6188\n"
"v -5.7709 -5.7709 5.7709\n"
"v -4.6188 -4.6188 5.0188\n"
"v -4.6188 -4.3359 4.9016\n"
"v -4.6188 -4.2188 4.6188\n"
"v -4.9016 -4.3359 4.6188\n"
"v -5.0188 -4.6188 4.6188\n"
"v -4.9016 -4.9016 4.6188\n"
"v -4.6188 -5.0188 4.6188\n"
"v -4.3359 -4.9016 4.9016\n"
"f 170 172 173\n"
"f 170 173 174\n"
"f 170 174 175\n"
"f 170 175 176\n"
"f 170 176 177\n"
"f 170 177 178\n"
"f 170 178 179\n"
"f 170 179 172\n"
"f 171 172 173\n"
"f 171 173 174\n"
"f 171 174 175\n"
"f 171 175 176\n"
"f 171 176 177\n"
"f 171 177 178\n"
"f 171 178 179\n"
"f 171 179 172\n"
"\n"
"g nozzle_14\n"
"usemtl nozzle_glow\n"
"v -4.6188 -4.6188 -4.6188\n"
"v -5.7709 -5.7709 -5.7709\n"
"v -4.6188 -4.6188 -4.2188\n"
"v -4.6188 -4.3359 -4.3359\n"
"v -4.6188 -4.2188 -4.6188\n"
"v -4.9016 -4.3359 -4.6188\n"
"v -5.0188 -4.6188 -4.6188\n"
"v -4.9016 -4.9016 -4.6188\n"
"v -4.6188 -5.0188 -4.6188\n"
"v -4.3359 -4.9016 -4.3359\n"
"f 180 182 183\n"
"f 180 183 184\n"
"f 180 184 185\n"
"f 180 185 186\n"
"f 180 186 187\n"
"f 180 187 188\n"
"f 180 188 189\n"
"f 180 189 182\n"
"f 181 182 183\n"
"f 181 183 184\n"
"f 181 184 185\n"
"f 181 185 186\n"
"f 181 186 187\n"
"f 181 187 188\n"
"f 181 188 189\n"
"f 181 189 182\n"
"\n"
"# Mini-Sonne\n"
"g mini_sun\n"
"usemtl MiniSun_Emissive\n"
"v -1.2000  1.941641  0.000000\n"
"v  1.2000  1.941641  0.000000\n"
"v -1.2000 -1.941641  0.000000\n"
"v  1.2000 -1.941641  0.000000\n"
"v  0.000000 -1.2000  1.941641\n"
"v  0.000000  1.2000  1.941641\n"
"v  0.000000 -1.2000 -1.941641\n"
"v  0.000000  1.2000 -1.941641\n"
"v  1.941641  0.000000 -1.2000\n"
"v  1.941641  0.000000  1.2000\n"
"v -1.941641  0.000000 -1.2000\n"
"v -1.941641  0.000000  1.2000\n"
"f 190 201 195\n"
"f 190 195 191\n"
"f 190 191 197\n"
"f 190 197 200\n"
"f 190 200 201\n"
"f 191 195 199\n"
"f 195 201 194\n"
"f 201 200 192\n"
"f 200 197 196\n"
"f 197 191 198\n"
"f 193 199 194\n"
"f 193 194 192\n"
"f 193 192 196\n"
"f 193 196 198\n"
"f 193 198 199\n"
"f 194 199 195\n"
"f 192 194 201\n"
"f 196 192 200\n"
"f 198 196 197\n"
"f 199 198 191\n"
"\n"
"# Dicke Kruste\n"
"g mini_sun_crust\n"
"usemtl Crust_Rock\n"
"v -1.8000  2.912462  0.000000\n"
"v  1.8000  2.912462  0.000000\n"
"v -1.8000 -2.912462  0.000000\n"
"v  1.8000 -2.912462  0.000000\n"
"v  0.000000 -1.8000  2.912462\n"
"v  0.000000  1.8000  2.912462\n"
"v  0.000000 -1.8000 -2.912462\n"
"v  0.000000  1.8000 -2.912462\n"
"v  2.912462  0.000000 -1.8000\n"
"v  2.912462  0.000000  1.8000\n"
"v -2.912462  0.000000 -1.8000\n"
"v -2.912462  0.000000  1.8000\n"
"f 202 213 207\n"
"f 202 207 203\n"
"f 202 203 209\n"
"f 202 209 212\n"
"f 202 212 213\n"
"f 203 207 211\n"
"f 207 213 206\n"
"f 213 212 204\n"
"f 212 209 208\n"
"f 209 203 210\n"
"f 205 211 206\n"
"f 205 206 204\n"
"f 205 204 208\n"
"f 205 208 210\n"
"f 205 210 211\n"
"f 206 211 207\n"
"f 204 206 213\n"
"f 208 204 212\n"
"f 210 208 209\n"
"f 211 210 203\n"
"\n"
"# Habitat Felder 1..6 mit Bäumen und Seen\n"
"g habitat_field_01\n"
"usemtl Habitat_Ground\n"
"v 6.1 -0.4 0.0\n"
"v 6.9 -0.4 0.0\n"
"v 6.9  0.4 0.0\n"
"v 6.1  0.4 0.0\n"
"f 214 215 216 217\n"
"usemtl Tree_Foliage\n"
"v 6.30  0.00  0.60\n"
"v 6.50  0.00  0.00\n"
"v 6.35  0.15  0.00\n"
"v 6.30  0.20  0.00\n"
"v 6.25  0.15  0.00\n"
"v 6.20  0.00  0.00\n"
"v 6.25 -0.15  0.00\n"
"v 6.30 -0.20  0.00\n"
"v 6.35 -0.15  0.00\n"
"f 218 219 220\n"
"f 218 220 221\n"
"f 218 221 222\n"
"f 218 222 223\n"
"f 218 223 224\n"
"f 218 224 225\n"
"f 218 225 226\n"
"f 218 226 219\n"
"usemtl Tree_Foliage\n"
"v 6.70  0.10  0.60\n"
"v 6.90  0.10  0.00\n"
"v 6.80  0.20  0.00\n"
"v 6.70  0.25  0.00\n"
"v 6.60  0.20  0.00\n"
"v 6.55  0.10  0.00\n"
"v 6.60  0.00  0.00\n"
"v 6.70 -0.05  0.00\n"
"v 6.80  0.00  0.00\n"
"f 227 228 229\n"
"f 227 229 230\n"
"f 227 230 231\n"
"f 227 231 232\n"
"f 227 232 233\n"
"f 227 233 234\n"
"f 227 234 235\n"
"f 227 235 228\n"
"usemtl Tree_Foliage\n"
"v 6.40 -0.25  0.60\n"
"v 6.60 -0.25  0.00\n"
"v 6.50 -0.15  0.00\n"
"v 6.40 -0.10  0.00\n"
"v 6.30 -0.15  0.00\n"
"v 6.25 -0.25  0.00\n"
"v 6.30 -0.35  0.00\n"
"v 6.40 -0.40  0.00\n"
"v 6.50 -0.35  0.00\n"
"f 236 237 238\n"
"f 236 238 239\n"
"f 236 239 240\n"
"f 236 240 241\n"
"f 236 241 242\n"
"f 236 242 243\n"
"f 236 243 244\n"
"f 236 244 237\n"
"g habitat_field_01_lake\n"
"usemtl Lake_Water\n"
"v 6.50  0.00  0.00\n"
"v 6.50  0.50  0.00\n"
"v 6.35  0.35  0.00\n"
"v 6.00  0.00  0.00\n"
"v 6.35 -0.35  0.00\n"
"v 6.50 -0.50  0.00\n"
"v 6.65 -0.35  0.00\n"
"v 7.00  0.00  0.00\n"
"v 6.65  0.35  0.00\n"
"f 245 246 247\n"
"f 245 247 248\n"
"f 245 248 249\n"
"f 245 249 250\n"
"f 245 250 251\n"
"f 245 251 252\n"
"f 245 252 253\n"
"f 245 253 246\n"
"\n"
"g habitat_field_02\n"
"usemtl Habitat_Ground\n"
"v 2.85 5.23 0.0\n"
"v 3.65 5.23 0.0\n"
"v 3.65 6.03 0.0\n"
"v 2.85 6.03 0.0\n"
"f 254 255 256 257\n"
"usemtl Tree_Foliage\n"
"v 3.05 5.63 0.60\n"
"v 3.25 5.63 0.00\n"
"v 3.10 5.78 0.00\n"
"v 3.05 5.83 0.00\n"
"v 3.00 5.78 0.00\n"
"v 2.95 5.63 0.00\n"
"v 3.00 5.48 0.00\n"
"v 3.05 5.43 0.00\n"
"v 3.10 5.48 0.00\n"
"f 258 259 260\n"
"f 258 260 261\n"
"f 258 261 262\n"
"f 258 262 263\n"
"f 258 263 264\n"
"f 258 264 265\n"
"f 258 265 266\n"
"f 258 266 259\n"
"g habitat_field_02_lake\n"
"usemtl Lake_Water\n"
"v 3.25 5.63 0.00\n"
"v 3.25 6.13 0.00\n"
"v 3.10 5.98 0.00\n"
"v 2.75 5.63 0.00\n"
"v 3.10 5.28 0.00\n"
"v 3.25 5.13 0.00\n"
"v 3.40 5.28 0.00\n"
"v 3.75 5.63 0.00\n"
"v 3.40 5.98 0.00\n"
"f 267 268 269\n"
"f 267 269 270\n"
"f 267 270 271\n"
"f 267 271 272\n"
"f 267 272 273\n"
"f 267 273 274\n"
"f 267 274 275\n"
"f 267 275 268\n"
"\n"
"g habitat_field_03\n"
"usemtl Habitat_Ground\n"
"v -3.65 5.23 0.0\n"
"v -2.85 5.23 0.0\n"
"v -2.85 6.03 0.0\n"
"v -3.65 6.03 0.0\n"
"f 276 277 278 279\n"
"usemtl Tree_Foliage\n"
"v -3.45 5.63 0.60\n"
"v -3.25 5.63 0.00\n"
"v -3.40 5.78 0.00\n"
"v -3.45 5.83 0.00\n"
"v -3.50 5.78 0.00\n"
"v -3.55 5.63 0.00\n"
"v -3.50 5.48 0.00\n"
"v -3.45 5.43 0.00\n"
"v -3.40 5.48 0.00\n"
"f 280 281 282\n"
"f 280 282 283\n"
"f 280 283 284\n"
"f 280 284 285\n"
"f 280 285 286\n"
"f 280 286 287\n"
"f 280 287 288\n"
"f 280 288 281\n"
"g habitat_field_03_lake\n"
"usemtl Lake_Water\n"
"v -3.25 5.63 0.00\n"
"v -3.25 6.13 0.00\n"
"v -3.40 5.98 0.00\n"
"v -3.75 5.63 0.00\n"
"v -3.40 5.28 0.00\n"
"v -3.25 5.13 0.00\n"
"v -3.10 5.28 0.00\n"
"v -2.75 5.63 0.00\n"
"v -3.10 5.98 0.00\n"
"f 289 290 291\n"
"f 289 291 292\n"
"f 289 292 293\n"
"f 289 293 294\n"
"f 289 294 295\n"
"f 289 295 296\n"
"f 289 296 297\n"
"f 289 297 290\n"
"\n"
"g habitat_field_04\n"
"usemtl Habitat_Ground\n"
"v -6.9 -0.4 0.0\n"
"v -6.1 -0.4 0.0\n"
"v -6.1  0.4 0.0\n"
"v -6.9  0.4 0.0\n"
"f 298 299 300 301\n"
"usemtl Tree_Foliage\n"
"v -6.70  0.00  0.60\n"
"v -6.50  0.00  0.00\n"
"v -6.65  0.15  0.00\n"
"v -6.70  0.20  0.00\n"
"v -6.75  0.15  0.00\n"
"v -6.80  0.00  0.00\n"
"v -6.75 -0.15  0.00\n"
"v -6.70 -0.20  0.00\n"
"v -6.65 -0.15  0.00\n"
"f 302 303 304\n"
"f 302 304 305\n"
"f 302 305 306\n"
"f 302 306 307\n"
"f 302 307 308\n"
"f 302 308 309\n"
"f 302 309 310\n"
"f 302 310 303\n"
"g habitat_field_04_lake\n"
"usemtl Lake_Water\n"
"v -6.50  0.00  0.00\n"
"v -6.50  0.50  0.00\n"
"v -6.65  0.35  0.00\n"
"v -7.00  0.00  0.00\n"
"v -6.65 -0.35  0.00\n"
"v -6.50 -0.50  0.00\n"
"v -6.35 -0.35  0.00\n"
"v -6.00  0.00  0.00\n"
"v -6.35  0.35  0.00\n"
"f 311 312 313\n"
"f 311 313 314\n"
"f 311 314 315\n"
"f 311 315 316\n"
"f 311 316 317\n"
"f 311 317 318\n"
"f 311 318 319\n"
"f 311 319 312\n"
"\n"
"g habitat_field_05\n"
"usemtl Habitat_Ground\n"
"v -3.65 -6.03 0.0\n"
"v -2.85 -6.03 0.0\n"
"v -2.85 -5.23 0.0\n"
"v -3.65 -5.23 0.0\n"
"f 320 321 322 323\n"
"usemtl Tree_Foliage\n"
"v -3.45 -5.63 0.60\n"
"v -3.25 -5.63 0.00\n"
"v -3.40 -5.48 0.00\n"
"v -3.45 -5.43 0.00\n"
"v -3.50 -5.48  0.00\n"
"v -3.55 -5.63  0.00\n"
"v -3.50 -5.78  0.00\n"
"v -3.45 -5.83  0.00\n"
"v -3.40 -5.78  0.00\n"
"f 324 325 326\n"
"f 324 326 327\n"
"f 324 327 328\n"
"f 324 328 329\n"
"f 324 329 330\n"
"f 324 330 331\n"
"f 324 331 332\n"
"f 324 332 325\n"
"g habitat_field_05_lake\n"
"usemtl Lake_Water\n"
"v -3.25 -5.63 0.00\n"
"v -3.25 -5.13 0.00\n"
"v -3.40 -5.28 0.00\n"
"v -3.75 -5.63 0.00\n"
"v -3.40 -5.98 0.00\n"
"v -3.25 -6.13 0.00\n"
"v -3.10 -5.98 0.00\n"
"v -2.75 -5.63 0.00\n"
"v -3.10 -5.28 0.00\n"
"f 333 334 335\n"
"f 333 335 336\n"
"f 333 336 337\n"
"f 333 337 338\n"
"f 333 338 339\n"
"f 333 339 340\n"
"f 333 340 341\n"
"f 333 341 334\n"
"\n"
"g habitat_field_06\n"
"usemtl Habitat_Ground\n"
"v 2.85 -6.03 0.0\n"
"v 3.65 -6.03 0.0\n"
"v 3.65 -5.23 0.0\n"
"v 2.85 -5.23 0.0\n"
"f 342 343 344 345\n"
"usemtl Tree_Foliage\n"
"v 3.05 -5.63 0.60\n"
"v 3.25 -5.63 0.00\n"
"v 3.10 -5.48 0.00\n"
"v 3.05 -5.43 0.00\n"
"v 3.00 -5.48 0.00\n"
"v 2.95 -5.63 0.00\n"
"v 3.00 -5.78 0.00\n"
"v 3.05 -5.83 0.00\n"
"v 3.10 -5.78 0.00\n"
"f 346 347 348\n"
"f 346 348 349\n"
"f 346 349 350\n"
"f 346 350 351\n"
"f 346 351 352\n"
"f 346 352 353\n"
"f 346 353 354\n"
"f 346 354 347\n"
"g habitat_field_06_lake\n"
"usemtl Lake_Water\n"
"v 3.25 -5.63 0.00\n"
"v 3.25 -5.13 0.00\n"
"v 3.10 -5.28 0.00\n"
"v 2.75 -5.63 0.00\n"
"v 3.10 -5.98 0.00\n"
"v 3.25 -6.13 0.00\n"
"v 3.40 -5.98 0.00\n"
"v 3.75 -5.63 0.00\n"
"v 3.40 -5.28 0.00\n"
"f 355 356 357\n"
"f 355 357 358\n"
"f 355 358 359\n"
"f 355 359 360\n"
"f 355 360 361\n"
"f 355 361 362\n"
"f 355 362 363\n"
"f 355 363 356\n"
;

// ------------------------------------------------------------
// Datenstrukturen
// ------------------------------------------------------------
typedef struct { float x,y,z; } Vec3;
typedef struct { unsigned int a,b,c; } Tri;

typedef struct {
    Vec3* verts; size_t vcount, vcap;
    Tri* tris;   size_t tcount, tcap;
    Vec3* norms; size_t ncount, ncap; // per-vertex normals
    float bbmin[3], bbmax[3];
} Mesh;

// Forward declarations
static void mesh_init(Mesh* m);
static void mesh_free(Mesh* m);
static void push_vert(Mesh* m, float x,float y,float z);
static void push_tri(Mesh* m, unsigned int a,unsigned int b,unsigned int c);
static void mesh_compute_normals(Mesh* m);
static int  mesh_parse_obj(Mesh* m, const char* data);

// ------------------------------------------------------------
// Mesh helpers
// ------------------------------------------------------------
static void mesh_init(Mesh* m) {
    m->verts=NULL; m->vcount=0; m->vcap=0;
    m->tris=NULL;  m->tcount=0; m->tcap=0;
    m->norms=NULL; m->ncount=0; m->ncap=0;
    m->bbmin[0]=m->bbmin[1]=m->bbmin[2]= 1e9f;
    m->bbmax[0]=m->bbmax[1]=m->bbmax[2]=-1e9f;
}
static void mesh_free(Mesh* m) {
    free(m->verts); free(m->tris); free(m->norms);
}
static void push_vert(Mesh* m, float x,float y,float z) {
    if (m->vcount+1 > m->vcap) { m->vcap = m->vcap? m->vcap*2:1024; m->verts = (Vec3*)realloc(m->verts, m->vcap*sizeof(Vec3)); }
    m->verts[m->vcount].x=x; m->verts[m->vcount].y=y; m->verts[m->vcount].z=z;
    if (x<m->bbmin[0]) m->bbmin[0]=x; if (y<m->bbmin[1]) m->bbmin[1]=y; if (z<m->bbmin[2]) m->bbmin[2]=z;
    if (x>m->bbmax[0]) m->bbmax[0]=x; if (y>m->bbmax[1]) m->bbmax[1]=y; if (z>m->bbmax[2]) m->bbmax[2]=z;
    m->vcount++;
}
static void push_tri(Mesh* m, unsigned int a,unsigned int b,unsigned int c) {
    if (m->tcount+1 > m->tcap) { m->tcap = m->tcap? m->tcap*2:2048; m->tris = (Tri*)realloc(m->tris, m->tcap*sizeof(Tri)); }
    // OBJ ist 1-basiert; intern 0-basiert speichern
    m->tris[m->tcount].a=a-1; m->tris[m->tcount].b=b-1; m->tris[m->tcount].c=c-1;
    m->tcount++;
}
static void mesh_compute_normals(Mesh* m) {
    m->ncap = m->vcount;
    m->norms = (Vec3*)malloc(m->ncap*sizeof(Vec3));
    m->ncount = m->vcount;
    for (size_t i=0;i<m->ncount;i++) { m->norms[i].x=0; m->norms[i].y=0; m->norms[i].z=0; }
    for (size_t t=0;t<m->tcount;t++) {
        Tri tr=m->tris[t];
        Vec3 v0=m->verts[tr.a], v1=m->verts[tr.b], v2=m->verts[tr.c];
        float ux=v1.x-v0.x, uy=v1.y-v0.y, uz=v1.z-v0.z;
        float vx=v2.x-v0.x, vy=v2.y-v0.y, vz=v2.z-v0.z;
        float nx=uy*vz-uz*vy, ny=uz*vx-ux*vz, nz=ux*vy-uy*vx; // cross(u,v)
        m->norms[tr.a].x+=nx; m->norms[tr.a].y+=ny; m->norms[tr.a].z+=nz;
        m->norms[tr.b].x+=nx; m->norms[tr.b].y+=ny; m->norms[tr.b].z+=nz;
        m->norms[tr.c].x+=nx; m->norms[tr.c].y+=ny; m->norms[tr.c].z+=nz;
    }
    for (size_t i=0;i<m->ncount;i++) {
        float nx=m->norms[i].x, ny=m->norms[i].y, nz=m->norms[i].z;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if (len>1e-8f) { m->norms[i].x/=len; m->norms[i].y/=len; m->norms[i].z/=len; }
    }
}

// ------------------------------------------------------------
// Robuster OBJ-Parser (keine globalen strtok-Seiteneffekte, CRLF-tolerant)
// ------------------------------------------------------------
static int next_token(char** p, char* out, int outsz) {
    char* s = *p;
    // führende Leerzeichen/Tabs überspringen
    while (*s==' ' || *s=='\t') s++;
    if (*s=='\0') { *p = s; return 0; }
    // bis Space/Tab/Ende kopieren
    int n = 0;
    while (*s!=' ' && *s!='\t' && *s!='\0' && n < outsz-1) { out[n++] = *s++; }
    out[n] = '\0';
    *p = s;
    return 1;
}

static void parse_face_line(Mesh* m, char* line) {
    char* p = line + 1; // nach 'f'
    unsigned int idx[64];
    int n = 0;
    char tok[128];
    while (n < 64 && next_token(&p, tok, sizeof(tok))) {
        if (tok[0] == '#') break; // Inline-Kommentar
        // nur vertex index vor erstem '/'
        char* slash = strchr(tok, '/');
        if (slash) *slash = '\0';
        long vi = strtol(tok, NULL, 10);
        if (vi != 0) idx[n++] = (unsigned int)vi;
    }
    if (n >= 3) {
        for (int i = 2; i < n; ++i) push_tri(m, idx[0], idx[i-1], idx[i]);
    }
}

static int mesh_parse_obj(Mesh* m, const char* data) {
    mesh_init(m);
    char* buf = strdup(data); // writable copy
    if (!buf) return 0;

    char* cur = buf;
    while (*cur) {
        char* line = cur;
        // Zeilenende finden (CR/LF tolerant)
        char* nl = strpbrk(cur, "\r\n");
        if (nl) {
            *nl = '\0';
            cur = nl + 1;
            if (*cur == '\n' || *cur == '\r') cur++; // CRLF
        } else {
            cur = line + strlen(line);
        }

        // Trim leading whitespace
        while (*line==' ' || *line=='\t') line++;
        if (*line=='\0' || *line=='#') continue;

        if (line[0]=='v' && (line[1]==' ' || line[1]=='\t')) {
            float x=0,y=0,z=0;
            int got = sscanf(line+1, "%f %f %f", &x, &y, &z);
            if (got == 3) push_vert(m, x, y, z);
        } else if (line[0]=='f' && (line[1]==' ' || line[1]=='\t')) {
            parse_face_line(m, line);
        } else {
            // andere Records ignorieren (vn, vt, usemtl, g, o, s, mtllib, ...)
        }
    }

    free(buf);
    mesh_compute_normals(m);
    return 1;
}

// ------------------------------------------------------------
// Mathe/Rendering
// ------------------------------------------------------------
static void set_perspective(float fovy_deg, float aspect, float znear, float zfar) {
    float fovy_rad = fovy_deg * (float)M_PI / 180.0f;
    float f = 1.0f / tanf(fovy_rad/2.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float m[16] = {
        f/aspect, 0, 0, 0,
        0, f, 0, 0,
        0, 0, (zfar+znear)/(znear-zfar), -1,
        0, 0, (2*zfar*znear)/(znear-zfar), 0
    };
    glLoadMatrixf(m);
    glMatrixMode(GL_MODELVIEW);
}

static void set_lookat(float eyeX,float eyeY,float eyeZ,float centerX,float centerY,float centerZ,float upX,float upY,float upZ) {
    float fx=centerX-eyeX, fy=centerY-eyeY, fz=centerZ-eyeZ;
    float flen=sqrtf(fx*fx+fy*fy+fz*fz); if (flen<1e-6f) flen=1e-6f; fx/=flen; fy/=flen; fz/=flen;
    float ulen=sqrtf(upX*upX+upY*upY+upZ*upZ); if (ulen<1e-6f) ulen=1e-6f; upX/=ulen; upY/=ulen; upZ/=ulen;
    float sx=fy*upZ-fz*upY, sy=fz*upX-fx*upZ, sz=fx*upY-fy*upX;
    float ux=sy*fz-sz*fy, uy=sz*fx-sx*fz, uz=sx*fy-sy*fx;
    float m[16] = {
        sx, ux, -fx, 0,
        sy, uy, -fy, 0,
        sz, uz, -fz, 0,
       -(sx*eyeX+sy*eyeY+sz*eyeZ),
       -(ux*eyeX+uy*eyeY+uz*eyeZ),
        (fx*eyeX+fy*eyeY+fz*eyeZ),
        1
    };
    glLoadMatrixf(m);
}

static void render_mesh(const Mesh* m, int wireframe) {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    GLfloat lightDir[] = { -0.4f, 0.8f, 0.4f, 0.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightDir);
    GLfloat diffuse[] = {0.8f,0.8f,0.85f,1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);

    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);

    glBegin(GL_TRIANGLES);
    for (size_t i=0;i<m->tcount;i++) {
        Tri tr=m->tris[i];
        Vec3 n0=m->norms[tr.a]; Vec3 v0=m->verts[tr.a];
        glNormal3f(n0.x,n0.y,n0.z); glVertex3f(v0.x,v0.y,v0.z);
        Vec3 n1=m->norms[tr.b]; Vec3 v1=m->verts[tr.b];
        glNormal3f(n1.x,n1.y,n1.z); glVertex3f(v1.x,v1.y,v1.z);
        Vec3 n2=m->norms[tr.c]; Vec3 v2=m->verts[tr.c];
        glNormal3f(n2.x,n2.y,n2.z); glVertex3f(v2.x,v2.y,v2.z);
    }
    glEnd();
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------
int main(int argc, char** argv) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO)!=0) { fprintf(stderr,"SDL_Init error: %s\n", SDL_GetError()); return 1; }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window* win = SDL_CreateWindow("Centauri OBJ Orbit Viewer",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!win) { fprintf(stderr,"SDL_CreateWindow error: %s\n", SDL_GetError()); SDL_Quit(); return 1; }

    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) { fprintf(stderr,"SDL_GL_CreateContext error: %s\n", SDL_GetError()); SDL_DestroyWindow(win); SDL_Quit(); return 1; }
    SDL_GL_SetSwapInterval(1); // vsync

    Mesh mesh;
    if (!mesh_parse_obj(&mesh, objData)) {
        fprintf(stderr,"Failed to parse embedded OBJ data.\n");
        SDL_GL_DeleteContext(ctx); SDL_DestroyWindow(win); SDL_Quit();
        return 1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    glCullFace(GL_BACK);

    int running=1;
    int width=1280, height=720;
    float azimuth = 30.0f;
    float elevation = 20.0f;
    float distance = 30.0f;
    int wireframe = 0;

    float cx = (mesh.bbmin[0]+mesh.bbmax[0])*0.5f;
    float cy = (mesh.bbmin[1]+mesh.bbmax[1])*0.5f;
    float cz = (mesh.bbmin[2]+mesh.bbmax[2])*0.5f;

    Uint64 prev = SDL_GetPerformanceCounter();
    const double freq = (double)SDL_GetPerformanceFrequency();

    glViewport(0,0,width,height);

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type==SDL_QUIT) running=0;
            else if (e.type==SDL_KEYDOWN) {
                SDL_Keycode k = e.key.keysym.sym;
                if (k==SDLK_ESCAPE || k==SDLK_q) running=0;
                else if (k==SDLK_LEFT)  azimuth -= 5.0f;
                else if (k==SDLK_RIGHT) azimuth += 5.0f;
                else if (k==SDLK_UP)    elevation = fminf(elevation+5.0f, 89.0f);
                else if (k==SDLK_DOWN)  elevation = fmaxf(elevation-5.0f, -89.0f);
                else if (k==SDLK_PLUS || k==SDLK_EQUALS) distance = fmaxf(distance-1.0f, 2.0f);
                else if (k==SDLK_MINUS) distance = fminf(distance+1.0f, 1000.0f);
                else if (k==SDLK_f)     wireframe = !wireframe;
            } else if (e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED) {
                width = e.window.data1; height = e.window.data2;
                glViewport(0,0,width,height);
            }
        }

        Uint64 now = SDL_GetPerformanceCounter();
        double dt = (double)(now - prev) / freq;
        prev = now;

        azimuth += (float)(10.0 * dt); // sanfte Auto-Rotation

        float az = azimuth * (float)M_PI/180.0f;
        float el = elevation * (float)M_PI/180.0f;
        float camX = cx + distance * cosf(el) * cosf(az);
        float camY = cy + distance * sinf(el);
        float camZ = cz + distance * cosf(el) * sinf(az);

        glClearColor(0.02f,0.02f,0.03f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        set_perspective(60.0f, (float)width/(float)height, 0.1f, 5000.0f);
        set_lookat(camX,camY,camZ, cx,cy,cz, 0,1,0);

        glPushMatrix();
        // Normierung: Objekt auf ~20 Einheiten Größe bringen
        float ex = mesh.bbmax[0]-mesh.bbmin[0];
        float ey = mesh.bbmax[1]-mesh.bbmin[1];
        float ez = mesh.bbmax[2]-mesh.bbmin[2];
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

