// Grenades with the numbers of CS2: weapons.vdata and the console variables of the game files, flight as measured by memorin.app. Lengths in Source units (UNIT).
// shortcut: how a fire picks its next flame and how smoke counts as touching it are not published, both are our own; worth another look once somebody has them
#define UNIT 0.0254f
enum { SGRID = 25, SHIGH = 12, SFULL = 1033 }; // smoke: half-metre cells round where it burst. SFULL of them are as much as an ellipsoid of 149 x 88 units with its middle 68 above the floor
#define SCELL 0.5f
typedef struct { float t, holeT; Vector3 hole; int n, m; short q[SFULL]; unsigned char at[SGRID * SGRID * SHIGH]; struct { short c; float k, way; } f[1200]; } Smoke; // at: 1 next in line, 2 full, 3 full and beside a wall
static Smoke smk[NNADE]; // beside areas[]
static const Vector3 SIX[6] = {{1, 1e-4f, 2e-4f}, {-1, 1e-4f, 2e-4f}, {1e-4f, 2e-4f, 1}, {1e-4f, 2e-4f, -1}, {1e-4f, 1, 2e-4f}, {1e-4f, -1, 2e-4f}}; // a hair off the axes: a ray that runs along the face of a box misses it
static float nadeNow; // the time nades_tick has got to
static float pen = 0.775f, wear = 0.5f; // of the hit being dealt: what a vest lets through, what it costs the vest

static float area_life(int type) { return type == 2 ? 18 : type == 3 ? 7 : 5.5f; }
static int area_on(const Area *a, float now) { return a->t > 0 && now - a->t < area_life(a->type); }
static int nade_kind(int slot, int team) { return slot == 3 && S.mode == TAC && team != tac.atk ? 4 : slot; } // who defends burns with incendiaries
#define IN_HAND nade_kind(nadeType, 0)

static void nades_shift(float d) { for (int i = 0; i < NNADE; i++) nades[i].t += d, areas[i].tick += d, smk[i].holeT += d, smk[i].t = areas[i].t += areas[i].t > 0 ? d : 0; } // the game stood still for d seconds
// ---------- flight ----------
static Nade nade_from(Vector3 eye, Vector3 v, float ya, float pi, float s, int type, float now) { // s: 1 left button, 0 right, a half both
    float k = 675 * UNIT * (fabsf(s - 0.5f) <= 0.1f ? 0.65f : 0.3f + 0.7f * s);
    Vector3 f = forward_dir(ya, pi + (90 - fabsf(pi)) / 9); // 10 degrees up when you look level
    eye.y -= 12 * UNIT * (1 - s);
    RayCollision rc = map_ray_to((Ray){eye, f}, 22 * UNIT);
    eye = Vector3Add(eye, Vector3Scale(f, rc.hit && rc.distance < 22 * UNIT ? fmaxf(rc.distance - 6 * UNIT, 0) : 16 * UNIT));
    return (Nade){eye, Vector3Add(Vector3Scale(f, k), Vector3Scale(v, 1.25f)), now, type, 1};
}
static int nade_step(Nade *n) { // 1/128 s of flight, 1 when it goes off. Fixed steps: the same throw lands in the same place at any frame rate
    static const float FUSE[5] = {1.6f, 1.6f, 10, 2, 2}; // HE and flash: set to 1.5 s and looked at every 0.2 s. Smoke waits until it lies still
    const float h = 1 / 128.0f;
    Vector3 m = {n->v.x, n->v.y - 160 * UNIT * h, n->v.z}; // 320 units a second squared; moves by the mean of the speed before and after
    float l = Vector3Length(m) * h;
    int still = 0;
    n->v.y -= 320 * UNIT * h, n->age += h;
    RayCollision rc = l > 0 ? map_ray_to((Ray){n->p, Vector3Normalize(m)}, l + 0.05f) : (RayCollision){0};
    if (!(rc.hit && rc.distance < l + 0.05f)) {
        n->p = Vector3Add(n->p, Vector3Scale(m, h));
        if (n->p.y < 0.05f) rc = (RayCollision){1, 0, {n->p.x, 0, n->p.z}, {0, 1, 0}}; else rc.hit = 0;
    }
    if (rc.hit) {
        if (FIRE(n->type) && rc.normal.y >= 0.866f) return n->p = rc.point, 1; // bursts on anything up to 30 degrees steep, bounces off the rest
        n->p = Vector3Add(rc.point, Vector3Scale(rc.normal, 0.05f)), n->hits += Vector3DotProduct(n->v, rc.normal) < -0.8f;
        n->v = Vector3Scale(Vector3Reflect(n->v, rc.normal), 0.45f);
        if (rc.normal.y > 0.1f && Vector3Length(n->v) < 20 * UNIT) n->v = (Vector3){0}, still = 1;
    }
    return n->age >= FUSE[n->type] || (n->type == 2 && still && n->age >= 1.5f);
}

