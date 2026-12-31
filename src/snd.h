// ---------- sound: every effect is mixed here, on top of the music raylib plays ----------
// Where it comes from (level, delay and shade between the two ears), how far away, walls in between, the echo of the place you stand in, a limiter at the end.
#include "fx.h"
typedef struct { float *d; int n; } Snd; // stereo samples at RATE
typedef struct { Snd s; Vector3 p; double at, step; float vol, ref, wet, g[2], lag[2], lp[2], tg[2], tlag[2], tlp[2], z[2][2]; int in3d, on; } Voice; // t*: where g, lag and lp are heading
#define NV 64
static Voice vox[NV];
static int RATE = 48000;
static Vector3 earP;
static float earY;
static int sndMap; // you are on a map: real walls to echo from
static struct { float d[8], td[8], g[8][2], tg[8][2], late, tlate, rt, wind, twind, deaf, tdeaf, dist[8], roof; } room = {.roof = 1};
static float ear_k(float hz) { return 1 - expf(-2 * PI * fminf(hz, RATE * 0.45f) / RATE); } // one-pole low-pass coefficient

// ----- the audio thread -----
static float snd_read(const Snd *s, double at, int e, int mono) {
    int i = (int)at;
    if (at < 0 || i >= s->n - 1) return 0;
    float u = (float)(at - i), *a = s->d + 2 * i;
    return mono ? ((a[0] + a[1]) * (1 - u) + (a[2] + a[3]) * u) * 0.5f : a[e] * (1 - u) + a[2 + e] * u;
}
static void snd_block(float *out, int n) {
    static float dl[1 << 16], comb[8][7200], ap[4][2600], cz[8], dull, mz[2][2], env, wz[4], ph; // echo line, late echo, muffling, limiter, wind
    static unsigned w, rnd = 1;
    float sum[1024] = {0}, wet[512] = {0};
    const float gl = 1 - expf(-1.0f / (0.004f * RATE)), slow = 1 - expf(-1.0f / (0.05f * RATE)), rel = expf(-1.0f / (0.09f * RATE)), sc = fminf(RATE / 44100.0f, 4.36f); // the buffers fit 192 kHz
    for (Voice *v = vox; v < vox + NV; v++) {
        if (!__atomic_load_n(&v->on, __ATOMIC_ACQUIRE)) continue;
        for (int i = 0; i < n; i++, v->at += v->step) {
            if (v->at >= v->s.n + 64) { __atomic_store_n(&v->on, 0, __ATOMIC_RELEASE); break; }
            for (int e = 0; e < 2; e++) {
                v->g[e] += (v->tg[e] - v->g[e]) * gl, v->lag[e] += (v->tlag[e] - v->lag[e]) * gl, v->lp[e] += (v->tlp[e] - v->lp[e]) * gl;
                float *z = v->z[e], x = snd_read(&v->s, v->at - v->lag[e] * v->step, e, v->in3d);
                z[0] += (x - z[0]) * v->lp[e], z[1] += (z[0] - z[1]) * v->lp[e];
                sum[2 * i + e] += z[1] * v->g[e], wet[i] += z[1] * v->g[e] * v->wet;
            }
        }
    }
    static const int CL[4] = {1557, 1617, 1491, 1422}, AL[2] = {556, 341};
    float fb = powf(0.001f, 1520 / 44100.0f / fmaxf(room.rt, 0.1f));
    for (int i = 0; i < n; i++, w++) {
        dl[w & 65535] = wet[i];
        float in = 0, o[2];
        for (int k = 0; k < 8; k++) { // straight back from the walls around you, each from its side
            float x = dl[(w - (unsigned)room.d[k]) & 65535];
            for (int e = 0; e < 2; e++) room.g[k][e] += (room.tg[k][e] - room.g[k][e]) * slow, sum[2 * i + e] += x * room.g[k][e];
            in += x * (room.g[k][0] + room.g[k][1]) * 0.5f;
        }
        dull += (in * 0.6f + wet[i] * 0.5f - dull) * 0.45f, room.late += (room.tlate - room.late) * slow;
        for (int e = 0; e < 2; e++) { // and the long tail of closed rooms
            o[e] = 0;
            for (int c = 0; c < 4; c++) {
                float *b = &comb[e * 4 + c][w % (int)((CL[c] + 23 * e) * sc)], y = *b;
                cz[e * 4 + c] += (y - cz[e * 4 + c]) * 0.55f, *b = dull + cz[e * 4 + c] * fb, o[e] += y;
            }
            for (int c = 0; c < 2; c++) { float *b = &ap[e * 2 + c][w % (int)((AL[c] + 23 * e) * sc)], y = *b; *b = o[e] + y * 0.5f, o[e] = y - o[e] * 0.5f; }
            sum[2 * i + e] += o[e] * room.late * 0.25f;
        }
        // wind over the open maps, muffled ears and a ring after a flash
        room.wind += (room.twind - room.wind) * slow * 0.05f, room.deaf += (room.tdeaf - room.deaf) * slow, ph += 1.0f / RATE;
        if (ph > 1000) ph -= 1000;
        float mk = room.deaf > 0.01f ? ear_k(18000 * powf(0.022f, room.deaf)) : 1;
        for (int e = 0; e < 2; e++) {
            rnd = rnd * 1664525u + 1013904223u;
            float a = 0.5f + 0.5f * sinf(ph * 0.61f + e) * sinf(ph * 0.23f + 2 * e), x = sum[2 * i + e];
            wz[e] += ((int)rnd / 2147483648.0f - wz[e]) * (0.012f + 0.03f * a), wz[2 + e] += (wz[e] - wz[2 + e]) * 0.05f;
            x += wz[2 + e] * room.wind * (0.4f + a);
            mz[e][0] += (x - mz[e][0]) * mk, mz[e][1] += (mz[e][0] - mz[e][1]) * mk;
            sum[2 * i + e] = mz[e][1] + sinf(ph * 2 * PI * 3150) * room.deaf * 0.012f + out[2 * i + e];
        }
        env = fmaxf(env * rel, fmaxf(fabsf(sum[2 * i]), fabsf(sum[2 * i + 1])));
        for (int e = 0; e < 2; e++) out[2 * i + e] = sum[2 * i + e] * (env > 0.92f ? 0.92f / env : 1);
    }
}
static void snd_mix(void *buf, unsigned int frames) { for (float *o = buf; frames; ) { int n = frames < 512 ? (int)frames : 512; snd_block(o, n), o += 2 * n, frames -= n; } }

