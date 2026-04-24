#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ----------------------------------------------------------------------------------
// Embedded OBJ data (amalgamated Blender-ready single OBJ from earlier message)
// ----------------------------------------------------------------------------------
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
"v -7.00000000 11.32623791 0.00000000\n"
"v  7.00000000 11.32623791 0.00000000\n"
"v -7.00000000 -11.32623791 0.00000000\n"
"v  7.00000000 -11.32623791 0.00000000\n"
"v  0.00000000 -7.00000000 11.32623791\n"
"v  0.00000000  7.00000000 11.32623791\n"
"v  0.00000000 -7.00000000 -11.32623791\n"
"v  0.00000000  7.00000000 -11.32623791\n"
"v  11.32623791 0.00000000 -7.00000000\n"
"v  11.32623791 0.00000000  7.00000000\n"
"v -11.32623791 0.00000000 -7.00000000\n"
"v -11.32623791 0.00000000  7.00000000\n"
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
"v -8.00000000 12.94427191 0.00000000\n"
"v  8.00000000 12.94427191 0.00000000\n"
"v -8.00000000 -12.94427191 0.00000000\n"
"v  8.00000000 -12.94427191 0.00000000\n"
"v  0.00000000 -8.00000000 12.94427191\n"
"v  0.00000000  8.00000000 12.94427191\n"
"v  0.00000000 -8.00000000 -12.94427191\n"
"v  0.00000000  8.00000000 -12.94427191\n"
"v  12.94427191 0.00000000 -8.00000000\n"
"v  12.94427191 0.00000000  8.00000000\n"
"v -12.94427191 0.00000000 -8.00000000\n"
"v -12.94427191 0.00000000  8.00000000\n"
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
"# Diagonal nozzles 07..14\n"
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
"v -3.50 -5.48 0.00\n"
"v -3.55 -5.63 0.00\n"
"v -3.50 -5.78 0.00\n"
"v -3.45 -5.83 0.00\n"
"v -3.40 -5.78 0.00\n"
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

// --- Datenstrukturen ---
typedef struct { float x, y, z; } Vertex;

// Enum für Material-IDs, basierend auf den OBJ-Gruppen/Materialien
typedef enum {
    MAT_DEFAULT,
    MAT_CORE,           // metal_core
    MAT_RADIATION,      // radiation
    MAT_CONVECTION,     // convection
    MAT_CORONA_EMISSIVE, // corona_emissive (Äußerste Schale)
    MAT_NOZZLE_GLOW,    // nozzle_glow (Triebwerke)
    MAT_SUN_CORE,       // MiniSun_Emissive
    MAT_CRUST_ROCK,     // Crust_Rock
    MAT_HABITAT_GROUND, // Habitat_Ground
    MAT_HABITAT_FOLIAGE, // Tree_Foliage
    MAT_HABITAT_WATER   // Lake_Water
} MaterialID;

typedef struct {
    unsigned int v[4]; // Bis zu 4 Indizes (für Quads, obwohl OBJ meist in Triangles ist)
    MaterialID mat_id;
    int index_count; // 3 für Triangle, 4 für Quad
} Face;

typedef struct {
    Vertex *vertices;
    Face *faces;
    int num_vertices;
    int num_faces;
} Model;

// --- Globale Modell- und Grafikvariablen ---
SDL_Window* gWindow = NULL;
SDL_GLContext gContext;
Model gModel = {0};
int gScreenWidth = 1024;
int gScreenHeight = 768;

// Kamera-Variablen
float azimuth = 45.0f; // Horizontale Drehung
float elevation = 20.0f; // Vertikale Drehung
float distance = 40.0f; // Abstand vom Zentrum
int wireframe = 0; // Drahtgittermodus

// ----------------------------------------------------------------------
// I. SICHERE STRING-PARSING-HILFSFUNKTIONEN
// ----------------------------------------------------------------------

// Überspringt Whitespace (Leerzeichen, Tabs)
static const char* skip_whitespace(const char* p) {
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    return p;
}