// ---------- what they do ----------
static int he_dmg(Vector3 at, Vector3 feet) { // 99 at the middle of the body, a bell curve that ends at 350 units. Parts of a body behind cover do not count
    static const float PART[3][2] = {{0.55f, 0.6f}, {0.95f, 0.2f}, {0.12f, 0.2f}};
    float d = Vector3Distance(at, (Vector3){feet.x, feet.y + 0.5f * EYE, feet.z}) / UNIT, s = 0;
    for (int i = 0; d < 350 && i < 3; i++) s += PART[i][1] * clear_line((Vector3){at.x, at.y + 0.05f, at.z}, (Vector3){feet.x, feet.y + PART[i][0] * EYE, feet.z});
    return (int)(99 * expf(-d * d / (2 * 116.67f * 116.67f)) * s);
}
static void flash_len(float deg, float d, float *full, float *all) { // seconds of pure white and until it is gone, by how far off your view it bursts. Weaker with distance, nothing at 3000 units
    static const float F[4][3] = {{53, 1.88f, 4.87f}, {72, 0.45f, 3.4f}, {101, 0.08f, 1.95f}, {1e9f, 0.08f, 0.95f}};
    int i = 0;
    while (deg >= F[i][0]) i++;
    float k = Clamp(1 - d / (3000 * UNIT), 0, 1);
    *full = F[i][1] * k, *all = F[i][2] * k;
}
static float flashed(float now) { float t = now - flashT; return t < 0 || t >= flashAll ? 0 : t < flashFull ? 1 : 1 - (t - flashFull) / (flashAll - flashFull); } // how white your screen is

