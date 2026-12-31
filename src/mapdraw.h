// Draws the maps, the build pieces and the aim room. Included by main.c after the bots' fields
static void mbox(Vector3 p, Vector3 size, Color c, int mt) { // box in a map material
    float a = MT_TILE(mt), z = 0;
    SetShaderValue(sh, albLoc, &a, SHADER_UNIFORM_FLOAT);
    DrawModelEx(matCube[mt], p, (Vector3){0, 1, 0}, 0, size, c);
    SetShaderValue(sh, albLoc, &z, SHADER_UNIFORM_FLOAT);
}
static const Color PC_COL[3] = {{190, 140, 92, 255}, {172, 170, 164, 255}, {136, 148, 160, 255}}; // chips when shot
static const int PC_MT[3] = {MT_WOOD, MT_BRICK, MT_CONT};
// Piece meshes: made the first time a shape is needed, then one draw call each. Every plank, beam or panel stores its centre (tangent xyz)
// and a delay (tangent w) for the build-in animation; colour alpha = how much photo texture shows.
#define PMV 9000
static float pmP[PMV * 3], pmN[PMV * 3], pmT[PMV * 2], pmG[PMV * 4];
static Color pmC[PMV];
static int pmn;
static unsigned pmSeed;
static float pm_rnd(void) { pmSeed = pmSeed * 1103515245u + 12345u; return (pmSeed >> 16 & 1023) / 1023.0f; }
static float board_v(int b, int n, float k) { static const int B[10] = {2, 68, 123, 182, 231, 279, 337, 386, 435, 478}; b %= 10 - n; return Lerp(B[b] + 4, B[b + n] - 4, k) / 480; } // n boards of the wood photo
static void pm_quad(const Vector3 *q, const Vector2 *uv, Vector3 out, Color c, Vector3 ctr, float d) { // q in a ring; out: which way it faces
    if (pmn + 6 > PMV) return;
    Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(q[1], q[0]), Vector3Subtract(q[2], q[0])));
    int fl = Vector3DotProduct(n, out) < 0;
    if (fl) n = Vector3Negate(n);
    static const int ix[2][6] = {{0, 1, 2, 0, 2, 3}, {0, 2, 1, 0, 3, 2}};
    for (int k = 0; k < 6; k++, pmn++) {
        int i = ix[fl][k];
        memcpy(pmP + pmn * 3, &q[i], 12), memcpy(pmN + pmn * 3, &n, 12), memcpy(pmT + pmn * 2, &uv[i], 8), pmC[pmn] = c;
        pmG[pmn * 4] = ctr.x, pmG[pmn * 4 + 1] = ctr.y, pmG[pmn * 4 + 2] = ctr.z, pmG[pmn * 4 + 3] = d;
    }
}
static void pm_box(Vector3 c, const Vector3 *h, Color col, float d, int board) { // h: three half edges. board: grain along the longest edge, else the texture at its real size
    float len[3] = {Vector3Length(h[0]), Vector3Length(h[1]), Vector3Length(h[2])}, off = pm_rnd();
    int L = len[0] >= len[1] && len[0] >= len[2] ? 0 : len[1] >= len[2] ? 1 : 2, b = (int)(pm_rnd() * 8.99f);
    for (int ax = 0; ax < 3; ax++) for (int s = -1; s <= 1; s += 2) {
        int a = ax ? 0 : 2, e = ax == 1 ? 2 : 1;
        if (board && e == L) e = a, a = L;
        Vector3 q[4];
        Vector2 uv[4];
        for (int k = 0; k < 4; k++) {
            float x = k == 1 || k == 2 ? 1 : -1, y = k > 1 ? 1 : -1;
            q[k] = Vector3Add(Vector3Add(c, Vector3Scale(h[ax], (float)s)), Vector3Add(Vector3Scale(h[a], x), Vector3Scale(h[e], y)));
            uv[k] = board ? (Vector2){off + x * len[a] / 4.8f, board_v(b, 1, (y + 1) / 2)} : (Vector2){Vector3DotProduct(q[k], h[a]) / len[a] / 1.8f, -Vector3DotProduct(q[k], h[e]) / len[e] / 1.8f};
        }
        pm_quad(q, uv, Vector3Scale(h[ax], (float)s), col, c, d);
    }
}
static Color shade(Color c, float k) { return (Color){(unsigned char)Clamp(c.r * k, 0, 255), (unsigned char)Clamp(c.g * k, 0, 255), (unsigned char)Clamp(c.b * k, 0, 255), c.a}; }
static const Color PM_FILL[3] = {{250, 230, 200, 255}, {214, 160, 132, 255}, {186, 198, 212, 60}}, PM_FRAME[3] = {{186, 150, 110, 255}, {214, 208, 198, 0}, {108, 120, 136, 30}};
static void pm_beam(Vector3 a, Vector3 b, Vector3 up, float w, float t, int mat, float d) { // square bar from a to b, w wide, t thick along up
    Vector3 l = Vector3Subtract(b, a), sd = Vector3Normalize(Vector3CrossProduct(l, up)), n = Vector3Normalize(Vector3CrossProduct(sd, l));
    pm_box(Vector3Scale(Vector3Add(a, b), 0.5f), (Vector3[3]){Vector3Scale(l, 0.5f), Vector3Scale(sd, w / 2), Vector3Scale(n, t / 2)}, shade(PM_FRAME[mat], 0.92f + 0.12f * pm_rnd()), d, mat == 0);
}
static void pm_strip(const Part *q, const Vector2 *p, int n, float t, Color col, float d, int ax, float lo, float hi, int b) { // a board or panel: outline p on both faces, t to each side of the plane; closed along the band edges lo and hi of axis ax. b >= 0: board b of the wood photo
    Vector3 c = {0}, nn = Vector3CrossProduct(q->u, q->v);
    Vector2 uv[12];
    float off = pm_rnd();
    for (int i = 0; i < n; i++) {
        float al = ax ? p[i].x : p[i].y, ac = ax ? p[i].y : p[i].x;
        c = Vector3Add(c, Vector3Scale(part_pt(q, p[i].x, p[i].y, 0), 1.0f / n));
        uv[i] = b >= 0 ? (Vector2){off + al / 4.8f, board_v(b, 1, (ac - lo) / (hi - lo))} : (Vector2){p[i].x / 3, -p[i].y / 3};
    }
    for (int s = -1; s <= 1; s += 2) for (int k = 1; k + 1 < n; k += 2) {
        int ix[4] = {0, k, k + 1, k + 2 < n ? k + 2 : k + 1};
        Vector3 v[4];
        Vector2 w[4];
        for (int e = 0; e < 4; e++) v[e] = part_pt(q, p[ix[e]].x, p[ix[e]].y, s * t), w[e] = uv[ix[e]];
        pm_quad(v, w, Vector3Scale(nn, (float)s), col, c, d);
    }
    for (int i = 0; ax >= 0 && i < n; i++) {
        Vector2 a = p[i], e = p[(i + 1) % n];
        float x = ax ? a.y : a.x, y = ax ? e.y : e.x;
        if (fabsf(x - y) > 1e-4f || (x > lo + 1e-3f && x < hi - 1e-3f)) continue;
        pm_quad((Vector3[4]){part_pt(q, a.x, a.y, -t), part_pt(q, e.x, e.y, -t), part_pt(q, e.x, e.y, t), part_pt(q, a.x, a.y, t)}, (Vector2[4]){uv[i], uv[(i + 1) % n], uv[(i + 1) % n], uv[i]}, Vector3Scale(ax ? q->v : q->u, x < (lo + hi) / 2 ? -1.0f : 1.0f), col, c, d);
    }
}
static int poly_in(const Part *q, Vector2 c) { for (int e = 0; e < q->n; e++) { Vector2 a = q->p[e], b = q->p[(e + 1) % q->n]; if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) < 0) return 0; } return 1; }
static void pm_parts(const Part *q, int n, int mat) { // plates as planks, bricks or corrugated sheet, with a bar along every edge that doesn't join another plate of the same plane
    for (int k = 0; k < n; k++) {
        const Part *a = &q[k];
        if (a->kind == 2) continue;
        float x1 = 0, y1 = 0, row = BW / 16 * (mat ? 2 : 1), rib = BW / 18, W = 0.3f;
        for (int i = 0; i < a->n; i++) x1 = fmaxf(x1, a->p[i].x), y1 = fmaxf(y1, a->p[i].y);
        Vector2 c[12], d[12];
        if (mat != 1) pmSeed = 5, pm_strip(a, a->p, a->n, a->t * 0.17f, mat ? PM_FILL[2] : (Color){90, 62, 40, 0}, mat ? 0.3f : 1, -1, 0, 1, -1); // backing
        for (int i = 0; mat < 2 && i * row < y1 - 1e-3f; i++) { // planks, brick courses: the same in every plate, so a row runs on past the joints
            float gap = mat ? 0 : 0.014f, lo = i * row + gap, hi = (i + 1) * row - gap;
            int m = poly_clip(a->p, a->n, 0, 1, hi, c);
            m = poly_clip(c, m, 0, -1, -lo, d);
            pmSeed = i * 7919u + 13;
            float r1 = pm_rnd(), r2 = pm_rnd(), r3 = pm_rnd();
            if (m > 2) pm_strip(a, d, m, a->t * (mat ? 0.4f : 0.32f + 0.08f * r1), mat ? PM_FILL[1] : shade(PM_FILL[0], 0.78f + 0.24f * r2), Clamp(0.6f * lo / BH, 0, 0.6f) + 0.4f * r3, 1, lo, hi, mat ? -1 : (int)(r3 * 8.99f));
        }
        for (int i = 0; mat == 2 && i * rib < x1 - 1e-3f; i++) { // corrugation
            float lo = (i + 0.24f) * rib, hi = (i + 0.76f) * rib;
            int m = poly_clip(a->p, a->n, 1, 0, hi, c);
            m = poly_clip(c, m, -1, 0, -lo, d);
            pmSeed = i * 7919u + 13;
            if (m > 2) pm_strip(a, d, m, a->t * 0.34f, shade(PM_FILL[2], 1.12f + 0.08f * pm_rnd()), 0.2f + 0.7f * lo / BW, 0, lo, hi, -1);
        }
        Vector3 nn = Vector3CrossProduct(a->u, a->v);
        for (int e = 0; e < a->n; e++) {
            Vector2 A = a->p[e], B = a->p[(e + 1) % a->n], w = Vector2Normalize(Vector2Subtract(B, A)), in = {-w.y, w.x};
            float l = Vector2Distance(A, B), at[40];
            int m = 0;
            at[m++] = 0;
            for (int j = 0; j < n; j++) for (int i = 0; i < q[j].n && j != k && m < 38; i++) { // corners of its neighbours along this edge
                Vector2 h = Vector2Subtract(q[j].p[i], A);
                float g = Vector2DotProduct(h, w);
                if (fabsf(Vector2DotProduct(h, in)) < 1e-3f && g > 1e-3f && g < l - 1e-3f) { int z = m++; while (at[z - 1] > g) at[z] = at[z - 1], z--; at[z] = g; }
            }
            at[m] = l;
            for (int i = 0; i < m; i++) {
                float g = (at[i] + at[i + 1]) / 2;
                Vector2 out = {A.x + w.x * g - in.x * 0.01f, A.y + w.y * g - in.y * 0.01f};
                int join = at[i + 1] - at[i] < 1e-3f;
                for (int j = 0; j < n; j++) join |= j != k && Vector3Equals(q[j].o, a->o) && Vector3Equals(q[j].v, a->v) && q[j].kind != 2 && poly_in(&q[j], out);
                if (join) continue;
                Vector2 s0 = {A.x + w.x * at[i] + in.x * W / 2, A.y + w.y * at[i] + in.y * W / 2}, s1 = {A.x + w.x * at[i + 1] + in.x * W / 2, A.y + w.y * at[i + 1] + in.y * W / 2};
                for (int z = 0; z < 2; z++) { // round a hole the bars run on to close its corners
                    Vector2 *c = z ? &s1 : &s0, f = {c->x + w.x * (z ? W : -W) / 2, c->y + w.y * (z ? W : -W) / 2};
                    int in2 = poly_in(a, f);
                    for (int j = 0; j < n; j++) in2 |= Vector3Equals(q[j].o, a->o) && Vector3Equals(q[j].v, a->v) && q[j].kind != 2 && poly_in(&q[j], f);
                    if (in2) *c = (Vector2){c->x + w.x * (z ? W : -W), c->y + w.y * (z ? W : -W)};
                }
                pmSeed = 77 + e * 31 + i;
                pm_beam(part_pt(a, s0.x, s0.y, 0), part_pt(a, s1.x, s1.y, 0), nn, W, a->t * (1 - 0.03f * (e % 3)), mat, 0.5f + 0.5f * pm_rnd()); // crossing bars differ a little in thickness: no flicker
            }
        }
    }
}
static void pm_slab(int t0, int t1, int d, float h0, float h1, int mat) { // the part of a ramp over 2x2 tiles t0..t1 (corners), rising toward d from h0 to h1
    float h = BW / 2, x0 = t0 % 2 * h, z0 = t0 / 2 * h, x1 = t1 % 2 * h + h, z1 = t1 / 2 * h + h;
    Vector3 a = d % 2 ? (Vector3){x1 - x0, 0, 0} : (Vector3){0, 0, z1 - z0}, b = d == 0 ? (Vector3){x1 - x0, h1 - h0, 0} : d == 1 ? (Vector3){0, h1 - h0, z1 - z0} : d == 2 ? (Vector3){x0 - x1, h1 - h0, 0} : (Vector3){0, h1 - h0, z0 - z1};
    Vector3 o = {d == 2 ? x1 : x0, h0, d == 3 ? z1 : z0}, n = Vector3Normalize(Vector3CrossProduct(a, b));
    if (n.y < 0) n = Vector3Negate(n);
    float la = Vector3Length(a), lb = Vector3Length(b);
    Part q = {Vector3Subtract(o, Vector3Scale(n, BT / 2)), Vector3Scale(a, 1 / la), Vector3Scale(b, 1 / lb), BT, 4, 0, {{0, 0}, {la, 0}, {la, lb}, {0, lb}}};
    pm_parts(&q, 1, mat);
}
static void pm_roof(const Piece *p) { // cone, any edit: its height grid with courses of boards along the slope, bars on the rim and the ridges
    int m = p->edit, mat = p->mat;
    float T = BT * 0.7f;
    for (int i = 0; i < HF; i++) for (int j = 0; j < HF; j++) {
        Vector3 q[4], c = pc_pt(p, (i + 0.5f) / HF, (j + 0.5f) / HF);
        if (!hf_quad(p, i, j, q)) continue;
        int fl = fabsf((q[0].y + q[2].y) / 2 - c.y) > fabsf((q[1].y + q[3].y) / 2 - c.y); // split along the crease
        if (fl) { Vector3 t = q[0]; q[0] = q[1], q[1] = q[2], q[2] = q[3], q[3] = t; }
        for (int k = 0; k < 2; k++) for (int side = 0; side < 2; side++) { // two triangles (quads with a doubled corner), top and underside
            Vector3 v[4] = {q[0], q[1 + k], q[2 + k], q[2 + k]};
            Vector3 fn = Vector3CrossProduct(Vector3Subtract(v[1], v[0]), Vector3Subtract(v[2], v[0]));
            if (fn.y < 0) fn = Vector3Negate(fn);
            Vector2 g = Vector2Normalize((Vector2){fn.x, fn.z}); // downhill; flat: any
            if (fabsf(fn.x) + fabsf(fn.z) < 1e-4f) g = (Vector2){1, 0};
            int band = (int)roundf(fminf(v[0].y, fminf(v[1].y, v[2].y)) / (BH / 2) * HF); // same for a whole course
            float lo = 1e9f, hi = -1e9f;
            for (int e = 0; e < 3; e++) { float w = v[e].x * g.x + v[e].z * g.y; lo = fminf(lo, w), hi = fmaxf(hi, w); }
            Vector2 uv[4];
            pmSeed = band * 7919 + 13;
            float jit = pm_rnd();
            for (int e = 0; e < 4; e++) {
                float al = v[e].x * -g.y + v[e].z * g.x, dn = v[e].x * g.x + v[e].z * g.y;
                uv[e] = mat == 0 ? (Vector2){al / 4.8f + jit, board_v(band * 2, 2, (dn - lo) / (hi - lo))} : (Vector2){al / 1.8f, dn * 1.25f / 1.8f};
                if (side) v[e].y -= T;
            }
            Color col = shade(PM_FILL[mat], mat == 2 ? 1.05f + 0.12f * (band & 1) : (band & 2 ? 0.66f : 0.86f) + 0.16f * jit);
            pm_quad(v, uv, (Vector3){0, side ? -1 : 1, 0}, col, c, Clamp(c.y / (BH / 2) * 0.8f, 0, 1));
        }
    }
    Vector3 k[4] = {pc_pt(p, 0, 0), pc_pt(p, 1, 0), pc_pt(p, 1, 1), pc_pt(p, 0, 1)}, mid = pc_pt(p, 0.5f, 0.5f), up = {0, 1, 0}, in = {0, 0.02f - T / 2, 0};
    for (int e = 0; e < 4; e++) { // rim
        in.y = 0.02f - T / 2 - 0.015f * (e & 1); // corners overlap: no two tops level
        Vector3 a = Vector3Add(k[e], in), b = Vector3Add(k[(e + 1) % 4], in), iw = Vector3Scale((Vector3[4]){{0, 0, 1}, {-1, 0, 0}, {0, 0, -1}, {1, 0, 0}}[e], 0.15f);
        pm_beam(Vector3Add(a, iw), Vector3Add(b, iw), up, 0.3f, T, mat, 0.2f * e);
    }
    int d1 = !m || m == 9 || m == 1 || m == 8 || m == 14 || m == 7, d2 = !m || m == 6 || m == 2 || m == 4 || m == 13 || m == 11; // creases run corner to corner
    in.y = 0.05f - T / 2;
    for (int e = 0; e < 4; e++) if (e % 2 ? d2 : d1) pm_beam(Vector3Add(k[e], in), Vector3Add(mid, in), up, 0.26f, T, mat, 0.6f + 0.1f * e);
}
static void pm_upload(Mesh *m) {
    m->vertexCount = pmn, m->triangleCount = pmn / 3, m->vertices = pmP, m->normals = pmN, m->texcoords = pmT, m->tangents = pmG, m->colors = (unsigned char *)pmC;
    UploadMesh(m, 0);
    m->vertices = m->normals = m->texcoords = m->tangents = NULL, m->colors = NULL; // on the GPU now; the buffers are shared
}
static Mesh *door_mesh(void) { // hinge at the origin, DOORH high; whitewashed boards, three bars, a ring
    static Mesh m;
    if (m.vaoId) return &m;
    float w = DOORW * BW, h = DOORH * BH, t = WT * 0.8f;
    Part q = {{0}, {1, 0, 0}, {0, 1, 0}, t, 4, 0, {{0, 0}, {w, 0}, {w, h}, {0, h}}};
    pmn = 0;
    for (int i = 0; i < 6; i++) {
        float a = i * w / 6 + 0.015f, b = (i + 1) * w / 6 - 0.015f, top = h - (i == 2 || i == 4 ? h * 0.3f : 0); // two short boards: you can see through at the top
        pmSeed = i * 31 + 7, pm_strip(&q, (Vector2[4]){{a, 0}, {b, 0}, {b, top}, {a, top}}, 4, t * (0.36f + 0.05f * pm_rnd()), i && i < 5 ? (Color){255, 250, 240, 40} : (Color){210, 160, 115, 255}, 0, 0, a, b, i);
    }
    for (int i = 0; i < 3; i++) { float y = 0.17f + i * (h - 0.34f) / 2; pm_beam((Vector3){0, y, 0}, (Vector3){w, y, 0}, (Vector3){0, 0, 1}, 0.32f, t, 0, 0); }
    for (int i = 0; i < 8; i++) { float a = i * PI / 4, b = a + PI / 4; for (int s = -1; s <= 1; s += 2) pm_beam((Vector3){w - 0.3f + 0.13f * cosf(a), h * 0.44f + 0.13f * sinf(a), s * t * 0.7f}, (Vector3){w - 0.3f + 0.13f * cosf(b), h * 0.44f + 0.13f * sinf(b), s * t * 0.7f}, (Vector3){0, 0, 1}, 0.045f, 0.045f, 2, 0); }
    pm_upload(&m);
    return &m;
}
static Mesh *pc_mesh(const Piece *g) {
    static Mesh ms[3][4][1 << 11]; // shape = edit bits plus direction
    Mesh *m = &ms[g->mat][g->type][g->edit | g->dir << 9];
    if (m->vaoId) return m;
    Piece p = *g;
    p.cx = p.cz = p.lv = 0, pmn = 0, pmSeed = 77u + g->type * 31 + g->edit * 7 + g->dir;
    int e = p.edit, a = e >> 2 & 3, b = e >> 4 & 3, c = e >> 6 & 3;
    Part q[NPART];
    int n = pc_parts(&p, q);
    pm_parts(q, n, p.mat);
    if (p.type == P_CONE && (e == 10 || e == 12 || e == 5 || e == 3)) pm_slab(0, 3, e == 10 ? 0 : e == 12 ? 1 : e == 5 ? 2 : 3, 0, BH, p.mat); // two corners on one side: a ramp
    else if (p.type == P_CONE) pm_roof(&p);
    else if (p.type != P_RAMP) ;
    else if ((e & 3) == 3) pm_slab(a, a, tile_dir(a, b), 0, BH / 2, p.mat), pm_slab(b < c ? b : c, b < c ? c : b, tile_dir(a, b), BH / 2, BH / 2, p.mat), pm_slab(6 - a - b - c, 6 - a - b - c, (tile_dir(a, b) + 2) % 4, BH / 2, BH, p.mat);
    else if ((e & 3) == 2) pm_slab(a, a, tile_dir(a, b), 0, BH / 2, p.mat), pm_slab(b, b, 0, BH / 2, BH / 2, p.mat), pm_slab(c, c, tile_dir(b, c), BH / 2, BH, p.mat);
    else { int t0 = 0, t1 = 3; if (e & 3) { t0 = 3, t1 = 0; for (int t = 0; t < 4; t++) if (e >> 2 >> t & 1) t0 = t < t0 ? t : t0, t1 = t > t1 ? t : t1; } pm_slab(t0, t1, p.dir, 0, BH, p.mat); }
    pm_upload(m);
    return m;
}
static void draw_piece(const Piece *p, Color c, float grow, int ghost) { // grow 0..1: snapping together
    static Material mt[4];
    if (!mt[3].maps) {
        for (int i = 0; i < 3; i++) mt[i] = matCube[PC_MT[i]].materials[0], mt[i].maps = memcpy(MemAlloc(12 * sizeof(MaterialMap)), mt[i].maps, 12 * sizeof(MaterialMap)); // 12 = MAX_MATERIAL_MAPS
        mt[3] = LoadMaterialDefault(), mt[3].shader = sh;
    }
    Material *m = &mt[ghost ? 3 : p->mat];
    m->maps[MATERIAL_MAP_ALBEDO].color = c;
    float a = ghost ? -2 : -1, z = 0, one = 1;
    mt[0].maps[MATERIAL_MAP_ALBEDO].color = c; // the door is always wood
    if (!ghost) set_rough(p->mat == 2 ? 0.45f : 0.9f);
    SetShaderValue(sh, growLoc, grow < 1 ? &grow : &one, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, albLoc, &a, SHADER_UNIFORM_FLOAT);
    Mesh *ms = pc_mesh(p);
    Matrix at = MatrixTranslate(p->cx * BW, p->lv * BH + (p->type == P_FLOOR && !p->lv ? 0.11f : 0), p->cz * BW); // a floor on the ground lies just on top of it
    rlDrawRenderBatchActive();
    if (ghost) rlColorMask(0, 0, 0, 0), DrawMesh(*ms, *m, at), rlColorMask(1, 1, 1, 1), set_em(0.7f); // depth first, so only the front of the blueprint shows
    DrawMesh(*ms, *m, at);
    int mir = 0;
    const WShape *w = p->type == P_WALL && !ghost ? wall_shape(p->edit, &mir) : NULL;
    if (w && w->door >= 0) { // the door swings about its left side
        float k = Clamp(((float)GetTime() - p->openT) / 0.25f, 0, 1), an = (p->open & 1 ? k : 1 - k) * (p->open & 2 ? -1.8f : 1.8f), x = (mir ? 1 - w->door - DOORW : w->door) * BW, hs = (p->edit & 0x1C0 ? 0.5f : DOORH) / DOORH;
        Vector3 u = p->dir ? (Vector3){1, 0, 0} : (Vector3){0, 0, 1}, n = Vector3CrossProduct(u, (Vector3){0, 1, 0}), a = Vector3Add(Vector3Scale(u, cosf(an)), Vector3Scale(n, sinf(an))), b = Vector3CrossProduct(a, (Vector3){0, 1, 0}), o = {p->cx * BW + u.x * x, p->lv * BH, p->cz * BW + u.z * x};
        DrawMesh(*door_mesh(), mt[0], (Matrix){a.x, 0, b.x, o.x, a.y, hs, b.y, o.y, a.z, 0, b.z, o.z, 0, 0, 0, 1});
    }
    if (ghost) set_em(0);
    SetShaderValue(sh, albLoc, &z, SHADER_UNIFORM_FLOAT);
}
static float grid_line(const Piece *p, int k) { return p->type == P_RAMP ? (float[4]){0, 0.4f, 0.6f, 1}[k] : (float)k / pc_n(p); } // ramps: big corners, narrow middle
static Vector3 grid_pt(const Piece *p, float a, float b) { // edit grid 0..1: on the wall itself; floors, ramps and cones lie flat at the bottom of the cell
    Vector3 o = {p->cx * BW, p->lv * BH, p->cz * BW};
    return p->type != P_WALL ? (Vector3){o.x + a * BW, o.y, o.z + b * BW} : p->dir ? (Vector3){o.x + a * BW, o.y + b * BH, o.z} : (Vector3){o.x, o.y + b * BH, o.z + a * BW};
}
static void strip3(Vector3 a, Vector3 b, Vector3 n, float w, Color c) { // flat line from a to b in the plane with normal n, seen from both sides
    Vector3 s = Vector3Scale(Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), n)), w / 2), q[4] = {Vector3Subtract(a, s), Vector3Subtract(b, s), Vector3Add(b, s), Vector3Add(a, s)};
    DrawTriangle3D(q[0], q[1], q[2], c), DrawTriangle3D(q[0], q[2], q[3], c), DrawTriangle3D(q[0], q[2], q[1], c), DrawTriangle3D(q[0], q[3], q[2], c);
}
static void draw_grid(const Piece *p, int mask, int hot, int bad, const int *path, int pn) { // the piece as Fortnite's edit blueprint: blue tiles stay, crossed ones are out; bad: red, not a shape. Ramps: arrows, path = tiles dragged over
    int N = pc_n(p), ramp = p->type == P_RAMP;
    Vector3 n = p->type != P_WALL ? (Vector3){0, 1, 0} : p->dir ? (Vector3){0, 0, 1} : (Vector3){1, 0, 0};
    rlDrawRenderBatchActive(), rlDisableDepthMask();
    set_em(0.75f);
    for (int t = 0; t < N * N; t++) {
        if (ramp && t == 4) continue; // blank centre
        int at = -1, out = !ramp && p->type != P_CONE && mask >> t & 1, up = p->type == P_CONE && mask >> t & 1;
        for (int i = 0; i < pn; i++) if (path[i] == t) at = i;
        if (ramp && pn && at < 0) out = 1;
        float a0 = grid_line(p, t % N) + 0.006f, a1 = grid_line(p, t % N + 1) - 0.006f, b0 = grid_line(p, t / N) + 0.006f, b1 = grid_line(p, t / N + 1) - 0.006f;
        Vector3 q[4] = {grid_pt(p, a0, b0), grid_pt(p, a1, b0), grid_pt(p, a1, b1), grid_pt(p, a0, b1)};
        for (int k = 0; k < 4; k++) q[k].y += p->type == P_WALL ? 0 : up ? 0.45f : 0.07f; // raised corner of a cone
        int hi = t == hot || up || at >= 0;
        Color f = bad && (out || hi) ? Fade(C_RED, 0.55f) : out ? Fade((Color){190, 200, 210, 255}, t == hot ? 0.3f : 0.1f) : hi ? (Color){95, 185, 255, 190} : (Color){36, 110, 215, 150}, ln = Fade(WHITE, out && t != hot ? 0.55f : 0.9f);
        for (int k = 0; k < 2; k++) DrawTriangle3D(q[0], q[1 + k], q[2 + k], f), DrawTriangle3D(q[0], q[2 + k], q[1 + k], f);
        for (int k = 0; k < 4; k++) strip3(q[k], q[(k + 1) % 4], n, t == hot ? 0.09f : 0.05f, ln);
        if (out && !ramp) strip3(q[0], q[2], n, 0.04f, ln), strip3(q[1], q[3], n, 0.04f, ln);
        if (up) for (int k = 0; k < 4; k++) strip3(q[k], (Vector3){q[k].x, q[k].y - 0.4f, q[k].z}, (Vector3){0, 0, 1}, 0.05f, ln);
        if (ramp && t % 2 && !out) { // arrow on the edge tiles
            int d = at > 0 ? (t - path[at - 1] == 1 ? 0 : t - path[at - 1] == 3 ? 1 : t - path[at - 1] == -1 ? 2 : 3) : at == 0 && pn > 1 ? (path[1] - t == 1 ? 0 : path[1] - t == 3 ? 1 : path[1] - t == -1 ? 2 : 3) : p->dir;
            Vector3 c = Vector3Scale(Vector3Add(q[0], q[2]), 0.5f), f3 = Vector3Scale((Vector3[4]){{1, 0, 0}, {0, 0, 1}, {-1, 0, 0}, {0, 0, -1}}[d], 0.62f), r3 = {-f3.z, 0, f3.x}, v[3] = {Vector3Add(c, f3), Vector3Subtract(Vector3Subtract(c, f3), r3), Vector3Add(Vector3Subtract(c, f3), r3)};
            for (int k = 0; k < 3; k++) strip3(v[k], v[(k + 1) % 3], n, 0.1f, Fade(WHITE, 0.75f));
        }
    }
    rlDrawRenderBatchActive(), rlEnableDepthMask(), set_em(0);
}
// A Valorant layout is some 300 boxes: merged into one mesh per surface, so it costs a dozen draw calls
static struct { Mesh m; int mt, far; Color c; float em; } vg[256]; // mt: map material, -1 plain colour, -2 window glass; em: glow; far: outside the walls, casts no shadow
static int nvg, vgMap = -1;
static Texture2D radarT;
static void vg_add(const Blk *b, int n, int mt, Color c) {
    if (!n) return;
    Mesh m = {.vertexCount = n * 36, .triangleCount = n * 12, .vertices = MemAlloc(n * 36 * 12), .normals = MemAlloc(n * 36 * 12)};
    static const int IX[6] = {0, 1, 2, 0, 2, 3};
    for (int k = 0, o = 0; k < n; k++) {
        float cy = cosf(b[k].yaw), sy = sinf(b[k].yaw);
        for (int f = 0; f < 6; f++) {
            int ax = f / 2, u = (ax + 1) % 3, v = (ax + 2) % 3;
            float sg = f % 2 ? 1 : -1;
            for (int i = 0; i < 6; i++, o += 3) {
                int q = sg > 0 ? IX[i] : IX[5 - i];
                float p[3], nr[3] = {0};
                p[ax] = sg, p[u] = q == 1 || q == 2 ? 1 : -1, p[v] = q > 1 ? 1 : -1, nr[ax] = sg;
                p[0] *= b[k].s.x / 2, p[1] *= b[k].s.y / 2, p[2] *= b[k].s.z / 2;
                m.vertices[o] = b[k].c.x + p[0] * cy + p[2] * sy, m.vertices[o + 1] = b[k].c.y + p[1], m.vertices[o + 2] = b[k].c.z - p[0] * sy + p[2] * cy;
                m.normals[o] = nr[0] * cy + nr[2] * sy, m.normals[o + 1] = nr[1], m.normals[o + 2] = -nr[0] * sy + nr[2] * cy;
            }
        }
    }
    UploadMesh(&m, false);
    vg[nvg].m = m, vg[nvg].mt = mt, vg[nvg].far = 0, vg[nvg].em = mt == -3 ? 0.9f : 0, vg[nvg++].c = c;
}
static Blk blk_part(const Blk *b, Vector3 off, Vector3 s) { // a box sitting on block b, moved along the block's own sides
    Blk o = *b;
    float c = cosf(b->yaw), n = sinf(b->yaw);
    o.c = Vector3Add(b->c, (Vector3){off.x * c + off.z * n, off.y, off.z * c - off.x * n}), o.s = s;
    return o;
}
enum { G_FLOOR, G_WALL, G_SIDE, G_CRATE, G_CONT, G_DARK, G_CAP, G_TRIM, G_STONE, G_FRAME, G_GLASS, G_LIT, G_SHUT, G_METAL, G_AC, G_BAND, G_PIPE, G_GLOW, G_FOOT, G_ROLL, G_NEON, G_PATCH, G_CONT1, G_CONT2, NG };
#define NZONE 8 // parts of a map that can look different, see LOOKS
static struct { Blk *b; int n, cap; } vgs[NG * NZONE];
static int vg_zone(int k, Vector3 p);
static void vg_put(int k, Blk b) {
    k += NG * vg_zone(k, b.c);
    if (vgs[k].n == vgs[k].cap) vgs[k].b = realloc(vgs[k].b, (vgs[k].cap = vgs[k].cap * 2 + 64) * sizeof(Blk));
    vgs[k].b[vgs[k].n++] = b;
}
static int in_vmap(const VMap *v, float px, float py) { // inside the outlines, map units
    int in = 0;
    for (const short *q = v->edge; *q != -2; q++) {
        int c = 0;
        while (q[2 * c] != -1) c++;
        for (int i = 0, j = c - 1; i < c; j = i++)
            if ((q[2 * i + 1] > py) != (q[2 * j + 1] > py) && px < (q[2 * j] - q[2 * i]) * (py - q[2 * i + 1]) / (q[2 * j + 1] - q[2 * i + 1]) + q[2 * i]) in = !in;
        q += 2 * c;
    }
    return in;
}
static unsigned char dtTaken[4096]; // a bit per side of a wall: low nibble a door is there, high nibble a site letter
static int open_at(Vector3 p) { // in the air inside the map
    if (MD->v ? !in_vmap(MD->v, 512 + p.z / MD->v->s, 512 - p.x / MD->v->s) : fabsf(p.x) > 15 || p.z < -22 || p.z > 18) return 0;
    for (int i = 0; i < NMAP; i++) {
        const Blk *b = &MAP[i];
        Vector3 d = Vector3Subtract(p, b->c);
        float c = cosf(b->yaw), s = sinf(b->yaw);
        if (fabsf(d.y) < b->s.y / 2 && fabsf(d.x * c - d.z * s) < b->s.x / 2 && fabsf(d.x * s + d.z * c) < b->s.z / 2) return 0;
    }
    return 1;
}
// From quality "Medium" on: windows, shutters, pipes, cables, air conditioners and lamps on the walls. Only drawn: flat, or above reach
static const Blk *dtB;
static int dtSd; // the wall and which of its four sides
static Blk dt_box(float a, float y, float w, float h, float d0, float d1) { // a along the wall, y above the ground there, d0 to d1 in front of it
    float o = (dtSd & 1 ? 1 : -1) * ((dtSd & 2 ? dtB->s.x : dtB->s.z) / 2 + (d0 + d1) / 2), t = d1 - d0;
    y += dtB->f - dtB->c.y;
    return dtSd & 2 ? blk_part(dtB, (Vector3){o, y, a}, (Vector3){t, h, w}) : blk_part(dtB, (Vector3){a, y, o}, (Vector3){w, h, t});
}
static int dt_free(float a, float y, float w, float h) { // nothing in front of this part of the wall
    for (int i = 0; i < 18; i++) {
        float d = i < 9 ? 0.02f : 0.35f; // right on it, and further out
        if (!open_at(dt_box(a + (i % 3 - 1) * w / 2, y + (i / 3 % 3 - 1) * h / 2, 0, 0, d, d).c)) return 0;
    }
    return 1;
}
#include "paint.h"
static int vg_zone(int k, Vector3 p) { int z = 0; if (PALT && MD->v && k != G_GLASS && k != G_LIT) part_at(p, &z); return z; }
static void dt_wall(const Blk *b, int id) {
    float top = b->c.y + b->s.y / 2 - b->f, bot = b->c.y - b->s.y / 2 - b->f, row0 = top > 8 ? 5.75f : top - 1.5f;
    for (int sd = 0; sd < 4; sd++) {
        dtB = b, dtSd = sd;
        float L = sd & 2 ? b->s.z : b->s.x;
        if (L < 2 || (MD->v && dtTaken[id] >> (4 + sd) & 1)) continue;
        unsigned h = (id * 7919u + sd * 104729u + 12345u) * 2654435761u;
        int low = !(dtTaken[id] >> sd & 1), nb = (int)fmaxf(1, L / 3.3f), kind = h >> 28; // one kind of window per wall, as builders do
        float w = kind & 1 ? 1.15f : 1.7f, wh = kind & 2 ? 1.7f : 1.25f;
#define DT(G, ...) vg_put(G, dt_box(__VA_ARGS__))
        for (int i = 0; i < nb; i++) {
            float a = (i + 0.5f) * L / nb - L / 2;
            for (float y = row0; y + wh / 2 + 0.45f < top; y += 2.9f) {
                h = (h ^ h >> 15) * 2246822519u + 3266489917u;
                int r = h >> 27;
                if (y - wh / 2 - 0.3f < bot || L / nb < w + 0.7f || !dt_free(a, y, w + 0.5f, wh + 0.5f)) continue;
                if (r < (PALT ? 20 : 12)) { // blind wall, sometimes with a grille
                    if (r < 2) for (int k = 0; k < 7; k++) DT(G_METAL, a, y - 0.3f + k * 0.1f, 0.8f, 0.05f, 0, 0.05f);
                    continue;
                }
                DT(THEME->sky == 5 && r & 1 ? G_LIT : G_GLASS, a, y, w, wh, 0, 0.02f);
                DT(G_STONE, a, y + wh / 2 + 0.1f, w + 0.4f, 0.2f, 0, 0.11f), DT(G_STONE, a, y - wh / 2 - 0.05f, w + 0.44f, 0.1f, 0, 0.19f);
                for (int s = -1; s <= 1; s += 2) {
                    DT(G_STONE, a + s * (w / 2 + 0.07f), y, 0.14f, wh, 0, 0.09f), DT(G_FRAME, a + s * (w / 2 - 0.035f), y, 0.07f, wh, 0, 0.055f), DT(G_FRAME, a, y + s * (wh / 2 - 0.035f), w, 0.07f, 0, 0.055f);
                    if (kind & 4 && L / nb > 2 * w + 0.5f) {
                        DT(G_SHUT, a + s * (w * 0.75f + 0.16f), y, w / 2, wh, 0, 0.06f);
                        for (int k = 0; k < 3; k++) DT(G_SHUT, a + s * (w * 0.75f + 0.16f), y + (k - 1) * wh * 0.4f, w / 2, 0.09f, 0.06f, 0.08f);
                    }
                }
                DT(G_FRAME, a, y, 0.05f, wh, 0, 0.05f), DT(G_FRAME, a, y + wh * 0.18f, w, 0.05f, 0, 0.045f);
                if (PALT && (r & 3) == 1 && r < 27 && (S.siteMap == 15 || S.siteMap == 16 || S.siteMap == 6 || S.siteMap == 3)) { // flowers on the sill
                    DT(G_FRAME, a, y - wh / 2 - 0.02f, w, 0.22f, 0.19f, 0.42f);
                    for (int k = 0; k < 26; k++) leaf(DP(a + vr(-0.48f, 0.48f) * w, y - wh / 2 + vr(0.1f, 0.34f), vr(0.22f, 0.44f)), dt_out(), 0.16f, k % 4 ? k & 1 ? T_LEAF1 : T_LEAF : k & 8 ? T_AWN : T_SIGN);
                }
                if (r > 26 && !(kind & 4) && dt_free(a, y - wh / 2 - 0.5f, 0.9f, 0.6f)) { // air conditioner under the sill
                    float ay = y - wh / 2 - 0.48f;
                    DT(G_AC, a, ay, 0.86f, 0.58f, 0.06f, 0.38f), DT(G_DARK, a - 0.12f, ay, 0.5f, 0.48f, 0.38f, 0.385f);
                    for (int k = 0; k < 8; k++) DT(G_AC, a - 0.12f, ay - 0.21f + k * 0.06f, 0.5f, 0.015f, 0.385f, 0.4f);
                    for (int s = -1; s <= 1; s += 2) DT(G_METAL, a + s * 0.3f, ay - 0.32f, 0.05f, 0.05f, 0, 0.36f);
                }
            }
            if (!low) continue;
            if ((h >> 9) % 5 == 0 && dt_free(a, 3.1f, 0.5f, 0.6f) && bot < 1) { // lamp
                DT(G_METAL, a, 3.2f, 0.12f, 0.22f, 0, 0.05f), DT(G_METAL, a, 3.27f, 0.05f, 0.05f, 0.05f, 0.3f), DT(G_METAL, a, 3.2f, 0.3f, 0.06f, 0.14f, 0.44f), DT(THEME->sky == 5 ? G_LIT : G_STONE, a, 3.14f, 0.2f, 0.07f, 0.19f, 0.39f);
            } else if ((h >> 9) % 5 == 1 && dt_free(a, 1.5f, 0.6f, 2.6f) && bot < 0.5f && top > 4) { // fuse box and its cable
                DT(G_METAL, a, 1.45f, 0.42f, 0.6f, 0, 0.13f), DT(G_METAL, a, 1.45f, 0.36f, 0.54f, 0.13f, 0.145f), DT(G_METAL, a + 0.1f, 2.85f, 0.035f, 2.2f, 0, 0.035f);
            }
        }
        float e = L / 2 - 0.3f, ph = fminf(top, 10.6f) - bot;
        if (low && L > 5 && bot < 0.5f && dt_free(e, bot + ph / 2 + 0.2f, 0.2f, ph - 0.8f)) { // rainwater pipe: two turned boxes read as round
            Blk p = dt_box(e, bot + ph / 2, 0.1f, ph, 0.05f, 0.15f);
            vg_put(G_PIPE, p), p.yaw += PI / 4, vg_put(G_PIPE, p);
            for (float y = bot + 0.6f; y < top - 0.3f; y += 2) DT(G_PIPE, e, y, 0.17f, 0.05f, 0, 0.17f);
        }
        if (!PALT && L > 5 && bot < 0.5f && top > 4) // cable along the wall
            for (int i = 0; i < nb; i++) { float a = (i + 0.5f) * L / nb - L / 2; if (dt_free(a, 3.95f, L / nb, 0.1f)) DT(G_METAL, a, 3.95f, L / nb, 0.035f, 0, 0.035f); }
#undef DT
    }
}
#define VG_KEY (S.siteMap + (REAL + DECOR) * 100 + VAL * 1000) // the radar picture depends on the style too
static void vg_radar(void) {
    static const Color RC[2][2] = {{{34, 46, 60, 170}, {88, 104, 122, 200}}, {{128, 132, 136, 215}, {176, 180, 182, 225}}};
    Image im = GenImageColor(256, 256, BLANK); // radar: the ground inside the outlines, the higher the brighter
    float hi = 0;
    for (int i = 0; i < MD->v->ngnd; i++) hi = fmaxf(hi, VS_ * MD->v->gnd[i].h1);
    for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) {
        float px = y * 4 + 2, py = 1022 - x * 4;
        if (!in_vmap(MD->v, px, py)) continue;
        float h = floor_h((x - 127.5f) * 4 * MD->v->s, (y - 127.5f) * 4 * MD->v->s);
        ImageDrawPixel(&im, x, y, ColorLerp(RC[VAL][0], RC[VAL][1], hi ? h / hi : h > 2));
    }
    if (radarT.id) UnloadTexture(radarT);
    radarT = LoadTextureFromImage(im), UnloadImage(im), SetTextureFilter(radarT, TEXTURE_FILTER_BILINEAR);
}
static void vt_add(int k, int mt, Color c, int far) {
    int n = vt[k].n / 6;
    if (!n) return;
    Mesh m = {.vertexCount = n, .triangleCount = n / 3, .vertices = MemAlloc(n * 12), .normals = MemAlloc(n * 12)};
    for (int i = 0; i < n; i++) memcpy(&m.vertices[i * 3], &vt[k].v[i * 6], 12), memcpy(&m.normals[i * 3], &vt[k].v[i * 6 + 3], 12);
    UploadMesh(&m, false);
    vg[nvg].m = m, vg[nvg].mt = mt, vg[nvg].far = far, vg[nvg].em = mt == -3 ? 0.9f : 0, vg[nvg++].c = c;
}
static void vt_hills(Color air) { // hills: the farther, the more of the air's colour; windows of the high-rises
    Color hill = S.siteMap == 13 || S.siteMap == 18 ? (Color){226, 232, 250, 255} : S.siteMap == 9 ? (Color){206, 150, 104, 255} : (Color){88, 132, 96, 255};
    vt_add(T_HILL, -1, ColorLerp(hill, air, 0.35f), 1), vt_add(T_HILL1, -1, ColorLerp(hill, air, 0.62f), 1), vt_add(T_PANE, -2, (Color){48, 78, 98, 255}, 1), vt_add(T_LIT, -3, (Color){255, 196, 120, 255}, 1);
}
static void vg_build(void) {
    for (int i = 0; i < nvg; i++) UnloadMesh(vg[i].m);
    nvg = 0, vgMap = VG_KEY;
    for (int i = 0; i < NT; i++) vt[i].n = 0;
    for (int i = 0; i < NA(vgs); i++) vgs[i].n = 0;
    if (DECOR) dress();
    if (DECOR) for (int i = 0; i < NMAP; i++) if ((MAP[i].k == MB_CRATE || MAP[i].k == MB_ROOF) && MAP[i].s.y >= 4) dt_wall(&MAP[i], i);
#define PUT(G, ...) vg_put(G, blk_part(b, __VA_ARGS__))
    for (int i = 0; i < NMAP && MD->v; i++) {
        const Blk *b = &MAP[i];
        Vector3 z = b->s, o = {0};
        int wall = b->k == MB_CRATE && z.y >= 4, small = b->k <= MB_CONT && !wall;
        if (b->k == MB_BARREL || b->k == MB_DOOR || b->k == MB_SLAB) continue; // real models, doors that turn: drawn on their own
        if (b->sh) { shape(b); continue; }
        if (wall) {
            PUT(i < MD->nOut ? G_WALL : G_SIDE, o, z);
            PUT(PALT ? G_FOOT : G_DARK, (Vector3){0, 0.2f - z.y / 2, 0}, (Vector3){z.x + 0.06f, 0.4f, z.z + 0.06f});
            PUT(G_CAP, (Vector3){0, z.y / 2, 0}, (Vector3){z.x + 0.12f, 0.16f, z.z + 0.12f});
            if (PALT && z.y > 5) PUT(G_BAND, (Vector3){0, 0.75f - z.y / 2, 0}, (Vector3){z.x + 0.04f, 1.1f, z.z + 0.04f}), PUT(G_TRIM, (Vector3){0, 1.34f - z.y / 2, 0}, (Vector3){z.x + 0.07f, 0.08f, z.z + 0.07f});
            else if (DECOR && i >= MD->nOut && z.y > 5 && !PALT) PUT(G_BAND, (Vector3){0, 0.8f - z.y / 2, 0}, (Vector3){z.x + 0.03f, 1.6f, z.z + 0.03f}); // darker paint up to the hip
            else if (i >= MD->nOut && !PALT) PUT(G_TRIM, (Vector3){0, 4.2f - z.y / 2, 0}, (Vector3){z.x + 0.05f, 0.22f, z.z + 0.05f}); // painted line round the buildings
        } else if (b->k == MB_FLOOR && z.y > 0.75f && z.x > 1 && z.z > 1) { // raised floor: walls below, a slab on top
            PUT(G_SIDE, o, (Vector3){z.x, z.y - 0.02f, z.z});
            PUT(G_FLOOR, (Vector3){0, z.y / 2 - 0.08f, 0}, (Vector3){z.x + 0.04f, 0.16f, z.z + 0.04f});
        } else if (b->k == MB_FLOOR) PUT(G_FLOOR, o, z);
        else if (b->k == MB_ROOF) PUT(G_SIDE, o, z);
        else if (b->k == MB_LOW) PUT(G_SIDE, o, z), PUT(G_CAP, (Vector3){0, z.y / 2 - 0.04f, 0}, (Vector3){z.x + 0.08f, 0.1f, z.z + 0.08f});
        else {
            PUT(small && b->k == MB_CRATE ? RADIANITE(b, i) ? G_GLOW : G_CRATE : PALT && i % 3 ? i % 3 > 1 ? G_CONT2 : G_CONT1 : G_CONT, o, z);
            for (int e = 0; e < 12; e++) { // a beam along every edge
                int a = e / 4, u = (a + 1) % 3, v = (a + 2) % 3;
                float d[3], q[3] = {0.18f, 0.18f, 0.18f}, zz[3] = {z.x, z.y, z.z};
                d[a] = 0, d[u] = (e & 1 ? 0.5f : -0.5f) * zz[u], d[v] = (e & 2 ? 0.5f : -0.5f) * zz[v], q[a] = zz[a] + 0.02f;
                PUT(b->k == MB_CONT ? G_TRIM : PALT && !RADIANITE(b, i) ? G_FRAME : G_DARK, (Vector3){d[0], d[1], d[2]}, (Vector3){q[0], q[1], q[2]});
            }
        }
    }
#undef PUT
#define VG(G, ...) vg_add(vgs[G + z * NG].b, vgs[G + z * NG].n, __VA_ARGS__)
    int z = 0;
    Color tn = MD->tint;
    int wood = MD->mWall == MT_SANDBLK || MD->mSide == MT_SANDBLK;
    if (PALT) {
        const Pal *P = PAL;
        const float w = MD->v ? 1024 * MD->v->s : 0;
        const struct Part *lk = 0;
        for (z = 0; !z || (lk = part_n(z)); z++) {
        P = z ? &lk->p : PAL;
        VG(G_STONE, MT_CONCRETE, z && lk->up & UP_TIMBER ? (Color){236, 226, 208, 255} : ColorBrightness(P->wall, 0.35f)), VG(G_FRAME, MT_WOOD, P->wood), VG(G_GLASS, -2, (Color){58, 104, 128, 255}), VG(G_LIT, -3, (Color){255, 196, 120, 255});
        VG(G_SHUT, MT_WOOD, P->roof), VG(G_METAL, -1, P_FRAME), VG(G_AC, -1, (Color){214, 220, 222, 255}), VG(G_PIPE, -1, P->trim), VG(G_DARK, -1, MD->v ? P_FRAME : (Color){62, 66, 78, 255});
        VG(G_ROLL, MT_CONT, ColorLerp(P->band, (Color){190, 196, 196, 255}, 0.35f)), VG(G_NEON, -3, P->trim);
        }
        z = 0, P = PAL;
        vt_add(T_ROOF, MT_CONT, P->roof, 0), vt_add(T_UNDER, -1, ColorBrightness(P->wood, -0.35f), 0), vt_add(T_BRACE, -1, P_FRAME, 0), vt_add(T_SIGN, -1, (Color){250, 244, 228, 255}, 0), vt_add(T_SIGN1, -1, ColorBrightness(P->band, -0.15f), 0), vt_add(T_AWN, -1, P->trim, 0), vt_add(T_AWN1, -1, ColorBrightness(P->trim, 0.55f), 0);
        vt_add(T_LEAF, -1, (Color){54, 104, 52, 255}, 0), vt_add(T_LEAF1, -1, (Color){96, 152, 58, 255}, 0), vt_add(T_LEAF2, -1, (Color){158, 198, 74, 255}, 0);
        vt_add(T_FAR, MT_PLASTER, P->wall, 1), vt_add(T_FAR1, MT_PLASTER, P->side, 1), vt_add(T_FARROOF, MT_CONT, P->roof, 1);
        const Color *sk = PSKY[MD->mood ? MD->mood : THEME->sky];
        vt_add(T_STONE, MT_CONCRETE, ColorLerp(P->wall, (Color){170, 172, 170, 255}, 0.5f), 0), vt_hills((Color){sk[4].r, sk[4].g, sk[4].b, 255});
        vt_add(T_SALT, MT_PLASTER, S.siteMap == 18 || S.siteMap == 13 ? (Color){244, 248, 255, 255} : (Color){236, 226, 246, 255}, 0), vt_add(T_WOOD, MT_WOOD, ColorBrightness(P->wood, 0.12f), 0), vt_add(T_GOLD, -1, (Color){226, 178, 84, 255}, 0), vt_add(T_CRYST, -1, S.siteMap == 17 ? (Color){244, 128, 190, 255} : (Color){132, 64, 200, 255}, 1);
        if (vt[T_CRYST].n) vg[nvg - 1].em = 0.3f;
        if (!MD->v) return;
        vg_put(G_FLOOR, (Blk){{0, -0.05f, 0}, {w, 0.1f, w}});
        for (z = 0; !z || (lk = part_n(z)); z++) {
        P = z ? &lk->p : PAL;
        VG(G_FLOOR, z ? lk->mf : MD->mFloor, P->floor), VG(G_WALL, z ? lk->mw : MD->mWall, P->wall), VG(G_SIDE, z ? lk->ms : MD->mSide, P->side), VG(G_CRATE, MT_WOOD, ColorBrightness(P->wood, -0.18f)), VG(G_CONT, MT_CONT, P->band), VG(G_CONT1, MT_CONT, (Color){84, 140, 194, 255}), VG(G_CONT2, MT_CONT, (Color){210, 214, 218, 255}), VG(G_CAP, MT_CONCRETE, ColorBrightness(P->wall, 0.2f)), VG(G_BAND, MT_CONCRETE, P->band), VG(G_FOOT, MT_CONCRETE, ColorBrightness(P->floor, -0.2f));
        VG(G_TRIM, -1, P->trim);
        if (THEME->sky == 5 && vgs[G_TRIM + z * NG].n) vg[nvg - 1].em = 0.9f; // neon at night
        VG(G_GLOW, MT_CONCRETE, P_MINT);
        if (vgs[G_GLOW + z * NG].n) vg[nvg - 1].em = 0.35f;
        }
        vg_radar();
        return;
    }
    VG(G_STONE, MT_CONCRETE, tn), VG(G_FRAME, -1, wood ? (Color){84, 58, 38, 255} : MD->mWall == MT_CONCRETE ? (Color){52, 56, 60, 255} : (Color){206, 202, 190, 255}), VG(G_GLASS, -2, (Color){40, 46, 50, 255}), VG(G_LIT, -3, (Color){255, 196, 120, 255});
    VG(G_SHUT, MT_WOOD, wood ? (Color){104, 140, 150, 255} : (Color){120, 150, 122, 255}), VG(G_METAL, -1, (Color){104, 106, 106, 255}), VG(G_PIPE, -1, (Color){104, 106, 106, 255});
    VG(G_AC, -1, (Color){196, 194, 186, 255});
    Color old = ColorLerp(MD->v ? MD->v->trim : (Color){150, 90, 60, 255}, (Color){120, 116, 108, 255}, 0.45f); // paint that has seen some summers
    vt_add(T_AWN, -1, old, 0), vt_add(T_AWN1, -1, ColorBrightness(old, 0.45f), 0), vt_add(T_SIGN1, -1, ColorBrightness(old, -0.35f), 0), vt_add(T_ROOF, MT_CONT, (Color){126, 84, 66, 255}, 0), vt_add(T_UNDER, -1, (Color){72, 58, 46, 255}, 0), vt_add(T_BRACE, -1, (Color){58, 60, 62, 255}, 0), vt_add(T_SIGN, -1, (Color){206, 202, 192, 255}, 0);
    VG(G_ROLL, MT_CONT, ColorLerp(old, (Color){150, 152, 150, 255}, 0.6f)), VG(G_PATCH, MT_BRICK, ColorBrightness(tn, -0.1f)), VG(G_CRATE, MT_WOOD, tn);
    vt_add(T_LEAF, -1, (Color){44, 66, 36, 255}, 0), vt_add(T_LEAF1, -1, (Color){66, 90, 44, 255}, 0), vt_add(T_LEAF2, -1, (Color){92, 114, 56, 255}, 0);
    if (!MD->v) { VG(G_DARK, -1, (Color){40, 40, 42, 255}); return; }
    int flat = REAL ? MT_CONCRETE : -1;
    Color tr = DECOR ? old : MD->v->trim;
    float w = 1024 * MD->v->s;
    vg_put(G_FLOOR, (Blk){{0, -0.05f, 0}, {w, 0.1f, w}});
    vt_add(T_FAR, MD->mWall, MD->v->wall, 1), vt_add(T_FAR1, MD->mSide, MD->v->side, 1), vt_add(T_STONE, MT_CONCRETE, tn, 0), vt_add(T_FARROOF, MT_CONT, (Color){112, 82, 70, 255}, 1);
    vt_hills(ColorBrightness(THEME->clear, -0.35f));
    VG(G_FLOOR, S.siteMap == 13 || S.siteMap == 18 ? MT_PLASTER : MD->mFloor, MD->v->floor), VG(G_WALL, MD->mWall, MD->v->wall), VG(G_SIDE, MD->mSide, MD->v->side), VG(G_BAND, MD->mSide, ColorBrightness(MD->v->side, -0.25f)), VG(G_CONT, MT_CONT, ColorLerp(tr, tn, 0.35f));
    VG(G_DARK, flat, ColorBrightness(tn, REAL ? -0.4f : -0.62f)), VG(G_CAP, flat, ColorBrightness(tn, -0.12f)), VG(G_TRIM, -1, tr);
    vg_radar();
}
static void a_door(const Blk *b, Vector3 off, Vector3 s, Color c, int mt) { // a box on a turned block
    Blk p = blk_part(b, off, s);
    float a = mt < 0 ? 0 : MT_TILE(mt);
    SetShaderValue(sh, albLoc, &a, SHADER_UNIFORM_FLOAT);
    DrawModelEx(mt < 0 ? cube : matCube[mt], p.c, (Vector3){0, 1, 0}, b->yaw * RAD2DEG, p.s, c), a = 0;
    SetShaderValue(sh, albLoc, &a, SHADER_UNIFORM_FLOAT);
}
static Color barrel_col(int k) { return REAL ? (Color[]){{74, 90, 104, 255}, {122, 80, 62, 255}, {84, 92, 76, 255}}[k % 5 % 3] : ColorLerp(MD->tint, WHITE, 0.5f); }
static void draw_vmap(void) {
    if (vgMap != VG_KEY) vg_build();
    for (int i = 0; i < nvg; i++) {
        if ((vg[i].mt < -1 || vg[i].far) && shadowPass) continue;
        float a = vg[i].mt < 0 ? 0 : MT_TILE(vg[i].mt), gl = vg[i].mt == -2 ? -1 : 0;
        if (REAL) SetShaderValue(sh, camoLoc, &gl, SHADER_UNIFORM_FLOAT); // below 0: glass
        if (vg[i].em) set_em(vg[i].em);
        Material m = vg[i].mt < 0 ? cube.materials[0] : matCube[vg[i].mt].materials[0];
        Color keep = m.maps[MATERIAL_MAP_ALBEDO].color;
        SetShaderValue(sh, albLoc, &a, SHADER_UNIFORM_FLOAT);
        m.maps[MATERIAL_MAP_ALBEDO].color = vg[i].c, DrawMesh(vg[i].m, m, MatrixIdentity()), m.maps[MATERIAL_MAP_ALBEDO].color = keep;
        if (vg[i].em) set_em(0);
    }
    float z = 0;
    SetShaderValue(sh, albLoc, &z, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, camoLoc, &z, SHADER_UNIFORM_FLOAT);
    for (int i = 0; i < NMAP && MD->v; i++) {
        const Blk *b = &MAP[i];
        if (b->k == MB_DOOR) { // wing, frame bars and the post it turns on
            Color wd = ColorLerp(MD->tint, MD->v->trim, 0.25f), tr = MD->v->trim;
            a_door(b, (Vector3){0, 0, 0}, (Vector3){b->s.x, b->s.y, b->s.z}, wd, MT_WOOD);
            for (int e = 0; e < 3; e++) a_door(b, (Vector3){0, (e - 1) * (b->s.y / 2 - 0.1f), 0}, (Vector3){b->s.x + 0.06f, 0.2f, b->s.z + 0.02f}, tr, -1);
            a_door(b, (Vector3){0, 0, 0}, (Vector3){0.5f, b->s.y, 0.5f}, ColorBrightness(tr, -0.4f), -1);
        }
        if (b->k == MB_SLAB && b->c.y > -9) { // half of a steel door, or of a stone with veins that glow blue, yellow, red
            int k = nslab > 1 && (b == slab[1].b[0] || b == slab[1].b[1]), sw = MD->v->sw[k][0] > 0, z = b->s.z > b->s.x;
            float w = z ? b->s.z : b->s.x, h = b->s.y, q = nslab ? (float)slab[k].hp / slab[k].full : 1;
            Color vein = q > 0.66f ? (Color){70, 190, 255, 255} : q > 0.33f ? (Color){255, 200, 60, 255} : (Color){255, 70, 50, 255}, c = sw ? ColorLerp((Color){112, 124, 134, 255}, (Color){70, 50, 44, 255}, 1 - q) : (Color){150, 142, 128, 255};
#define SLABP(u, v_, su, sv, d, col, mt) a_door(b, z ? (Vector3){0, v_, u} : (Vector3){u, v_, 0}, z ? (Vector3){b->s.x + (d), sv, su} : (Vector3){su, sv, b->s.z + (d)}, col, mt)
            SLABP(0, 0, w, h, 0, c, sw ? MT_CONT : MT_CONCRETE);
            for (int e = 0; e < 4 && sw; e++) SLABP(0, (e - 1.5f) * h / 4, w, 0.14f, 0.1f, ColorBrightness(c, -0.35f), -1);
            if (sw) SLABP(0, h * 0.05f, w * 0.7f, 0.16f, 0.12f, MD->v->trim, -1);
            set_em(0.9f);
            for (int e = 0; e < 4 && !sw; e++) SLABP(w * ((e * 37 % 5) / 5.0f - 0.4f), h * ((e * 0.23f) - 0.38f), e & 1 ? w * 0.4f : 0.07f, e & 1 ? 0.07f : h * 0.24f, 0.04f, vein, -1);
            set_em(0);
        }
        int nx = (int)fmaxf(1, roundf(b->s.x / 0.7f)), nz = (int)fmaxf(1, roundf(b->s.z / 0.7f));
        for (int k = 0; b->k == MB_BARREL && k < nx * nz; k++)
            DrawModelEx(barrelM, (Vector3){b->c.x - b->s.x / 2 + (k % nx + 0.5f) * b->s.x / nx, b->c.y - b->s.y / 2 + barrelY, b->c.z - b->s.z / 2 + (k / nx + 0.5f) * b->s.z / nz}, (Vector3){0, 1, 0}, (float)(k * 137 % 360), (Vector3){barrelS, barrelS, barrelS}, barrel_col(k + i));
    }
    for (int i = 0; i < nslab; i++) if (slab[i].sw.x < 1e5f) { // the switch: a post with a lit button
        Vector3 p = {slab[i].sw.x, floor_h(slab[i].sw.x, slab[i].sw.y), slab[i].sw.y};
        box((Vector3){p.x, p.y + 0.6f, p.z}, (Vector3){0.34f, 1.2f, 0.34f}, (Color){72, 78, 88, 255}), box((Vector3){p.x, p.y + 1.24f, p.z}, (Vector3){0.44f, 0.1f, 0.44f}, (Color){44, 48, 56, 255});
        set_em(1), box((Vector3){p.x, p.y + 1.31f, p.z}, (Vector3){0.24f, 0.07f, 0.24f}, slab[i].hp < 1 ? (Color){60, 60, 60, 255} : slab[i].shut ? (Color){255, 80, 60, 255} : (Color){90, 235, 120, 255}), set_em(0);
    }
}
static void draw_map(const Theme *T) {
    set_em(0), set_surf(1);
    if (mapLive) { set_surf(0), DrawModel(cmap, (Vector3){0, 0, 0}, 1, (Color){215, 215, 220, 255}); return; }
    if (!FNITE && !MD->v) box((Vector3){0, -0.05f, -2}, (Vector3){31, 0.1f, 41}, T->floor);
    if (!T->line.a) { // built-in maps: open sky, photo materials, walls with a dark plinth and a cap, wooden crates with framed edges
        if (!shadowPass) { // sky dome round the map, drawn from inside
            float one = 1, zero = 0;
            Vector3 sc = {T->lamp.r / 255.0f, T->lamp.g / 255.0f, T->lamp.b / 255.0f};
            SetShaderValue(sh, skyLoc, &one, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, sunLoc, &sc, SHADER_UNIFORM_VEC3);
            rlDisableBackfaceCulling(), rlDisableDepthMask();
            DrawModelEx(sphere, (Vector3){0, 0, -2}, (Vector3){0, 1, 0}, 0, (Vector3){400, 400, 400}, T->ceil);
            rlDrawRenderBatchActive(), rlEnableBackfaceCulling(), rlEnableDepthMask();
            SetShaderValue(sh, skyLoc, &zero, SHADER_UNIFORM_FLOAT);
        }
        if (FNITE) { // open ground with the tile grid; pieces whiten while they build up
            float now = (float)GetTime();
            if (!shadowPass) {
                mbox((Vector3){0, -0.05f, 0}, (Vector3){300, 0.1f, 300}, MD->tint, MD->mFloor);
                for (int i = -19; i <= 19; i++) box((Vector3){i * BW, 0.006f, 0}, (Vector3){0.05f, 0.01f, 38 * BW}, Fade(BLACK, 0.18f)), box((Vector3){0, 0.006f, i * BW}, (Vector3){38 * BW, 0.01f, 0.05f}, Fade(BLACK, 0.18f));
            }
            extern int editing(void);
            Matrix vp = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
            Vector4 fp[4] = {{vp.m3 + vp.m0, vp.m7 + vp.m4, vp.m11 + vp.m8, vp.m15 + vp.m12}, {vp.m3 - vp.m0, vp.m7 - vp.m4, vp.m11 - vp.m8, vp.m15 - vp.m12}, {vp.m3 + vp.m1, vp.m7 + vp.m5, vp.m11 + vp.m9, vp.m15 + vp.m13}, {vp.m3 - vp.m1, vp.m7 - vp.m5, vp.m11 - vp.m9, vp.m15 - vp.m13}}; // the sides of what this pass sees
            for (int k = 0; k < npc; k++) { // fresh pieces are bluish, shot ones darken
                int seen = 1;
                for (int i = 0; i < 4; i++) if (fp[i].x * (pcs[k].cx + 0.5f) * BW + fp[i].y * (pcs[k].lv + 0.5f) * BH + fp[i].z * (pcs[k].cz + 0.5f) * BW + fp[i].w < -BW * 1.3f * sqrtf(fp[i].x * fp[i].x + fp[i].y * fp[i].y + fp[i].z * fp[i].z)) seen = 0;
                if (!seen) continue;
                if (k == editing()) continue; // shown as its edit grid
                if (pcs[k].wait) { if (!shadowPass) draw_piece(&pcs[k], (Color){255, 205, 50, 110}, 1, 1); continue; } // yellow: waits for you to step out
                float hp = Clamp(pc_hp(&pcs[k], now) / pc_max(&pcs[k], now), 0, 1);
                draw_piece(&pcs[k], ColorBrightness(ColorLerp((Color){150, 205, 255, 255}, pcs[k].foe ? (Color){255, 196, 184, 255} : (Color){255, 250, 240, 255}, Clamp((now - pcs[k].t) / 1.2f, 0, 1)), -0.5f * (1 - hp)), (now - pcs[k].t) / 0.3f, 0);
            }
            if (S.mode == CLIMB && !shadowPass) for (int i = 0; i < 4; i++) box((Vector3){(i % 2 * 3 - 1) * BW, 20 * BH, (i / 2 * 3 - 1) * BW}, (Vector3){0.1f, 40 * BH, 0.1f}, C_GOLD); // corners of the 3 x 3 tiles
            set_surf(0);
            return;
        }
        Color tn = MD->tint, frame = ColorBrightness((Color){92, 62, 36, 255}, -0.1f), plinth = ColorBrightness(tn, -0.55f), cap = ColorBrightness(tn, -0.15f);
        static const Color CONT[4] = {{176, 64, 48, 255}, {52, 96, 156, 255}, {66, 128, 78, 255}, {206, 146, 56, 255}}; // container paint
        if (MD->v || DECOR) draw_vmap();
        if (!MD->v && !shadowPass) mbox((Vector3){0, -0.05f, -2}, (Vector3){31, 0.1f, 41}, PALT ? PAL->floor : tn, MD->mFloor);
        for (int i = 0; i < NMAP && !MD->v; i++) {
            Vector3 c = MAP[i].c, z = MAP[i].s;
            if (MAP[i].k == 2) { // barrels: real models in a grid over the footprint
                int nx = (int)fmaxf(1, roundf(z.x / 0.7f)), nz = (int)fmaxf(1, roundf(z.z / 0.7f));
                for (int u = 0; u < nx; u++)
                    for (int v = 0; v < nz; v++) DrawModelEx(barrelM, (Vector3){c.x - z.x / 2 + (u + 0.5f) * z.x / nx, barrelY, c.z - z.z / 2 + (v + 0.5f) * z.z / nz}, (Vector3){0, 1, 0}, (float)((u * 7 + v * 13 + i * 31) % 360), (Vector3){barrelS, barrelS, barrelS}, barrel_col(u + 2 * v + i));
                continue;
            }
            if (MAP[i].k == 1) { // shipping container: corrugated sides in a paint color, dark frame along every edge
                Color pc = ColorTint(CONT[i % 4], tn);
                mbox(c, z, pc, MT_CONT);
                Color fr = ColorBrightness(pc, -0.45f);
                for (int h = 0; h < 2; h++) // a top and a bottom rail on each long side, posts at the corners, one per 3.2 m when stacked
                    for (int sd = -1; sd <= 1; sd += 2) {
                        Vector3 rp = c, rs = z;
                        rp.y = c.y - z.y / 2 + (h ? z.y - 0.06f : 0.06f) , rs.y = 0.12f;
                        if (z.x > z.z) rp.z += sd * z.z / 2, rs.z = 0.08f; else rp.x += sd * z.x / 2, rs.x = 0.08f;
                        box(rp, rs, fr);
                        for (float y0 = c.y - z.y / 2 + 3.2f; y0 < c.y + z.y / 2 - 0.1f; y0 += 3.2f) rp.y = y0, box(rp, rs, fr);
                    }
                for (int u = -1; u <= 1; u += 2)
                    for (int v = -1; v <= 1; v += 2) box((Vector3){c.x + u * (z.x / 2 - 0.05f), c.y, c.z + v * (z.z / 2 - 0.05f)}, (Vector3){0.14f, z.y + 0.01f, 0.14f}, fr);
                continue;
            }
            if (z.y < 4 && MAP[i].k != 3) { // crate: planks plus 12 edge beams
                mbox(c, z, PALT ? PAL->wood : tn, MT_WOOD);
                for (int a = 0; a < 3; a++)
                    for (int u = -1; u <= 1; u += 2)
                        for (int v = -1; v <= 1; v += 2) {
                            Vector3 o = c, sz = {0.14f, 0.14f, 0.14f};
                            float *op = &o.x, *sp = &sz.x, *zp = &z.x;
                            sp[a] = zp[a] + 0.02f, op[(a + 1) % 3] += u * zp[(a + 1) % 3] / 2, op[(a + 2) % 3] += v * zp[(a + 2) % 3] / 2;
                            box(o, sz, PALT ? P_FRAME : ColorTint(frame, tn));
                        }
                continue;
            }
            mbox(c, z, !PALT ? tn : i < 4 ? PAL->wall : PAL->side, i < 4 ? MD->mWall : MD->mSide);
            Vector3 p1 = {c.x, 0.2f, c.z}, s1 = {z.x + 0.06f, 0.4f, z.z + 0.06f}, p2 = {c.x, c.y + z.y / 2, c.z}, s2 = {z.x + 0.12f, 0.16f, z.z + 0.12f};
            if (PALT) mbox(p1, s1, PAL->band, MT_CONCRETE), mbox(p2, s2, ColorBrightness(PAL->wall, 0.2f), MT_CONCRETE);
            else if (REAL) mbox(p1, s1, ColorBrightness(plinth, 0.2f), MT_CONCRETE), mbox(p2, s2, cap, MT_CONCRETE);
            else box(p1, s1, plinth), box(p2, s2, cap);
        }
        set_surf(0);
        if (shadowPass) return;
        Color paint = PALT ? (Color){240, 228, 190, 255} : (Color){196, 70, 40, 255}; // bomb site marking on the floor
        for (int i = 0; i < NSITE; i++) {
            Rectangle q = site_rc(i);
            float x = q.x + q.width / 2, z = q.y + q.height / 2, y = (MD->v ? vm_gnd(MD->v, 512 + z / MD->v->s, 512 - x / MD->v->s) : 0) + 0.012f;
            for (int sd = -1; sd <= 1; sd += 2) box((Vector3){x + sd * q.width / 2, y, z}, (Vector3){0.18f, 0.02f, q.height}, paint), box((Vector3){x, y, z + sd * q.height / 2}, (Vector3){q.width, 0.02f, 0.18f}, paint);
        }
        return;
    }
    if (MD->v) { draw_vmap(), set_surf(0); return; }
    if (S.quality) set_em(0.7f), box((Vector3){0, 6.05f, -2}, (Vector3){31, 0.1f, 41}, T->ceil), set_em(0); // ceiling faces away from the sun: show its own color
    for (int i = 0; i < NMAP; i++) box(MAP[i].c, MAP[i].s, MAP[i].s.y < 4 ? ColorLerp(T->board, T->neon, 0.22f) : i < 4 ? T->wall : T->side); // crates tinted so cover reads at a glance
    set_surf(0);
    if (S.quality < 2) return;
    set_em(1);
    for (int i = 0; i < NMAP; i++) // neon trim along each block's base
        if (i >= 4) box((Vector3){MAP[i].c.x, 0.04f, MAP[i].c.z}, (Vector3){MAP[i].s.x + 0.04f, 0.05f, MAP[i].s.z + 0.04f}, T->neon);
    box((Vector3){MD->site.x, 0.03f, MD->site.y}, (Vector3){6, 0.02f, 6}, Fade(T->neon, 0.25f)); // plant zone
    set_em(0);
}
static void draw_room(void) {
    const Theme *T = THEME;
    if (ONMAP) { draw_map(T); return; }
    float pw = SPACING * 3.4f;
    set_em(0);
    if (S.quality == 0) { // minimal: back wall + target panel only
        box((Vector3){0, 5, -WALL_D - 1}, (Vector3){28, 10, 0.2f}, T->wall);
        box((Vector3){0, EYE, -WALL_D - 0.88f}, (Vector3){pw, pw, 0.04f}, T->board);
        return;
    }
    set_surf(1);
    box((Vector3){0, -0.05f, -1.5f}, (Vector3){28, 0.1f, 19}, T->floor);
    set_em(0.7f), box((Vector3){0, 10.05f, -1.5f}, (Vector3){28, 0.1f, 19}, T->ceil), set_em(0);
    box((Vector3){0, 5, -WALL_D - 1.1f}, (Vector3){28, 10, 0.2f}, T->wall);
    box((Vector3){-14.1f, 5, -1.5f}, (Vector3){0.2f, 10, 19}, T->side);
    box((Vector3){14.1f, 5, -1.5f}, (Vector3){0.2f, 10, 19}, T->side);
    box((Vector3){0, 5, 8.1f}, (Vector3){28, 10, 0.2f}, T->side);
    set_surf(0);
    box((Vector3){0, EYE, -WALL_D - 0.88f}, (Vector3){pw, pw, 0.04f}, T->board);
    if (S.quality < 2) return; // low: no extras
    set_em(1);
    for (int x = -6; x <= 6; x += 6) box((Vector3){(float)x, 9.98f, -2}, (Vector3){0.5f, 0.04f, 14}, T->lamp); // ceiling light strips
    box((Vector3){0, EYE + pw / 2, -WALL_D - 0.85f}, (Vector3){pw, 0.03f, 0.03f}, T->neon); // board frame
    box((Vector3){0, EYE - pw / 2, -WALL_D - 0.85f}, (Vector3){pw, 0.03f, 0.03f}, T->neon);
    box((Vector3){-pw / 2, EYE, -WALL_D - 0.85f}, (Vector3){0.03f, pw, 0.03f}, T->neon);
    box((Vector3){pw / 2, EYE, -WALL_D - 0.85f}, (Vector3){0.03f, pw, 0.03f}, T->neon);
    box((Vector3){0, 0.04f, -WALL_D - 0.98f}, (Vector3){28, 0.05f, 0.05f}, T->neon); // floor edges
    box((Vector3){-13.98f, 0.04f, -1.5f}, (Vector3){0.05f, 0.05f, 19}, T->neon);
    box((Vector3){13.98f, 0.04f, -1.5f}, (Vector3){0.05f, 0.05f, 19}, T->neon);
    set_em(0);
}