// Liest eine einzelne float-Zahl
static const char* parse_float(const char* p, float* out_val) {
    p = skip_whitespace(p);
    if (*p == '\0' || *p == '\n') return NULL; 

    char buffer[32]; 
    int i = 0;
    
    // Kopiere Zeichen, die zu einer float-Zahl gehören können:
    // Vorzeichen, Ziffern, Dezimalpunkt, E/e (Exponentialnotation)
    while ((*p != ' ' && *p != '\t' && *p != '\n' && *p != '\0') && i < 31) {
        if (i == 0 && (*p == '+' || *p == '-')) {
            buffer[i++] = *p++;
            continue;
        }
        if ((*p >= '0' && *p <= '9') || *p == '.' || *p == 'e' || *p == 'E') {
             buffer[i++] = *p++;
        } else {
             break; // Nicht Teil der Zahl, breche ab
        }
    }
    buffer[i] = '\0';
    
    if (i > 0) {
        // strtof ist die empfohlene, wenn auch nicht perfekt sichere, Art der Konvertierung
        // wenn die Pointer-Logik sicherstellt, dass nur Zahlen gelesen werden.
        *out_val = strtof(buffer, NULL); 
        return p; 
    }
    return NULL;
}

// Liest eine einzelne Integer-Zahl (für Index)
static const char* parse_int(const char* p, unsigned int* out_val) {
    p = skip_whitespace(p);
    if (*p == '\0' || *p == '\n') return NULL;

    char buffer[32];
    int i = 0;
    
    // Erlaubt: Ziffern (Hält vor dem nächsten Whitespace oder '/')
    while (*p >= '0' && *p <= '9' && i < 31) {
        buffer[i++] = *p++;
    }
    buffer[i] = '\0';

    if (i > 0) {
        // strtoul zur sicheren Konvertierung von Index-Zahlen
        *out_val = (unsigned int)strtoul(buffer, NULL, 10);
        return p; 
    }
    return NULL;
}

// Liest ein Wort (z.B. Materialname)
static const char* parse_word(const char* p, char* buffer, size_t max_len) {
    p = skip_whitespace(p);
    if (*p == '\0' || *p == '\n') return NULL;

    int i = 0;
    while (*p != ' ' && *p != '\t' && *p != '\n' && *p != '\0' && i < max_len - 1) {
        buffer[i++] = *p++;
    }
    buffer[i] = '\0';

    return p;
}


// ----------------------------------------------------------------------
// II. DATEN-LADUNG UND AUFRÄUMUNG
// ----------------------------------------------------------------------

/**
 * Konvertiert einen Materialnamen aus dem OBJ-File in eine interne ID.
 */
static MaterialID get_material_id(const char* mat_name) {
    if (strcmp(mat_name, "metal_core") == 0) return MAT_CORE;
    if (strcmp(mat_name, "radiation") == 0) return MAT_RADIATION;
    if (strcmp(mat_name, "convection") == 0) return MAT_CONVECTION;
    if (strcmp(mat_name, "corona_emissive") == 0) return MAT_CORONA_EMISSIVE;
    if (strcmp(mat_name, "nozzle_glow") == 0) return MAT_NOZZLE_GLOW;
    if (strcmp(mat_name, "MiniSun_Emissive") == 0) return MAT_SUN_CORE;
    if (strcmp(mat_name, "Crust_Rock") == 0) return MAT_CRUST_ROCK;
    if (strcmp(mat_name, "Habitat_Ground") == 0) return MAT_HABITAT_GROUND;
    if (strcmp(mat_name, "Tree_Foliage") == 0) return MAT_HABITAT_FOLIAGE;
    if (strcmp(mat_name, "Lake_Water") == 0) return MAT_HABITAT_WATER;
    return MAT_DEFAULT;
}

/**
 * Lädt OBJ-Daten aus einem C-String mit sicherem Pointer-basiertem Parsing.
 */