// ----- the game's side -----
static void ear_set(Voice *v, int walls) { // from where the sound is to what each ear gets
    Vector3 d = Vector3Subtract(v->p, earP), f = forward_dir(earY, 0);
    float l = Vector3Length(d) + 0.01f, side = (d.x * -f.z + d.z * f.x) / l, front = (d.x * f.x + d.z * f.z) / l, g = v->vol * v->ref / (v->ref + l), near = Clamp(l / 0.6f, 0, 1); // side: 1 right, -1 left
    if (walls && sndMap && l > 0.5f) v->on = clear_line(earP, Vector3Add(v->p, Vector3Scale(d, -0.3f / l))) ? 1 : 2; // on: 2 there is a wall between
    float air = 19000 / (1 + l * 0.035f) * (front < 0 ? 1 + 0.35f * front : 1);
    if (v->on == 2) g *= 0.6f, air = fminf(air, 1400);
    side *= near;
    for (int e = 0; e < 2; e++) {
        float s = e ? side : -side; // towards this ear
        v->tg[e] = g * sqrtf(0.5f + 0.42f * s) * 1.2f, v->tlag[e] = s < 0 ? -s * 0.00065f * RATE : 0, v->tlp[e] = ear_k(air * (s < 0 ? 1 + 0.65f * s : 1));
    }
}
static void snd_put(Snd s, const Vector3 *p, float vol, float pitch, float ref, float wet) { // p: NULL = in your head. ref: distance in m where it is half as loud
    if (!s.n || vol < 0.004f) return;
    for (Voice *v = vox; v < vox + NV; v++) {
        if (__atomic_load_n(&v->on, __ATOMIC_ACQUIRE)) continue;
        Voice t = {.s = s, .step = pitch, .vol = vol, .ref = ref, .wet = wet, .in3d = p != NULL, .on = 1};
        if (p) t.p = *p, ear_set(&t, 1);
        else t.tg[0] = t.tg[1] = vol, t.tlp[0] = t.tlp[1] = 1;
        memcpy(t.g, t.tg, sizeof t.g), memcpy(t.lag, t.tlag, sizeof t.lag), memcpy(t.lp, t.tlp, sizeof t.lp);
        int on = t.on;
        t.on = 0, *v = t, __atomic_store_n(&v->on, on, __ATOMIC_RELEASE); // now the audio thread may have it
        return;
    } // shortcut: 64 sounds at once, the 65th is not heard. Drop the quietest instead if that ever shows
}
static void play(Snd s) { snd_put(s, NULL, 1, 1, 0, 0); }
static void play_me(Snd s, float vol, float pitch) { snd_put(s, NULL, vol, pitch * (0.98f + frand() * 0.04f), 0, 0.7f); } // your own gun, steps, reload: they echo
static void play_at(Snd s, Vector3 p) { snd_put(s, &p, 1, 0.95f + frand() * 0.1f, 8, 0.7f); }
static void snd_tick(Vector3 eye, float yw, int map, float deaf) { // each frame: your ears moved
    static int k;
    earP = eye, earY = yw, sndMap = map, room.tdeaf = deaf, k++;
    for (int i = 0; i < NV; i++) if (__atomic_load_n(&vox[i].on, __ATOMIC_ACQUIRE) && vox[i].in3d) {
        Voice *v = &vox[i], t = *v;
        ear_set(&t, k % 8 == i % 8);
        memcpy(v->tg, t.tg, sizeof t.tg), memcpy(v->tlag, t.tlag, sizeof t.tlag), memcpy(v->tlp, t.tlp, sizeof t.tlp);
        int was = 3 - t.on;
        __atomic_compare_exchange_n(&v->on, &was, t.on, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED); // not if it ended meanwhile
    }
    int i = k % 9; // the place around you, one ray a frame
    if (i == 8) room.roof = Lerp(room.roof, map ? map_hit((Ray){eye, {0.05f, 0.998f, 0.03f}}) < 14 : 1, 0.25f);
    else room.dist[i] = map ? map_hit((Ray){eye, forward_dir(i * 45 + 11, 0)}) : 7 + (i & 3) * 1.7f;
    float av = 0;
    int nh = 0;
    for (int j = 0; j < 8; j++) {
        float d = room.dist[j], s = sinf((j * 45 + 11 - yw) * DEG2RAD), g = d > 0.2f && d < 70 ? 0.42f / (1 + d * 0.11f) : 0, at = Clamp(2 * d / 343 * RATE, 0.004f * RATE, 60000);
        if (d < 70) av += d, nh++;
        room.td[j] = at;
        int move = fabsf(at - room.d[j]) > 40; // the wall is at another distance: fade out, move, fade in
        if (move && room.g[j][0] + room.g[j][1] < 0.004f) room.d[j] = at, move = 0;
        for (int e = 0; e < 2; e++) room.tg[j][e] = move ? 0 : g * (0.5f + (e ? 0.4f : -0.4f) * s);
    }
    av = nh ? av / nh : 40;
    room.rt = 0.3f + Clamp(av, 1, 26) * 0.075f * room.roof, room.tlate = 0.05f + (map ? 0.2f : 0.1f) * room.roof, room.twind = map ? 0.10f * (1 - 0.8f * room.roof) : 0;
}

