// The feel of the two games: weapon numbers, recoil, spread, recovery. Included by main.c after the movement presets.
// CS2: weapons.vdata and the console variables of the 17 December 2026 build. The recoil and accuracy steps are the ones CS:GO shipped with, which CS2 still follows.
// Valorant: the curves in the weapon files (patch 13.x) and Riot's patch notes. README, "Where the numbers come from", has the links.
typedef struct {
    float cyc, speed, deploy, spread, crouch[2], stand[2], jump, jumpI, land[2], fire, move; // seconds, units a second; the rest as tangents. [1]: scoped
    float recC, recS, recCF, recSF; int r0, r1; // time to lose 90 % of the spread, crouched / standing, for the first shots and (F) from shot r1 on
    float ang, mag[2], magV[2]; int seed, full;
} CsGun;
static const CsGun CSG[5] = {
    {0.1f, 215, 1, 0.0006f, {0.00481f, 0.00481f}, {0.00641f, 0.00641f}, 0.14076f, 0.10094f, {0.000242f, 0.000242f}, 0.0078f, 0.17506f, 0.305257f, 0.368f, 0.419728f, 0.506f, 2, 5, 70, {30, 30}, {0, 0}, 223, 1}, // AK-47
    {0.09f, 225, 1.133333f, 0.0006f, {0.0041f, 0.0041f}, {0.0049f, 0.0049f}, 0.09727f, 0.09441f, {0.000192f, 0.000192f}, 0.007f, 0.13788f, 0.2421f, 0.338941f, 0.332888f, 0.466044f, 2, 5, 70, {23, 23}, {0, 0}, 38965, 1}, // M4A4
    {0.17f, 240, 1, 0.0015f, {0.00368f, 0.00368f}, {0.0049f, 0.0049f}, 0.09448f, 0.0966f, {0.000198f, 0.000198f}, 0.052f, 0.01387f, 0.291277f, 0.349532f, 0.291277f, 0.349532f, 3, 10, 0, {23, 23}, {0, 0}, 5426, 0}, // USP-S
    {1.455f, 200, 1.266667f, 0.0002f, {0.0606f, 0.0015f}, {0.0808f, 0.002f}, 0.13383f, 0.17286f, {0.000307f, 0.0001f}, 0.05385f, 0.17648f, 0.24671f, 0.34539f, 0.24671f, 0.34539f, 2, 5, 20, {78, 25}, {15, 2}, 4100, 0}, // AWP
    {0.225f, 230, 1, 0.002f, {0.00218f, 0.00218f}, {0.0042f, 0.0042f}, 0.3f, 0.1f, {0.0003f, 0.0003f}, 0.0722f, 0.0481f, 0.449927f, 0.8112f, 0.449927f, 0.8112f, 3, 10, 60, {48.2f, 48.2f}, {18, 18}, 1291, 0}, // Desert Eagle. shortcut: jumping, landing and the seed are not from the files
};
typedef struct {
    float rate, deploy, rec, eff, still, crouch, walk, run, air; // shots a second, recovery time, tap efficiency; still: exact below this part of the run speed; the rest degrees added while moving
    int prot; // shots before the sideways kick may change sides
    float spr[4][2], pit[14][2], yaw[11][2]; // shots in a row, degrees
    float jolt, back; // degrees the view jumps with the shot, seconds until it is back
    int mag; float reload, pace[2], zoom[2], dmg[3][3], far[2]; // pace: share of the knife's speed, plain and scoped; dmg: head, body, leg up to far[0] metres, up to far[1], beyond. 0: the same at any range
    float ads, adsS, up; int burst, pen, pel, semi; float wide; // ads: shots a second down the sights (0: 90 %), adsS: what aiming takes off the spread, up: how fast the kick builds, degrees a second (0: 12). burst: shots a click down the sights. pen: through walls, 0 low, 1 medium, 2 high. pel: pellets, wide: how far they open, over the Bucky's. semi: a shot a click
} ValGun;
// jolt and back are measured frame by frame in 60 fps recordings of the game; Operator and Marshal in Riot's own clips, nine shots. shortcut: Guardian, Spectre, Sheriff and Bucky were not in them, those numbers are a guess
static const ValGun VG[20] = {
    {9.75f, 1, 0.375f, 6, 0.28f, 0.8f, 3, 6, 13, 6, {{0, 0.25f}, {1, 0.3f}, {2, 0.35f}, {5, 1}}, // Vandal
        {{0, 0}, {1, 0.4f}, {2, 0.9f}, {7, 7.6f}, {8.77f, 7.455f}, {10.49f, 8.084f}, {12.8f, 7.535f}, {14.87f, 8.163f}, {17.61f, 7.773f}, {19.82f, 8.362f}, {22.2f, 7.931f}},
        {{0, 0}, {3, 0.15f}, {12.35f, 2}, {14.95f, 1.938f}, {17.17f, 2.081f}, {19.31f, 1.938f}, {21.81f, 2.119f}, {24.05f, 1.92f}}, 0.74f, 0.088f, 25, 2.5f, {0.8f, 0.76f}, {1.25f}, {{160, 40, 34}}, .adsS = 0.13f, .pen = 1},
    {11, 1, 0.35f, 4, 0.28f, 0.8f, 3, 6, 13, 8, {{0, 0.2f}, {1, 0.28f}, {2, 0.36f}, {4, 0.9f}}, // Phantom, here the Hush. Its last two sideways keys are left out: they repeat the wobble
        {{0, 0}, {1, 0.3f}, {2, 0.7f}, {7, 6.4f}, {9.08f, 6.767f}, {12.3f, 6.474f}, {15.28f, 6.963f}, {18.2f, 6.673f}, {21.13f, 7.124f}, {24.75f, 6.705f}, {27.91f, 7.092f}},
        {{0, 0}, {3.16f, 0.092f}, {13, 1.8f}, {15.56f, 1.737f}, {18.19f, 1.835f}, {20.34f, 1.703f}, {22.01f, 1.805f}, {24.02f, 1.699f}}, 0.71f, 0.088f, 30, 2.5f, {0.8f, 0.76f}, {1.25f}, {{156, 39, 33}, {140, 35, 30}}, {20}, .adsS = 0.13f, .pen = 1},
    {6.75f, 0.75f, 0.3f, 4, 0.28f, 0.5f, 1.1f, 2.3f, 7, 99, {{0, 0.3f}, {1, 0.65f}, {3, 1.65f}}, {{0, 0}, {5, 2}}, {{0, 0}}, 1.16f, 0.147f, 13, 1.5f, {0.85f}, {0}, {{105, 30, 26}, {88, 25, 21}}, {30}, .pen = 1, .semi = 1}, // Ghost
    {0.6f, 1.5f, 0.375f, 1, 0.15f, 7.5f, 10, 15, 15, 99, {{0, 5}, {0.35f, 5.25f}}, {{0, 0}}, {{0, 0}}, 3.8f, 0.3f, 5, 3.7f, {0.76f, 0.72f}, {2.5f, 5}, {{255, 150, 120}}, .pen = 2, .semi = 1}, // Operator
    {5.25f, 1, 0.3f, 10, 0.28f, 0.8f, 3, 6, 13.5f, 99, {{0, 0.1f}, {1, 0.3f}, {2, 1.1f}, {3, 1.6f}}, {{0, 0}, {1, 0.25f}, {2, 1}, {6, 5}}, {{0, 0}, {2, -0.1f}, {7, -1.25f}}, 1.05f, 0.15f, 12, 2.5f, {0.8f, 0.76f}, {1.5f}, {{195, 65, 49}}, .ads = 5.25f, .adsS = 0.13f, .pen = 2, .semi = 1}, // Guardian, here the Stag
    {13.333f, 0.75f, 0.45f, 3, 0.28f, 0.15f, 1, 2.5f, 10, 8, {{0, 0.4f}, {2, 0.85f}, {5, 1.05f}, {7, 1.4f}}, {{0, 0}, {1, 0.15f}, {2, 0.5f}, {9, 5}, {11, 5.4f}}, {{0, 0}, {6, 0.01f}, {13, 1.25f}}, 0.5f, 0.07f, 30, 2.25f, {0.85f, 0.76f}, {1.15f}, {{78, 26, 22}, {66, 22, 19}, {60, 20, 17}}, {15, 30}, .adsS = 0.21f}, // Spectre, here the Wasp
    {4, 1, 0.5f, 2, 0.28f, 0.5f, 1.2f, 3, 7, 99, {{0, 0.25f}, {1, 1.1f}, {2, 2.75f}}, {{0, 0}, {1, 1}, {2, 2}}, {{0, 0}}, 2, 0.2f, 6, 2.25f, {0.8f}, {0}, {{160, 55, 47}, {145, 50, 43}}, {30}, .pen = 2, .semi = 1}, // Sheriff
    {1.5f, 1.25f, 0.375f, 1, 0.15f, 7.5f, 10, 15, 20, 99, {{0, 1}, {0.05f, 1.25f}}, {{0, 0}}, {{0, 0}}, 2.95f, 0.4f, 5, 2.5f, {0.8f, 0.9f}, {3.5f}, {{202, 101, 86}}, .pen = 1, .semi = 1}, // Marshal, here the Kestrel
    {1.1f, 1, 0.4f, 1, 0.28f, 0.5f, 1, 2, 4, 99, {{0, 0}}, {{0, 0}}, {{0, 0}}, 2.2f, 0.25f, 5, 2.5f, {0.75f}, {0}, {{34, 17, 14}, {26, 13, 11}, {18, 9, 8}}, {8, 12}, .pel = 15, .semi = 1, .wide = 1}, // Bucky, here the Breaker: fifteen pellets, damage for each
    // shortcut: jolt, back and prot of the guns below are taken from their nearest relative above, they are not published and were not in the recordings
    {6.75f, 0.75f, 0.3f, 4, 0.28f, 0.5f, 1.1f, 2.3f, 7, 99, {{0, 0.4f}, {1, 0.8f}, {3, 1.8f}}, {{0, 0}, {3, 1}}, {{0, 0}}, 1.1f, 0.14f, 12, 1.75f, {0.85f}, {0}, {{78, 26, 22}, {66, 22, 19}}, {30}, .semi = 1}, // Classic, everybody's free pistol
    {10, 1, 0.45f, 3, 0.28f, 0.5f, 0.8f, 2, 7, 99, {{0, 0.65f}, {1, 0.85f}, {2, 1.05f}, {4, 1.7f}}, {{0, 0}, {1, 0.4f}, {2, 0.9f}, {4, 5.5f}}, {{0, 0}, {2, 0}, {5, 1.25f}}, 0.8f, 0.09f, 15, 1.5f, {0.85f}, {0}, {{78, 26, 22}, {63, 21, 18}}, {20}}, // Frenzy, here the Hornet
    {5.1f, 0.75f, 0.4f, 4, 0.28f, 0.5f, 1.2f, 2.7f, 7, 99, {{0, 0.275f}, {1, 0.55f}, {2, 0.9f}, {3, 2}}, {{0, 0}, {1, 0.55f}, {2, 1}, {4, 3}}, {{0, 0}}, 1.5f, 0.17f, 8, 1.5f, {0.85f}, {0}, {{152, 39, 33}, {128, 39, 33}, {112, 34, 28}}, {10, 30}, .pen = 1, .semi = 1}, // Bandit, here the Rook
    {3, 0.75f, 0.375f, 1, 0.28f, 0.5f, 1, 2, 4, 99, {{0, 0}}, {{0, 0}}, {{0, 0}}, 2.4f, 0.25f, 2, 1.75f, {0.8f}, {0}, {{22, 11, 9}, {12, 6, 5}, {6, 3, 3}}, {7, 15}, .pel = 15, .semi = 1, .wide = 1.33f}, // Shorty, here the Stub
    {16, 0.75f, 0.45f, 1, 0.28f, 0.15f, 1, 2.5f, 10, 4, {{0, 0.65f}, {6, 1.5f}}, {{0, 0}, {6, 5}, {11, 9}}, {{0, 0}, {10, 1.5f}}, 0.45f, 0.06f, 20, 2.25f, {0.85f, 0.76f}, {1.15f}, {{68, 27, 23}, {57, 23, 19}}, {15}, .ads = 8.4706f, .adsS = 0.4f, .burst = 4}, // Stinger, here the Gnat
    {10, 1, 0.35f, 3, 0.28f, 0.8f, 3, 6, 13, 6, {{0, 0.3f}, {1, 0.4f}, {2, 0.5f}, {6, 1.25f}}, // Bulldog, here the Mastiff
        {{0, 0}, {1, 0.35f}, {2, 0.8f}, {7, 5.5f}, {9.23f, 6.08f}, {11.78f, 5.818f}, {14.01f, 6.39f}, {16.51f, 5.964f}, {18.59f, 6.532f}, {20.88f, 6.153f}, {22.54f, 6.721f}},
        {{0, 0}, {2, 0.1f}, {5, 0.5f}, {9, -1.507f}, {11.9f, -1.821f}, {14.85f, -1.647f}, {17.79f, -1.821f}, {19.83f, -1.63f}, {21.95f, -1.816f}, {24.11f, -1.68f}}, 0.74f, 0.088f, 24, 2.5f, {0.8f, 0.76f}, {1.25f}, {{116, 35, 30}}, .ads = 6.3157f, .adsS = 0.045f, .burst = 3, .pen = 1},
    {7, 1, 0.4f, 9, 0.28f, 0.8f, 3, 6, 13, 6, {{0, 0.15f}, {1, 0.2f}, {2, 0.5f}, {5, 1}}, // Warden, here the Bastion
        {{0, 0}, {1, 0.45f}, {2, 0.9f}, {3, 1.8f}, {4, 3.2f}, {6, 6}, {7.5f, 6.75f}, {8.77f, 7.455f}, {10.49f, 8.084f}, {12.8f, 7.535f}, {14.87f, 8.163f}, {17.61f, 7.773f}, {19.82f, 8.362f}, {22.2f, 7.931f}},
        {{0, 0}, {3, 0.15f}, {8.36f, 1.337f}, {15.31f, 1.276f}, {17.53f, 1.418f}, {19.67f, 1.276f}, {22.17f, 1.457f}, {24.41f, 1.257f}}, 0.95f, 0.12f, 18, 2.5f, {0.8f, 0.76f}, {2}, {{200, 50, 42}}, .ads = 7, .adsS = 0.13f, .pen = 2},
    {13, 1.25f, 0.65f, 1, 0.28f, 0.4f, 3, 6.5f, 10, 10, {{0, 1}, {12, 0.7f}}, {{0, 0}, {9, 6}, {19, 8}, {29, 10}, {39, 12}, {47, 13}}, // Ares, here the Ram
        {{0.2f, 0}, {6, 0}, {10, 1.5f}, {15, 1.85f}, {20, 1.95f}, {27.7f, 2.4f}, {44, 2.75f}}, 0.55f, 0.07f, 50, 3.25f, {0.76f, 0.76f}, {1.15f}, {{75, 30, 26}, {70, 28, 24}}, {30}, .ads = 13, .adsS = 0.25f, .up = 2, .pen = 2},
    {12, 1.25f, 0.65f, 1, 0.28f, 0.4f, 3, 6.5f, 10, 10, {{0, 0.8f}, {35, 1.1f}, {75, 1.3f}}, // Odin, here the Tusk
        {{0, 0}, {1, 0.35f}, {2, 1}, {11.8f, 8.144f}, {27.39f, 11.5f}, {35, 13}, {44, 15}, {55, 15.75f}, {65.02f, 16.2f}, {75, 17}},
        {{0, 0}, {1, 0}, {9, 1.65f}, {16.41f, 1.8f}, {25.2f, 2.5f}, {32.06f, 2}, {38.9f, 2.75f}, {47.57f, 2.6f}, {54.03f, 3.5f}, {63.37f, 3.15f}, {70.71f, 3.75f}}, 0.55f, 0.07f, 100, 5, {0.76f, 0.76f}, {1.15f}, {{95, 38, 32}, {78, 31, 26}}, {30}, .ads = 15.6f, .adsS = 0.13f, .up = 2, .pen = 2},
    {3.5f, 1, 0.4f, 4, 0.28f, 0.5f, 1, 2, 4, 99, {{0, 0}, {3, 1.5f}}, {{0, 0}, {3, 5}, {4, 6}, {6, 5}, {7, 6.25f}}, {{0, 0}, {2, 2.5f}}, 1.6f, 0.2f, 5, 2.2f, {0.75f}, {0}, {{34, 17, 15}, {20, 10, 9}, {14, 7, 6}}, {10, 15}, .pel = 12, .wide = 0.83f}, // Judge, here the Gavel
    {2.75f, 1.25f, 0.375f, 1, 0.15f, 7.5f, 10, 15, 20, 99, {{0, 3.5f}}, {{0, 0}, {1, 3}}, {{0, 0}}, 2.95f, 0.3f, 2, 3.8f, {0.8f, 0.8f}, {3.5f}, {{238, 140, 119}}, .pen = 2, .semi = 1}, // Outlaw, here the Lynx
};
static int vg_of(int g) { static const signed char T[5][9] = {{0, 1, 4, 5, 14, 13, 16, 17, 15}, {9, 6, 2, 10, 11, 12}, {0}, {3, 7, 19}, {8, 18}}; return T[g & 7][g >> 3]; } // a gun number's line in the table above
static int gun_i(int w) { return !VAL ? w == 3 ? 3 : w == 1 ? gkind(1) ? 4 : 2 : S.recoilPat : vg_of(GID(w == 2 || w > 4 || (w == 4 && FNITE) ? 0 : w)); }
static int val_dmg(int gi, float d, int part) { const ValGun *g = &VG[gi]; return (int)g->dmg[g->far[0] && d > g->far[0] ? 1 + (g->far[1] && d > g->far[1]) : 0][part]; } // part: 0 head, 1 body, 2 leg
#define GUN_I gun_i(wep)
#define CSW (&CSG[GUN_I])
#define VLW (&VG[GUN_I])
#define ADS (VAL && !FNITE && wep == 0 && scope) // Valorant rifles: right mouse button, 1.25x
#define REALGUN (!FNITE && (ONMAP || S.mode == SPRAY || S.mode == COUNTER || (S.recoil && !HOLDFIRE))) // guns that kick as in the game
#define EXACT (!ONMAP && S.mode != SPRAY && S.mode != COUNTER) // aim drills train the hand: the first standing shot goes exactly where you aim
#define RVIEW rview(rc.y) // how much of the kick the view shows
#define DEPLOY (wep == 5 ? 1 : !REALGUN || wep == 2 ? 0.25f : VAL ? VLW->deploy : CSW->deploy)
static float burstT; // the next click after a Finch burst
static int burstL; // shots still to come of a burst: the Classic's right click, the Gnat and the Mastiff down the sights
#define ALT_CLASSIC (VAL && !FNITE && wep == 1 && !gkind(1))
static float shot_gap(void) {
    const ValGun *g = VLW;
    if (!VAL) return CSW->cyc;
    if (ALT_CLASSIC && burstL) return 0.05f; // three rounds almost at once
    if (ADS && g->burst) return burstL ? 1 / g->rate : g->burst / g->ads - (g->burst - 1) / g->rate;
    if (g == &VG[17] && !ADS) return 1 / Lerp(g->rate, 15.6f, Clamp(sprayN / 24.0f, 0, 1)); // shortcut: the Odin speeds up while it fires, how fast is not published
    return 1 / (ADS ? g->ads > 0 ? g->ads : g->rate * 0.9f : g->rate);
}
#define SHOT_GAP shot_gap()
#define STILL (MV == 2 ? VLW->still : MOVES[MV].accurate) // part of the run speed below which moving costs no accuracy
static const float BEST_STOP[4] = {0, 0.074f, 0.1f, 0}; // s from a full run to that, with the opposite key (rifles). The self-test measures it
static Vector2 aimP, aimV, vpun; // CS2: aim punch (deg) and its speed, view punch
static float apn, rIdx; // CS2: spread that builds up and fades (tangent), place in the recoil table
static float stab, stab0, vSide = 1, vSideTo = 1; // Valorant: shots in a row, as recovery sees them (stab0, rc0: when you let go); which way the gun drifts, -1..1
static Vector2 rc0;
static float rview(float up) { return FNITE || ADS ? 1 : VAL ? 0.6f * Clamp((up - 0.4f) / 0.8f, 0, 1) : 0.45f; } // how much of the climb the view shows. CS2: view_recoil_tracking. Valorant: recordings show none after a single shot. shortcut: the 0.6 for a spray is an estimate, players pull against it
static void val_jolt(float since) { // up at once, back before the next shot, so bullets never notice. Aim drills: a third of it
    float u = since / VLW->back, k = u >= 0 && u < 1 ? VLW->jolt * (REALGUN ? 1 : 0.3f) : 0;
    vpun = wep == 3 && gkind(3) < 2 ? (Vector2){gkind(3) ? 0 : -0.35f * k * sinf(u * 2 * PI) * (1 - u), k * (1 - u) * (gkind(3) ? 1 : fminf(1, 0.2f + u * 6))} : (Vector2){0, k * (1 - u * u)}; // snipers come back at an even speed; the Operator takes two frames to get up and shakes to the side
}