int loadOBJFromString(const char *obj_string, Model *model) {
    if (!model || !obj_string) return 0;
    
    const char *p_cursor = obj_string;
    MaterialID current_mat = MAT_DEFAULT;
    
    // Initialisiere Modell-Felder
    model->num_vertices = 0;
    model->num_faces = 0;
    model->vertices = NULL;
    model->faces = NULL;
    
    while (*p_cursor != '\0') {
        p_cursor = skip_whitespace(p_cursor);

        // Gehe zum nächsten Zeilenanfang
        if (*p_cursor == '\n') {
            p_cursor++;
            continue;
        }

        // Überspringe Kommentare
        if (*p_cursor == '#') {
            while (*p_cursor != '\n' && *p_cursor != '\0') p_cursor++;
            continue;
        }

        // ------------------
        // Material / Gruppe (usemtl / g)
        // ------------------
        if (*p_cursor == 'u' && strncmp(p_cursor, "usemtl", 6) == 0) {
            p_cursor += 6;
            char mat_name[64] = {0};
            p_cursor = parse_word(p_cursor, mat_name, 64);
            current_mat = get_material_id(mat_name);
        } else if (*p_cursor == 'g' && *(p_cursor + 1) == ' ') {
            // Group-Tags können auch zur Materialerkennung dienen
            p_cursor++;
            char group_name[64] = {0};
            p_cursor = parse_word(p_cursor, group_name, 64);
            // Wir ignorieren den Group-Namen hier, um die Logik zu vereinfachen, 
            // da die usemtl-Tags die Farbe bestimmen.
        }

        // ------------------
        // Vertex (v x y z)
        // ------------------
        else if (*p_cursor == 'v' && *(p_cursor + 1) == ' ') {
            p_cursor += 2; // Gehe hinter "v "
            
            float x, y, z;
            const char *next_p = parse_float(p_cursor, &x);
            if (next_p) next_p = parse_float(next_p, &y);
            if (next_p) next_p = parse_float(next_p, &z);
            
            if (next_p) {
                model->num_vertices++;
                Vertex *new_vertices = (Vertex *)realloc(model->vertices, model->num_vertices * sizeof(Vertex));
                if (!new_vertices) { 
                    free(model->vertices); free(model->faces); 
                    perror("realloc Vertex Fehler"); return 0; 
                }
                model->vertices = new_vertices;
                model->vertices[model->num_vertices - 1] = (Vertex){x, y, z};
                p_cursor = next_p; 
            }
        }
        
        // ------------------
        // Face (f v1 v2 v3 [v4])
        // ------------------
        else if (*p_cursor == 'f' && *(p_cursor + 1) == ' ') {
            p_cursor += 2; // Gehe hinter "f "
            
            unsigned int v[4] = {0};
            int count = 0;
            const char *next_p = p_cursor;
            
            // Versuche, bis zu 4 Indizes zu lesen
            while (count < 4) {
                const char *current_p = next_p;
                
                // Nur den Vertex-Index lesen (ignoriert /t /n)
                current_p = parse_int(current_p, &v[count]);
                
                if (current_p == NULL) break;
                
                // Springe über optionale /t und /n (Textur/Normalen-Indizes)
                if (*current_p == '/') {
                    while (*current_p != ' ' && *current_p != '\t' && *current_p != '\n' && *current_p != '\0') {
                        current_p++;
                    }
                }
                next_p = current_p;
                count++;
            }

            if (count >= 3) { // Muss mindestens ein Dreieck sein
                model->num_faces++;
                Face *new_faces = (Face *)realloc(model->faces, model->num_faces * sizeof(Face));
                if (!new_faces) { 
                    free(model->vertices); free(model->faces); 
                    perror("realloc Face Fehler"); return 0; 
                }
                model->faces = new_faces;

                Face *current_face = &model->faces[model->num_faces - 1];
                for(int i = 0; i < count; i++) {
                    current_face->v[i] = v[i] - 1; // 1-basiert auf 0-basiert
                }
                current_face->mat_id = current_mat;
                current_face->index_count = count;
                p_cursor = next_p; 
            }
        }
        
        // Finde das Ende der aktuellen Zeile
        while (*p_cursor != '\n' && *p_cursor != '\0') {
            p_cursor++;
        }
        if (*p_cursor == '\n') {
            p_cursor++; // Gehe zur nächsten Zeile
        }
    }

    printf("OBJ aus String geladen: %d Vertices, %d Faces.\n", model->num_vertices, model->num_faces);
    return 1;
}

void destroyModel(Model *model) {
    if (model->vertices) free(model->vertices);
    if (model->faces) free(model->faces);
    model->num_vertices = 0;
    model->num_faces = 0;
    model->vertices = NULL;
    model->faces = NULL;
}


// ----------------------------------------------------------------------
// III. OPENGL & SDL2 INITIALISIERUNG
// ----------------------------------------------------------------------

void set_perspective(float fov, float aspect, float near_plane, float far_plane) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    
    // Einfache manuelle Frustum-Berechnung (oder gluPerspective, falls verfügbar)
    float f = 1.0f / tanf(fov / 2.0f * (float)M_PI / 180.0f);
    glFrustum(-near_plane/f, near_plane/f, -aspect*near_plane/f, aspect*near_plane/f, near_plane, far_plane);
}