static Vector3 smoke_at(const Area *a, int c) { return (Vector3){a->p.x + (c % SGRID - SGRID / 2) * SCELL, a->p.y + (c / SGRID / SGRID - 2.5f) * SCELL, a->p.z + (c / SGRID % SGRID - SGRID / 2) * SCELL}; }
static void smoke_fill(int i, float now) { // flows from cell to cell, nearest first and never through a wall: a ball in the open, a plug in a corridor
    Smoke *s = &smk[i];
    const Area *a = &areas[i];
    if (s->t != a->t) memset(s, 0, sizeof *s), s->t = a->t, s->holeT = -99, s->m = 1, s->f[0].c = SGRID / 2 * (SGRID + 1) + 3 * SGRID * SGRID, s->at[s->f[0].c] = 1;
    float u = 1 - Clamp((now - a->t) / 1.1f, 0, 1);
    int most = 8 + (int)((SFULL - 8) * (1 - u * u) * (1 - u * u));
    while (s->n < most && s->m) {
        int b = 0;
        for (int k = 1; k < s->m; k++) if (s->f[k].k < s->f[b].k) b = k;
        int c = s->f[b].c;
        float way = s->f[b].way;
        if (s->f[b].k > 2) { s->m = 0; break; } // a closed room, all full
        s->f[b] = s->f[--s->m], s->at[c] = 2, s->q[s->n++] = c;
        Vector3 p = smoke_at(a, c);
        for (int d = 0; d < 6; d++) {
            int x = c % SGRID + (int)SIX[d].x, z = c / SGRID % SGRID + (int)SIX[d].z, y = c / SGRID / SGRID + (int)SIX[d].y, n = x + SGRID * (z + SGRID * y);
            if (x < 0 || z < 0 || y < 0 || x >= SGRID || z >= SGRID || y >= SHIGH || s->at[n] || s->m == 1200) continue;
            RayCollision rc = map_ray_to((Ray){p, SIX[d]}, SCELL);
            if (rc.hit && rc.distance < SCELL) { if (d < 4) s->at[c] = 3; continue; }
            float go = way + SCELL / (d < 4 ? 149 * UNIT : 88 * UNIT), h = hypotf(x - SGRID / 2, z - SGRID / 2) * SCELL / (149 * UNIT), v = ((y - 2.5f) * SCELL - 68 * UNIT) / (88 * UNIT);
            s->at[n] = 1, s->f[s->m].c = n, s->f[s->m].way = go, s->f[s->m++].k = fmaxf(hypotf(h, v), go / 2.3f);
        }
    }
}
static float smoke_den(int i, Vector3 p, float now) { // 0 clear to 1. An HE clears 200 units round it, the smoke is back after five seconds
    const Area *a = &areas[i];
    const Smoke *s = &smk[i];
    int x = (int)floorf((p.x - a->p.x) / SCELL + SGRID / 2 + 0.5f), z = (int)floorf((p.z - a->p.z) / SCELL + SGRID / 2 + 0.5f), y = (int)floorf((p.y - a->p.y) / SCELL + 3);
    if (x < 0 || z < 0 || y < 0 || x >= SGRID || z >= SGRID || y >= SHIGH || s->at[x + SGRID * (z + SGRID * y)] < 2) return 0;
    float d = Clamp((a->t + 18 - now) / 1.5f, 0, 1), h = now - s->holeT;
    return h < 5 ? d * (1 - 0.98f * (1 - sstep(200 * UNIT, 240 * UNIT, Vector3Distance(p, s->hole))) * (1 - powf(sstep(0.5f, 5, h), 1.8f))) : d;
}
static int smoke_blocks(Vector3 a, Vector3 b) { // more than 0.7 m of smoke between a and b
    float now = nadeNow, l = Vector3Distance(a, b), sum = 0;
    Vector3 d = Vector3Scale(Vector3Subtract(b, a), 1 / fmaxf(l, 1e-6f));
    for (int i = 0; i < NNADE; i++) {
        if (areas[i].type != 2 || !area_on(&areas[i], now)) continue;
        float m = Vector3DotProduct(Vector3Subtract(areas[i].p, a), d), t = fmaxf(m - 8.5f, 0);
        if (Vector3Distance(Vector3Add(a, Vector3Scale(d, Clamp(m, 0, l))), areas[i].p) > 8.5f) continue;
        for (smoke_fill(i, now); t < fminf(l, m + 8.5f); t += 0.25f) if ((sum += 0.25f * smoke_den(i, Vector3Add(a, Vector3Scale(d, t)), now)) > 0.7f) return 1;
    }
    return 0;
}

