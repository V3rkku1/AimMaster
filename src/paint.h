// The Valorant style at quality "Realistic": every map's palette and what is built round its walls (ivy, eaves, crate braces, site letters, houses behind). Only drawn, nothing here is solid. Included by main.c
typedef struct { Color wall, side, floor, band, trim, wood, roof; } Pal;
static const Pal PALS[NMAPS + 1] = { // order of MAPS
    {{242, 210, 158, 255}, {234, 178, 120, 255}, {230, 200, 152, 255}, {104, 147, 140, 255}, {218, 108, 72, 255}, {196, 137, 86, 255}, {186, 86, 62, 255}},   // Dust
    {{178, 184, 214, 255}, {128, 156, 200, 255}, {128, 134, 160, 255}, {96, 113, 160, 255}, {215, 172, 99, 255}, {170, 132, 106, 255}, {74, 86, 130, 255}},    // Night
    {{214, 218, 218, 255}, {128, 176, 190, 255}, {158, 164, 172, 255}, {91, 133, 149, 255}, {220, 182, 89, 255}, {190, 143, 95, 255}, {74, 98, 118, 255}},    // Harbor
    {{230, 140, 102, 255}, {246, 216, 178, 255}, {196, 178, 162, 255}, {118, 125, 111, 255}, {241, 188, 94, 255}, {180, 116, 79, 255}, {150, 78, 72, 255}},    // Town
    {{226, 216, 202, 255}, {236, 186, 132, 255}, {162, 162, 168, 255}, {94, 154, 152, 255}, {244, 194, 77, 255}, {194, 137, 86, 255}, {66, 116, 126, 255}},   // Split
    {{220, 200, 180, 255}, {206, 194, 186, 255}, {212, 182, 146, 255}, {181, 118, 91, 255}, {228, 152, 94, 255}, {186, 134, 88, 255}, {84, 108, 132, 255}},    // Corrode
    {{244, 214, 160, 255}, {238, 172, 98, 255}, {184, 172, 158, 255}, {186, 114, 80, 255}, {232, 113, 70, 255}, {196, 121, 77, 255}, {112, 92, 92, 255}},       // Haven
    {{248, 242, 230, 255}, {164, 208, 228, 255}, {228, 212, 184, 255}, {100, 150, 193, 255}, {231, 203, 108, 255}, {202, 159, 108, 255}, {208, 94, 64, 255}},    // Saltworks
    {{212, 126, 94, 255}, {194, 204, 200, 255}, {166, 164, 168, 255}, {86, 122, 138, 255}, {232, 166, 86, 255}, {180, 130, 88, 255}, {82, 98, 112, 255}},      // Ironyard
    {{244, 208, 152, 255}, {234, 176, 118, 255}, {230, 198, 150, 255}, {95, 149, 139, 255}, {215, 96, 67, 255}, {200, 139, 86, 255}, {194, 86, 58, 255}},     // Sunkeep
    {{234, 238, 240, 255}, {148, 192, 212, 255}, {172, 178, 188, 255}, {89, 165, 180, 255}, {228, 133, 104, 255}, {198, 164, 114, 255}, {70, 98, 124, 255}},   // Relay
    {{248, 228, 184, 255}, {168, 200, 146, 255}, {186, 184, 166, 255}, {127, 153, 114, 255}, {224, 188, 76, 255}, {196, 146, 90, 255}, {184, 98, 68, 255}},     // Vane
    {{236, 178, 146, 255}, {246, 222, 190, 255}, {188, 178, 172, 255}, {108, 104, 128, 255}, {222, 104, 128, 255}, {186, 125, 92, 255}, {108, 98, 118, 255}},    // Terrace
    {{232, 226, 216, 255}, {150, 196, 204, 255}, {176, 176, 182, 255}, {84, 140, 150, 255}, {236, 124, 84, 255}, {198, 144, 92, 255}, {70, 104, 122, 255}},   // Pit
};
#define PAL (&PALS[S.siteMap])
static const Color P_MINT = {84, 222, 168, 255}, P_FRAME = {84, 96, 110, 255};
// loose faces, merged into one mesh per colour like the boxes
enum { T_ROOF, T_UNDER, T_BRACE, T_LEAF, T_LEAF1, T_LEAF2, T_SIGN, T_FAR, T_FAR1, T_FARROOF, T_AWN, T_AWN1, T_SIGN1, NT };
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
                Vector3 d = Vector3Subtract(c, DP(a, 3, 0));
                float r = Vector3Length(d), f = Vector3DotProduct(d, dt_out());
                if (r < best && r > 4 && f > 0.6f * r && dt_free(a, 3, 2.6f, 2.6f)) best = r, signs[s].b = i, signs[s].sd = sd, signs[s].a = a;
            }
        }
        if (signs[s].b < 0) continue;
        dtB = &MAP[signs[s].b], dtSd = signs[s].sd, dtTaken[signs[s].b] |= 16 << dtSd;
        Vector3 n = dt_out();
        float fl = Vector3DotProduct(Vector3CrossProduct((Vector3){0, 1, 0}, n), Vector3Subtract(DP(1, 0, 0), DP(0, 0, 0))) > 0 ? 1 : -1; // which way is right for the reader
        Color wc = signs[s].b < MD->nOut ? PAL->wall : PAL->side;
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
static void dress(void) { // everything round the walls
    vrS = 77 + S.siteMap, memset(dtTaken, 0, sizeof dtTaken);
    if (MD->v) site_letters();
    for (int i = 0; i < NMAP; i++) {
        const Blk *b = &MAP[i];
        float top = b->c.y + b->s.y / 2, bot = b->c.y - b->s.y / 2;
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
            int seen = open_at(DP(0, top - 0.6f, 0.5f)) || open_at(DP(0.4f * L, top - 0.6f, 0.5f)) || open_at(DP(-0.4f * L, top - 0.6f, 0.5f));
            if (seen && top > (MD->v ? 8 : 4.2f) && L > 0.8f) eave(L, top);
            if (bot < 0.1f && L > 3.4f && !(dtTaken[i] >> sd & 0x11) && vr(0, 1) < 0.4f) {
                float a = vr(-0.5f, 0.5f) * (L - 3.4f);
                int kind = vr(0, 1) > 0.5f;
                if (dt_free(a, 1.7f, 3.2f, 2.6f)) door(a, kind), dtTaken[i] |= 1 << sd;
            }
            if (seen && L > 2.5f && !(dtTaken[i] >> sd & 0x11) && vr(0, 1) < 0.35f) {
                float w = vr(1.6f, fminf(L, 5)), a = vr(-0.5f, 0.5f) * (L - w), y = top > 8 && vr(0, 1) < 0.6f ? top - 0.3f : fminf(top, vr(4.6f, 6.4f)), h = vr(1.2f, fminf(3.6f, y - 2.3f));
                if (dt_free(a, y - h / 2, w * 0.9f, h * 0.8f)) ivy(a, y, w, h);
            }
            if (bot < 0.1f && L > 1.5f) for (int k = 0; k < (int)(L * 0.5f); k++) { // grass at the foot of the wall
                float a = vr(-0.5f, 0.5f) * L;
                if (vr(0, 1) < 0.55f || !open_at(DP(a, 0.3f, 0.2f))) continue;
                for (int j = 0; j < 14; j++) {
                    Vector3 p = DP(a + vr(-0.22f, 0.22f), 0, vr(0.04f, 0.2f)), n = dt_out(), t = {p.x + vr(-0.1f, 0.1f) + n.x * 0.08f, vr(0.1f, 0.32f), p.z + vr(-0.1f, 0.1f) + n.z * 0.08f}, r = Vector3Scale(Vector3CrossProduct(n, (Vector3){0, 1, 0}), 0.022f);
                    vt_face(j % 3 ? T_LEAF1 : T_LEAF2, Vector3Add(p, r), Vector3Subtract(p, r), t, t, Vector3Add(n, (Vector3){0, 0.8f, 0}), 1);
                }
            }
            if (MD->v && i < MD->nOut && L > 4 && out_at(DP(0, 0, 3)) && !seen) { // behind the outer walls: trees and houses that look over them
                float r = vr(0, 1), w = vr(3.5f, 6), d = vr(3.5f, 6), off = d * 1.5f + 3;
                Vector3 c = DP(vr(-0.3f, 0.3f) * L, 0, off);
                int ok = 1;
                for (int k = 0; k < 8; k++) ok &= out_at((Vector3){c.x + cosf(k * PI / 4) * 9, 0, c.z + sinf(k * PI / 4) * 9});
                if (r < 0.45f && ok) house(c, w, d, vr(13, 20));
                else if (r > 0.6f) { c = DP(vr(-0.4f, 0.4f) * L, vr(10.5f, 13.5f), 4); if (out_at(c)) bush(c, vr(2, 3.4f), vr(2, 3), 420, 0.75f); }
            }
        }
    }
}