// ----- loading -----
static Snd snd_of(Wave w, float db) { // takes the wave
    if (!w.frameCount) return (Snd){0};
    WaveFormat(&w, RATE, 32, 2);
    float *d = w.data, g = powf(10, db / 20);
    for (unsigned i = 0; i < w.frameCount * 2; i++) d[i] = g > 1 ? tanhf(d[i] * g) : d[i] * g; // boosts soft-clip
    return (Snd){d, (int)w.frameCount};
}
static Snd ogg_snd(const unsigned char *b, const unsigned char *e, float db) { return snd_of(LoadWaveFromMemory(".ogg", b, (int)(e - b)), db); }
static Snd snd_cut(Snd s, double a, double n) { // a part of a longer one, in samples
    int i = (int)Clamp(a, 0, s.n), k = (int)Clamp(n, 0, s.n - i);
    return (Snd){s.d + 2 * i, k};
}
enum { GS_AK, GS_M4, GS_VANDAL, GS_STAG, GS_PISTOL, GS_SHERIFF, GS_DEAGLE, GS_AWP, GS_HERON, GS_KESTREL, GS_BREAKER, GS_PUMP, GS_SMG, GS_HUSH, GS_MOTH, GS_FINCH, GS_HORNET, GS_ROOK, GS_STUB, GS_GNAT, GS_MASTIFF, GS_BASTION, GS_RAM, GS_TUSK, GS_GAVEL, GS_LYNX, NGS };
static Snd gunN[NGS][3], gunF[NGS], fxS[NFX], hitS[3], sWhoosh, sWhoosh2, sStab, sShing, sKnHit, sBolt, sRl[2][3], sStep[6], sImp[3], sNade[4]; // guns near (3 takes) and far; knife; reload by [rifle][magazine out, in, bolt]; sImp: a bullet on stone, wood, body; sNade: pin, bounce, burst into flame, smoke
static Snd make_snd(float secs, int kind) { // the three hit sounds of the settings
    int n = (int)(44100 * secs);
    float *d = MemAlloc(n * sizeof(float));
    for (int i = 0; i < n; i++) {
        float t = i / 44100.0f;
        d[i] = kind == 0 ? sinf(2 * PI * (1150 * t - 200 * t * t / secs)) * expf(-t * 55) * 0.22f + (frand() * 2 - 1) * expf(-t * 500) * 0.15f                    // a short soft tock, felt more than heard
             : kind == 1 ? sinf(2 * PI * 1320 * t) * expf(-t * 11) * 0.18f + sinf(2 * PI * 3300 * t) * expf(-t * 30) * 0.05f                                     // a mellow bell
                         : (frand() * 2 - 1) * expf(-t * 400) * 0.6f + sinf(2 * PI * 3000 * t) * expf(-t * 150) * 0.3f;                                          // a click
    }
    return snd_of((Wave){(unsigned)n, 44100, 32, 1, d}, 0);
}
static void snd_load(void) {
#define G(n) {sf_g##n, sf_g##n##_end}
    const unsigned char *g[NGS][2] = {G(ak), G(m4), G(vandal), G(stag), G(pistol), G(sheriff), G(deagle), G(awp), G(heron), G(kestrel), G(breaker), G(pump), G(smg), G(hush), G(moth), G(finch), G(hornet), G(rook), G(stub), G(gnat), G(mastiff), G(bastion), G(ram), G(tusk), G(gavel), G(lynx)};
#undef G
    short z[64] = {0};
    Sound t = LoadSoundFromWave((Wave){64, 44100, 16, 1, z});
    if (IsSoundValid(t)) RATE = (int)t.stream.sampleRate, UnloadSound(t); // raylib stores sounds at the speed of the sound card
    for (int i = 0; i < NGS; i++) {
        Snd s = ogg_snd(g[i][0], g[i][1], 0);
        for (int k = 0; k < 4; k++) *(k < 3 ? &gunN[i][k] : &gunF[i]) = snd_cut(s, k * (s.n / 4), s.n / 4);
    }
    Snd f = ogg_snd(sf_nade, sf_nade_end, 0);
    for (int i = 0; i < 4; i++) sNade[i] = snd_cut(f, i * (f.n / 4), f.n / 4);
    f = ogg_snd(sf_fx, sf_fx_end, 0);
    for (int i = 0; i < NFX; i++) fxS[i] = snd_cut(f, FXT[i][0] * (RATE / 44100.0), FXT[i][1] * (RATE / 44100.0));
    for (int i = 0; i < 3; i++) hitS[i] = make_snd((float[]){0.25f, 0.4f, 0.06f}[i], i);
    sWhoosh = ogg_snd(sf_slash1, sf_slash1_end, -14), sWhoosh2 = ogg_snd(sf_slash2, sf_slash2_end, -14), sStab = ogg_snd(sf_stab, sf_stab_end, -8), sKnHit = ogg_snd(sf_hit, sf_hit_end, -6), sShing = ogg_snd(sf_draw, sf_draw_end, -12), sBolt = ogg_snd(sf_bolt, sf_bolt_end, -14);
    const unsigned char *st[6][2] = {{sf_step0, sf_step0_end}, {sf_step1, sf_step1_end}, {sf_step2, sf_step2_end}, {sf_step3, sf_step3_end}, {sf_step4, sf_step4_end}, {sf_step5, sf_step5_end}};
    for (int i = 0; i < 6; i++) sStep[i] = ogg_snd(st[i][0], st[i][1], -11);
    sImp[0] = ogg_snd(sf_impstone, sf_impstone_end, -10), sImp[1] = ogg_snd(sf_impwood, sf_impwood_end, -8), sImp[2] = ogg_snd(sf_impbody, sf_impbody_end, -4);
    for (int a = 0; a < 2; a++) { // reload recordings, cut into magazine out, magazine in, bolt: each plays when the hand does it
        static const float CUT[2][3][2] = {{{0, 0.3f}, {0.62f, 1.08f}, {1.08f, 1.5f}}, {{0, 0.3f}, {0.72f, 0.92f}, {0.92f, 1.3f}}};
        Snd s = a ? ogg_snd(sf_akreload, sf_akreload_end, -5) : ogg_snd(sf_reload, sf_reload_end, -8);
        for (int k = 0; k < 3; k++) sRl[a][k] = snd_cut(s, CUT[a][k][0] * RATE, (CUT[a][k][1] - CUT[a][k][0]) * RATE);
    }
    AttachAudioMixedProcessor(snd_mix);
}