static void fire_lay(Area *a) { // a flame every 42 units, 16 at most, each next to one before it: round corners and down steps, not through walls
    float most = (a->type == 3 ? 150 : 110) * UNIT, step = 42 * UNIT, turn = a->p.x * 7 + a->p.z * 3;
    a->f[0] = a->p, a->nf = 1, a->r = 0;
    for (int i = 0; i < a->nf; i++) for (int k = 0; k < 6 && a->nf < 16; k++) {
        float an = turn + k * PI / 3;
        Vector3 up = {a->f[i].x, a->f[i].y + 0.45f, a->f[i].z}, q = {up.x + step * cosf(an), up.y, up.z + step * sinf(an)};
        int ok = hypotf(q.x - a->p.x, q.z - a->p.z) < most && clear_line(up, q);
        for (int j = 0; j < a->nf; j++) ok &= hypotf(a->f[j].x - q.x, a->f[j].z - q.z) > 0.8f * step;
        RayCollision rc = ok ? map_ray_to((Ray){q, {0, -1, 0}}, 3) : (RayCollision){0};
        if (rc.hit && rc.distance < 3) a->f[a->nf++] = rc.point;
    }
    for (int i = 0; i < a->nf; i++) a->r = fmaxf(a->r, hypotf(a->f[i].x - a->p.x, a->f[i].z - a->p.z) + 46 * UNIT);
}
static int fire_lit(const Area *a, int j, float now) { // the molotov takes 1.8 s to spread, the incendiary a tenth of that
    float u = now - a->t;
    return j < a->nf && !(a->out >> j & 1) && u >= (a->type == 3 ? 1.83f : 0.18f) * j / 16 && u < area_life(a->type) - j * 7 % 16 * 0.1f;
}
static int fire_at(const Area *a, Vector3 p, float now) { // somebody with the feet at p burns
    for (int j = 0; j < a->nf; j++) if (fabsf(a->f[j].y - p.y) < 1.2f && hypotf(a->f[j].x - p.x, a->f[j].z - p.z) < 46 * UNIT && fire_lit(a, j, now)) return 1;
    return 0;
}