static float key_at(const float (*k)[2], int n, float x) { // straight lines between the keys; unused keys are zero
    int i = 0;
    while (i + 1 < n && k[i + 1][0] > k[i][0] && x > k[i + 1][0]) i++;
    if (i + 1 >= n || k[i + 1][0] <= k[i][0]) return k[i][1];
    return Lerp(k[i][1], k[i + 1][1], Clamp((x - k[i][0]) / (k[i + 1][0] - k[i][0]), 0, 1));
}
static int src_seed, src_iy, src_iv[32]; // the Source engine's random stream (ran1 of Numerical Recipes): the same seed gives the same spray
static void src_step(void) { int k = src_seed / 127773; src_seed = 16807 * (src_seed - k * 127773) - 2836 * k; if (src_seed < 0) src_seed += 2147483647; }
static void src_start(int seed) {
    src_seed = seed;
    for (int j = 39; j >= 0; j--) { src_step(); if (j < 32) src_iv[j] = src_seed; }
    src_iy = src_iv[0];
}
static float src_float(void) { // -1..1
    src_step();
    int j = src_iy / (1 + 2147483646 / 32);
    src_iy = src_iv[j], src_iv[j] = src_seed;
    return 2 * fminf((float)(src_iy / 2147483647.0), 1 - 1.2e-7f) - 1;
}
static Vector2 cs_kick(int gun, int scoped, int shot) { // x: angle from straight up (deg), y: strength (deg/s)
    static Vector2 tab[5][2][64];
    static int made;
    for (int g = 0; g < 5 && !made; g++) for (int m = 0; m < 2; m++) {
        const CsGun *w = &CSG[g];
        Vector2 last = {0, 0};
        src_start(w->seed);
        for (int i = 0; i < 64; i++) {
            float a = src_float() * w->ang, f = w->mag[m] + src_float() * w->magV[m];
            if (w->full && i) a = Lerp(last.x, a, 0.55f), f = Lerp(last.y, f, 0.55f);
            if (w->full && i < 4) f *= Lerp(0.75f, 1, i / 4.0f);
            tab[g][m][i] = last = (Vector2){a, f};
        }
    }
    made = 1;
    return tab[gun][scoped][shot & 63];
}
static void gun_reset(void) { rc = aimP = aimV = vpun = rc0 = (Vector2){0, 0}, apn = rIdx = stab = stab0 = 0, vSide = vSideTo = 1, sprayN = burstL = 0; }
static void gun_kick(void) { // after a shot: what it does to the next one
    sprayN++;
    if (FNITE) { rc = (Vector2){Clamp(rc.x + (frand() - 0.5f) * 0.4f, -1, 1), fminf(rc.y + 0.35f, 3)}; return; } // a small climb, no pattern
    if (VAL) {
        stab = fminf(stab + 1, fmaxf(28, VLW->mag));
        if (sprayN > VLW->prot && frand() < 0.1f) vSideTo = -vSideTo;
        return;
    }
    Vector2 k = cs_kick(GUN_I, SCOPED, (int)rIdx);
    k = (Vector2){sinf(k.x * DEG2RAD) * k.y, cosf(k.x * DEG2RAD) * k.y};
    aimV = Vector2Add(aimV, k), vpun = Vector2Add(vpun, Vector2Scale(k, 0.055f)), apn += CSW->fire, rIdx++; // 0.055: weapon_recoil_view_punch_extra
}
static void gun_tick(float dt, float idle) { // idle: seconds since the gun could have fired again
    if (FNITE) { if (idle > 0.02f) rc = Vector2Scale(rc, expf(-dt * 7)); return; }
    if (VAL) {
        const ValGun *g = VLW;
        float k = duck > 0.5f ? g->up > 0 ? 0.6f : 0.85f : 1, u = Clamp(1 - idle / g->rec, 0, 1);
        val_jolt(idle + SHOT_GAP);
        vSide += Clamp(vSideTo - vSide, -dt * 2 / 0.6f, dt * 2 / 0.6f); // 0.6 s from one side to the other
        if (idle <= 0 && sprayN) { // the kick builds at 12 degrees a second towards the curve
            float run = !airborne && moveFrac > 0.6f ? 1.8f : 1; // patch 6.11
            k *= ADS ? 0.7f : 1;
            rc0 = rc = Vector2MoveTowards(rc, (Vector2){key_at(g->yaw, 11, stab) * vSide * k, key_at(g->pit, 14, stab) * k * run}, (g->up > 0 ? g->up : 12) * run * dt), stab0 = stab;
        } else stab = stab0 * powf(u, g->eff), rc = Vector2Scale(rc0, u * u); // shortcut: how recovery time and tap efficiency combine is Riot's description put into a formula, not their code
        if (idle > g->rec) sprayN = 0, vSide = vSideTo = 1; // starts to the right again
        return;
    }
    const CsGun *g = CSW;
    int m = SCOPED, low = duck > 0.9f;
    float base = low && !airborne ? g->crouch[m] : g->stand[m] + (airborne ? g->jump : 0), t = Clamp((rIdx - g->r0) / (g->r1 - g->r0), 0, 1);
    float rec = airborne ? g->recS * 4 : low ? Lerp(g->recC, g->recCF, t) : Lerp(g->recS, g->recSF, t);
    for (int n = (int)ceilf(dt * 512), i = 0; i < n; i++) {
        float h = dt / n, l;
        aimP = Vector2Scale(aimP, expf(-8 * h)), l = Vector2Length(aimP), aimP = l > 18 * h ? Vector2Scale(aimP, 1 - 18 * h / l) : (Vector2){0, 0};
        aimP = Vector2Add(aimP, Vector2Scale(aimV, h / 2)), aimV = Vector2Scale(aimV, expf(-4.5f * h)), aimP = Vector2Add(aimP, Vector2Scale(aimV, h / 2));
    }
    rc = Vector2Scale(aimP, 2), vpun = Vector2Scale(vpun, expf(-18 * dt)); // weapon_recoil_scale 2, view_punch_decay 18
    if (idle > g->cyc * 0.1f) rIdx *= expf(-4.605f * dt);
    if (idle > 0.25f) sprayN = 0;
    apn = base > apn ? base : Lerp(base, apn, expf(-2.302585f / rec * dt)); // ln 10: down to a tenth in the recovery time
}
static float cone(void) { // degrees: the next bullet lands somewhere in a circle of this radius
    float f = hspeed() / (MOVES[MV].maxSpeed * wep_speed(SCOPED || ADS));
    if (MV == 3) return airborne ? wep == 3 ? 12 : 7 : f > 0.3f ? (fminf(f, 1) - 0.3f) / 0.7f * (wep == 3 ? 14 : wep == 1 ? 4.5f : 9) : 0;
    if (!MV) f = 0;
    if (VAL) {
        const ValGun *g = VLW;
        float lk = ((float)GetTime() - landT) / 0.23f, s = key_at(g->spr, 4, stab) * (duck > 0.5f ? wep == 3 ? 0.9f : g->up > 0 ? 0.6f : 0.85f : 1);
        if (EXACT && wep != 3) s = fmaxf(s - g->spr[0][1], 0);
        if (ADS) s = fmaxf(s * 1.15f - g->adsS, 0);
        if (SCOPED) s = 0;
        return s + (airborne ? g->air : f < g->still ? 0 : duck > 0.5f ? g->crouch : f < 0.6f ? g->walk : g->run) + (lk < 1 && landV > 0 ? 0.7f * (1 - lk) : 0);
    }
    const CsGun *g = CSW;
    float r = EXACT ? fmaxf(apn - g->stand[wep == 3], 0) : apn, k = Clamp((f - 0.34f) / 0.61f, 0, 1); // counts from 34 % of the run speed, in full from 95 %
    r += (BDOWN(B_WALK) || duck > 0.9f ? k : powf(k, 0.25f)) * g->move; // no slope to speak of unless you walk
    if (airborne) r += g->jumpI * Clamp((sqrtf(fabsf(vel.y / 0.0254f)) / 17.378f - 0.25f) / 0.75f, 0, 2); // worst at takeoff and landing, least at the top of the jump. 17.378: root of the jump's 302
    return atanf(fminf(r, 1)) * RAD2DEG + (EXACT ? 0 : g->spread * RAD2DEG);
}
static int shot_moving(void) { // this shot is off because you move, not because you spray
    return MV && (airborne || (float)GetTime() - landT < 0.2f || hspeed() / (MOVES[MV].maxSpeed * wep_speed(SCOPED || ADS)) >= STILL);
}
static Vector2 miss_by(float r) { // where in the circle. Valorant spreads moving shots evenly and pulls the others to the middle; CS2 always pulls
    float a = frand() * 2 * PI, u = frand();
    r *= VAL && shot_moving() ? sqrtf(u) : u;
    return (Vector2){cosf(a) * r, sinf(a) * r};
}
static const Vector2 *spray_path(int *n) { // where the bullets of a full magazine go if you do nothing: CS2 all 30, Valorant the ones that are the same every time
    static Vector2 p[2][9][30];
    static int made[2][9];
    int v = VAL, g = v ? gkind(0) : S.recoilPat;
    if (!made[v][g]) {
        int w = wep, sc = scope, fn = sprayN, air = airborne;
        float du = duck, mf = moveFrac, a = apn, ri = rIdx, s1 = stab, s0 = stab0, vs = vSide, vt = vSideTo;
        Vector2 k[5] = {rc, aimP, aimV, vpun, rc0};
        gun_reset(), wep = scope = airborne = 0, duck = moveFrac = 0, made[v][g] = 1;
        for (int i = 0; i < 30; i++) {
            p[v][g][i] = rc, gun_kick(), vSideTo = 1;
            for (int j = 0; j < 16; j++) gun_tick(SHOT_GAP / 16, -1);
        }
        wep = w, scope = sc, sprayN = fn, airborne = air, duck = du, moveFrac = mf, apn = a, rIdx = ri, stab = s1, stab0 = s0, vSide = vs, vSideTo = vt, rc = k[0], aimP = k[1], aimV = k[2], vpun = k[3], rc0 = k[4];
    }
    const ValGun *q = &VG[gun_i(0)];
    *n = !v ? 30 : (int)fminf(30, fminf(q->prot + 1, q->mag));
    return p[v][g];
}
static void cs_landed(float fall) { // CS2: a landing opens the spread and dips the view, both by how hard it was. fall: units a second
    float p = fminf(CSW->land[SCOPED] * fall, 1);
    apn = fminf(apn + p, 1), vpun.y -= asinf(p) * RAD2DEG * 0.2f;
}