// ----- what the game plays -----
static int gun_snd(int mi) { // the sound of a weapon model
    return (int[]){[WP_PISTOL] = S.pistolModel & 1 || VAL ? GS_PISTOL : GS_MOTH, [WP_AK] = GS_AK, [WP_M4] = GS_M4, [WP_AWP] = GS_AWP, [WP_VANDAL] = GS_VANDAL, [WP_HUSH] = GS_HUSH, [WP_MOTH] = GS_MOTH, [WP_HERON] = GS_HERON, [WP_PUMP] = VAL ? GS_BREAKER : GS_PUMP,
        [WP_SHERIFF] = GS_SHERIFF, [WP_WASP] = GS_SMG, [WP_KESTREL] = GS_KESTREL, [WP_STAG] = GS_STAG, [WP_DEAGLE] = GS_DEAGLE, [WP_FINCH] = GS_FINCH, [WP_HORNET] = GS_HORNET, [WP_ROOK] = GS_ROOK, [WP_STUB] = GS_STUB, [WP_GNAT] = GS_GNAT, [WP_MASTIFF] = GS_MASTIFF, [WP_BASTION] = GS_BASTION, [WP_RAM] = GS_RAM, [WP_TUSK] = GS_TUSK, [WP_GAVEL] = GS_GAVEL, [WP_LYNX] = GS_LYNX, [WP_KNIFE] = 0}[mi < WP_KNIFE ? mi : WP_KNIFE];
}
static Snd sndC[4]; // your own files: shot, kill, reload, step
static const char *sndName[4];
static Snd step_snd(void) { return S.ownStep && sndC[3].n ? sndC[3] : sStep[GetRandomValue(0, 5)]; }
static void step_sound(void) { // your own
    play_me(step_snd(), 0.8f, 0.92f + frand() * 0.16f);
    if (jumpH < 0.01f && pos.y > 0.3f && MD->v == NULL) play_me(sImp[1], 0.22f, 0.72f); // up on a crate
}
static void land_sound(float hard) { play_me(fxS[FX_LAND], 0.4f + 0.6f * hard, 1.1f - 0.2f * hard); }
static void step_at(Vector3 p) { // somebody else walks
    snd_put(step_snd(), &p, 1, 0.9f + frand() * 0.2f, 7, 0.5f);
}
static void shot_at(int mi, Vector3 p) { // somebody else's gun: up close the shot, from far mostly its echo off the houses
    int k = gun_snd(mi);
    float t = Clamp((Vector3Distance(p, earP) - 8) / 26, 0, 1), pt = 0.97f + frand() * 0.06f;
    snd_put(gunN[k][GetRandomValue(0, 2)], &p, 0.85f - 0.6f * t, pt, 13, 0.7f), snd_put(gunF[k], &p, 1.3f * t, pt, 34, 0.2f);
}
static void whizz(Vector3 a, Vector3 b) { // a bullet passed your head
    Vector3 d = Vector3Subtract(b, a);
    float l = Vector3Length(d) + 0.01f, t = Vector3DotProduct(Vector3Subtract(earP, a), d) / (l * l);
    if (t * l < 4 || t > 1.2f) return;
    Vector3 q = Vector3Add(a, Vector3Scale(d, t));
    float r = Vector3Distance(q, earP);
    if (r > 0.25f && r < 3) snd_put(fxS[FX_WHIZ1 + GetRandomValue(0, 2)], &q, 1.4f - r * 0.35f, 0.9f + frand() * 0.2f, 3, 0.2f);
}
static int snd_test(void) { // into a buffer instead of the sound card
    static float o[2 * 4800], sine[2 * 4800];
    int ok = 1, r0 = RATE, m0 = sndMap;
    float pk = 0, e[2] = {0}, hi = 0;
    for (int i = 0; i < 4800; i++) sine[2 * i] = sine[2 * i + 1] = sinf(i * 0.4f) * 0.9f; // 3 kHz
    RATE = 48000, sndMap = 0, earP = (Vector3){0}, earY = 0, memset(vox, 0, sizeof vox);
    Snd s = {sine, 4800};
    Vector3 right = {6, 0, 0};
    snd_put(s, &right, 1, 1, 8, 0), snd_mix(o, 4800);
    int first[2] = {-1, -1};
    for (int i = 0; i < 9600; i++) { e[i & 1] += o[i] * o[i]; if (first[i & 1] < 0 && fabsf(o[i]) > 1e-3f) first[i & 1] = i / 2; }
    ok &= e[1] > 3 * e[0] && e[0] > 0 && first[0] > first[1] + 15; // from the right: louder there, and there first
    memset(vox, 0, sizeof vox), memset(o, 0, sizeof o), snd_put(s, &right, 1, 1, 8, 0);
    vox[0].on = 2, ear_set(&vox[0], 0), snd_mix(o, 4800);
    for (int i = 1; i < 9600; i += 2) hi += o[i] * o[i];
    ok &= hi < 0.3f * e[1]; // behind a wall: dull and quiet
    memset(vox, 0, sizeof vox), memset(o, 0, sizeof o);
    for (int i = 0; i < 80; i++) play(s); // more than there are voices
    snd_mix(o, 4800);
    for (int i = 0; i < 9600; i++) pk = fmaxf(pk, fabsf(o[i])), ok &= o[i] == o[i];
    ok &= pk < 0.93f && pk > 0.5f; // the limiter holds
    RATE = 384000, snd_mix(o, 4800), RATE = 48000; // a fast sound card stays inside the echo buffers (see it with -fsanitize=address)
    memset(o, 0, sizeof o), snd_mix(o, 4800), ok &= !vox[0].on && !vox[63].on; // played to their end
    memset(vox, 0, sizeof vox), memset(&room, 0, sizeof room), room.roof = 1, RATE = r0, sndMap = m0;
    if (!ok) printf("sound: %.3f %.3f first %d %d wall %.3f peak %.2f\n", e[0], e[1], first[0], first[1], hi, pk);
    return ok;
}
