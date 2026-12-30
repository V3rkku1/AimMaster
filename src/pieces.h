// ---------- Creative: grid building. Tuning in cm (1 u = 1 cm) times UC(): this world is 1.625x real (eye height 2.6). Tile 512, level 384 ----------
#define GS (EYE / 1.6f)
#define UC(cm) ((cm) * 0.01f * GS)
#define BW UC(512) // tile width
#define BH UC(384) // level height
#define BT UC(24) // ramp / cone thickness
#define WT UC(16) // walls and rails
#define FT UC(32) // floors
#define PR UC(35) // capsule radius
#define PH UC(180) // capsule height
#define NPC 8192 // building never stops: past this the oldest piece goes
#define RAIL (BH / 4) // rails on edited floors: as high as a low wall
#define REACH 1.5f // tiles from the player's centre to the slot
enum { P_WALL, P_FLOOR, P_RAMP, P_CONE };
typedef struct { int type, mat, dir, cx, cz, lv, edit; float dmg, t, die; int open; float openT; int wait, foe; } Piece; // wall dir 0: on x = cx*BW, 1: on z = cz*BW; ramp rises toward dir 0 +x, 1 +z, 2 -x, 3 -z
// edit: wall 9 bits (j*3+i, j up) and floor 4 bits (j*2+i, i along x, j along z) = tiles out; cone 4 bits = raised corners; ramp: bits 0-1 kind (0 full, 1 half, 2 quarter turn, 3 half turn), half: bits 2-5 tiles kept, turns: tiles A, B, C at bits 2, 4, 6 (half turn: D is the one left). die: time a collapsing piece goes. open: its door, 1 = open, 2 = which way it swings. wait: built into you, yellow and open until you are out. foe: the box fight bot built it
static Piece pcs[NPC + 1]; // the last one: the blueprint while you edit it before placing
static int nfix; // the first pieces belong to the arena: nothing breaks or edits them
static int npc, pcHit = -1; // pcHit: piece the last map_ray / pc_ray hit
static const float PC_HP0[2][3] = {{90, 99, 110}, {84, 93, 103}}, PC_HP1[2][3] = {{150, 300, 500}, {140, 280, 467}}, PC_BUILDT[2][3] = {{4, 11.5f, 24.5f}, {3.5f, 12, 23}}; // [wall, other][wood, brick, metal]: start HP, max HP, seconds to grow
static float pc_built(const Piece *p, float now) { return Clamp((now - p->t) / PC_BUILDT[p->type != P_WALL][p->mat], 0, 1); }
static float pc_max(const Piece *p, float now) { int o = p->type != P_WALL; return Lerp(PC_HP0[o][p->mat], PC_HP1[o][p->mat], pc_built(p, now)); }
static float pc_hp(const Piece *p, float now) { return pc_max(p, now) - p->dmg; } // damage while building comes off; growth goes on
static int pc_n(const Piece *p) { return p->type == P_WALL || p->type == P_RAMP ? 3 : 2; } // edit grid side
static BoundingBox pc_box(const Piece *p) { // whole piece, rails included
    float x0 = p->cx * BW, z0 = p->cz * BW, y0 = p->lv * BH;
    if (p->type == P_WALL) return p->dir == 0 ? (BoundingBox){{x0 - WT / 2, y0, z0}, {x0 + WT / 2, y0 + BH, z0 + BW}} : (BoundingBox){{x0, y0, z0 - WT / 2}, {x0 + BW, y0 + BH, z0 + WT / 2}};
    float e = p->edit ? RAIL : 0;
    return (BoundingBox){{x0, y0 - (p->type == P_FLOOR ? FT : 0), z0}, {x0 + BW, y0 + (p->type == P_FLOOR ? e : p->type == P_RAMP ? BH + e : p->edit ? BH : BH / 2), z0 + BW}};
}
// Edited shapes, sizes measured from pictures of Fortnite's (wall = 1 x 1). q: convex pieces of the wall that stay; door: left side of the door hole
#define RC(a, b, c, d) {4, {{a, b}, {c, b}, {c, d}, {a, d}}}
#define DOORW 0.28f // door hole width
#define WINB 0.29f // window bottom and top
#define WINT 0.65f
#define DOORH 0.55f // door top
typedef struct { int mask, n; float door; struct { int n; Vector2 p[5]; } q[7]; } WShape;
static const WShape WSH[18] = {
    {0, 1, -1, {RC(0, 0, 1, 1)}},
    {0x1C0, 1, -1, {RC(0, 0, 1, 0.5f)}}, {0x1F8, 1, -1, {RC(0, 0, 1, 0.25f)}}, // medium, low
    {0x1B6, 1, -1, {RC(0, 0, 0.25f, 1)}}, {0x1F6, 1, -1, {RC(0, 0, 0.5f, 0.5f)}}, {0x1FC, 1, -1, {RC(0, 0, 0.5f, 0.25f)}}, // column, medium half, low half
    {0x008, 4, -1, {RC(0, 0, 1, WINB), RC(0, WINT, 1, 1), RC(0, WINB, 0.14f, WINT), RC(0.36f, WINB, 1, WINT)}}, // side window
    {0x010, 4, -1, {RC(0, 0, 1, WINB), RC(0, WINT, 1, 1), RC(0, WINB, 0.33f, WINT), RC(0.67f, WINB, 1, WINT)}}, // middle window
    {0x028, 5, -1, {RC(0, 0, 1, WINB), RC(0, WINT, 1, 1), RC(0, WINB, 0.14f, WINT), RC(0.36f, WINB, 0.64f, WINT), RC(0.86f, WINB, 1, WINT)}}, // two windows
    {0x009, 3, 0.11f, {RC(0, 0, 0.11f, DOORH), RC(0.39f, 0, 1, DOORH), RC(0, DOORH, 1, 1)}}, {0x012, 3, 0.36f, {RC(0, 0, 0.36f, DOORH), RC(0.64f, 0, 1, DOORH), RC(0, DOORH, 1, 1)}}, // side door, middle door
    {0x029, 6, 0.11f, {RC(0, 0, 0.11f, DOORH), RC(0, DOORH, 0.39f, 1), RC(0.39f, 0, 1, WINB), RC(0.39f, WINB, 0.64f, WINT), RC(0.86f, WINB, 1, WINT), RC(0.39f, WINT, 1, 1)}}, // door and window
    {0x1C9, 3, 0.11f, {RC(0, 0, 0.11f, 0.5f), RC(0.39f, 0, 1, 0.5f), RC(0.11f, 0.5f, 0.39f, DOORH)}}, {0x1D2, 3, 0.36f, {RC(0, 0, 0.36f, 0.5f), RC(0.64f, 0, 1, 0.5f), RC(0.36f, 0.5f, 0.64f, DOORH)}}, // medium with a door
    {0x017, 7, -1, {RC(0, 0, 0.09f, 0.55f), {5, {{0, 0.55f}, {0.09f, 0.55f}, {0.25f, 0.75f}, {0.25f, 1}, {0, 1}}}, {4, {{0.25f, 0.75f}, {0.4f, 0.85f}, {0.4f, 1}, {0.25f, 1}}}, RC(0.4f, 0.85f, 0.6f, 1),
                    {4, {{0.6f, 0.85f}, {0.75f, 0.75f}, {0.75f, 1}, {0.6f, 1}}}, {5, {{0.75f, 0.75f}, {0.91f, 0.55f}, {1, 0.55f}, {1, 1}, {0.75f, 1}}}, RC(0.91f, 0, 1, 0.55f)}}, // arch
    {0x036, 4, -1, {RC(0, 0, 0.25f, 0.35f), {5, {{0, 0.35f}, {0.25f, 0.35f}, {0.36f, 0.55f}, {0.36f, 1}, {0, 1}}}, {4, {{0.36f, 0.55f}, {0.62f, 0.72f}, {0.62f, 1}, {0.36f, 1}}}, {4, {{0.62f, 0.72f}, {1, 0.85f}, {1, 1}, {0.62f, 1}}}}}, // half arch
    {0x00B, 1, -1, {{3, {{0, 1}, {1, 0}, {1, 1}}}}}, {0x0C8, 1, -1, {{3, {{0, 0}, {1, 0}, {1, 1}}}}}}; // top diagonal, bottom diagonal
