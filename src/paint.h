// What is built round the walls of the maps: doors, eaves, ivy, wires, posters, crate braces, site letters, houses behind; and the palettes of the Valorant style. Only drawn, nothing here is solid. Included by main.c
typedef struct { Color wall, side, floor, band, trim, wood, roof; } Pal;
static const Pal PALS[NMAPS + 1] = { // order of MAPS
    {{196, 204, 180, 255}, {240, 224, 188, 255}, {240, 218, 164, 255}, {70, 156, 158, 255}, {240, 156, 74, 255}, {190, 140, 92, 255}, {84, 132, 112, 255}},   // Lagoon
    {{160, 166, 210, 255}, {176, 150, 206, 255}, {120, 126, 158, 255}, {70, 74, 150, 255}, {255, 84, 168, 255}, {150, 122, 120, 255}, {58, 62, 112, 255}},      // Nightfall
    {{214, 218, 218, 255}, {204, 128, 100, 255}, {158, 164, 172, 255}, {64, 104, 134, 255}, {232, 112, 64, 255}, {190, 143, 95, 255}, {74, 98, 118, 255}},     // Drydock
    {{244, 206, 172, 255}, {232, 162, 132, 255}, {206, 194, 194, 255}, {134, 124, 152, 255}, {214, 92, 80, 255}, {180, 122, 88, 255}, {178, 82, 70, 255}},     // Campanile
    {{224, 206, 178, 255}, {226, 164, 138, 255}, {158, 150, 152, 255}, {128, 134, 146, 255}, {110, 104, 98, 255}, {176, 124, 84, 255}, {78, 128, 96, 255}},   // Split
    {{195, 189, 189, 255}, {221, 201, 168, 255}, {191, 181, 167, 255}, {184, 179, 180, 255}, {158, 148, 152, 255}, {186, 142, 100, 255}, {92, 118, 140, 255}},    // Corrode
    {{228, 213, 186, 255}, {221, 203, 175, 255}, {168, 159, 149, 255}, {178, 167, 151, 255}, {132, 94, 68, 255}, {176, 132, 90, 255}, {150, 118, 88, 255}},       // Haven
    {{248, 242, 230, 255}, {164, 208, 228, 255}, {228, 212, 184, 255}, {100, 150, 193, 255}, {231, 203, 108, 255}, {202, 159, 108, 255}, {208, 94, 64, 255}},    // Saltworks
    {{212, 126, 94, 255}, {194, 204, 200, 255}, {166, 164, 168, 255}, {86, 122, 138, 255}, {232, 166, 86, 255}, {180, 130, 88, 255}, {82, 98, 112, 255}},      // Ironyard
    {{244, 208, 152, 255}, {234, 176, 118, 255}, {230, 198, 150, 255}, {95, 149, 139, 255}, {215, 96, 67, 255}, {200, 139, 86, 255}, {194, 86, 58, 255}},     // Sunkeep
    {{234, 238, 240, 255}, {148, 192, 212, 255}, {172, 178, 188, 255}, {89, 165, 180, 255}, {228, 133, 104, 255}, {198, 164, 114, 255}, {70, 98, 124, 255}},   // Relay
    {{248, 228, 184, 255}, {168, 200, 146, 255}, {186, 184, 166, 255}, {127, 153, 114, 255}, {224, 188, 76, 255}, {196, 146, 90, 255}, {184, 98, 68, 255}},     // Vane
    {{236, 178, 146, 255}, {246, 222, 190, 255}, {188, 178, 172, 255}, {108, 104, 128, 255}, {222, 104, 128, 255}, {186, 125, 92, 255}, {108, 98, 118, 255}},    // Terrace
    {{170, 190, 220, 255}, {226, 226, 226, 255}, {240, 244, 250, 255}, {84, 112, 164, 255}, {255, 134, 60, 255}, {168, 130, 112, 255}, {236, 242, 250, 255}},   // Frostline
    {{206, 200, 180, 255}, {250, 236, 208, 255}, {200, 196, 180, 255}, {66, 142, 130, 255}, {226, 96, 72, 255}, {176, 110, 78, 255}, {36, 150, 136, 255}},       // Jade
    {{250, 222, 188, 255}, {236, 176, 148, 255}, {206, 196, 182, 255}, {196, 108, 84, 255}, {214, 92, 72, 255}, {176, 124, 86, 255}, {200, 104, 78, 255}},     // Ascent
    {{246, 206, 152, 255}, {238, 178, 124, 255}, {220, 190, 146, 255}, {78, 140, 152, 255}, {224, 146, 62, 255}, {188, 130, 84, 255}, {82, 144, 150, 255}},     // Bind
    {{226, 218, 190, 255}, {212, 200, 166, 255}, {190, 184, 160, 255}, {112, 150, 112, 255}, {226, 138, 66, 255}, {166, 116, 80, 255}, {92, 138, 112, 255}},     // Lotus
    {{206, 218, 234, 255}, {120, 156, 192, 255}, {238, 243, 250, 255}, {216, 122, 62, 255}, {246, 196, 66, 255}, {166, 130, 104, 255}, {234, 240, 248, 255}},     // Icebox
    {{232, 226, 216, 255}, {150, 196, 204, 255}, {176, 176, 182, 255}, {84, 140, 150, 255}, {236, 124, 84, 255}, {198, 144, 92, 255}, {70, 104, 122, 255}},   // Pit
};
#define PAL (&PALS[S.siteMap])
// Parts of a map that look different from the rest: the first that holds a point wins. x, y as in valmaps.h
enum { UP_TIMBER = 1, UP_NEON = 2, UP_SALT = 4 }; // beams over the ground floor, a strip of light, drifts of salt at the foot of the walls
static const struct Part { unsigned char map; short x0, y0, x1, y1; Pal p; unsigned char mw, ms, mf, up; } LOOKS[] = {
    // Split: the new town of white plaster and dark steel, the shaft and the middle, the old town of pink plaster and wood
    {4, 236, 290, 396, 428, {{216, 206, 198, 255}, {212, 200, 194, 255}, {126, 116, 116, 255}, {92, 112, 114, 255}, {190, 236, 246, 255}, {198, 150, 104, 255}, {66, 116, 100, 255}}, MT_CONCRETE, MT_CONCRETE, MT_WOOD, UP_NEON},
    {4, 0, 0, 1024, 420, {{226, 212, 200, 255}, {222, 206, 194, 255}, {178, 174, 166, 255}, {88, 110, 112, 255}, {190, 236, 246, 255}, {198, 150, 104, 255}, {66, 116, 100, 255}}, MT_CONCRETE, MT_CONCRETE, MT_PAVE, UP_NEON},
    {4, 322, 604, 552, 784, {{230, 166, 152, 255}, {230, 160, 146, 255}, {190, 116, 70, 255}, {222, 212, 204, 255}, {92, 108, 108, 255}, {170, 118, 76, 255}, {76, 124, 92, 255}}, MT_PLASTER, MT_PLASTER, MT_WOOD, 0},
    {4, 352, 412, 716, 756, {{190, 178, 172, 255}, {212, 178, 166, 255}, {146, 138, 138, 255}, {88, 106, 108, 255}, {222, 174, 66, 255}, {150, 136, 122, 255}, {66, 116, 100, 255}}, MT_CONCRETE, MT_PLASTER, MT_PAVE, 0},
    // Corrode: the lane of grey stone, sandstone by A, mid between grey walls and yellow arches, red brick by B
    {5, 138, 120, 366, 420, {{184, 181, 181, 255}, {200, 189, 170, 255}, {166, 159, 151, 255}, {156, 151, 152, 255}, {132, 124, 128, 255}, {168, 134, 100, 255}, {92, 118, 140, 255}}, MT_SANDBLK, MT_SANDBLK, MT_PAVE, UP_SALT},
    {5, 0, 0, 1024, 430, {{208, 157, 125, 255}, {221, 201, 165, 255}, {197, 183, 167, 255}, {200, 193, 188, 255}, {168, 158, 156, 255}, {186, 142, 100, 255}, {92, 118, 140, 255}}, MT_BRICK, MT_SANDBLK, MT_PAVE, UP_TIMBER | UP_SALT},
    {5, 300, 430, 780, 610, {{196, 189, 192, 255}, {222, 201, 162, 255}, {198, 187, 171, 255}, {184, 179, 180, 255}, {158, 148, 152, 255}, {186, 142, 100, 255}, {92, 118, 140, 255}}, MT_SANDBLK, MT_SANDBLK, MT_PAVE, UP_SALT},
    {5, 0, 610, 860, 1024, {{184, 115, 98, 255}, {210, 154, 126, 255}, {190, 177, 165, 255}, {203, 195, 191, 255}, {168, 158, 156, 255}, {186, 142, 100, 255}, {92, 118, 140, 255}}, MT_BRICK, MT_BRICK, MT_PAVE, UP_TIMBER | UP_SALT},
    // Haven: sand on A long, the garage with its blue beams, the monastery of B, the white yard, grass on C long, concrete round C
    {6, 536, 80, 692, 350, {{230, 217, 189, 255}, {225, 207, 179, 255}, {217, 194, 158, 255}, {180, 167, 150, 255}, {150, 126, 100, 255}, {176, 140, 96, 255}, {150, 118, 88, 255}}, MT_PLASTER, MT_PLASTER, MT_SAND, 0},
    {6, 446, 596, 568, 696, {{216, 219, 206, 255}, {214, 218, 202, 255}, {128, 133, 138, 255}, {206, 209, 196, 255}, {186, 72, 48, 255}, {180, 110, 78, 255}, {150, 118, 88, 255}}, MT_PLASTER, MT_WOOD, MT_PAVE, 0},
    {6, 276, 426, 486, 592, {{230, 215, 189, 255}, {223, 205, 177, 255}, {172, 143, 116, 255}, {160, 128, 102, 255}, {182, 70, 46, 255}, {176, 140, 96, 255}, {150, 118, 88, 255}}, MT_PLASTER, MT_PLASTER, MT_WOOD, UP_TIMBER},
    {6, 486, 434, 742, 700, {{237, 232, 221, 255}, {234, 228, 215, 255}, {151, 156, 135, 255}, {218, 212, 199, 255}, {184, 68, 48, 255}, {190, 146, 98, 255}, {150, 118, 88, 255}}, MT_PLASTER, MT_SANDBLK, MT_PAVE, UP_TIMBER},
    {6, 522, 700, 830, 930, {{232, 226, 205, 255}, {227, 220, 198, 255}, {151, 160, 117, 255}, {206, 200, 181, 255}, {150, 106, 70, 255}, {190, 146, 98, 255}, {150, 118, 88, 255}}, MT_PLASTER, MT_SANDBLK, MT_SAND, 0},
    {6, 276, 690, 526, 948, {{206, 208, 206, 255}, {163, 161, 163, 255}, {183, 182, 180, 255}, {150, 148, 151, 255}, {126, 92, 74, 255}, {214, 140, 82, 255}, {150, 118, 88, 255}}, MT_CONCRETE, MT_CONCRETE, MT_CONCRETE, UP_TIMBER},
};
static const struct Part *part_n(int n) { // part n of this map, from 1, or 0
    for (int i = 0; i < NA(LOOKS); i++) if (LOOKS[i].map == S.siteMap && !--n) return &LOOKS[i];
    return 0;
}
static const struct Part *part_at(Vector3 p, int *n) { // n: which part of this map, 0 the rest
    float x = 512 + p.z / MD->v->s, y = 512 - p.x / MD->v->s;
    *n = 0;
    for (int i = 0; i < NA(LOOKS); i++) if (LOOKS[i].map == S.siteMap) { ++*n; if (x >= LOOKS[i].x0 && x < LOOKS[i].x1 && y >= LOOKS[i].y0 && y < LOOKS[i].y1) return &LOOKS[i]; }
    *n = 0;
    return 0;
}
static const Color P_MINT = {84, 222, 168, 255}, P_FRAME = {84, 96, 110, 255};
// loose faces, merged into one mesh per colour like the boxes
enum { T_ROOF, T_UNDER, T_BRACE, T_LEAF, T_LEAF1, T_LEAF2, T_SIGN, T_FAR, T_FAR1, T_FARROOF, T_AWN, T_AWN1, T_SIGN1, T_STONE, T_HILL, T_HILL1, T_PANE, T_LIT, T_SALT, T_CRYST, NT };
static struct { float *v; int n, cap; } vt[NT];
static void vt_face(int k, Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 out, int own) { // out: roughly where it looks; own: light it as if it looked exactly there
    Vector3 n = Vector3CrossProduct(Vector3Subtract(c, a), Vector3Subtract(d, b));
    if (Vector3DotProduct(n, out) < 0) { Vector3 t = b; b = d, d = t, n = Vector3Negate(n); }
    n = Vector3Normalize(own ? out : n);
    if (vt[k].n + 36 > vt[k].cap) vt[k].v = realloc(vt[k].v, (vt[k].cap = vt[k].cap * 2 + 4096) * sizeof(float));
    Vector3 q[6] = {a, b, c, a, c, d};
    for (int i = 0; i < 6; i++) memcpy(vt[k].v + vt[k].n, (float[]){q[i].x, q[i].y, q[i].z, n.x, n.y, n.z}, 24), vt[k].n += 6;
}
static void vt_bar(int k, Vector3 p, Vector3 q, Vector3 n, float w, float h) { // flat bar lying on a wall that looks along n
    Vector3 s = Vector3Scale(Vector3Normalize(Vector3CrossProduct(Vector3Subtract(q, p), n)), w / 2), u = Vector3Scale(n, h);
    Vector3 a = Vector3Subtract(p, s), b = Vector3Add(p, s), c = Vector3Add(q, s), d = Vector3Subtract(q, s);
#define UP(x) Vector3Add(x, u)
    vt_face(k, UP(a), UP(b), UP(c), UP(d), n, 0), vt_face(k, a, UP(a), UP(d), d, Vector3Negate(s), 0), vt_face(k, b, UP(b), UP(c), c, s, 0);
    vt_face(k, a, UP(a), UP(b), b, Vector3Subtract(p, q), 0), vt_face(k, d, UP(d), UP(c), c, Vector3Subtract(q, p), 0);
#undef UP
}
static unsigned vrS;
static float vr(float a, float b) { vrS = vrS * 1664525u + 1013904223u; return a + (b - a) * (vrS >> 8) / 16777216.0f; }
static void leaf(Vector3 p, Vector3 out, float s, int k) { // four corners hanging down, light as on a round bush
    Vector3 o = Vector3Normalize(Vector3Add(out, (Vector3){vr(-0.6f, 0.6f), vr(-0.2f, 0.6f), vr(-0.6f, 0.6f)})), side = Vector3Normalize(Vector3CrossProduct(o, (Vector3){vr(-0.5f, 0.5f), -1, vr(-0.5f, 0.5f)})), dn = Vector3CrossProduct(side, o);
    Vector3 c = Vector3Add(p, Vector3Scale(dn, s * 0.4f)), l = Vector3Normalize(Vector3Add(Vector3Add(out, (Vector3){0, 0.5f, 0}), Vector3Scale(o, 0.5f)));
    vt_face(k, p, Vector3Add(c, Vector3Scale(side, s * 0.42f)), Vector3Add(p, Vector3Scale(dn, s)), Vector3Subtract(c, Vector3Scale(side, s * 0.42f)), o, 0);
    for (int i = 0; i < 6; i++) memcpy(vt[k].v + vt[k].n - 36 + i * 6 + 3, &l, 12);
}
static void bush(Vector3 c, float r, float h, int n, float s) { // crown of a tree: leaves on an egg, light ones on top
    for (int i = 0; i < n; i++) {
        float a = vr(0, 2 * PI), y = vr(-0.7f, 1), q = sqrtf(fmaxf(0, 1 - y * y)) * vr(0.75f, 1.08f);
        Vector3 d = {cosf(a) * q, y, sinf(a) * q};
        leaf((Vector3){c.x + d.x * r, c.y + y * h, c.z + d.z * r}, d, s * vr(0.7f, 1.2f), y > vr(0, 0.9f) ? T_LEAF2 : y > vr(-0.6f, 0.3f) ? T_LEAF1 : T_LEAF);
    }
}
#define DP(a, y, d) dt_box(a, y, 0, 0, d, d).c
static Vector3 dt_out(void) { return Vector3Normalize(Vector3Subtract(DP(0, 0, 1), DP(0, 0, 0))); }
static void ivy(float a, float top, float w, float h) {
    Vector3 out = dt_out();
    float ph = vr(0, 9);
    for (int i = 0, n = (int)(w * h * 30); i < n; i++) {
        float x = vr(-0.5f, 0.5f), t = vr(0, 1), len = h * (1 - 1.6f * x * x) * (0.62f + 0.38f * sinf(x * w * 3.1f + ph) * sinf(x * w * 1.3f + 2 * ph)), d = vr(0.02f, 0.05f + 0.14f * (1 - t));
        leaf(DP(a + x * w, top - t * t * len, d), out, vr(0.12f, 0.24f), d > 0.12f ? T_LEAF2 : vr(0, 1) > 0.35f ? T_LEAF1 : T_LEAF);
    }
}
static void eave(float L, float top) { // tiled edge along the top of a wall
    float in = -fminf((dtSd & 2 ? dtB->s.x : dtB->s.z) / 2, 0.7f), o = 0.85f, e = L / 2 + 0.02f, lo = top - 0.12f, hi = top + 0.45f;
    Vector3 n = dt_out(), up = {n.x * 0.4f, 1, n.z * 0.4f};
    vt_face(T_ROOF, DP(-e, hi, in), DP(e, hi, in), DP(e, lo, o), DP(-e, lo, o), up, 0);
    vt_face(T_UNDER, DP(-e, lo, o), DP(e, lo, o), DP(e, lo - 0.14f, o), DP(-e, lo - 0.14f, o), n, 0);
    vt_face(T_UNDER, DP(-e, lo - 0.14f, o), DP(e, lo - 0.14f, o), DP(e, lo - 0.1f, 0), DP(-e, lo - 0.1f, 0), (Vector3){0, -1, 0}, 0);
    int k = (int)fmaxf(1, L / 1.1f);
    for (int i = 0; i < k; i++) vg_put(G_FRAME, dt_box((i + 0.5f) * L / k - L / 2, lo - 0.22f, 0.14f, 0.18f, 0, o - 0.1f));
}
static const float LETTER[3][2][24] = { // strokes of A, B, C; x 0 .. 0.7, y 0 .. 1, -1 ends
    {{0, 0, 0.35f, 1, 0.7f, 0, -1}, {0.13f, 0.34f, 0.57f, 0.34f, -1}},
    {{0, 0, 0, 1, 0.46f, 1, 0.62f, 0.86f, 0.62f, 0.64f, 0.48f, 0.52f, 0.66f, 0.38f, 0.66f, 0.14f, 0.5f, 0, 0, 0, -1}, {0, 0.52f, 0.48f, 0.52f, -1}},
    {{0.66f, 0.78f, 0.48f, 1, 0.18f, 1, 0, 0.8f, 0, 0.2f, 0.18f, 0, 0.48f, 0, 0.66f, 0.22f, -1}, {-1}},
};
static void site_letters(void) { // each on the nearest wall that looks at its site
    struct { int b, sd; float a; } signs[3] = {{-1}, {-1}, {-1}};
    for (int s = 0; s < NSITE && s < 3; s++) {
        Rectangle q = site_rc(s);
        Vector3 c = {q.x + q.width / 2, 3, q.y + q.height / 2};
        float best = 1e9f;
        for (int i = 0; i < NMAP; i++) for (int sd = 0; sd < 4; sd++) {
            dtB = &MAP[i], dtSd = sd;
            float L = sd & 2 ? dtB->s.z : dtB->s.x;
            if (dtB->k != MB_CRATE || dtB->s.y < 5 || L < 3.4f) continue;
            for (float a = 1.7f - L / 2; a <= L / 2 - 1.6f; a += 0.8f) {
                Vector3 d = Vector3Subtract(c, DP(a, 3 - dtB->f, 0));
                float r = Vector3Length(d), f = Vector3DotProduct(d, dt_out());
                if (r < best && r > 4 && f > 0.6f * r && dt_free(a, 3, 2.6f, 2.6f)) best = r, signs[s].b = i, signs[s].sd = sd, signs[s].a = a;
            }
        }
        if (signs[s].b < 0) continue;
        dtB = &MAP[signs[s].b], dtSd = signs[s].sd, dtTaken[signs[s].b] |= 16 << dtSd;
        Vector3 n = dt_out();
        float fl = Vector3DotProduct(Vector3CrossProduct((Vector3){0, 1, 0}, n), Vector3Subtract(DP(1, 0, 0), DP(0, 0, 0))) > 0 ? 1 : -1; // which way is right for the reader
        Color wc = signs[s].b < MD->nOut ? PALT ? PAL->wall : MD->v->wall : PALT ? PAL->side : MD->v->side;
        int ink = wc.r + wc.g + wc.b > 590 ? T_SIGN1 : T_SIGN; // dark paint on light walls
        for (int k = 0; k < 2; k++)
            for (const float *p = LETTER[s][k]; p[0] >= 0 && p[2] >= 0; p += 2) {
                Vector2 e = Vector2Scale(Vector2Normalize((Vector2){p[2] - p[0], p[3] - p[1]}), 0.05f); // strokes run into each other
                vt_bar(ink, DP(signs[s].a + fl * (p[0] - e.x - 0.34f) * 2.3f, 2 + (p[1] - e.y) * 2.3f, 0.01f), DP(signs[s].a + fl * (p[2] + e.x - 0.34f) * 2.3f, 2 + (p[3] + e.y) * 2.3f, 0.01f), n, 0.34f, 0.015f);
            }
        for (int k = -1; k <= 1; k += 2) vt_bar(ink, DP(signs[s].a - 1.35f, 3.15f + k * 1.55f, 0.01f), DP(signs[s].a + 1.35f, 3.15f + k * 1.55f, 0.01f), n, 0.09f, 0.015f);
    }
}
static void door(float a, int kind) { // shut for good: two wooden wings under a beam, or a roller shutter with an awning
    float w = kind ? 2.6f : 1.9f, h = kind ? 2.7f : 2.5f;
    for (int s = -1; s <= 1; s += 2) vg_put(G_FRAME, dt_box(a + s * (w / 2 + 0.1f), h / 2, 0.2f, h, 0, 0.16f));
    vg_put(G_FRAME, dt_box(a, h + 0.12f, w + 0.7f, 0.24f, 0, 0.22f)), vg_put(G_STONE, dt_box(a, 0.06f, w + 0.4f, 0.12f, 0, 0.2f));
    if (!kind) {
        for (int s = -1; s <= 1; s += 2) {
            vg_put(G_SHUT, dt_box(a + s * w / 4, h / 2, w / 2 - 0.03f, h, 0, 0.07f)), vg_put(G_METAL, dt_box(a + s * 0.12f, 1.05f, 0.05f, 0.26f, 0.07f, 0.13f));
            for (int k = 0; k < 3; k++) vg_put(G_SHUT, dt_box(a + s * w / 4, 0.45f + k * 0.8f, w / 2 - 0.12f, 0.12f, 0.07f, 0.1f));
        }
        return;
    }
    vg_put(G_ROLL, dt_box(a, h / 2, w, h, 0, 0.06f)), vg_put(G_METAL, dt_box(a, 0.16f, w, 0.1f, 0.06f, 0.1f));
    Vector3 n = dt_out(), up = {n.x * 0.5f, 1, n.z * 0.5f};
    if (!PALT) { // the board of a shop that is gone
        vt_bar(T_AWN, DP(a, h + 0.32f, 0), DP(a, h + 0.92f, 0), n, w + 0.5f, 0.07f);
        for (int k = 0; k < 5; k++) { float x = a + (k - 2) * 0.42f; vt_bar(T_AWN1, DP(x, h + 0.45f + 0.12f * (k % 2), 0.07f), DP(x, h + 0.78f, 0.07f), n, 0.24f, 0.01f); }
        return;
    }
    for (int k = 0; k < 7; k++) { // striped cloth
        float x0 = a - w / 2 - 0.3f + k * (w + 0.6f) / 7, x1 = x0 + (w + 0.6f) / 7;
        vt_face(k % 2 ? T_AWN1 : T_AWN, DP(x0, h + 0.95f, 0.02f), DP(x1, h + 0.95f, 0.02f), DP(x1, h + 0.45f, 1.05f), DP(x0, h + 0.45f, 1.05f), up, 0);
        vt_face(k % 2 ? T_AWN1 : T_AWN, DP(x0, h + 0.45f, 1.05f), DP(x1, h + 0.45f, 1.05f), DP(x1, h + 0.25f, 1.07f), DP(x0, h + 0.25f, 1.07f), n, 0);
        vt_face(T_UNDER, DP(x0, h + 0.94f, 0.02f), DP(x1, h + 0.94f, 0.02f), DP(x1, h + 0.44f, 1.04f), DP(x0, h + 0.44f, 1.04f), (Vector3){0, -1, 0}, 0);
    }
}
static int out_at(Vector3 p) { return !in_vmap(MD->v, 512 + p.z / MD->v->s, 512 - p.x / MD->v->s); }
static void house(Vector3 c, float w, float d, float h) { // behind the walls: four sides, a hipped roof, rows of windows
    Vector3 q[4] = {{c.x - w, 0, c.z - d}, {c.x + w, 0, c.z - d}, {c.x + w, 0, c.z + d}, {c.x - w, 0, c.z + d}};
    int k = vr(0, 1) > 0.5f ? T_FAR : T_FAR1;
    float r = h + fminf(w, d) * 0.55f, ov = 1.12f;
    for (int i = 0; i < 4; i++) {
        Vector3 a = q[i], b = q[(i + 1) % 4], o = Vector3Subtract(Vector3Lerp(a, b, 0.5f), c), a1 = a, b1 = b, ra, rb;
        a1.y = b1.y = h, o.y = 0;
        vt_face(k, a, b, b1, a1, o, 0);
        ra = Vector3Lerp(c, a, w > d ? (i % 2 ? 0.45f : 0.45f) : 0.45f), rb = Vector3Lerp(c, b, 0.45f);
        if (w > d) ra.z = rb.z = c.z; else ra.x = rb.x = c.x;
        ra.y = rb.y = r;
        a1 = Vector3Add(c, Vector3Scale(Vector3Subtract(a, c), ov)), b1 = Vector3Add(c, Vector3Scale(Vector3Subtract(b, c), ov)), a1.y = b1.y = h - 0.3f;
        vt_face(T_FARROOF, a1, b1, rb, ra, (Vector3){o.x * 0.1f, 1, o.z * 0.1f}, 0);
        float len = Vector3Distance(a, b);
        int nw = (int)(len / 3);
        for (int j = 0; j < nw; j++) for (float y = 9.5f; y < h - 1.4f; y += 3) {
            Vector3 m = Vector3Add(Vector3Lerp(a, b, (j + 0.5f) / nw), Vector3Scale(Vector3Normalize(o), 0.02f));
            m.y = y;
            vt_bar(T_UNDER, (Vector3){m.x, y - 0.8f, m.z}, (Vector3){m.x, y + 0.8f, m.z}, Vector3Normalize(o), 1.1f, 0.03f);
        }
    }
}
// What stands over the roofs, so that every map is known by its skyline: put together from two shapes
static void prism(int k, Vector3 c, float r0, float r1, float h, int n, float yaw) { // n sides, r0 wide (to the corners) at the bottom, r1 at the top
    Vector3 top = {c.x, c.y + h, c.z}, bot = c;
    for (int i = 0; i < n; i++) {
        float a = yaw + i * 2 * PI / n, b = yaw + (i + 1) * 2 * PI / n;
        Vector3 u = {cosf(a), 0, sinf(a)}, v = {cosf(b), 0, sinf(b)}, p = Vector3Add(bot, Vector3Scale(u, r0)), q = Vector3Add(bot, Vector3Scale(v, r0)), p1 = Vector3Add(top, Vector3Scale(u, r1)), q1 = Vector3Add(top, Vector3Scale(v, r1));
        vt_face(k, p, q, q1, p1, Vector3Add(Vector3Add(u, v), (Vector3){0, (r0 - r1) / h, 0}), 0);
        if (r1 > 0.05f) vt_face(k, p1, q1, top, top, (Vector3){0, 1, 0}, 1);
        if (r0 > r1) continue;
        vt_face(k, p, q, bot, bot, (Vector3){0, -1, 0}, 1);
    }
}
static void beam(int k, Vector3 a, Vector3 b, float w) { // square bar between two points
    Vector3 d = Vector3Normalize(Vector3Subtract(b, a)), s = Vector3Normalize(Vector3CrossProduct(d, fabsf(d.y) > 0.9f ? (Vector3){1, 0, 0} : (Vector3){0, 1, 0})), u = Vector3CrossProduct(s, d);
    for (int i = 0; i < 4; i++) {
        Vector3 n = i < 2 ? s : u, m = i < 2 ? u : s;
        if (i & 1) n = Vector3Negate(n);
        Vector3 o = Vector3Scale(n, w / 2), e = Vector3Scale(m, w / 2);
        vt_face(k, Vector3Add(Vector3Add(a, o), e), Vector3Subtract(Vector3Add(a, o), e), Vector3Subtract(Vector3Add(b, o), e), Vector3Add(Vector3Add(b, o), e), n, 0);
    }
}
#define AT(dx, dy, dz) ((Vector3){c.x + (dx), c.y + (dy), c.z + (dz)})
#define SQ (PI / 4) // a square prism with its sides along the axes
static void mast(Vector3 c, float w, float h) { // lattice: four legs and braces
    for (int i = 0; i < 4; i++) {
        float x0 = (i == 0 || i == 3 ? -w : w) / 2, z0 = (i < 2 ? -w : w) / 2, x1 = (i < 2 ? w : -w) / 2, z1 = (i == 0 || i == 3 ? -w : w) / 2;
        beam(T_AWN, AT(x0, 0, z0), AT(x0, h, z0), 0.3f);
        for (float y = 0; y < h - w * 0.5f; y += w * 1.4f) beam(T_AWN, AT(x0, y, z0), AT(x1, fminf(h, y + w * 1.4f), z1), 0.14f);
    }
}
static void bulb(Vector3 c, float r, int k, int onion) { // dome with a spike
    static const float R[2][7] = {{1, 0.97f, 0.88f, 0.74f, 0.53f, 0.28f, 0.1f}, {0.92f, 1.06f, 1.08f, 0.94f, 0.66f, 0.28f, 0}}, Y[2][7] = {{0, 0.25f, 0.48f, 0.68f, 0.86f, 0.98f, 1.5f}, {0, 0.22f, 0.5f, 0.82f, 1.12f, 1.34f, 1.6f}};
    for (int i = 0; i < 6; i++) prism(k, AT(0, Y[onion][i] * r, 0), R[onion][i] * r, R[onion][i + 1] * r, (Y[onion][i + 1] - Y[onion][i]) * r, 14, 0);
    beam(T_AWN, AT(0, 1.5f * r, 0), AT(0, 2 * r, 0), 0.12f);
}
static void block(Vector3 c, float w, float d, float h, int k) { // high-rise: bands of windows, some lit at night
    Vector3 q[4] = {AT(-w, 0, -d), AT(w, 0, -d), AT(w, 0, d), AT(-w, 0, d)};
    for (int i = 0; i < 4; i++) {
        Vector3 a = q[i], b = q[(i + 1) % 4], a1 = a, b1 = b, o = Vector3Normalize(Vector3Subtract(Vector3Lerp(a, b, 0.5f), c));
        a1.y = b1.y = h, vt_face(k, a, b, b1, a1, o, 0);
        for (float y = 11; y < h - 2; y += 3.4f) for (int j = 0, n = (int)(Vector3Distance(a, b) / 2.6f); j < n; j++) {
            Vector3 m = Vector3Add(Vector3Lerp(a, b, (j + 0.5f) / n), Vector3Scale(o, 0.04f)), e = {o.z * 0.85f, 0, -o.x * 0.85f}; // flat panes: a city has thousands
            vt_face(THEME->sky == 5 && vr(0, 1) < 0.45f ? T_LIT : T_PANE, (Vector3){m.x - e.x, y + 0.25f, m.z - e.z}, (Vector3){m.x + e.x, y + 0.25f, m.z + e.z}, (Vector3){m.x + e.x, y + 2.15f, m.z + e.z}, (Vector3){m.x - e.x, y + 2.15f, m.z - e.z}, o, 0);
        }
    }
    vt_face(T_STONE, AT(-w, h, -d), AT(w, h, -d), AT(w, h, d), AT(-w, h, d), (Vector3){0, 1, 0}, 0);
    prism(T_STONE, AT(0, h, 0), fminf(w, d) * 0.8f, fminf(w, d) * 0.7f, 2.4f, 4, SQ), beam(T_BRACE, AT(w * 0.5f, h, d * 0.4f), AT(w * 0.5f, h + 7, d * 0.4f), 0.2f);
}
enum { L_BELL = 1, L_LIGHT, L_CRANE, L_SHIP, L_BLOCK, L_DOMES, L_PAGODA, L_MILL, L_DISH, L_STACK, L_SHRINE, L_PALM, L_ROCK, L_CRYST };
static void palm(Vector3 c, float h) {
    float lean = vr(0, 2 * PI);
    Vector3 p = c, q;
    for (int i = 1; i <= 6; i++, p = q) q = AT(cosf(lean) * h * 0.012f * i * i, h * i / 6, sinf(lean) * h * 0.012f * i * i), beam(T_UNDER, p, q, 0.42f - 0.03f * i);
    for (int i = 0; i < 11; i++) { // fronds: a rib that bends down, leaves on both sides
        float a = i * 2 * PI / 11 + vr(-0.2f, 0.2f), l = vr(3.4f, 4.6f), up = vr(0.2f, 1);
        Vector3 d = {cosf(a), 0, sinf(a)}, s = {-d.z, 0, d.x}, b0 = p;
        for (int j = 1; j <= 5; j++) {
            float t = j / 5.0f, w = 0.62f * (1 - t * t * 0.9f), w0 = 0.62f * (1 - (t - 0.2f) * (t - 0.2f) * 0.9f);
            Vector3 b1 = Vector3Add(p, (Vector3){d.x * l * t, up * 1.5f * t - 3.2f * t * t, d.z * l * t}), dn = {0, -0.3f, 0};
            for (int e = -1; e <= 1; e += 2) vt_face(i % 3 ? T_LEAF1 : T_LEAF2, b0, b1, Vector3Add(Vector3Add(b1, Vector3Scale(s, e * w)), dn), Vector3Add(Vector3Add(b0, Vector3Scale(s, e * w0)), dn), (Vector3){s.x * e * 0.3f, 1, s.z * e * 0.3f}, 0);
            b0 = b1;
        }
    }
}
static void landmark(int kind, Vector3 c, float h) { // c: on the ground, h: height
    switch (kind) {
    case L_BELL: // brick shaft, open belfry, steep roof
        prism(T_FAR1, c, 5.2f, 4.9f, h * 0.68f, 4, SQ);
        for (int i = 0; i < 3; i++) prism(T_STONE, AT(0, h * (0.3f + 0.19f * i), 0), 5.5f, 5.5f, 0.7f, 4, SQ);
        for (int i = 0; i < 4; i++) for (int s = -1; s <= 1; s++) { float a = i * PI / 2; beam(T_FAR, AT(cosf(a) * 3 - sinf(a) * s * 2.9f, h * 0.68f, sinf(a) * 3 + cosf(a) * s * 2.9f), AT(cosf(a) * 3 - sinf(a) * s * 2.9f, h * 0.8f, sinf(a) * 3 + cosf(a) * s * 2.9f), s ? 0.9f : 0.5f); }
        prism(T_AWN, AT(0, h * 0.71f, 0), 1.7f, 1, 2.2f, 10, 0), prism(T_STONE, AT(0, h * 0.8f, 0), 5.7f, 5.7f, 0.9f, 4, SQ), prism(T_ROOF, AT(0, h * 0.8f + 0.9f, 0), 5, 0, h * 0.2f, 4, SQ), beam(T_AWN, AT(0, h, 0), AT(0, h + 3, 0), 0.2f);
        for (int i = 0; i < 4; i++) { float a = i * PI / 2; vg_put(G_GLASS, (Blk){AT(cosf(a) * 3.5f, h * 0.44f, sinf(a) * 3.5f), {i & 1 ? 1.1f : 0.1f, 2.6f, i & 1 ? 0.1f : 1.1f}}); }
        break;
    case L_LIGHT:
        for (int i = 0; i < 5; i++) { float a = i / 5.0f, b = (i + 1) / 5.0f; prism(i & 1 ? T_AWN : T_SIGN, AT(0, h * 0.8f * a, 0), 4.6f - 2 * a, 4.6f - 2 * b, h * 0.16f, 16, 0); }
        prism(T_STONE, AT(0, h * 0.8f, 0), 3.7f, 3.7f, 0.5f, 16, 0), prism(T_BRACE, AT(0, h * 0.8f + 0.5f, 0), 1.7f, 1.7f, h * 0.1f, 8, 0), prism(T_AWN, AT(0, h * 0.9f + 0.5f, 0), 2.5f, 0, h * 0.09f, 12, 0);
        vg_put(G_LIT, (Blk){AT(0, h * 0.85f + 0.5f, 0), {2.6f, h * 0.06f, 2.6f}});
        break;
    case L_CRANE: { // tower crane with a load on the hook
        float a = c.x * 0.31f + c.z * 0.17f, ca = cosf(a), sa = sinf(a), l = h * 0.95f;
        mast(c, 2.2f, h), prism(T_SIGN, AT(ca * 1.4f, h - 0.6f, sa * 1.4f), 1.9f, 1.9f, 2.4f, 4, a + SQ);
        for (int s = -1; s <= 1; s += 2) beam(T_AWN, AT(-ca * l * 0.35f - sa * s, h + 1.8f, -sa * l * 0.35f + ca * s), AT(ca * l - sa * s * 0.5f, h + 1.8f, sa * l + ca * s * 0.5f), 0.26f);
        beam(T_AWN, AT(0, h + 3.8f, 0), AT(ca * l, h + 2.2f, sa * l), 0.26f);
        for (int i = 0; i < 14; i++) { float t0 = i / 14.0f, t1 = (i + 1) / 14.0f, s = i & 1 ? 1 : -1; beam(T_AWN, AT(ca * l * t0 - sa * s * (1 - 0.5f * t0), h + 1.8f, sa * l * t0 + ca * s * (1 - 0.5f * t0)), AT(ca * l * t1, h + 3.8f - 1.6f * t1, sa * l * t1), 0.13f); }
        beam(T_AWN, AT(0, h + 1.8f, 0), AT(0, h + 8, 0), 0.4f), beam(T_BRACE, AT(0, h + 8, 0), AT(ca * l * 0.7f, h + 2.7f, sa * l * 0.7f), 0.1f), beam(T_BRACE, AT(0, h + 8, 0), AT(-ca * l * 0.33f, h + 1.8f, -sa * l * 0.33f), 0.1f);
        prism(T_STONE, AT(-ca * l * 0.31f, h - 0.6f, -sa * l * 0.31f), 2.2f, 2.2f, 2.4f, 4, a + SQ), beam(T_BRACE, AT(ca * l * 0.6f, h + 1.8f, sa * l * 0.6f), AT(ca * l * 0.6f, h * 0.62f, sa * l * 0.6f), 0.08f);
        prism(T_FARROOF, AT(ca * l * 0.6f, h * 0.62f - 2.6f, sa * l * 0.6f), 2, 2, 2.6f, 4, a + SQ);
    } break;
    case L_SHIP: // the bridge, funnel and masts of the ship in the dock; x points up the map, so she lies along z
        for (int i = 0; i < 4; i++) {
            float w = 4.6f - 0.5f * i, d = 6.5f - 1.1f * i, y = 10 + i * 2.9f;
            Blk b = {AT(0, y + 1.4f, 1.5f), {2 * w, 2.8f, 2 * d}};
            vt_face(T_SIGN, AT(-w, y, 1.5f - d), AT(w, y, 1.5f - d), AT(w, y + 2.8f, 1.5f - d), AT(-w, y + 2.8f, 1.5f - d), (Vector3){0, 0, -1}, 0), vt_face(T_SIGN, AT(-w, y, 1.5f + d), AT(w, y, 1.5f + d), AT(w, y + 2.8f, 1.5f + d), AT(-w, y + 2.8f, 1.5f + d), (Vector3){0, 0, 1}, 0);
            for (int s = -1; s <= 1; s += 2) vt_face(T_SIGN, AT(s * w, y, 1.5f - d), AT(s * w, y, 1.5f + d), AT(s * w, y + 2.8f, 1.5f + d), AT(s * w, y + 2.8f, 1.5f - d), (Vector3){s, 0, 0}, 0);
            vg_put(G_GLASS, (Blk){{b.c.x, b.c.y + 0.4f, b.c.z}, {b.s.x + 0.08f, i == 3 ? 1.3f : 0.8f, b.s.z - 1}}), vg_put(G_GLASS, (Blk){{b.c.x, b.c.y + 0.4f, b.c.z}, {b.s.x - 1, i == 3 ? 1.3f : 0.8f, b.s.z + 0.08f}});
            vg_put(G_STONE, (Blk){AT(0, y + 2.85f, 1.5f), {b.s.x + 1.2f, 0.18f, b.s.z + 1.2f}});
        }
        prism(T_AWN, AT(0, 10, 11), 2.4f, 2.1f, 11, 14, 0), prism(T_SIGN, AT(0, 17.4f, 11), 2.34f, 2.28f, 1.6f, 14, 0), prism(T_BRACE, AT(0, 21, 11), 2.2f, 2.2f, 1.2f, 14, 0);
        beam(T_AWN, AT(0, 21.6f, 0), AT(0, h, 0), 0.4f), beam(T_AWN, AT(-3, h - 4, 0), AT(3, h - 4, 0), 0.2f), beam(T_AWN, AT(-2, h - 6, 0), AT(2, h - 6, 0), 0.2f);
        break;
    case L_BLOCK: block(c, vr(6, 9), vr(6, 9), h, vr(0, 1) < 0.5f ? T_FAR : T_FAR1); break;
    case L_DOMES: { // hall with a dome, in the desert a slim tower at each side
        int sun = THEME == &TH_SUN;
        prism(T_FAR, c, 12, 12, h * 0.45f, 4, SQ), prism(T_STONE, AT(0, h * 0.45f, 0), 12.4f, 12.4f, 0.6f, 4, SQ), prism(T_FAR, AT(0, h * 0.45f, 0), 6.6f, 6.6f, h * 0.12f, 14, 0), bulb(AT(0, h * 0.57f, 0), 6, T_FARROOF, sun);
        for (int s = -1; sun && s <= 1; s += 2) prism(T_FAR, AT(s * 9.5f, 0, 9.5f), 2, 1.5f, h * 0.78f, 10, 0), prism(T_STONE, AT(s * 9.5f, h * 0.78f, 9.5f), 2.4f, 2.4f, 0.6f, 10, 0), prism(T_FAR, AT(s * 9.5f, h * 0.78f + 0.6f, 9.5f), 1.2f, 1.2f, h * 0.09f, 10, 0), bulb(AT(s * 9.5f, h * 0.87f + 0.6f, 9.5f), 1.6f, T_FARROOF, 1);
    } break;
    case L_PAGODA:
        for (int i = 0; i < 5; i++) {
            float w = 6.8f - i * 0.95f, y = i * h * 0.17f, t = h * 0.17f;
            prism(i ? T_FAR : T_STONE, AT(0, y, 0), w, w, t, 4, SQ), prism(T_AWN, AT(0, y + t * 0.62f, 0), w + 0.15f, w + 0.15f, t * 0.12f, 4, SQ);
            prism(T_ROOF, AT(0, y + t * 0.98f, 0), w + 2.7f, w + 0.9f, t * 0.22f, 4, SQ), prism(T_ROOF, AT(0, y + t * 1.2f, 0), w + 0.9f, w - 1, t * 0.2f, 4, SQ); // flatter at the rim: the roof curves
            for (int k = 0; k < 4; k++) { float a = SQ + k * PI / 2, r = w + 2.6f; beam(T_AWN, AT(cosf(a) * r, y + t * 0.98f, sinf(a) * r), AT(cosf(a) * (r + 0.9f), y + t * 1.12f, sinf(a) * (r + 0.9f)), 0.3f); }
        }
        prism(T_ROOF, AT(0, h * 0.87f, 0), 2.6f, 0.3f, h * 0.07f, 4, SQ), beam(T_AWN, AT(0, h * 0.92f, 0), AT(0, h, 0), 0.3f);
        break;
    case L_MILL: { // on the mill's block
        prism(T_FAR, c, 5.2f, 3.4f, h * 0.7f, 12, 0), prism(T_ROOF, AT(0, h * 0.7f, 0), 4, 0.4f, h * 0.18f, 12, 0);
        for (int i = 0; i < 4; i++) {
            float a = 0.5f + i * PI / 2, l = h * 0.46f, y = h * 0.74f, z = -4.4f, ux = cosf(a), uy = sinf(a);
            beam(T_UNDER, AT(0, y, z), AT(ux * l, y + uy * l, z), 0.28f);
            Vector3 q[4] = {AT(ux * l * 0.2f, y + uy * l * 0.2f, z), AT(ux * l, y + uy * l, z), AT(ux * l - uy * 1.9f, y + uy * l + ux * 1.9f, z), AT(ux * l * 0.2f - uy * 1.9f, y + uy * l * 0.2f + ux * 1.9f, z)};
            for (int s = -1; s <= 1; s += 2) vt_face(T_SIGN, q[0], q[1], q[2], q[3], (Vector3){0, 0, s}, 0);
        }
        beam(T_UNDER, AT(0, h * 0.74f, -4.8f), AT(0, h * 0.74f, 0), 0.6f);
    } break;
    case L_DISH: { // radio telescope on a drum
        prism(T_STONE, c, 5, 4.2f, h * 0.5f, 12, 0), prism(T_BRACE, AT(0, h * 0.5f, 0), 1.6f, 1.2f, h * 0.14f, 8, 0);
        Vector3 n = Vector3Normalize((Vector3){0.5f, 0.75f, 0.45f}), s = Vector3Normalize(Vector3CrossProduct(n, (Vector3){0, 1, 0})), u = Vector3CrossProduct(s, n), b = AT(0, h * 0.64f, 0);
        float R = h * 0.36f;
#define DH(r, a) Vector3Add(b, Vector3Add(Vector3Scale(n, (r) * (r) * R * 0.34f), Vector3Add(Vector3Scale(s, cosf(a) * (r) * R), Vector3Scale(u, sinf(a) * (r) * R))))
        for (int i = 0; i < 18; i++) for (int j = 0; j < 3; j++) for (int e = -1; e <= 1; e += 2) { float a = i * PI / 9, a1 = a + PI / 9, r = j / 3.0f, r1 = (j + 1) / 3.0f; vt_face(e > 0 ? T_SIGN : T_STONE, DH(r, a), DH(r, a1), DH(r1, a1), DH(r1, a), Vector3Scale(n, (float)e), 0); }
        for (int i = 0; i < 3; i++) beam(T_AWN, DH(0.9f, i * 2.1f), Vector3Add(b, Vector3Scale(n, R * 0.95f)), 0.16f);
#undef DH
        mast(AT(9, 0, 7), 1.8f, h * 1.15f);
    } break;
    case L_STACK: // two chimneys of a works, bands near the top
        for (int s = 0; s < 2; s++) { float y = h * (1 - 0.14f * s), x = s * 9.0f; prism(T_FAR1, AT(x, 0, 0), 2.8f, 1.9f, y * 0.8f, 14, 0); for (int i = 0; i < 4; i++) prism(i & 1 ? T_SIGN : T_AWN, AT(x, y * (0.8f + 0.05f * i), 0), 1.9f - 0.06f * i, 1.84f - 0.06f * i, y * 0.05f, 14, 0); }
        break;
    case L_SHRINE: // stepped pyramid with a temple on top, overgrown
        for (int i = 0; i < 6; i++) { float w = h * (0.95f - 0.13f * i), y = h * 0.13f * i; prism(T_STONE, AT(0, y, 0), w, w * 0.95f, h * 0.13f, 4, SQ); for (int k = 0; k < 5; k++) { float a = SQ + (int)vr(0, 4) * PI / 2, q = vr(-0.6f, 0.6f) * w; bush(AT(cosf(a - SQ) * w * 0.7f - sinf(a - SQ) * q, y + h * 0.13f, sinf(a - SQ) * w * 0.7f + cosf(a - SQ) * q), 1.6f, 0.9f, 60, 0.8f); } }
        prism(T_FAR, AT(0, h * 0.78f, 0), h * 0.2f, h * 0.18f, h * 0.13f, 4, SQ), prism(T_ROOF, AT(0, h * 0.91f, 0), h * 0.23f, h * 0.16f, h * 0.09f, 4, SQ);
        vg_put(G_GLASS, (Blk){AT(0, h * 0.83f, 0), {h * 0.29f, h * 0.08f, h * 0.05f}}), vg_put(G_GLASS, (Blk){AT(0, h * 0.83f, 0), {h * 0.05f, h * 0.08f, h * 0.29f}});
        break;
    case L_PALM: palm(c, h); break;
    case L_CRYST: // spikes that lean out of one foot
        for (int i = 0; i < 7; i++) { float a = i * 0.9f + c.x, q = h * (1 - 0.11f * i), l = 0.05f + 0.06f * i, r = h * (0.075f - 0.006f * i); Vector3 t = AT(cosf(a) * q * l, q * 0.8f, sinf(a) * q * l), e = AT(cosf(a) * q * l * 1.3f, q, sinf(a) * q * l * 1.3f); for (int j = 0; j < 5; j++) { float u = j * 2 * PI / 5, v = u + 2 * PI / 5; Vector3 p0 = {cosf(u) * r, 0, sinf(u) * r}, p1 = {cosf(v) * r, 0, sinf(v) * r}, o = Vector3Add(p0, p1); vt_face(T_CRYST, Vector3Add(c, p0), Vector3Add(c, p1), Vector3Add(t, p1), Vector3Add(t, p0), o, 0), vt_face(T_CRYST, Vector3Add(t, p0), Vector3Add(t, p1), e, e, o, 0); } }
        break;
    case L_ROCK: // needle of rock with green on it
        for (int i = 0; i < 3; i++) { float a = i * 2.2f, q = h * (0.55f + 0.225f * (2 - i)); Vector3 b = AT(cosf(a) * h * 0.12f * i, 0, sinf(a) * h * 0.12f * i); prism(T_HILL1, b, h * 0.17f, h * 0.12f, q * 0.6f, 7, a), b.y = q * 0.6f, prism(T_HILL1, b, h * 0.12f, h * 0.045f, q * 0.4f, 7, a), b.y = q, bush(b, h * 0.07f, h * 0.05f, 160, 1.2f); }
        break;
    }
}
static const struct { unsigned char map, kind; short x, y, h; } MARKS[] = { // x, y as in valmaps.h, in the solid parts of the map or outside
    {0, L_SHRINE, 330, 1010, 46}, {0, L_LIGHT, 760, 330, 34}, {0, L_ROCK, 90, 90, 60}, {0, L_ROCK, 1130, 780, 70}, {0, L_PALM, 700, 300, 14}, {0, L_PALM, 820, 380, 13}, {0, L_PALM, 780, 690, 15}, {0, L_PALM, 830, 640, 13}, {0, L_PALM, 360, 420, 14}, {0, L_PALM, 330, 610, 15}, {0, L_PALM, 700, 60, 14}, {0, L_PALM, 1025, 300, 15}, {0, L_PALM, 460, 50, 15}, {0, L_PALM, 740, 920, 14}, {0, L_PALM, 380, 970, 14}, {0, L_PALM, 1015, 700, 14}, {0, L_PALM, 270, 290, 14},
    {1, L_BLOCK, 670, 512, 58}, {1, L_BLOCK, 480, 555, 40}, {1, L_BLOCK, 300, 560, 48}, {1, L_BLOCK, 430, 355, 36}, {1, L_BLOCK, 870, 450, 44}, {1, L_BLOCK, 740, 255, 40}, {1, L_BLOCK, 690, 710, 34}, {1, L_CRANE, 790, 720, 52},
    {2, L_SHIP, 735, 512, 38}, {2, L_CRANE, 480, 512, 30}, {2, L_CRANE, 825, 310, 44}, {2, L_CRANE, 340, 330, 40}, {2, L_STACK, 840, 720, 38},
    {3, L_BELL, 560, 520, 46}, {3, L_DOMES, 380, 390, 34}, {3, L_DOMES, 360, 1030, 40}, {3, L_BELL, 1080, 300, 40},
    {4, L_BLOCK, 330, 560, 44}, {4, L_BLOCK, 610, 560, 52}, {4, L_PAGODA, 740, 560, 34}, {4, L_CRANE, 860, 250, 44},
    {5, L_CRANE, 500, 625, 46}, {5, L_BELL, 300, 500, 36}, {5, L_CRYST, 800, 560, 30}, {5, L_CRYST, 1100, 200, 60}, {5, L_CRYST, 60, 60, 70}, {5, L_CRYST, 700, 1000, 48}, {5, L_CRYST, 120, 860, 40},
    {6, L_PAGODA, 520, 200, 42}, {6, L_PAGODA, 720, 760, 34}, {6, L_ROCK, 60, 200, 90}, {6, L_ROCK, 100, 860, 80},
    {7, L_LIGHT, 440, 390, 36}, {7, L_STACK, 860, 340, 34}, {7, L_DOMES, 1090, 700, 30},
    {8, L_STACK, 350, 380, 44}, {8, L_CRANE, 850, 640, 46}, {8, L_STACK, 750, 210, 38},
    {9, L_DOMES, 400, 400, 38}, {9, L_BELL, 800, 370, 34}, {9, L_PALM, 280, 330, 14}, {9, L_PALM, 640, 640, 14}, {9, L_PALM, 610, 380, 14}, {9, L_PALM, 830, 700, 14}, {9, L_PALM, 290, 640, 15}, {9, L_PALM, 1010, 330, 15},
    {10, L_DISH, 560, 350, 34}, {10, L_DISH, 540, 610, 30}, {10, L_ROCK, 60, 160, 90}, {10, L_ROCK, 1120, 860, 80},
    {11, L_MILL, 480, 215, 30}, {11, L_MILL, 660, 370, 32}, {11, L_MILL, 640, 1000, 36},
    {12, L_DOMES, 860, 320, 32}, {12, L_BELL, 380, 620, 42}, {12, L_PAGODA, 820, 680, 30},
    {13, L_DISH, 620, 385, 36}, {13, L_CRANE, 820, 330, 46}, {13, L_STACK, 800, 640, 40}, {13, L_CRANE, 320, 580, 40},
    {14, L_PAGODA, 330, 360, 48}, {14, L_PAGODA, 840, 380, 32}, {14, L_PAGODA, 840, 660, 32}, {14, L_ROCK, 40, 60, 120}, {14, L_ROCK, 30, 900, 100}, {14, L_ROCK, 560, 1100, 90}, {14, L_ROCK, 620, -60, 110}, {14, L_ROCK, 1160, 520, 90},
    {15, L_BELL, 590, 355, 46}, {15, L_DOMES, 640, 570, 34}, {15, L_BELL, 60, 250, 40}, {15, L_DOMES, 900, 900, 44}, {15, L_BELL, 1080, 420, 40},
    {16, L_DOMES, 490, 235, 32}, {16, L_BELL, 400, 500, 36}, {16, L_PALM, 800, 420, 15}, {16, L_PALM, 830, 400, 13}, {16, L_PALM, 780, 460, 14}, {16, L_PALM, 610, 390, 14}, {16, L_PALM, 520, 740, 14}, {16, L_DOMES, 860, 760, 38},
    {17, L_SHRINE, 640, 430, 40}, {17, L_ROCK, 60, 60, 110}, {17, L_ROCK, 40, 860, 90}, {17, L_ROCK, 980, 180, 100}, {17, L_ROCK, 760, 980, 80}, {17, L_PALM, 460, 760, 13}, {17, L_PALM, 670, 640, 14},
    {18, L_CRANE, 490, 420, 44}, {18, L_CRYST, 60, 160, 60}, {18, L_CRYST, 60, 800, 54}, {18, L_CRYST, 860, 820, 60}, {18, L_SHIP, 880, 180, 40}, {18, L_STACK, 370, 660, 30},
};
static const unsigned char HILLS[NMAPS + 1] = {26, 0, 0, 34, 0, 20, 90, 0, 0, 40, 100, 30, 46, 110, 100, 0, 60, 110, 100}; // how high the horizon rises, m
static void skyline(void) {
    for (int i = 0; i < NA(MARKS); i++) if (MARKS[i].map == S.siteMap) { Vector2 q = vm_at(MD->v, MARKS[i].x, MARKS[i].y); landmark(MARKS[i].kind, (Vector3){q.x, 0, q.y}, MARKS[i].h); }
    if (S.siteMap == 1 || S.siteMap == 4) for (int i = 0; i < 26; i++) { float a = i * 2 * PI / 26 + vr(-0.08f, 0.08f), r = vr(125, 190); block((Vector3){cosf(a) * r, 0, sinf(a) * r}, vr(8, 13), vr(8, 13), vr(40, 95), i & 1 ? T_FAR : T_FAR1); }
    float hh = HILLS[S.siteMap];
    for (int ring = 0; hh && ring < 2; ring++) { // two ranges, the far one higher
        float ph = vr(0, 9), R = ring ? 330 : 240, hs = hh * (ring ? 1 : 0.55f);
        Vector3 p[3], q[3];
        for (int i = 0; i <= 110; i++) {
            float a = i * 2 * PI / 110, n = 0.55f + 0.3f * sinf(a * 5 + ph) + 0.15f * sinf(a * 13 + 2 * ph) + (i % 110 ? 0.1f * sinf(i * 2.4f) : 0), h = hs * fmaxf(0.12f, n);
            for (int k = 0; k < 3; k++) { float r = R + (k - 1) * hs * 1.1f + (k == 1 ? 9 * sinf(a * 23) : 0); q[k] = (Vector3){cosf(a) * r, k == 0 ? -2 : k == 1 ? h * 0.52f : h, sinf(a) * r}; }
            for (int k = 0; i && k < 2; k++) vt_face(ring ? T_HILL1 : T_HILL, p[k], q[k], q[k + 1], p[k + 1], (Vector3){-cosf(a), 1, -sinf(a)}, 0);
            memcpy(p, q, sizeof p);
        }
    }
}
static void wire(Vector3 a, Vector3 b, float sag, int lamps) { // hangs from wall to wall
    Vector3 p = a;
    for (int i = 1; i <= 10; i++) {
        float t = i / 10.0f;
        Vector3 q = Vector3Lerp(a, b, t);
        q.y -= sag * 4 * t * (1 - t), beam(T_BRACE, p, q, 0.04f), p = q;
        if (lamps && i < 10) vg_put(G_LIT, (Blk){{q.x, q.y - 0.13f, q.z}, {0.13f, 0.17f, 0.13f}});
    }
}
static void patch(float a, float y, float w, float h) { // the plaster has come off: bricks
    for (float v = 0.07f - h / 2; v < h / 2; v += 0.14f) {
        float k = w / 2 * sqrtf(1 - 4 * v * v / (h * h)), l = -k * vr(0.6f, 1.1f), r = k * vr(0.6f, 1.1f);
        vg_put(G_PATCH, dt_box(a + (l + r) / 2, y + v, r - l, 0.14f, 0, 0.012f));
    }
}
static void clutter(float L, float top) { // a side of a wall in the CS2 style: posters, pallets, broken plaster, rubble. All flat or below the knee: nothing you could take for cover
    Vector3 n = dt_out();
    int brick = (dtB - MAP < MD->nOut || !MD->v ? MD->mWall : MD->mSide) == MT_BRICK;
    for (int k = 0; !brick && k < (int)(L / 5) + 1; k++) {
        float w = vr(0.7f, 2), h = vr(0.5f, 1.5f), a = vr(-0.5f, 0.5f) * fmaxf(0, L - w), y = vr(0, 1) < 0.5f ? h / 2 + vr(0.3f, 0.7f) : vr(2.5f, fmaxf(2.6f, top - 1.5f));
        if (y + h / 2 < top && dt_free(a, y, w, h)) patch(a, y, w, h);
    }
    if (L > 2 && vr(0, 1) < 0.35f) for (int k = 0, m = 1 + (vr(0, 1) < 0.5f); k < m; k++) { // posters, side by side
        float a = vr(-0.2f, 0.2f) * L + k * 1.05f, y = vr(1.7f, 1.9f);
        if (!dt_free(a, y, 1, 1.4f)) break;
        vt_bar(T_SIGN, DP(a, y - 0.65f, 0.012f), DP(a, y + 0.65f, 0.012f), n, 0.9f, 0.01f), vt_bar(k ? T_SIGN1 : T_AWN, DP(a, y + 0.02f, 0.022f), DP(a, y + 0.55f, 0.022f), n, 0.74f, 0.006f);
        for (int j = 0; j < 4; j++) vt_bar(T_BRACE, DP(a, y - 0.18f - j * 0.11f, 0.022f), DP(a, y - 0.14f - j * 0.11f, 0.022f), n, 0.7f - 0.12f * (j % 3), 0.004f);
    }
    if (L > 2.5f && vr(0, 1) < 0.25f) { // a pallet leans on the wall
        float a = vr(-0.5f, 0.5f) * (L - 1.4f);
        if (dt_free(a, 0.6f, 1.2f, 1.1f)) { for (int k = 0; k < 6; k++) vg_put(G_CRATE, dt_box(a - 0.5f + k * 0.2f, 0.6f, 0.13f, 1.2f, 0.11f, 0.135f)); for (int k = 0; k < 3; k++) vg_put(G_CRATE, dt_box(a, 0.1f + k * 0.5f, 1.13f, 0.1f, 0.012f, 0.11f)); }
    }
    for (int k = 0; k < (int)(L * 1.2f); k++) { // rubble
        float s = vr(0.05f, 0.17f), a = vr(-0.5f, 0.5f) * L;
        if (vr(0, 1) < 0.5f || !open_at(DP(a, 0.2f, 0.3f))) continue;
        Blk b = dt_box(a, s * 0.4f, s, s * 0.8f, 0.05f, 0.05f + s);
        b.yaw = vr(0, 3), vg_put(vr(0, 1) < 0.5f ? G_PATCH : G_STONE, b);
    }
}
static void dress(void) { // everything round the walls
    vrS = 77 + S.siteMap, memset(dtTaken, 0, sizeof dtTaken);
    if (MD->v) site_letters(), skyline();
    for (int i = 0; i < NMAP; i++) {
        const Blk *b = &MAP[i];
        float top = b->c.y + b->s.y / 2 - b->f, bot = b->c.y - b->s.y / 2 - b->f;
        for (int sd = 0; sd < 4; sd++) {
            dtB = b, dtSd = sd;
            float L = sd & 2 ? b->s.z : b->s.x;
            if (b->k <= MB_CONT && b->s.y < 4 && b->k != MB_CONT) { // crate: posts and slanted braces, a field about 1.8 m wide
                int nu = (int)fmaxf(1, roundf(L / 1.8f)), nv = (int)fmaxf(1, roundf(b->s.y / 1.8f));
                Vector3 n = dt_out();
                float w = L / nu, h = b->s.y / nv;
                for (int u = 0; u < nu; u++) for (int v = 0; v < nv; v++) {
                    float a0 = u * w - L / 2, y0 = bot + v * h;
                    vt_bar(T_BRACE, DP(a0, y0 + ((u + v) % 2 ? h : 0), 0), DP(a0 + w, y0 + ((u + v) % 2 ? 0 : h), 0), n, 0.1f, 0.045f);
                    if (u) vt_bar(T_BRACE, DP(a0, y0, 0), DP(a0, y0 + h, 0), n, 0.13f, 0.06f);
                    if (v) vt_bar(T_BRACE, DP(a0, y0, 0), DP(a0 + w, y0, 0), n, 0.13f, 0.06f);
                }
                continue;
            }
            if (b->k != MB_CRATE || b->s.y < 4) continue;
            int z = 0, up = PALT && MD->v && part_at(DP(0, 0, 0.5f), &z) ? part_at(DP(0, 0, 0.5f), &z)->up : 0, nb = (int)fmaxf(1, L / 3.3f);
            int seen = open_at(DP(0, top - 0.6f, 0.5f)) || open_at(DP(0.4f * L, top - 0.6f, 0.5f)) || open_at(DP(-0.4f * L, top - 0.6f, 0.5f));
            if (seen && top > (MD->v ? 8 : 4.2f) && L > 0.8f && (PALT || MD->mWall != MT_CONCRETE)) eave(L, top);
            if (seen && MD->v && top > 8 && L > 2.5f && vr(0, 1) < 0.3f) { // a wire to the wall across
                Vector3 p = DP(vr(-0.3f, 0.3f) * L, vr(6, 7.6f), 0.02f), n = Vector3RotateByAxisAngle(dt_out(), (Vector3){0, 1, 0}, vr(-0.5f, 0.5f));
                float l = open_at(Vector3Add(p, Vector3Scale(n, 0.1f))) ? map_hit((Ray){p, n}) : 99;
                if (l > 5 && l < 22) wire(p, Vector3Add(p, Vector3Scale(n, l)), l * 0.05f, up & UP_TIMBER && vr(0, 1) < 0.6f);
            }
            if (!PALT && bot < 0.1f && seen) clutter(L, top);
            if (seen && up & UP_TIMBER && top > 8.5f && L > 1) { // light plaster between beams, the posts beside the windows
                float w = L / nb, lo = 5, hi = top - 0.25f;
                vg_put(G_STONE, dt_box(0, (lo + hi) / 2, L, hi - lo, 0, 0.008f)), vg_put(G_FRAME, dt_box(0, lo, L + 0.1f, 0.3f, 0, 0.16f)), vg_put(G_FRAME, dt_box(0, hi - 0.1f, L, 0.22f, 0, 0.1f));
                for (int k = 0; k <= nb; k++) {
                    float a = k * w - L / 2;
                    vg_put(G_FRAME, dt_box(a, (lo + hi) / 2, 0.22f, hi - lo, 0, 0.1f));
                    for (int s = -1; s <= 1; s += 2) if ((s < 0 ? k : nb - k) && w > 2.4f) vt_bar(T_UNDER, DP(a, lo + 1.1f, 0), DP(a + s * 0.75f, lo, 0), dt_out(), 0.17f, 0.07f);
                }
            }
            if (seen && up & UP_NEON && top > 6) vg_put(G_DARK, dt_box(0, 4.75f, L, 0.34f, 0, 0.1f)), vg_put(G_NEON, dt_box(0, 4.6f, L, 0.07f, 0.1f, 0.14f));
            if (up & UP_SALT && bot < 0.1f && L > 1.5f && open_at(DP(0, 0.5f, 0.3f)) && vr(0, 1) < 0.7f) {
                int n = (int)(L / 0.8f) + 1;
                Vector3 p0 = {0}, q0 = {0}, out = dt_out();
                for (int k = 0; k <= n; k++) {
                    float a = (k / (float)n - 0.5f) * L, h = k % n ? vr(0.08f, 0.4f) : 0, d = 0.05f + h * vr(1.6f, 3);
                    Vector3 p1 = DP(a, h, 0), q1 = DP(a, 0.004f, d);
                    if (k) vt_face(T_SALT, p0, p1, q1, q0, Vector3Add(out, (Vector3){0, 1, 0}), 0);
                    p0 = p1, q0 = q1;
                }
            }
            if (bot < 0.1f && L > 3.4f && !(dtTaken[i] >> sd & 0x11) && vr(0, 1) < 0.4f) {
                float a = vr(-0.5f, 0.5f) * (L - 3.4f);
                int kind = vr(0, 1) > (up & UP_TIMBER ? 0.85f : 0.5f);
                if (dt_free(a, 1.7f, 3.2f, 2.6f)) door(a, kind), dtTaken[i] |= 1 << sd;
            }
            if (seen && L > 2.5f && !(dtTaken[i] >> sd & 0x11) && vr(0, 1) < (PALT ? 0.35f : 0.15f)) {
                float w = vr(1.6f, fminf(L, 5)), a = vr(-0.5f, 0.5f) * (L - w), y = top > 8 && vr(0, 1) < 0.6f ? top - 0.3f : fminf(top, vr(4.6f, 6.4f)), h = vr(1.2f, fminf(3.6f, y - 2.3f));
                if (dt_free(a, y - h / 2, w * 0.9f, h * 0.8f)) ivy(a, y, w, h);
            }
            if (bot < 0.1f && L > 1.5f && !(z && part_n(z)->mf == MT_WOOD)) for (int k = 0; k < (int)(L * 0.5f); k++) { // grass at the foot of the wall
                float a = vr(-0.5f, 0.5f) * L;
                if (vr(0, 1) < (PALT ? 0.55f : 0.75f) || !open_at(DP(a, 0.3f, 0.2f))) continue;
                for (int j = 0; j < 14; j++) {
                    Vector3 p = DP(a + vr(-0.22f, 0.22f), 0, vr(0.04f, 0.2f)), n = dt_out(), t = {p.x + vr(-0.1f, 0.1f) + n.x * 0.08f, p.y + vr(0.1f, 0.32f), p.z + vr(-0.1f, 0.1f) + n.z * 0.08f}, r = Vector3Scale(Vector3CrossProduct(n, (Vector3){0, 1, 0}), 0.022f);
                    vt_face(j % 3 ? T_LEAF1 : T_LEAF2, Vector3Add(p, r), Vector3Subtract(p, r), t, t, Vector3Add(n, (Vector3){0, 0.8f, 0}), 1);
                }
            }
            if (MD->v && i < MD->nOut && L > 4 && out_at(DP(0, 0, 3)) && !seen) { // behind the outer walls: trees and houses that look over them
                float r = vr(0, 1), w = vr(3.5f, 6), d = vr(3.5f, 6), off = d * 1.5f + 3;
                Vector3 c = DP(vr(-0.3f, 0.3f) * L, -b->f, off);
                int ok = 1;
                for (int k = 0; k < 8; k++) ok &= out_at((Vector3){c.x + cosf(k * PI / 4) * 9, 0, c.z + sinf(k * PI / 4) * 9});
                if (r < 0.45f && ok) house(c, w, d, vr(3, 10) + top + b->f);
                else if (r > 0.6f) { c = DP(vr(-0.4f, 0.4f) * L, vr(0.5f, 3.5f) + top, 4); if (out_at(c)) bush(c, vr(2, 3.4f), vr(2, 3), 420, 0.75f); }
            }
        }
    }
}