// ---------- how it looks ----------
static float h01(unsigned n) { n = (n ^ 61) ^ (n >> 16), n *= 9, n ^= n >> 4, n *= 0x27d4eb2d, n ^= n >> 15; return (n & 0xffff) / 65535.0f; } // the same number for the same cell every frame
static Texture puffT, flameT; // a lump of smoke, lit from above; a tongue of fire
static void puff_make(void) {
    Image n = GenImagePerlinNoise(128, 128, 7, 13, 4), m = GenImageColor(128, 128, BLANK);
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        float u = (x - 63.5f) / 64, v = (y - 63.5f) / 64, k = GetImageColor(n, x, y).r / 255.0f, r = sqrtf(u * u + v * v) + (k - 0.5f) * 0.55f;
        unsigned char l = (unsigned char)(255 * Clamp(0.86f + 0.22f * v + 0.30f * (k - 0.5f), 0, 1)); // the top of a sprite is v = 1
        ImageDrawPixel(&m, x, y, (Color){l, l, l, (unsigned char)(255 * (1 - sstep(0.30f, 0.88f, r)) * (1 - sstep(0.85f, 1, sqrtf(u * u + v * v))))});
    }
    puffT = LoadTextureFromImage(m), ImageClearBackground(&m, BLANK);
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { // y = 0: the foot. Ragged and narrower towards the tip, yellow inside, red at the edge
        float v = y / 127.0f, k = GetImageColor(n, x, 127 - y / 2).r / 255.0f - 0.5f, u = (x - 63.5f) / 64 + k * 0.9f * v, w = 0.62f * powf(1 - v, 0.7f) * sstep(-0.12f, 0.22f, v), f = Clamp(1 - fabsf(u) / fmaxf(w, 1e-3f), 0, 1) * (1 - sstep(0.75f, 1, v)), c = f * (1.1f - 0.6f * v);
        ImageDrawPixel(&m, x, y, (Color){255, (unsigned char)(70 + 150 * sstep(0.1f, 0.9f, c)), (unsigned char)(10 + 90 * sstep(0.45f, 1, c)), (unsigned char)(255 * sstep(0, 0.8f, f))});
    }
    flameT = LoadTextureFromImage(m), SetTextureFilter(flameT, TEXTURE_FILTER_BILINEAR);
     GenTextureMipmaps(&puffT), SetTextureFilter(puffT, TEXTURE_FILTER_TRILINEAR), UnloadImage(n), UnloadImage(m);
}
typedef struct { Vector3 p; float r, a, d; Color c; } Lump;
static int lump_far(const void *a, const void *b) { float d = ((const Lump *)b)->d - ((const Lump *)a)->d; return (d > 0) - (d < 0); }
static float smoke_in(Vector3 eye, float now) { // how thick it is where you look from
    float in = 0;
    for (int i = 0; i < NNADE; i++) if (areas[i].type == 2 && area_on(&areas[i], now)) {
        float s = 0;
        for (int k = 0; k < 8; k++) s += smoke_den(i, Vector3Add(eye, (Vector3){k & 1 ? 0.25f : -0.25f, k & 2 ? 0.25f : -0.25f, k & 4 ? 0.25f : -0.25f}), now) / 8;
        in = fmaxf(in, s);
    }
    return in;
}
static void draw_smokes(Vector3 eye, float now, Color sky) { // one lump for every fifth cell, all clouds in one list from far to near
    static Lump l[SFULL * NNADE / 4];
    int n = 0;
    if (!puffT.id) puff_make();
    for (int i = 0; i < NNADE; i++) {
        const Area *a = &areas[i];
        if (a->type != 2 || !area_on(a, now)) continue;
        smoke_fill(i, now);
        int by = a->by == ME || S.mode != TAC ? 0 : TEAM(a->by);
        Color tint = S.mode == TAC && by != tac.atk ? (Color){75, 127, 155, 255} : (Color){180, 129, 50, 255}; // the two sides' colors, a touch of them
        float age = now - a->t;
        for (int k = 0; k < smk[i].n; k++) {
            int c = smk[i].q[k], wall = smk[i].at[c] == 3;
            float h = h01(c + 7919u * i), u = h01(c * 31u + 5);
            if (h > (wall ? 0.32f : 0.2f)) continue;
            Vector3 p = smoke_at(a, c), o = {sinf(age * 0.35f + u * 40) * 0.12f, sinf(age * 0.5f + u * 70) * 0.08f, cosf(age * 0.3f + u * 50) * 0.12f};
            float den = smoke_den(i, p, now), d = Vector3DotProduct(Vector3Subtract(p, eye), camF), hy = (p.y - a->p.y) / 4;
            if (den < 0.03f || d < 0.2f) continue;
            Color s = ColorLerp(ColorLerp((Color){250, 250, 250, 255}, sky, 0.12f), tint, 0.09f);
            l[n++] = (Lump){Vector3Add(p, o), (wall ? 0.62f : 0.95f + 0.3f * u) * (0.6f + 0.4f * den), den * Clamp(d / 1.2f, 0, 1), d, ColorBrightness(s, -0.30f * (1 - Clamp(hy, 0, 1)) - 0.08f * u)};
        }
    }
    if (!n) return;
    qsort(l, n, sizeof *l, lump_far);
    sprites(1, 0);
    for (int i = 0; i < n; i++) {
        float an = (h01((unsigned)(l[i].r * 1e5f)) - 0.5f) * 0.9f; // each a little turned, the light stays above
        Vector3 x = Vector3Add(Vector3Scale(camR, cosf(an) * l[i].r), Vector3Scale(camU, sinf(an) * l[i].r)), y = Vector3Add(Vector3Scale(camU, cosf(an) * l[i].r), Vector3Scale(camR, -sinf(an) * l[i].r));
        sprite(puffT, l[i].p, x, y, Fade(l[i].c, l[i].a));
    }
    sprites(0, 0);
}
static void draw_fire(const Area *a, float now) { // tongues over every flame, each rises, thins out and starts over
    if (!puffT.id) puff_make();
    sprites(1, 1);
    for (int j = 0; j < a->nf; j++) if (fire_lit(a, j, now)) sprite(glowT, (Vector3){a->f[j].x, a->f[j].y + 0.03f, a->f[j].z}, (Vector3){1, 0, 0}, (Vector3){0, 0, 1}, Fade((Color){255, 96, 20, 255}, 0.34f + 0.06f * sinf(now * 17 + j))); // light on the ground
    sprites(0, 1), sprites(1, 0);
    for (int j = 0; j < a->nf; j++) {
        if (!fire_lit(a, j, now)) continue;
        float g = Clamp((now - a->t - (a->type == 3 ? 1.83f : 0.18f) * j / 16) / 0.35f, 0.25f, 1);
        for (int k = 0; k < 6; k++) {
            float fr = h01(j * 16 + k), an = k * 2.4f + j, rr = 0.50f * sqrtf(k / 6.0f), t = now * (1.5f + 0.9f * fr) + fr * 9, u = t - floorf(t), h = (0.34f + 0.42f * u) * (0.7f + 0.6f * fr) * g, w = (0.44f + 0.16f * fr) * g * (((int)floorf(t) + k) % 2 ? 1 : -1);
            Vector3 q = {a->f[j].x + cosf(an) * rr, a->f[j].y + h - 0.03f, a->f[j].z + sinf(an) * rr};
            sprite(flameT, q, Vector3Scale(camR, w), (Vector3){0.10f * sinf(t * 3), h, 0.10f * cosf(t * 2.3f)}, Fade(WHITE, 0.9f * sstep(0, 0.2f, u) * (1 - sstep(0.55f, 1, u))));
        }
    }
    sprites(0, 0);
}
static void flame(Vector3 p, Vector3 x, float h, float now) { // a small one: a burning rag, a lighter. x: across the screen, in the frame it is drawn in
    if (!puffT.id) puff_make();
    sprites(1, 1), sprite(glowT, (Vector3){p.x, p.y + h * 0.4f, p.z}, Vector3Scale(x, h), (Vector3){0, h, 0}, (Color){255, 120, 30, 70});
    sprites(0, 1), sprites(1, 0);
    for (int i = 0; i < 4; i++) {
        float t = now * 2.6f + i * 0.25f, u = t - floorf(t), w = h * (0.42f - 0.2f * u) * (i % 2 ? 1 : -1);
        sprite(flameT, Vector3Add(p, Vector3Add(Vector3Scale(x, 0.16f * h * u * sinf(now * 9 + i * 2)), (Vector3){0, h * (0.2f + 0.6f * u), 0})), Vector3Scale(x, w), (Vector3){0, h * 0.5f, 0}, Fade(WHITE, 0.95f * sinf(u * PI)));
    }
    sprites(0, 0);
}
static void draw_nade(int i, float now) { // in flight: without pin and lever, turning as fast as it goes, on its side once it lies. As large against people as in CS2
    static float at[NNADE], turn[NNADE], last;
    static const float SIZE[5] = {1.4f, 1.6f, 1.7f, 1, 1.6f};
    const Nade *n = &nades[i];
    float v = Vector3Length(n->v), k = EYE / 1.7f / 1.15f * SIZE[n->type], yw = atan2f(n->v.x, -n->v.z) * RAD2DEG;
    if (at[i] != n->t) at[i] = n->t, turn[i] = 0;
    float dt = Clamp(now - last, 0, 0.1f), lie = roundf((turn[i] - 90) / 180) * 180 + 90;
    if (n->hits && v < 1.5f) turn[i] += (lie - turn[i]) * (1 - expf(-dt * 14)); else turn[i] += dt * fminf(600, 45 * v);
    if (i == NNADE - 1) last = now;
    Vector3 p = Vector3Subtract(n->p, Vector3Scale(n->v, n->age - now + n->t)); // between two steps
    static float face[NNADE];
    if (v > 0.5f) face[i] = yw;
    rlPushMatrix(), rlTranslatef(p.x, p.y, p.z), rlRotatef(-face[i], 0, 1, 0), rlRotatef(-turn[i], 1, 0, 0), rlRotatef(20, 0, 0, 1), rlScalef(k, k, k), draw_wp(WP_HE + n->type, 1, 0);
    Vector3 rag = Vector3Transform((Vector3){-.02f, .13f, 0}, rlGetMatrixTransform());
    rlPopMatrix();
    if (n->type == 3) flame(rag, camR, 0.2f, now);
}
