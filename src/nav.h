// The map as boxes: rays, floors, bodies, and how bots find their way. Included by main.c after pieces.h
static Vector2 blk_loc(const Blk *b, float x, float z) { // (x, z) seen from a block, along its own sides
    x -= b->c.x, z -= b->c.z;
    if (!b->yaw) return (Vector2){x, z};
    float c = cosf(b->yaw), s = sinf(b->yaw);
    return (Vector2){x * c - z * s, x * s + z * c};
}
static RayCollision blk_ray(Ray r, const Blk *b) {
    if (!b->yaw) return GetRayCollisionBox(r, blk_bb(b));
    Vector2 p = blk_loc(b, r.position.x, r.position.z), d = blk_loc(b, b->c.x + r.direction.x, b->c.z + r.direction.z);
    RayCollision rc = GetRayCollisionBox((Ray){{p.x, r.position.y - b->c.y, p.y}, {d.x, r.direction.y, d.y}}, (BoundingBox){Vector3Scale(b->s, -0.5f), Vector3Scale(b->s, 0.5f)});
    rc.point = Vector3Add(r.position, Vector3Scale(r.direction, rc.distance)), rc.normal = Vector3RotateByAxisAngle(rc.normal, (Vector3){0, 1, 0}, b->yaw);
    return rc;
}
static int blk_miss(Ray r, const Blk *b, float d) { // quick look from above: the ray passes it by, or it is further than d. Leaves a tenth of the boxes for blk_ray
    float x = b->c.x - r.position.x, z = b->c.z - r.position.z, dx = r.direction.x, dz = r.direction.z, R = (b->s.x * b->s.x + b->s.z * b->s.z) / 4 + 0.01f, k = x * dz - z * dx;
    return k * k > R * (dx * dx + dz * dz) || x * x + z * z > 2 * (R + d * d);
}
#define NEAR_C 4.0f // m, a square of the list below
#define NEAR_N 58
#define NEAR_M 0.7f // the list of a square holds everything up to this far outside it
static const short *blks_near(float x, float z, int *n) { // the blocks round a place: a handful, not all of the map's 300
    static const Blk *of;
    static int at[NEAR_N * NEAR_N + 1], cap;
    static short *in;
    if (of != MAP) {
        int k = 0;
        of = MAP;
        for (int c = 0; c < NEAR_N * NEAR_N; at[++c] = k) for (int i = 0; i < MD->n; i++) {
            const Blk *b = &MAP[i];
            float co = fabsf(cosf(b->yaw)), si = fabsf(sinf(b->yaw)), hx = (b->s.x * co + b->s.z * si) / 2, hz = (b->s.x * si + b->s.z * co) / 2, r = NEAR_C / 2 + NEAR_M;
            if (b->k == MB_DOOR) hx = hz = hypotf(b->s.x, b->s.z) / 2; // it turns
            if (fabsf(b->c.x - (c % NEAR_N - NEAR_N / 2 + 0.5f) * NEAR_C) > hx + r || fabsf(b->c.z - (c / NEAR_N - NEAR_N / 2 + 0.5f) * NEAR_C) > hz + r) continue;
            if (k == cap) in = realloc(in, (cap = cap * 2 + 4096) * sizeof *in);
            in[k++] = (short)i;
        }
    }
    int c = (int)Clamp(floorf(z / NEAR_C) + NEAR_N / 2, 0, NEAR_N - 1) * NEAR_N + (int)Clamp(floorf(x / NEAR_C) + NEAR_N / 2, 0, NEAR_N - 1);
    *n = NMAP ? at[c + 1] - at[c] : 0;
    return in + at[c];
}
static float top_at(float x, float z, float lim, int floors) { // highest top no higher than lim at (x, z), 0 the ground. floors: skip crates and walls
    float y = 0;
    int n;
    const short *in = blks_near(x, z, &n);
    for (int i = 0; i < n; i++) {
        const Blk *b = &MAP[in[i]];
        float t = b->c.y + b->s.y / 2;
        if (t <= y || t > lim || (floors && b->k != MB_FLOOR)) continue;
        Vector2 q = blk_loc(b, x, z);
        if (fabsf(q.x) <= b->s.x / 2 && fabsf(q.y) <= b->s.z / 2) y = t;
    }
    return y;
}
static float floor_h(float x, float z) { return top_at(x, z, 99, 1); }
static float map_hit(Ray r) { // distance to the nearest wall/crate along the ray, 1e9 if none
    if (CUSTOM) { RayCollision rc = grid_ray(r, 400); return rc.hit ? rc.distance : 1e9f; }
    float d = 1e9f;
    for (int i = 0; i < NMAP; i++) {
        if (blk_miss(r, &MAP[i], d)) continue;
        RayCollision rc = blk_ray(r, &MAP[i]);
        if (rc.hit && rc.distance < d) d = rc.distance;
    }
    if (npc) { RayCollision pr = pc_ray(r, d); if (pr.hit) d = pr.distance; }
    return d;
}
static int mapBlk; // block the last map_ray hit, -1 = floor or custom map
static RayCollision map_ray_to(Ray r, float lim) { // like map_hit plus the hit normal, and the floor counts (bullet holes). Looks no further than lim
    mapBlk = -1;
    if (CUSTOM) return grid_ray(r, 400);
    RayCollision best = {0};
    best.distance = lim;
    int n = NMAP;
    const short *in = lim < NEAR_M ? blks_near(r.position.x, r.position.z, &n) : 0;
    for (int j = 0; j < n; j++) {
        int i = in ? in[j] : j;
        if (blk_miss(r, &MAP[i], best.distance)) continue;
        RayCollision rc = blk_ray(r, &MAP[i]);
        if (rc.hit && rc.distance < best.distance) best = rc, mapBlk = i;
    }
    RayCollision pr = pc_ray(r, best.distance);
    if (pr.hit) best = pr, mapBlk = -1;
    float t = r.direction.y < 0 ? -r.position.y / r.direction.y : 1e9f;
    if (t < best.distance) best = (RayCollision){1, t, Vector3Add(r.position, Vector3Scale(r.direction, t)), {0, 1, 0}}, mapBlk = -1, pcHit = -1;
    return best;
}
static RayCollision map_ray(Ray r) { return map_ray_to(r, 1e9f); }
static int clear_line(Vector3 a, Vector3 b) { float l = Vector3Distance(a, b); return map_hit((Ray){a, Vector3Scale(Vector3Subtract(b, a), 1 / l)}) >= l; }
static int walled(Vector3 e, Vector3 p) { // a body standing at p has map between every part of it and an eye at e
    Vector2 d = Vector2Normalize((Vector2){e.z - p.z, p.x - e.x}); // along its shoulders
    for (int i = 0; i < 20; i++) { float x = (const float[]){0, 0.45f, -0.45f, 0.9f, -0.9f}[i % 5]; if (clear_line(e, (Vector3){p.x + d.x * x, p.y + (const float[]){EYE, 1.5f, 0.15f, 2.85f}[i / 5], p.z + d.y * x})) return 0; } // shortcut: a slit a few cm wide can hide a hand (2 of 10,000 places), more lines if maps get such slits
    return 1;
}
#define THIN(b) ((b)->s.y < 4 && (b)->k < MB_FLOOR) // cover: bullets go through
static int npass; // the walls a bullet went through, nearest first
static struct { float in, out, left; Vector3 p, n; } passed[4]; // where it went in and came out, and how much of its damage is left behind that
static RayCollision map_pass(Ray r, int pen) { // where a bullet stops. pen: Valorant's low, medium, high; -1: the CS2 style, only through cover and at half damage
    static const float RES[8] = {2, 1.5f, 1, 3, 3, 3, 3, 1e6f}, POW[3] = {0.9f, 2.2f, 4.5f}; // how hard a metre of each kind is, against a metre of crate; and how much of that a gun goes through. shortcut: the game does not publish these, they come from what is known to be bangable
    float at = 0, pow = pen < 0 ? 3 : POW[pen], use = 0;
    for (npass = 0;;) {
        RayCollision m = map_ray((Ray){Vector3Add(r.position, Vector3Scale(r.direction, at)), r.direction});
        m.distance += at;
        if (!m.hit || mapBlk < 0 || npass > 3 || (pen < 0 && (npass || !THIN(&MAP[mapBlk])))) return m;
        const Blk *b = &MAP[mapBlk];
        float d = m.distance, out = d, res = pen < 0 || (!b->k && b->s.y < 4) ? 1 : RES[b->k];
        if (Vector3DotProduct(m.normal, r.direction) > 0) use += (d - at) * res; // two blocks in one another: it was inside this one already
        else {
            RayCollision e = blk_ray((Ray){Vector3Add(r.position, Vector3Scale(r.direction, d + 5)), Vector3Negate(r.direction)}, b);
            if (!e.hit || Vector3DotProduct(e.normal, r.direction) <= 0) return m; // more than five metres
            out = d + 5 - e.distance, use += (out - d) * res;
        }
        if (use >= pow) return m;
        passed[npass].in = d, passed[npass].out = out, passed[npass].left = pen < 0 ? 0.5f : 1 - 0.7f * use / pow, passed[npass].p = m.point, passed[npass++].n = m.normal, at = out + 0.02f;
    }
}
static float pass_left(float d) { float l = 1; for (int i = 0; i < npass; i++) if (passed[i].in < d) l = passed[i].left; return l; } // of the damage, at that distance
#define STEP_UP 0.75f // walked over without a jump
#define BODY_H 2.9f
static int in_block(float x, float z, float r) { // something in the way of a body standing on the floor there
    float y = floor_h(x, z);
    int n;
    const short *in = blks_near(x, z, &n); // r: no more than NEAR_M
    for (int i = 0; i < n; i++) {
        const Blk *b = &MAP[in[i]];
        if (b->c.y + b->s.y / 2 <= y + STEP_UP || b->c.y - b->s.y / 2 >= y + BODY_H) continue;
        Vector2 q = blk_loc(b, x, z);
        if (fabsf(q.x) < b->s.x / 2 + r && fabsf(q.y) < b->s.z / 2 + r) return 1;
    }
    return 0;
}
typedef struct {
    Vector3 p; int hp; float seen, react, phase, hitT, deadT, err, shotT; // err: degrees off the head when first seen
    int walk, moving, nwp, iwp; Vector2 wp[4]; float stepT, blindT, defuse, face, ph; int plan; Vector2 v; // v: their speed, x and z; plan: see team_tick; ph: step phase; walk: roams spots or follows wp[]; blindT: flashed until; face: heading while walking
} Bot;
#define NBOT 16
static struct { int cx, cz, nx, nz, st, side, pumped, blind; float t, react, place, shot; } foe; // the box fight bot's plan. cx, cz: its cell. st 0: boxed in, 1: a wall edited open or being shot, 2: walking to cell (nx, nz). t: next change, react: first shot, place: next piece, blind: tries since it last saw you
static Bot bots[NBOT]; // 1v1 arena: bots[0] is the opponent, driven by the network
// Bots find their way round the Valorant layouts on a grid: steps to the goal are counted outward from it, then each bot goes downhill
#define DOOR_R 2.6f // half a wing
static Blk *vdoor[2]; // the turning doors of the map vdMap; shut 0, open a quarter turn
static int nvd, vdOpen[2], vdMap = -1;
static float vdT[2] = {-9, -9};
static struct { Blk *b[2]; Vector3 c[2], d; Vector2 sw; int hp, full, shut; float t, hitT, open; } slab[2]; // pairs of slabs. c: where they stand shut, d: how far the second one slides, the first goes the other way. t: last switched, open: 0..1
static int nslab;
static void slab_put(int i, float o) { for (int k = 0; k < 2; k++) slab[i].b[k]->c = slab[i].hp > 0 ? Vector3Add(slab[i].c[k], Vector3Scale(slab[i].d, k ? o : -o)) : (Vector3){slab[i].c[k].x, -60, slab[i].c[k].z}; } // broken: deep in the ground
static void doors_find(void) {
    for (int i = 0; i < nslab; i++) for (int k = 0; k < 2; k++) slab[i].b[k]->c = slab[i].c[k];
    nslab = 0;
    for (int i = 0; MD->v && i + 1 < MD->n && nslab < 2; i++) if (MAP[i].k == MB_SLAB) {
        Blk *a = (Blk *)&MAP[i], *b = (Blk *)&MAP[i + 1];
        const short *q = MD->v->sw[nslab];
        Vector3 d = Vector3Subtract(b->c, a->c);
        int hp = q[0] ? 500 : 400;
        slab[nslab] = (typeof(slab[0])){{a, b}, {a->c, b->c}, Vector3Scale(d, 0.98f), q[0] ? vm_at(MD->v, q[0], q[1]) : (Vector2){1e6f}, hp, hp, !q[0], -9, -9, q[0] > 0}, slab_put(nslab, slab[nslab].open), nslab++, i++;
    }
    vdMap = S.siteMap, nvd = 0;
    for (int i = 0; MD->v && i < MD->n && nvd < 2; i++) if (MAP[i].k == MB_DOOR) vdoor[nvd] = (Blk *)&MAP[i], vdOpen[nvd++] = 0;
}
static void doors_set(float now) { for (int i = 0; i < nvd; i++) { float u = Clamp((now - vdT[i]) / 1.4f, 0, 1); u = u * u * (3 - 2 * u), vdoor[i]->yaw = PI / 2 * (vdOpen[i] ? u : 1 - u); } for (int i = 0; i < nslab; i++) { float u = Clamp((now - slab[i].t) / 0.8f, 0, 1); slab_put(i, slab[i].open = slab[i].shut ? 1 - u : u); } }
#define NVC 0.8f // cell, m
#define NVN 280
#define NROPE 3
static float navH[NVN * NVN]; // floor height, -1 blocked
static unsigned short navD[NBOT][NVN * NVN]; // cells to bot i's goal
static int navMap = -1;
static int nav_cell(float x, float z) { return (int)Clamp(floorf(z / NVC) + NVN / 2, 1, NVN - 2) * NVN + (int)Clamp(floorf(x / NVC) + NVN / 2, 1, NVN - 2); }
static Vector2 nav_at(int c) { return (Vector2){(c % NVN - NVN / 2 + 0.5f) * NVC, (c / NVN - NVN / 2 + 0.5f) * NVC}; }
static unsigned char navR[NVN * NVN]; // a bit for each rope within reach
static int nav_link(int a, int b) { return navH[a] >= 0 && navH[b] >= 0 && (navR[a] & navR[b] || fabsf(navH[a] - navH[b]) <= STEP_UP); }
static void nav_put(int k) { Vector2 p = nav_at(k); int e = k % NVN < 1 || k % NVN > NVN - 2 || k < NVN || k >= NVN * (NVN - 1); navH[k] = e || in_block(p.x, p.y, 0.38f) ? -1 : floor_h(p.x, p.y); }
static void nav_near(Vector3 p) { int c = nav_cell(p.x, p.z); for (int k = 0; navMap == S.siteMap && k < 121; k++) { int t = c + k % 11 - 5 + (k / 11 - 5) * NVN; if (t >= 0 && t < NVN * NVN) nav_put(t); } } // a way has opened there, or closed
static void nav_to(int i, float x, float z) { // count from the goal
    static int q[NVN * NVN];
    unsigned short *D = navD[i];
    int n = 0, c = nav_cell(x, z);
    if (navMap != S.siteMap) {
        navMap = S.siteMap;
        float dy[2];
        if (vdMap != S.siteMap) doors_find();
        for (int k = 0; k < nvd; k++) dy[k] = vdoor[k]->yaw, vdoor[k]->yaw = PI / 2; // bots open the doors they come to
        for (int k = 0; k < nslab; k++) if (slab[k].sw.x < 1e5f) slab_put(k, 1); // and shoot the ones that are shut
        for (int k = 0; k < NVN * NVN; k++) nav_put(k);
        for (int k = 0; k < nslab; k++) slab_put(k, slab[k].open);
        for (int k = 0; k < nvd; k++) vdoor[k]->yaw = dy[k];
        memset(navR, 0, sizeof navR);
        for (int r = 0; r < NROPE && MD->v && MD->v->rope[r][2]; r++) for (int k = 0; k < NVN * NVN; k++) if (Vector2Distance(nav_at(k), vm_at(MD->v, MD->v->rope[r][0], MD->v->rope[r][1])) < 1.5f) navR[k] |= 1 << r;
    }
    memset(D, 255, sizeof navD[i]);
    for (int r = 1, g = c; r < 5 && navH[c] < 0; r++) for (int k = 0; k < (2 * r + 1) * (2 * r + 1) && navH[c] < 0; k++) { int t = g + k % (2 * r + 1) - r + (k / (2 * r + 1) - r) * NVN; if (t >= 0 && t < NVN * NVN && navH[t] >= 0) c = t; } // goal at a wall or on a crate: the nearest open cell
    D[c] = 0, q[n++] = c;
    for (int k = 0; k < n; k++)
        for (int e = 0; e < 4; e++) { int t = q[k] + (const int[4]){1, -1, NVN, -NVN}[e]; if (D[t] == 65535 && nav_link(q[k], t)) D[t] = D[q[k]] + 1, q[n++] = t; }
}
static int nav_ok(int c, int t) { // one step from c to a cell beside it, no cutting corners
    int dx = t % NVN - c % NVN, dz = t / NVN - c / NVN;
    return c == t || navH[c] < 0 || (abs(dx) < 2 && abs(dz) < 2 && nav_link(c, t) && nav_link(c, c + dx) && nav_link(c, c + dz * NVN));
}
static Vector2 nav_next(int i, float x, float z) { // centre of the neighbour cell nearest the goal
    int c = nav_cell(x, z), b = c;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        int t = c + dz * NVN + dx;
        if (navD[i][t] < navD[i][b] && nav_ok(c, t)) b = t;
    }
    return nav_at(b);
}
static void bot_step(Bot *b, float x, float z, float dt) { // to a place beside it: up and down a rope first, then over the edge
    float d = floor_h(x, z) - b->p.y, c = floor_h(b->p.x, b->p.z) - b->p.y;
    if (d > 1.2f) { b->p.y += 4.3f * dt; return; }
    b->p.x = x, b->p.z = z, b->p.y += c < -1.2f && d < -1.2f ? fmaxf(d, -6 * dt) : d * Clamp(dt * 14, 0, 1);
}
static Vector2 nav_lean(float x, float z) { // how far off the middle of its cell toward one that is blocked, on each axis: only the middles are sure to be clear of the walls
    int c = nav_cell(x, z), sx = 1, sz = NVN;
    Vector2 m = nav_at(c), o = {x - m.x, z - m.y};
    if (navH[c] < 0) return (Vector2){0};
    if (o.x < 0) sx = -sx;
    if (o.y < 0) sz = -sz;
    int bx = !nav_link(c, c + sx), bz = !nav_link(c, c + sz);
    if (!bx && !bz && !nav_link(c, c + sx + sz)) fabsf(o.x) < fabsf(o.y) ? (bx = 1) : (bz = 1);
    return (Vector2){bx ? o.x : 0, bz ? o.y : 0};
}
static Vector2 nav_ahead(int i, float x, float z) { // the furthest of the next steps with a straight line to it: no zigzag from cell to cell
    Vector2 p = {x, z}, g = nav_next(i, x, z), q = g;
    for (int k = 0; k < 6; k++) {
        q = nav_next(i, q.x, q.y);
        int n = (int)(Vector2Distance(p, q) / (NVC * 0.4f)) + 1, c = nav_cell(x, z);
        for (int j = 1; j <= n; j++) {
            Vector2 r = Vector2Lerp(p, q, (float)j / n), l = nav_lean(r.x, r.y);
            int t = nav_cell(r.x, r.y);
            if (!nav_ok(c, t) || (j > 1 && fmaxf(fabsf(l.x), fabsf(l.y)) > 0.2f)) return g;
            c = t;
        }
        g = q;
    }
    return g;
}
// the spots this mode uses: on a Valorant layout the ones round this round's site, roaming modes all of them
#define SP0 (MD->v && S.mode != DM && S.mode != ARENA ? MD->v->st[siteI].a : 0)
#define SPN (MD->v && S.mode != DM && S.mode != ARENA ? MD->v->st[siteI].n : NSPOTS)
static Vector3 spot_at(int i) { return (Vector3){BOT_SPOTS[i][0], MD->v ? floor_h(BOT_SPOTS[i][0], BOT_SPOTS[i][1]) : 0, BOT_SPOTS[i][1]}; }
static Vector3 up_eye(Vector3 p) { return (Vector3){p.x, p.y + EYE, p.z}; }
static Vector3 spot_rnd(void) { return spot_at(SP0 + GetRandomValue(0, SPN - 1)); }
static Vector3 site_start(float *yw) { // where a round starts
    if (!MD->v || S.mode == ARENA) { *yw = 0; return (Vector3){SITE_SPAWN.x, MD->v ? floor_h(SITE_SPAWN.x, SITE_SPAWN.z) : 0, SITE_SPAWN.z}; }
    const SiteDef *d = &MD->v->st[siteI];
    Vector2 p = vm_at(MD->v, d->sx, d->sy);
    *yw = d->yaw;
    return (Vector3){p.x, floor_h(p.x, p.y), p.y};
}