static int wall_mirror(int m) { return (m & 0x49) << 2 | (m & 0x124) >> 2 | (m & 0x92); }
static const WShape *wall_shape(int m, int *mir) { // NULL: Fortnite has no such wall
    for (int k = 0; k < 36; k++) if ((k & 1 ? wall_mirror(WSH[k / 2].mask) : WSH[k / 2].mask) == m) { *mir = k & 1; return &WSH[k / 2]; }
    return NULL;
}
static int tile_dir(int a, int b) { int di = b % 2 - a % 2, dj = b / 2 - a / 2; return abs(di) >= abs(dj) ? (di > 0 ? 0 : 2) : (dj > 0 ? 1 : 3); } // 2x2 tile a to tile b as a direction
// A piece is a few convex plates (walls, floors, rails, doors); meshes, bullets and walking all use them. Ramp and cone surfaces are height fields (pc_height)
typedef struct { Vector3 o, u, v; float t; int n, kind; Vector2 p[6]; } Part; // outline p along unit axes u, v from o; t thick about its plane. kind 0 upright, 1 floor, 2 closed door
#define NPART 9
static Vector3 part_pt(const Part *q, float x, float y, float z) { Vector3 n = Vector3CrossProduct(q->u, q->v); return Vector3Add(Vector3Add(q->o, Vector3Scale(q->u, x)), Vector3Add(Vector3Scale(q->v, y), Vector3Scale(n, z))); }
static void part_rail(Part *q, Vector3 a, Vector3 b, float h) { // rail h high from a to b, sloping with them
    Vector3 d = {b.x - a.x, 0, b.z - a.z};
    float l = Vector3Length(d), k = b.y - a.y;
    *q = (Part){a, Vector3Scale(d, 1 / l), {0, 1, 0}, WT, 4, 0, {{0, 0}, {l, k}, {l, k + h}, {0, h}}};
}
static int pc_parts(const Piece *p, Part *q) {
    Vector3 o = {p->cx * BW, p->lv * BH, p->cz * BW};
    int n = 0, m = p->edit;
    if (p->type == P_WALL) {
        int mir = 0;
        const WShape *w = wall_shape(m, &mir);
        if (!w) w = WSH;
        Part f = {o, p->dir ? (Vector3){1, 0, 0} : (Vector3){0, 0, 1}, {0, 1, 0}, WT};
        for (; n < w->n; n++) {
            q[n] = f, q[n].n = w->q[n].n;
            for (int k = 0; k < q[n].n; k++) { Vector2 a = w->q[n].p[mir ? q[n].n - 1 - k : k]; q[n].p[k] = (Vector2){(mir ? 1 - a.x : a.x) * BW, a.y * BH}; }
        }
        if (w->door >= 0 && !(p->open & 1)) {
            float x = (mir ? 1 - w->door - DOORW : w->door) * BW, h = (m & 0x1C0 ? 0.5f : DOORH) * BH;
            q[n] = f, q[n].n = 4, q[n].kind = 2, q[n].p[0] = (Vector2){x, 0}, q[n].p[1] = (Vector2){x + DOORW * BW, 0}, q[n].p[2] = (Vector2){x + DOORW * BW, h}, q[n++].p[3] = (Vector2){x, h};
        }
        return n;
    }
#define XZ(a, b, h) (Vector3){o.x + (a) * BW, o.y + (h), o.z + (b) * BW}
    if (p->type == P_FLOOR) {
        Part f = {{o.x, o.y - FT / 2, o.z}, {1, 0, 0}, {0, 0, 1}, FT, 0, 1};
        int c = (m & 1) + (m >> 1 & 1) + (m >> 2 & 1) + (m >> 3 & 1), t = 0;
        static const struct { int n[2]; Vector2 p[2][6]; int rails; Vector2 r[4]; } FSH[5] = { // for tile 0 out, 0 and 1 out, 0 and 3 out, all but 3 out; the others are these mirrored
            {{4}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, 0, {{0}}},
            {{4, 4}, {{{0, 0.5f}, {1, 0.5f}, {1, 1}, {0, 1}}, {{0.5f, 0}, {1, 0}, {1, 0.5f}, {0.5f, 0.5f}}}, 2, {{0, 0.5f}, {0.5f, 0.5f}, {0.5f, 0}}},
            {{4}, {{{0, 0.5f}, {1, 0.5f}, {1, 1}, {0, 1}}}, 1, {{0, 0.5f}, {1, 0.5f}}},
            {{6}, {{{0.5f, 0}, {1, 0}, {1, 0.5f}, {0.5f, 1}, {0, 1}, {0, 0.5f}}}, 1, {{0, 0.5f}, {0.5f, 0}}},
            {{5}, {{{0.65f, 0.5f}, {1, 0.5f}, {1, 1}, {0.5f, 1}, {0.5f, 0.65f}}}, 3, {{0.5f, 1}, {0.5f, 0.65f}, {0.65f, 0.5f}, {1, 0.5f}}}};
        int sh = c == 0 ? 0 : c == 1 ? 1 : c == 3 ? 4 : m == 6 || m == 9 ? 3 : 2, fx, fz, sw = sh == 2 && (m == 5 || m == 10); // sw: halves along z
        if (c == 1) while (!(m >> t & 1)) t++;
        if (c == 3) { while (m >> t & 1) t++; t = 3 - t; }
        fx = c == 2 ? m == 6 || m == 10 : t % 2, fz = c == 2 ? m == 12 : t / 2;
#define FP(a) (Vector2){(fx ? 1 - (sw ? (a).y : (a).x) : (sw ? (a).y : (a).x)), (fz ? 1 - (sw ? (a).x : (a).y) : (sw ? (a).x : (a).y))}
        for (int i = 0; i < 2 && FSH[sh].n[i]; i++, n++) {
            q[n] = f, q[n].n = FSH[sh].n[i];
            for (int k = 0; k < q[n].n; k++) { Vector2 a = FP(FSH[sh].p[i][(fx + fz + sw) % 2 ? q[n].n - 1 - k : k]); q[n].p[k] = (Vector2){a.x * BW, a.y * BW}; }
        }
        for (int i = 0; i < FSH[sh].rails; i++) { Vector2 a = FP(FSH[sh].r[i]), b = FP(FSH[sh].r[i + 1]); part_rail(&q[n++], XZ(a.x, a.y, 0), XZ(b.x, b.y, 0), RAIL); }
        if (sh == 3) { Vector2 a = FP(((Vector2){0.5f, 1})), b = FP(((Vector2){1, 0.5f})); part_rail(&q[n++], XZ(a.x, a.y, 0), XZ(b.x, b.y, 0), RAIL); }
#undef FP
        return n;
    }
    if (p->type == P_RAMP && m) { // rails: along the open side of each flight, behind the landing of a half turn
        int k = m & 3, t0 = 0, t1 = 3;
        float r = RAIL * 0.8f;
#define CORN(t, d, e) XZ(0.25f + (t) % 2 * 0.5f + ((d) == 0 ? 0.25f : (d) == 2 ? -0.25f : 0) + ((e) == 0 ? 0.25f : (e) == 2 ? -0.25f : 0), 0.25f + (t) / 2 * 0.5f + ((d) == 1 ? 0.25f : (d) == 3 ? -0.25f : 0) + ((e) == 1 ? 0.25f : (e) == 3 ? -0.25f : 0), 0) // corner of tile t toward sides d and e
#define UP(a, h) ((Vector3){(a).x, (a).y + (h), (a).z})
        if (k == 1) {
            for (int t = 3; t >= 0; t--) if (m >> 2 >> t & 1) t0 = t;
            for (int t = 0; t < 4; t++) if (m >> 2 >> t & 1) t1 = t;
            int in = p->dir % 2 ? (t0 % 2 ? 2 : 0) : (t0 / 2 ? 3 : 1), lo = tile_dir(t0, t1) == p->dir ? t0 : t1, hi = t0 + t1 - lo; // in: the open side
            part_rail(&q[n++], CORN(lo, (p->dir + 2) % 4, in), UP(CORN(hi, p->dir, in), BH), r);
        } else {
            int a = m >> 2 & 3, b = m >> 4 & 3, c = m >> 6 & 3, d = 6 - a - b - c, u = tile_dir(a, b), w = tile_dir(b, c);
            part_rail(&q[n++], CORN(a, (u + 2) % 4, w), UP(CORN(a, u, w), BH / 2), r); // first flight, inner side
            if (k == 2) part_rail(&q[n++], UP(CORN(c, (w + 2) % 4, (u + 2) % 4), BH / 2), UP(CORN(c, w, (u + 2) % 4), BH), r);
            else {
                int x = tile_dir(c, d);
                part_rail(&q[n++], UP(CORN(d, (x + 2) % 4, (w + 2) % 4), BH / 2), UP(CORN(d, x, (w + 2) % 4), BH), r);
                part_rail(&q[n++], UP(CORN(b, u, (w + 2) % 4), BH / 2), UP(CORN(c, u, w), BH / 2), r);
            }
        }
#undef CORN
#undef UP
    }
#undef XZ
    return n;
}
static int poly_clip(const Vector2 *p, int n, float nx, float ny, float c, Vector2 *o) { // the part of convex p with nx*x + ny*y <= c; at most one corner more
    int m = 0;
    for (int i = 0; i < n; i++) {
        Vector2 a = p[i], b = p[(i + 1) % n];
        float da = nx * a.x + ny * a.y - c, db = nx * b.x + ny * b.y - c;
        if (da <= 0) o[m++] = a;
        if ((da < 0 && db > 0) || (da > 0 && db < 0)) o[m++] = Vector2Lerp(a, b, da / (da - db));
    }
    return m;
}
static RayCollision part_ray(const Part *q, Ray r) { // clip the ray to the plate
    Vector3 n = Vector3CrossProduct(q->u, q->v), l = Vector3Subtract(r.position, q->o), hn = n;
    float px = Vector3DotProduct(l, q->u), py = Vector3DotProduct(l, q->v), pz = Vector3DotProduct(l, n), dx = Vector3DotProduct(r.direction, q->u), dy = Vector3DotProduct(r.direction, q->v), dz = Vector3DotProduct(r.direction, n), t0 = -1e9f, t1 = 1e9f;
    for (int e = -2; e < q->n; e++) {
        float a, b; // inside where a + b*t <= 0
        Vector3 m;
        if (e < 0) { float s = e == -1 ? 1 : -1; a = s * pz - q->t / 2, b = s * dz, m = Vector3Scale(n, s); }
        else {
            Vector2 A = q->p[e], B = q->p[(e + 1) % q->n], w = Vector2Normalize((Vector2){B.y - A.y, A.x - B.x});
            a = w.x * (px - A.x) + w.y * (py - A.y), b = w.x * dx + w.y * dy, m = Vector3Add(Vector3Scale(q->u, w.x), Vector3Scale(q->v, w.y));
        }
        if (fabsf(b) < 1e-9f) { if (a > 0) return (RayCollision){0}; continue; }
        float t = -a / b;
        if (b < 0) { if (t > t0) t0 = t, hn = m; } else if (t < t1) t1 = t;
        if (t0 > t1) return (RayCollision){0};
    }
    if (t1 < 0) return (RayCollision){0};
    if (t0 < 0) t0 = t1; // starts inside: where it leaves
    return (RayCollision){1, t0, Vector3Add(r.position, Vector3Scale(r.direction, t0)), hn};
}
static float sd(int d, float u, float v) { return d == 0 ? u : d == 1 ? v : d == 2 ? 1 - u : 1 - v; } // 0..1 across a tile toward direction d
static float pc_height(const Piece *p, float x, float z) { // ramp / cone surface over (x, z); -1e9 outside it
    float u = x / BW - p->cx, v = z / BW - p->cz;
    if (u < -1e-4f || u > 1.0001f || v < -1e-4f || v > 1.0001f) return -1e9f;
    u = Clamp(u, 0, 1), v = Clamp(v, 0, 1);
    int t = (v >= 0.5f) * 2 + (u >= 0.5f), m = p->edit;
    float y0 = p->lv * BH, H = m ? BH : BH / 2; // cones: a plain one peaks half a wall up, raised corners go a full wall up. Every slope is a ramp's
    if (p->type == P_CONE) {
        int n = (m & 1) + (m >> 1 & 1) + (m >> 2 & 1) + (m >> 3 & 1);
        if (!n) return y0 + H * (1 - 2 * fmaxf(fabsf(u - 0.5f), fabsf(v - 0.5f))); // peak in the middle
        if (n == 1) { int c = m == 1 ? 0 : m == 2 ? 1 : m == 4 ? 2 : 3; return y0 + H * (1 - fmaxf(fabsf(u - c % 2), fabsf(v - c / 2))); } // peak in that corner
        if (n == 3) { int c = !(m & 1) ? 0 : !(m & 2) ? 1 : !(m & 4) ? 2 : 3; return y0 + H * fmaxf(fabsf(u - c % 2), fabsf(v - c / 2)); } // valley: low in the corner left out
        if (m == 9) return y0 + H * (1 - fabsf(u - v)); // ridge along the diagonal
        if (m == 6) return y0 + H * (1 - fabsf(u + v - 1));
        return y0 + H * (m == 3 ? 1 - v : m == 12 ? v : m == 5 ? 1 - u : u); // two on one side: sloped roof
    }
    if ((m & 3) == 1 && !(m >> 2 >> t & 1)) return -1e9f; // half-width ramp: the other side is open
    if (m & 2) { // turning stairs: A rises to the middle, B is a landing (half turn: and C), the last one rises from it to the top
        int a = m >> 2 & 3, b = m >> 4 & 3, c = m >> 6 & 3, d = 6 - a - b - c, k = m & 1;
        return t == a ? y0 + BH * sd(tile_dir(a, b), u, v) : t == b || (k && t == c) ? y0 + BH / 2 : t == c ? y0 + BH * sd(tile_dir(b, c), u, v) : k ? y0 + BH * sd(tile_dir(c, d), u, v) : -1e9f;
    }
    return y0 + BH * sd(p->dir, u, v);
}
static Vector3 pc_pt(const Piece *p, float u, float v) { float x = (p->cx + u) * BW, z = (p->cz + v) * BW; return (Vector3){x, pc_height(p, x, z), z}; }
#define HF 8 // ramp / cone surfaces as an 8x8 height grid for drawing and bullets (walking uses the exact height)
static int hf_quad(const Piece *p, int i, int j, Vector3 *q) { // corners of grid cell (i, j), sampled just inside it so creases and open halves come out right; 0 if open
    static const float E = 1e-3f;
    float u0 = (float)i / HF + E, u1 = (float)(i + 1) / HF - E, v0 = (float)j / HF + E, v1 = (float)(j + 1) / HF - E;
    q[0] = pc_pt(p, u0, v0), q[1] = pc_pt(p, u1, v0), q[2] = pc_pt(p, u1, v1), q[3] = pc_pt(p, u0, v1);
    q[0].x = q[3].x = (p->cx + (float)i / HF) * BW, q[1].x = q[2].x = (p->cx + (i + 1.0f) / HF) * BW, q[0].z = q[1].z = (p->cz + (float)j / HF) * BW, q[2].z = q[3].z = (p->cz + (j + 1.0f) / HF) * BW; // heights from just inside, corners on the grid: no slits for bullets to slip through
    return q[0].y > -1e8f && q[1].y > -1e8f && q[2].y > -1e8f && q[3].y > -1e8f;
}
static void pc_take(RayCollision rc, Ray r, RayCollision *best, int k) {
    if (!rc.hit || rc.distance >= best->distance) return;
    if (Vector3DotProduct(rc.normal, r.direction) > 0) rc.normal = Vector3Negate(rc.normal); // triangles are two-sided: face the shooter
    *best = rc, pcHit = k;
}
static void pc_hit(const Piece *p, Ray r, RayCollision *best, int k) { // the piece's own surface, holes left out
    Part q[NPART];
    int n = pc_parts(p, q);
    for (int i = 0; i < n; i++) pc_take(part_ray(&q[i], r), r, best, k);
    if (p->type <= P_FLOOR) return;
    if (p->type == P_RAMP && !p->edit) {
        Vector3 c[4] = {pc_pt(p, 0, 0), pc_pt(p, 1, 0), pc_pt(p, 1, 1), pc_pt(p, 0, 1)};
        for (int t = 0; t < 2; t++) pc_take(GetRayCollisionTriangle(r, c[0], c[1 + t], c[2 + t]), r, best, k);
    } else
        for (int i = 0; i < HF; i++)
            for (int j = 0; j < HF; j++) {
                Vector3 c[4];
                if (hf_quad(p, i, j, c)) pc_take(GetRayCollisionTriangle(r, c[0], c[1], c[2]), r, best, k), pc_take(GetRayCollisionTriangle(r, c[0], c[2], c[3]), r, best, k);
            }
}
static RayCollision pc_ray(Ray r, float maxd) { // nearest piece along the ray (holes let it through), sets pcHit (-1 none)
    RayCollision best = {0};
    best.distance = maxd, pcHit = -1;
    for (int k = 0; k < npc; k++) {
        const Piece *p = &pcs[k];
        if (p->wait) continue;
        BoundingBox bb = pc_box(p);
        RayCollision rb = GetRayCollisionBox(r, bb); // cheap reject (unless the ray starts inside the box)
        if ((!rb.hit || rb.distance > best.distance) && !CheckCollisionBoxes(bb, (BoundingBox){r.position, r.position})) continue;
        pc_hit(p, r, &best, k);
    }
    best.hit = pcHit >= 0;
    return best;
}
// Support: pieces connect where they share a cell edge at a level (wall bottom / top, floor and cone sides, a ramp's low and high edge) or, for walls, a corner post. Level 0 touches the ground
typedef long long EK;
#define EKEY(o, i, j, l) ((((EK)(l) * 3 + (o)) * (1LL << 40)) | ((EK)((i) + 100000) << 20) | (EK)((j) + 100000)) // o 0: x = i line, z j..j+1; o 1: z = j line, x i..i+1; o 2: wall corner post at (i, j)
static EK edge_side(int d, int cx, int cz, int lv) { return d == 0 ? EKEY(0, cx + 1, cz, lv) : d == 1 ? EKEY(1, cx, cz + 1, lv) : d == 2 ? EKEY(0, cx, cz, lv) : EKEY(1, cx, cz, lv); } // a cell's edge on side d
#define NEK 6 // most edges of a piece
static int pc_edges(const Piece *p, EK *e) {
    int x = p->cx, z = p->cz, l = p->lv;
    if (p->type == P_WALL) {
        int o = p->dir;
        e[0] = EKEY(o, x, z, l), e[1] = EKEY(o, x, z, l + 1), e[2] = EKEY(2, x, z, l), e[3] = o ? EKEY(2, x + 1, z, l) : EKEY(2, x, z + 1, l);
        return 4;
    }
    if (p->type == P_RAMP) {
        int m = p->edit, lo = p->dir, hi = p->dir;
        if (m & 2) lo = tile_dir(m >> 2 & 3, m >> 4 & 3), hi = m & 1 ? (lo + 2) % 4 : tile_dir(m >> 4 & 3, m >> 6 & 3); // a half turn ends over the side it starts from
        e[0] = edge_side((lo + 2) % 4, x, z, l), e[1] = edge_side(hi, x, z, l + 1);
        return 2;
    }
    int n = 4;
    for (int d = 0; d < 4; d++) {
        static const int SIDE[4] = {10, 12, 5, 3}; // the two corners on that side
        e[d] = edge_side(d, x, z, l);
        if (p->type == P_CONE && (p->edit & SIDE[d]) == SIDE[d]) e[n++] = edge_side(d, x, z, l + 1); // raised side: holds up the next level, like the top of a ramp
    }
    return n;
}
static int pc_supported(const Piece *g) { // on the ground or sharing an edge with a piece that is not collapsing
    if (g->lv == 0) return 1;
    EK a[NEK], b[NEK];
    int na = pc_edges(g, a);
    for (int k = 0; k < npc; k++) {
        if (pcs[k].die) continue;
        int nb = pc_edges(&pcs[k], b);
        for (int i = 0; i < na; i++)
            for (int j = 0; j < nb; j++) if (a[i] == b[j]) return 1;
    }
    return 0;
}