int initGL() {
    glShadeModel(GL_SMOOTH);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL); 
    
    GLfloat light_ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    GLfloat light_diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat light_position[] = { 20.0f, 20.0f, 20.0f, 1.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);

    glClearColor(0.02f, 0.02f, 0.03f, 1.0f); 
    return 1;
}

int initSDL(int width, int height) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) { 
        fprintf(stderr, "SDL Init Fehler: %s\n", SDL_GetError()); 
        return 0; 
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    
    gWindow = SDL_CreateWindow("Dyson Sphere Viewer (Secure C Parsing)", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (gWindow == NULL) { 
        fprintf(stderr, "Fenster Fehler: %s\n", SDL_GetError()); 
        return 0; 
    }
    gContext = SDL_GL_CreateContext(gWindow);
    if (gContext == NULL) { 
        fprintf(stderr, "GL Kontext Fehler: %s\n", SDL_GetError()); 
        return 0; 
    }
    
    // Setze die Größe der globalen Variablen
    SDL_GetWindowSize(gWindow, &gScreenWidth, &gScreenHeight);
    
    return initGL();
}

void closeSDL() {
    SDL_GL_DeleteContext(gContext);
    SDL_DestroyWindow(gWindow);
    SDL_Quit();
}

// ----------------------------------------------------------------------
// IV. RENDERING-LOGIK
// ----------------------------------------------------------------------

/**
 * Setzt die OpenGL-Farbe basierend auf der Material-ID.
 */
static void set_material_color(MaterialID id) {
    switch (id) {
        case MAT_SUN_CORE:          // Mini-Sonne (Gelb/Weiß glühend)
        case MAT_CORONA_EMISSIVE:   // Äußere Corona (Hellblau/Weiß)
        case MAT_NOZZLE_GLOW:       // Düsen (Rot glühend)
            glColor3f(1.0f, 0.8f, 0.5f);
            break;
        case MAT_CORE:              // Innere Schale
            glColor3f(0.8f, 0.8f, 0.85f); // Hellgrau
            break;
        case MAT_RADIATION:         // Strahlungszone
            glColor3f(0.5f, 0.5f, 0.9f); // Mittelblau
            break;
        case MAT_CONVECTION:        // Konvektionszone
            glColor3f(0.8f, 0.4f, 0.1f); // Orange-Braun
            break;
        case MAT_CRUST_ROCK:        // Kruste
            glColor3f(0.35f, 0.25f, 0.15f); // Dunkelbraun
            break;
        case MAT_HABITAT_GROUND:    // Habitat-Boden
            glColor3f(0.4f, 0.6f, 0.2f); // Grün-Braun
            break;
        case MAT_HABITAT_FOLIAGE:   // Bäume
            glColor3f(0.1f, 0.8f, 0.1f); // Helles Grün
            break;
        case MAT_HABITAT_WATER:     // Seen
            glColor3f(0.2f, 0.4f, 0.8f); // Hellblau
            break;
        case MAT_DEFAULT:
        default:
            glColor3f(0.5f, 0.5f, 0.5f);
            break;
    }
}

void renderModel(const Model *model) {
    if (model->num_faces == 0 || model->num_vertices == 0) return;

    // Nur ein rudimentäres Beleuchtungsmodell (Flache Normalen)
    glEnable(GL_NORMALIZE);
    
    MaterialID last_mat = MAT_DEFAULT;
    
    for (int i = 0; i < model->num_faces; i++) {
        const Face *face = &model->faces[i];
        
        // Materialwechsel nur bei Bedarf
        if (face->mat_id != last_mat) {
            set_material_color(face->mat_id);
            last_mat = face->mat_id;
        }

        // Zeichne Dreiecke (GL_TRIANGLES) und Quads (GL_QUADS)
        if (face->index_count == 3) {
            glBegin(GL_TRIANGLES);
        } else if (face->index_count == 4) {
            glBegin(GL_QUADS);
        } else {
            continue; // Ungültige Face-Anzahl
        }
        
        // Iteriere über die Indizes der Fläche
        for (int j = 0; j < face->index_count; j++) {
            unsigned int idx = face->v[j];
            if (idx < model->num_vertices) {
                const Vertex v = model->vertices[idx];
                glVertex3f(v.x, v.y, v.z);
            }
        }
        glEnd();
    }
}


// ----------------------------------------------------------------------
// V. HAUPTPROGRAMM (GAME LOOP)
// ----------------------------------------------------------------------

int main(int argc, char* args[]) {
    // 1. Laden des Modells
    if (!loadOBJFromString(objData, &gModel)) {
        fprintf(stderr, "Programm beendet aufgrund eines Ladefehlers.\n");
        return 1;
    }

    // 2. Initialisiere Grafik/Fenster
    if (!initSDL(gScreenWidth, gScreenHeight)) {
        destroyModel(&gModel);
        return 1;
    }

    // 3. Hauptschleife
    int running = 1;
    SDL_Event e;
    Uint64 freq = SDL_GetPerformanceFrequency();
    Uint64 prev = SDL_GetPerformanceCounter();
    
    // Kamera-Zentrum und Geschwindigkeiten
    float cx = 0.0f, cy = 0.0f, cz = 0.0f; 
    float az_speed = 0.0f; 
    float el_speed = 0.0f;
    
    printf("\nSteuerung:\n");
    printf(" - Pfeiltasten: Drehung\n");
    printf(" - +/-: Zoom\n");
    printf(" - F: Drahtgitter umschalten\n");
    
    while (running) {
        // Event-Verarbeitung
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT || (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) || (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_q)) {
                running = 0;
            } else if (e.type == SDL_KEYDOWN) {
                SDL_Keycode k = e.key.keysym.sym;
                if (k==SDLK_PLUS || k==SDLK_KP_PLUS) distance = fmaxf(distance-2.0f, 5.0f); // Zoom In
                else if (k==SDLK_MINUS || k==SDLK_KP_MINUS) distance = fminf(distance+2.0f, 100.0f); // Zoom Out
                else if (k==SDLK_f) wireframe = !wireframe;
            } else if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                gScreenWidth = e.window.data1; 
                gScreenHeight = e.window.data2;
                glViewport(0, 0, gScreenWidth, gScreenHeight);
            }
        }
        
        // Tastenstatus abfragen (für kontinuierliche Bewegung)
        const Uint8 *state = SDL_GetKeyboardState(NULL);
        az_speed = 0.0f;
        el_speed = 0.0f;
        if (state[SDL_SCANCODE_LEFT]) az_speed = -40.0f;
        if (state[SDL_SCANCODE_RIGHT]) az_speed = 40.0f;
        if (state[SDL_SCANCODE_UP]) el_speed = 40.0f;
        if (state[SDL_SCANCODE_DOWN]) el_speed = -40.0f;


        // Zeitmessung
        Uint64 now = SDL_GetPerformanceCounter();
        double dt = (double)(now - prev) / freq;
        prev = now;

        // Kamerabewegung aktualisieren
        azimuth += (float)(az_speed * dt);
        elevation += (float)(el_speed * dt);
        
        // Elevation auf -89 bis +89 Grad begrenzen
        if (elevation > 89.0f) elevation = 89.0f;
        if (elevation < -89.0f) elevation = -89.0f;

        // Kamera-Position berechnen
        float az_rad = azimuth * (float)M_PI/180.0f;
        float el_rad = elevation * (float)M_PI/180.0f;
        
        float camX = cx + distance * cosf(el_rad) * cosf(az_rad);
        float camY = cy + distance * sinf(el_rad);
        float camZ = cz + distance * cosf(el_rad) * sinf(az_rad);

        // Rendering
        glViewport(0, 0, gScreenWidth, gScreenHeight);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 1. Perspektive setzen
        set_perspective(60.0f, (float)gScreenWidth/(float)gScreenHeight, 1.0f, 1000.0f);

        // 2. ModelView Matrix setzen (Kamera)
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        
        // Kamera-Position
        // Manuelle LookAt-Simulation: (camX, camY, camZ) schaut auf (cx, cy, cz)
        // Einfacher in Legacy GL: Translate und Rotate
        glTranslatef(0.0f, 0.0f, -distance);
        glRotatef(elevation, 1.0f, 0.0f, 0.0f);
        glRotatef(azimuth, 0.0f, 1.0f, 0.0f);
        glTranslatef(-cx, -cy, -cz); // Zentrum der Welt zum Ursprung bewegen
        
        // 3. Drahtgitter umschalten
        glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
        
        // 4. Modell zeichnen
        renderModel(&gModel);

        SDL_GL_SwapWindow(gWindow);
    }

    // 5. Aufräumen
    destroyModel(&gModel);
    closeSDL();

    return 0;
}
