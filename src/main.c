// AimMaster - aim trainer FPS (Gridshot, Spidershot, Microshot, Sixshot, Tracking, Reflex). C + raylib only.
// Skipped: asset loading at runtime (font + CC0 weapon scans embedded via .incbin, gun = shaded primitives, sounds synthesized), physics, ECS, UI lib.
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "cgltf.h" // no CGLTF_IMPLEMENTATION: links against the copy inside raylib
#include "valmaps.h"
#include "ownmaps.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void *glfwGetCurrentContext(void);
void glfwSetInputMode(void *window, int mode, int value);
int glfwRawMouseMotionSupported(void);

#ifdef _WIN32
#define RODATA ".section .rdata,\"dr\"\n"
#else
#define RODATA ".section .rodata\n"
#endif
// Mods: every asset is built into the exe, and data/<path> next to the exe (path as under assets/, e.g. data/guns/ak47.glb) replaces it when present
static void mod_file(const char *f, const unsigned char **p, const unsigned char **e) {
    FILE *fp = fopen(TextFormat("%sdata/%s", GetApplicationDirectory(), f + 7), "rb"); // f + 7: skip "assets/"
    if (!fp) return;
    fseek(fp, 0, SEEK_END);
    long n = ftell(fp);
    unsigned char *b = n > 0 ? malloc(n + 1) : NULL; // shortcut: kept for the whole run (loaded once at start)
    if (b && fseek(fp, 0, SEEK_SET) == 0 && fread(b, 1, n, fp) == (size_t)n) b[n] = 0, *p = b, *e = b + n, printf("mod: %s\n", f + 7);
    else free(b);
    fclose(fp);
}
#define EMBED(n, f) __asm__(RODATA ".global " #n "_raw\n" #n "_raw:\n.incbin \"" f "\"\n.global " #n "_raw_end\n" #n "_raw_end:\n.byte 0\n.text\n"); \
    extern const unsigned char n##_raw[], n##_raw_end[]; static const unsigned char *n = n##_raw, *n##_end = n##_raw_end; \
    __attribute__((constructor)) static void n##_mod(void) { mod_file(f, &n, &n##_end); }
EMBED(font_ttf, "assets/Rajdhani-Bold.ttf")
EMBED(wp_pistol, "assets/guns/pistol.glb") // built by assets/weapons/make.py. In guns/, not weapons/: the "data" folders players have hold old models of the same names
EMBED(wp_ak47, "assets/guns/ak47.glb") // shape: CC0 "High poly AK-47" (OpenGameArt)
EMBED(wp_m4, "assets/guns/m4.glb")
EMBED(wp_vandal, "assets/guns/vandal.glb")
EMBED(wp_awp, "assets/guns/awp.glb")
EMBED(wp_hush, "assets/guns/hush.glb") // own designs: the Valorant style's silenced rifle, silenced pistol and sniper, the Fortnite shotgun
EMBED(wp_moth, "assets/guns/moth.glb")
EMBED(wp_heron, "assets/guns/heron.glb")
EMBED(wp_breaker, "assets/guns/breaker.glb")
EMBED(wp_anvil, "assets/guns/anvil.glb")
EMBED(wp_wasp, "assets/guns/wasp.glb")
EMBED(wp_kestrel, "assets/guns/kestrel.glb")
EMBED(wp_stag, "assets/guns/stag.glb")
EMBED(wp_karambit, "assets/guns/karambit.glb")
EMBED(wp_butterfly, "assets/guns/butterfly.glb")
EMBED(wp_bayonet, "assets/guns/bayonet.glb")
EMBED(wp_dagger, "assets/guns/dagger.glb")
EMBED(wp_kukri, "assets/guns/kukri.glb")
EMBED(md_hands, "assets/models/hands.glb") // sleeve, glove, bare hand: built by assets/weapons/hands.py from the CC0 MakeHuman base mesh
EMBED(md_bot, "assets/models/bot.glb") // CC0, Quaternius Universal Base Characters body on the Universal Animation Library rig
EMBED(md_soldier, "assets/models/soldier.glb") // quality "Realistic": MakeHuman body and clothes on the bots' skeleton, made by assets/real/soldier.py, authors in CREDITS.txt
EMBED(tx_wall, "assets/textures/wall.jpg") // CC0 Poly Haven: clay_plaster, concrete_floor_worn_001 (grayscale detail)
EMBED(tx_floor, "assets/textures/floor.jpg")
EMBED(mt_sandblk, "assets/textures/m_sandblk.jpg") // CC0 Poly Haven surface textures for the maps, see assets/weapons/CREDITS.txt
EMBED(mt_sand, "assets/textures/m_sand.jpg")
EMBED(mt_wood, "assets/textures/m_wood.jpg")
EMBED(mt_concrete, "assets/textures/m_concrete.jpg")
EMBED(mt_asphalt, "assets/textures/m_asphalt.jpg")
EMBED(mt_brick, "assets/textures/m_brick.jpg")
EMBED(mt_pave, "assets/textures/m_pave.jpg")
EMBED(mt_plaster, "assets/textures/m_plaster.jpg")
EMBED(mt_cont, "assets/textures/m_container.jpg")
EMBED(rc_sandblk, "assets/real/sandblk_c.jpg") // quality "Realistic": scanned colour (c), relief and roughness (n), skies. Made by assets/real/make.py from CC0 Poly Haven files
EMBED(rc_sand, "assets/real/sand_c.jpg")
EMBED(rc_wood, "assets/real/wood_c.jpg")
EMBED(rc_concrete, "assets/real/concrete_c.jpg")
EMBED(rc_asphalt, "assets/real/asphalt_c.jpg")
EMBED(rc_brick, "assets/real/brick_c.jpg")
EMBED(rc_pave, "assets/real/pave_c.jpg")
EMBED(rc_plaster, "assets/real/plaster_c.jpg")
EMBED(rc_cont, "assets/real/cont_c.jpg")
EMBED(rn_sandblk, "assets/real/sandblk_n.jpg")
EMBED(rn_sand, "assets/real/sand_n.jpg")
EMBED(rn_wood, "assets/real/wood_n.jpg")
EMBED(rn_concrete, "assets/real/concrete_n.jpg")
EMBED(rn_asphalt, "assets/real/asphalt_n.jpg")
EMBED(rn_brick, "assets/real/brick_n.jpg")
EMBED(rn_pave, "assets/real/pave_n.jpg")
EMBED(rn_plaster, "assets/real/plaster_n.jpg")
EMBED(rn_cont, "assets/real/cont_n.jpg")
EMBED(sky0, "assets/real/sky0.jpg")
EMBED(sky1, "assets/real/sky1.jpg")
EMBED(sky2, "assets/real/sky2.jpg")
EMBED(sky3, "assets/real/sky3.jpg")
EMBED(sky4, "assets/real/sky4.jpg")
EMBED(sky5, "assets/real/sky5.jpg")
EMBED(pc_sandblk, "assets/real/psandblk_c.jpg") // the same for the Valorant style: painted, made by assets/real/paint.py
EMBED(pc_sand, "assets/real/psand_c.jpg")
EMBED(pc_wood, "assets/real/pwood_c.jpg")
EMBED(pc_concrete, "assets/real/pconcrete_c.jpg")
EMBED(pc_asphalt, "assets/real/pasphalt_c.jpg")
EMBED(pc_brick, "assets/real/pbrick_c.jpg")
EMBED(pc_pave, "assets/real/ppave_c.jpg")
EMBED(pc_plaster, "assets/real/pplaster_c.jpg")
EMBED(pc_cont, "assets/real/pcont_c.jpg")
EMBED(pn_sandblk, "assets/real/psandblk_n.jpg")
EMBED(pn_sand, "assets/real/psand_n.jpg")
EMBED(pn_wood, "assets/real/pwood_n.jpg")
EMBED(pn_concrete, "assets/real/pconcrete_n.jpg")
EMBED(pn_asphalt, "assets/real/pasphalt_n.jpg")
EMBED(pn_brick, "assets/real/pbrick_n.jpg")
EMBED(pn_pave, "assets/real/ppave_n.jpg")
EMBED(pn_plaster, "assets/real/pplaster_n.jpg")
EMBED(pn_cont, "assets/real/pcont_n.jpg")
EMBED(psky, "assets/real/psky.jpg")
EMBED(md_barrel, "assets/models/barrel.glb") // CC0 Poly Haven barrel_03
EMBED(sf_slash1, "assets/sfx/slash1.ogg") // CC0 knife sounds, see assets/weapons/CREDITS.txt
EMBED(sf_slash2, "assets/sfx/slash2.ogg")
EMBED(sf_stab, "assets/sfx/stab.ogg")
EMBED(sf_draw, "assets/sfx/draw.ogg")
EMBED(sf_hit, "assets/sfx/hit.ogg")
EMBED(sf_ak, "assets/sfx/ak.ogg") // CC0 gunshots from The Free Firearm Sound Library
EMBED(sf_pistol, "assets/sfx/pistol.ogg")
EMBED(sf_sniper, "assets/sfx/sniper.ogg")
EMBED(sf_bolt, "assets/sfx/bolt.ogg") // CC0 reload / bolt sounds by Joaken
EMBED(sf_reload, "assets/sfx/reload.ogg")
EMBED(sf_akreload, "assets/sfx/akreload.ogg")
EMBED(sf_step0, "assets/sfx/step0.ogg") // CC0 footsteps on stone by Fantozzi
EMBED(sf_step1, "assets/sfx/step1.ogg")
EMBED(sf_step2, "assets/sfx/step2.ogg")
EMBED(sf_step3, "assets/sfx/step3.ogg")
EMBED(sf_step4, "assets/sfx/step4.ogg")
EMBED(sf_step5, "assets/sfx/step5.ogg")
EMBED(sf_akfar, "assets/sfx/akfar.ogg") // far mic of the same AK recording: bots shooting across the map
EMBED(sf_impstone, "assets/sfx/imp_stone.ogg") // CC0 qubodup "Impact": bullets on walls, crates, bodies
EMBED(sf_impwood, "assets/sfx/imp_wood.ogg")
EMBED(sf_impbody, "assets/sfx/imp_body.ogg")
EMBED(cat_txt, "assets/catalog.txt") // Downloads screen list

#define YAW_PER_COUNT 0.07f // Valorant: degrees per mouse count at sens 1.0
#define CS_SENS (YAW_PER_COUNT / 0.022f) // CS2 sens per Valorant sens (CS2 m_yaw 0.022)
#define FN_SENS (YAW_PER_COUNT / 0.005555f) // Fortnite percent per Valorant sens
static const float SENS_K[3] = {1, CS_SENS, FN_SENS}; // by S.sensCs
#define EYE 2.6f
#define WALL_D 10.0f
#define WALL_Z (-WALL_D - 0.86f) // front face of the target panel
#define SPACING 1.6f
#define RADIUS 0.42f
#ifndef ROUND
#define ROUND 60.0f
#endif
#define VM_FOV 74.0f // horizontal view-model FOV
#define CD (warm >= 0 ? 3.0f : (float)S.countdown)
#define RLEN RLENM(S.mode)
#define RLENM(m) (warm >= 0 ? 30.0f : (m) == DAILY ? 60.0f : (m) == BOXF ? 120.0f : (m) == MATCH || (m) == TAC ? 1e6f : (m) == RANGE ? 30 * (RANGE_UP + 0.5f) + 1 : S.roundLen == 0 ? 30.0f : S.roundLen == 2 ? 120.0f : ROUND) // Daily is always 60 s: same round for everyone
#define VERSION "v5.9"

#define C_ACCENT (FNITE ? (Color){112, 92, 255, 255} : VAL ? (Color){45, 212, 191, 255} : (Color){10, 132, 255, 255}) // violet on the Fortnite tab, teal for the Valorant style
static const Color C_TEXT = {245, 245, 247, 255}, C_MUTED = {152, 152, 160, 255}, // Apple system colors
                   C_GOLD = {255, 204, 0, 255}, C_RED = {255, 69, 58, 255}, C_BG0 = {10, 10, 12, 255}, C_BGV = {13, 21, 30, 255};
#define C_BG (VAL ? C_BGV : C_BG0) // near black, or navy for the Valorant style

// ---------- playlist ----------
#define NM 30
#define SITE 6 // site-clear mode: walk a map, bots hold angles
#define ARENA 11 // 1v1 over the network on the site map
#define NET_PORT 27015
#define DM 12 // free-for-all deathmatch vs walking bots that respawn
#define BOMB 13 // plant on the site, hold until it blows
#define PEEK 14 // bots jiggle and wide-swing
#define SOUND 15 // no radar, bots walk: hunt them by their footsteps
#define PREFIRE 16 // every spot holds a bot: clear them all, fast
#define DAILY 17 // seeded Gridshot, same targets for everyone today
#define CREATIVE 18 // open ground, no bots, no timer: build walls, floors, ramps and cones
#define SWITCHM 19 // Target Switch: moving targets that take several hits
#define COURSE 20 // Edit Course: a lane of walls, edit your way through
#define CLIMB 21 // 90s Climb: as high as you can over the tiles you start on
#define BOXF 22 // Box Fight: a closed zone, one bot that builds, edits and shoots back
#define EDSH 23 // Edit and Shoot: open your wall, hit the target behind it, close it again
#define SPRAY 24 // Spray Control: one magazine at one spot, every bullet scored
#define COUNTER 25 // Counter-Strafe: run, stop, shoot; the time between stopping and shooting is the score
#define LINEUP 26 // Grenade Practice: an empty map, flight paths, saved throws
#define MATCH 27 // Match: rounds against a bot team that works together, first to 13
#define TAC 28 // 5v5: four bots with you, five against, see tac.h
#define RANGE 29 // Skill Test: thirty bots one after another, each gone after RANGE_UP seconds
#define RANGE_UP (S.botLevel == 2 ? 0.8f : S.botLevel ? 1.5f : 3.0f)
#define ROUNDS (S.mode == MATCH || S.mode == TAC) // a score of rounds, first to 13
#define WINS (S.shortM && S.mode == TAC ? 5 : 13) // rounds to win; 5v5 has a short match
#define HALF (WINS - 1) // rounds before the sides change
#define ROUND_T 100.0f // seconds to plant or clear the site
#define PLANT_T (VAL ? 4.0f : 3.2f)
#define DEFUSE_T (VAL ? 7.0f : 5.0f)
#define BLAST (VAL ? 45.0f : 40.0f) // seconds from the plant to the bang
#define BUYS (S.mode == BOMB || ROUNDS) // money, the buy menu, the bomb
#define UNTIMED(m) ((m) == ARENA || (m) == CREATIVE || (m) == LINEUP) // run until you leave
#define FNM(m) ((m) == CREATIVE || ((m) >= COURSE && (m) <= EDSH)) // Fortnite tab: building, edits, third person
#define FOE (S.mode == ARENA || S.mode == BOXF || S.mode == EDSH) // bots[0] is one whole player: drawn and hit as they stand, crouch and look
#define FNITE FNM(S.mode)
#define MAPMODE(m) ((m) == SITE || (m) == LINEUP || (m) == MATCH || (m) == TAC || (m) == RANGE || (m) == ARENA || ((m) >= DM && (m) <= PREFIRE) || FNM(m))
#define ONMAP MAPMODE(S.mode)
#define BOTS (ONMAP && S.mode != ARENA && !FNITE) // bot modes on the map
#define TRACKING (S.mode == 4 || S.mode == 7)
#define HOLDFIRE (TRACKING || S.mode == SWITCHM) // full-auto with any gun and no spray kick: these train the hand, not the pattern
#define SPIDER (S.mode == 1 || S.mode == 9)
#define GRID (S.mode == 0 || S.mode == 10 || S.mode == DAILY)
#define NENV 8 // arenas
typedef struct { const char *name, *tag, *desc; int n; float r; Color a, b; } Mode;
static const Mode MODES[NM] = {
    {"Gridshot", "3 TARGETS", "Three targets on a 3x3 grid. Flick fast, stay accurate.", 3, RADIUS, {0, 120, 255, 255}, {0, 220, 210, 255}},
    {"Spidershot", "1 TARGET", "Center, out, back to center. Flicks from the crosshair.", 1, RADIUS, {235, 50, 80, 255}, {255, 150, 60, 255}},
    {"Microshot", "3 SMALL", "Tiny targets anywhere on the wall. Precision over speed.", 3, 0.18f, {110, 60, 255, 255}, {230, 90, 255, 255}},
    {"Sixshot", "6 TARGETS", "Six targets at once. Plan your path through them.", 6, 0.35f, {255, 150, 0, 255}, {255, 70, 50, 255}},
    {"Tracking", "HOLD FIRE", "One target that never stops. Hold the mouse and stay on it.", 1, 0.4f, {0, 180, 110, 255}, {0, 130, 230, 255}},
    {"Reflex", "REACTION", "Targets flash in for 0.9 s. Shoot before they vanish.", 1, 0.38f, {200, 30, 70, 255}, {110, 30, 170, 255}},
    {"Site Clear", "4 BOTS", "Push the site and clear every angle. Crosshair at head height.", 0, 0.3f, {40, 50, 70, 255}, {230, 70, 90, 255}},
    {"Strafe Track", "ADAD", "Track a target that strafes like a player: bursts, stops, switches.", 1, 0.4f, {0, 150, 140, 255}, {120, 230, 90, 255}},
    {"Headshot Only", "3 HEADS", "Heads on bodies. Only the head counts, a body shot is a miss.", 3, 0.3f, {90, 90, 110, 255}, {255, 90, 90, 255}},
    {"Precision", "SHRINKS", "Spidershot where the target shrinks with every kill in a streak.", 1, 0.42f, {60, 70, 200, 255}, {0, 200, 255, 255}},
    {"Timed Grid", "1.2 S", "Gridshot targets that expire, faster as your streak grows.", 3, RADIUS, {220, 120, 0, 255}, {255, 210, 60, 255}},
    {"1v1 Arena", "ONLINE", "Host a match or join a friend's IP. Deathmatch on the site map.", 0, 0.3f, {120, 20, 30, 255}, {255, 120, 40, 255}},
    {"Deathmatch", "FFA", "Bots roam the map and respawn. Keep moving, keep killing.", 0, 0.3f, {150, 60, 20, 255}, {255, 180, 60, 255}},
    {"Bomb Plant", "HOLD E", "Plant on the site (hold E), then hold it 40 s while bots rotate in.", 0, 0.3f, {110, 20, 20, 255}, {255, 60, 40, 255}},
    {"Peek Duel", "JIGGLE", "Bots jiggle and wide-swing their angles. Hit them mid-peek.", 0, 0.3f, {30, 60, 110, 255}, {120, 200, 255, 255}},
    {"Sound Hunt", "NO RADAR", "Bots walk the map. No radar: find them by their footsteps.", 0, 0.3f, {20, 30, 40, 255}, {90, 120, 150, 255}},
    {"Prefire", "ALL SPOTS", "A bot on every common angle. Clear them all, fastest wins.", 0, 0.3f, {60, 90, 30, 255}, {190, 230, 80, 255}},
    {"Daily", "TODAY", "Gridshot with today's seed: everyone gets the same targets.", 3, RADIUS, {200, 150, 0, 255}, {255, 90, 120, 255}},
    {"Creative", "BUILD", "Open ground, third person. Build walls, floors, ramps and cones, edit them.", 0, 0.3f, {40, 110, 200, 255}, {120, 220, 160, 255}},
    {"Target Switch", "4 TARGETS", "Four moving targets, five hits each. Stay on one until it pops, then switch.", 4, 0.32f, {190, 40, 160, 255}, {255, 140, 90, 255}},
    {"Edit Course", "EDIT AND RUN", "A lane of walls that never ends. Edit each one open and run through it.", 0, 0.3f, {60, 60, 190, 255}, {120, 200, 255, 255}},
    {"90s Climb", "HEIGHT", "Build as high as you can without leaving the tiles you start on.", 0, 0.3f, {110, 50, 200, 255}, {255, 170, 90, 255}},
    {"Box Fight", "VS BUILDER BOT", "A closed zone and a bot that boxes up, edits and shoots. Take its walls.", 0, 0.3f, {170, 40, 90, 255}, {255, 150, 80, 255}},
    {"Edit and Shoot", "OPEN HIT CLOSE", "Open your wall, hit the target behind it, close the wall again.", 0, 0.3f, {30, 120, 130, 255}, {140, 240, 190, 255}},
    {"Spray Control", "FULL MAG", "Hold fire at one spot and keep every bullet on it. The dot shows where to aim next.", 0, 0.3f, {190, 80, 20, 255}, {255, 210, 90, 255}},
    {"Counter-Strafe", "RUN STOP SHOOT", "Run, stop, shoot. Shows how many ms after your stop each shot went off.", 1, 0.24f, {20, 110, 160, 255}, {130, 230, 255, 255}},
    {"Grenade Practice", "LINEUPS", "See where a grenade flies before you throw it. Save the good ones, go straight back to try again.", 0, 0.3f, {60, 70, 110, 255}, {255, 200, 90, 255}},
    {"Match", "VS BOT TEAM", "Rounds against a bot team: plant or clear the site, buy with what you earn. They push together, flash and save.", 0, 0.3f, {120, 40, 60, 255}, {255, 190, 120, 255}},
    {"5v5", "ATTACK AND DEFEND", "You and four bots against five: money, smokes, flashes, a bomb. Sides change after 12 rounds.", 0, 0.3f, {20, 70, 110, 255}, {110, 220, 255, 255}},
    {"Skill Test", "30 BOTS", "Thirty bots, one at a time, gone in a moment. Bot difficulty sets how long: 3, 1.5 or 0.8 s.", 0, 0.3f, {30, 100, 90, 255}, {120, 240, 200, 255}},
};
static int warm = -1; // warm-up routine: drill running now, NWARM = report, -1 off

// ---------- settings ----------
typedef struct {
    float sens, dpi, fov, volume, chLen, chGap, chThick, chCol[3]; // chCol: red, green, blue of a custom crosshair (chColor 6)
    int w, h, fullscreen, fps, showFps, chColor, chDot, chOutline, mode, best[NM], recent[NM][8];
    int quality, gun, gunSound, hitSound, uiSounds, targetColor; // quality: 0 minimal, 1 low, 2 medium, 3 high, 4 realistic
    int vsync, hitMarker, pointsPopup, scoreHud, editRelease, shotHint; // sounds: 3 = off, 4 = custom file
    float musicVol, trained, sensB, sensE; // trained = seconds played in total; sensB / sensE: times the sensitivity while building / editing
    int shuffle, plays[NM], env, movement, gunSkin, customMap, countdown, roundLen, botLevel, headLine, knife, pistolModel, hands, recoil, rifleModel, sniperModel, shortM, edgeCol, charm; // shortM 5v5 to 5 rounds, edgeCol enemies' edge red, purple, yellow;  rifleModel 0 M4 (Valorant: Hush), 1 AK-47 (Valorant: Vandal), 2 custom file; pistolModel 0 silenced, 1 plain; sniperModel 0 AWP, 1 custom file; env = arena theme; movement 0 off, 1 CS2, 2 Valorant; roundLen 0 30 s, 1 60 s, 2 120 s
    float cScale, cX, cY, cZ, cRot, mapScale; // custom gun model transform; mapScale multiplies the auto map size
    int style; // the game this plays and looks like: 0 CS2, 1 Valorant
    int siteMap, dailyDay, dailyBest, recoilPat, recoilXh, bindVer, sensCs; // siteMap: see MAP_NAMES; recoilPat 0 AK, 1 M4; recoilXh: crosshair follows the spray; bindVer: settings file already has the v3.9 keys; sensCs: the game whose sensitivity numbers show: 0 Valorant, 1 CS2, 2 Fortnite
    int chDyn, killCam, speedGraph; // chDyn: the crosshair opens to the real spread; killCam: slow bullet camera on the last kill
    int bind[32]; // raylib key code, 400 + mouse button, 500 wheel up, 501 wheel down, 0 unbound
} Settings;
enum { B_FWD, B_BACK, B_LEFT, B_RIGHT, B_JUMP, B_JUMP2, B_CROUCH, B_WALK, B_RIFLE, B_PISTOL, B_KNIFE, B_PING, B_LAST, B_INSPECT, B_RESTART, B_SCORE, B_USE, B_NADE, B_NEXTNADE, B_BUY, B_THIRD, B_RELOAD, B_WALL, B_FLOOR, B_RAMP, B_CONE, B_EDIT, NB };
static const char *BIND_NAMES[NB] = {"Forward", "Back", "Left", "Right", "Jump", "Jump (second key)", "Crouch", "Walk (Creative: sprint)", "Primary weapon", "Pistol", "Knife", "Ping (5v5)", "Last weapon", "Inspect", "Restart round", "Scoreboard", "Use / plant", "Throw grenade", "Next grenade", "Buy menu", "Third person", "Reload", "Build wall", "Build floor", "Build ramp", "Build cone", "Edit piece"};
#define DEFAULTS {.sens = 0.4f, .dpi = 800, .fov = 103, .volume = 60, .chLen = 6, .chGap = 3, .chThick = 2, .chCol = {255, 136, 0}, .w = 0, .h = 0, \
                  .fullscreen = 2, .charm = 1, .fps = 0, .chDot = 1, .chOutline = 1, .quality = 4, .uiSounds = 1, .cScale = 1, .hitMarker = 1, .pointsPopup = 1, .scoreHud = 1, .shotHint = 1, .musicVol = 40, .movement = 1, .countdown = 3, .roundLen = 1, .botLevel = 1, .mapScale = 1, .rifleModel = 1, .pistolModel = 1, .recoil = 1, .editRelease = 1, .sensB = 1, .sensE = 1, .killCam = 1, .speedGraph = 0, \
                  .bind = {KEY_W, KEY_S, KEY_A, KEY_D, KEY_SPACE, 0, KEY_LEFT_CONTROL, KEY_LEFT_SHIFT, KEY_ONE, KEY_TWO, KEY_THREE, KEY_Z, KEY_Q, KEY_F, KEY_R, KEY_TAB, KEY_E, KEY_G, KEY_X, KEY_B, KEY_F5, KEY_R, KEY_Q, KEY_E, KEY_C, KEY_V, KEY_G}}
#define NMAPS 13
#define VMAPS 4 // the first big layout
static const char *MAP_NAMES[NMAPS] = {"Dust", "Night Yard", "Harbor", "Old Town", "Split", "Corrode", "Haven", "Saltworks", "Ironyard", "Sunkeep", "Relay", "Vane", "Terrace"};
static const char MAP_ORDER[2][11] = {{7, 8, 9, 0, 1, 2, 3, -1}, {10, 11, 12, 4, 5, 6, 0, 1, 2, 3, -1}}; // which maps each game style offers, in this order
static const Settings DEF = DEFAULTS;
static Settings S = DEFAULTS;
static int map_slot(int st, int m) { for (int i = 0; MAP_ORDER[st][i] >= 0; i++) if (MAP_ORDER[st][i] == m) return i; return -1; }
static int map_count(int st) { int n = 0; while (MAP_ORDER[st][n] >= 0) n++; return n; }
#define VAL (S.style == 1)
#define VHUD (VAL && !FNITE) // Valorant look: HUD, gun in hand
#define EDGE (VAL && (!REAL || !FNITE)) // enemies get a red edge
int file_swap(const char *from, const char *to); // net.c: replaces a file in one step
static char dataDir[512] = "."; // settings.txt and history.csv live here: %APPDATA%\AimMaster, or next to the exe if that can't be written
static const char *data_path(const char *f) { return TextFormat("%s/%s", dataDir, f); }
static void data_init(void) {
    static const char *F[2] = {"settings.txt", "history.csv"};
    const char *a = getenv("APPDATA"); // unset outside Windows: files stay next to the program
    if (!a || !*a || snprintf(dataDir, sizeof dataDir, "%s%sAimMaster", a, strchr(a, '\\') ? "\\" : "/") >= (int)sizeof dataDir) { strcpy(dataDir, "."); return; }
    MakeDirectory(dataDir);
    for (int i = 0, n; i < 2; i++) // before v5.2 they lived next to the exe: bring them along once, the old ones stay
        if (!FileExists(data_path(F[i])) && FileExists(F[i])) {
            unsigned char *d = LoadFileData(F[i], &n);
            if (d) SaveFileData(data_path(F[i]), d, n), UnloadFileData(d);
        }
    FILE *f = fopen(data_path(F[0]), "a");
    if (f) fclose(f); else strcpy(dataDir, ".");
}
static const struct { const char *k; float *f; int *i; } KEYS[] = {
    {"valorant_sens", &S.sens, 0}, {"dpi", &S.dpi, 0}, {"fov", &S.fov, 0}, {"volume", &S.volume, 0},
    {"width", 0, &S.w}, {"height", 0, &S.h}, {"fullscreen", 0, &S.fullscreen}, {"fps_cap", 0, &S.fps},
    {"show_fps", 0, &S.showFps}, {"edit_on_release", 0, &S.editRelease}, {"build_sens", &S.sensB, 0}, {"edit_sens", &S.sensE, 0}, {"mode", 0, &S.mode}, {"ch_color", 0, &S.chColor}, {"ch_red", &S.chCol[0], 0}, {"ch_green", &S.chCol[1], 0}, {"ch_blue", &S.chCol[2], 0}, {"ch_length", &S.chLen, 0},
    {"ch_gap", &S.chGap, 0}, {"ch_thickness", &S.chThick, 0}, {"ch_dot", 0, &S.chDot}, {"ch_outline", 0, &S.chOutline},
    {"quality", 0, &S.quality}, {"gun", 0, &S.gun}, {"gun_sound", 0, &S.gunSound}, {"hit_sound", 0, &S.hitSound},
    {"ui_sounds", 0, &S.uiSounds}, {"target_color", 0, &S.targetColor}, {"custom_scale", &S.cScale, 0},
    {"custom_x", &S.cX, 0}, {"custom_y", &S.cY, 0}, {"custom_z", &S.cZ, 0}, {"custom_rotation", &S.cRot, 0},
    {"vsync", 0, &S.vsync}, {"hit_marker", 0, &S.hitMarker}, {"points_popup", 0, &S.pointsPopup}, {"score_hud", 0, &S.scoreHud}, {"shot_hint", 0, &S.shotHint},
    {"music_volume", &S.musicVol, 0}, {"shuffle", 0, &S.shuffle}, {"environment", 0, &S.env}, {"movement", 0, &S.movement}, {"gun_skin", 0, &S.gunSkin}, {"custom_map", 0, &S.customMap}, {"countdown", 0, &S.countdown}, {"round_length", 0, &S.roundLen}, {"bot_level", 0, &S.botLevel}, {"head_line", 0, &S.headLine}, {"knife", 0, &S.knife}, {"pistol_model", 0, &S.pistolModel}, {"hand_color", 0, &S.hands}, {"recoil", 0, &S.recoil}, {"rifle_model", 0, &S.rifleModel}, {"sniper_model", 0, &S.sniperModel}, {"short_match", 0, &S.shortM}, {"edge_color", 0, &S.edgeCol}, {"gun_charm", 0, &S.charm}, {"map_scale", &S.mapScale, 0}, {"trained_seconds", &S.trained, 0},
    {"key_forward", 0, &S.bind[0]}, {"key_back", 0, &S.bind[1]}, {"key_left", 0, &S.bind[2]}, {"key_right", 0, &S.bind[3]}, {"key_jump", 0, &S.bind[4]}, {"key_jump2", 0, &S.bind[5]},
    {"key_crouch", 0, &S.bind[6]}, {"key_walk", 0, &S.bind[7]}, {"key_primary", 0, &S.bind[8]}, {"key_pistol", 0, &S.bind[9]}, {"key_knife", 0, &S.bind[10]}, {"key_sniper", 0, &S.bind[11]},
    {"key_last_weapon", 0, &S.bind[12]}, {"key_inspect", 0, &S.bind[13]}, {"key_restart", 0, &S.bind[14]}, {"key_scoreboard", 0, &S.bind[15]}, {"key_use", 0, &S.bind[16]}, {"key_grenade", 0, &S.bind[17]}, {"key_next_grenade", 0, &S.bind[18]}, {"key_buy", 0, &S.bind[19]}, {"key_third_person", 0, &S.bind[20]}, {"key_reload", 0, &S.bind[21]}, {"key_build_wall", 0, &S.bind[22]}, {"key_build_floor", 0, &S.bind[23]}, {"key_build_ramp", 0, &S.bind[24]}, {"key_build_cone", 0, &S.bind[25]}, {"key_edit", 0, &S.bind[26]},
    {"site_map", 0, &S.siteMap}, {"daily_day", 0, &S.dailyDay}, {"daily_best", 0, &S.dailyBest}, {"recoil_pattern", 0, &S.recoilPat}, {"recoil_crosshair", 0, &S.recoilXh}, {"binds_version", 0, &S.bindVer}, {"sens_cs2", 0, &S.sensCs}, {"crosshair_spread", 0, &S.chDyn}, {"bullet_cam", 0, &S.killCam}, {"speed_graph", 0, &S.speedGraph}, {"style", 0, &S.style},
};
#define NKEYS (int)(sizeof(KEYS) / sizeof(KEYS[0]))

static void save_settings(void) {
    char tmp[600];
    snprintf(tmp, sizeof tmp, "%s", data_path("settings.tmp")); // written beside the old file, then swapped in: a crash or a full disk never costs you your scores
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    for (int i = 0; i < NKEYS; i++)
        if (KEYS[i].f) fprintf(f, "%s=%g\n", KEYS[i].k, *KEYS[i].f);
        else fprintf(f, "%s=%d\n", KEYS[i].k, *KEYS[i].i);
    for (int m = 0; m < NM; m++) {
        fprintf(f, "best_%d=%d\nplays_%d=%d\n", m, S.best[m], m, S.plays[m]);
        for (int i = 0; i < 8; i++) fprintf(f, "recent_%d_%d=%d\n", m, i, S.recent[m][i]);
    }
    if (!(ferror(f) | fclose(f))) file_swap(tmp, data_path("settings.txt"));
}

static void val_rifle(void) { // the Valorant rifles shoot differently: the model follows the gun
    if (!VAL) { if (S.rifleModel > 2) S.rifleModel = 1; S.recoilPat &= 1, S.pistolModel &= 1, S.sniperModel &= 1; }
    else if (S.rifleModel != 2) S.rifleModel = (int[]){1, 0, 3, 4}[S.recoilPat];
}
static void load_settings(void) {
    FILE *f = fopen(data_path("settings.txt"), "r");
    if (f) {
        char k[32]; float v; int a, b;
        while (fscanf(f, " %31[^=]=%f", k, &v) == 2) {
            if (!(fabsf(v) < 1e7f)) v = 0; // also catches nan
            if (sscanf(k, "recent_%d_%d", &a, &b) == 2 && a >= 0 && a < NM && b >= 0 && b < 8) S.recent[a][b] = (int)v;
            else if (sscanf(k, "best_%d", &a) == 1 && a >= 0 && a < NM) S.best[a] = (int)v;
            else if (sscanf(k, "plays_%d", &a) == 1 && a >= 0 && a < NM) S.plays[a] = (int)v;
            else if (sscanf(k, "recent%d", &b) == 1 && b >= 0 && b < 8) S.recent[0][b] = (int)v; // v1.5 files: Gridshot only
            else if (!strcmp(k, "best")) S.best[0] = (int)v;
            for (int i = 0; i < NKEYS; i++)
                if (!strcmp(k, KEYS[i].k)) { if (KEYS[i].f) *KEYS[i].f = v; else *KEYS[i].i = (int)v; }
        }
        fclose(f);
    }
    if (S.sens <= 0) S.sens = 0.4f;
    if (S.w < 640 || S.h < 480) S.w = S.h = 0; // 0: the monitor's own resolution, filled in once the window exists
    S.fov = Clamp(S.fov, 70, 130);
    S.dpi = Clamp(S.dpi, 100, 32000);
    for (int i = 0; i < 3; i++) S.chCol[i] = Clamp(roundf(S.chCol[i]), 0, 255);
    S.chColor = abs(S.chColor) % 7, S.targetColor = abs(S.targetColor) % 6, S.quality = abs(S.quality) % 5, S.fullscreen = abs(S.fullscreen) % 3, S.mode = abs(S.mode) % NM, S.env = abs(S.env) % NENV, S.movement = abs(S.movement) % 3, S.gunSkin = abs(S.gunSkin) % 5, S.countdown = abs(S.countdown) % 4, S.roundLen = abs(S.roundLen) % 3, S.botLevel = abs(S.botLevel) % 3, S.knife = abs(S.knife) % 5, S.pistolModel = abs(S.pistolModel) % 3, S.hands = abs(S.hands) % 3, S.recoil = abs(S.recoil) % 2, S.rifleModel = abs(S.rifleModel) % 5, S.sniperModel = abs(S.sniperModel) % 3, S.shortM = !!S.shortM, S.edgeCol = abs(S.edgeCol) % 3, S.charm = abs(S.charm) % 4;
    S.mapScale = Clamp(S.mapScale, 0.25f, 4), S.sensB = Clamp(S.sensB, 0.1f, 3), S.sensE = Clamp(S.sensE, 0.1f, 3);
    if (S.movement == 2) S.style = 1; // before v4.4 this was the Valorant movement preset
    S.movement = !!S.movement, S.style = !!S.style;
    for (int i = 0; i < NB; i++) if (S.bind[i] < 0 || S.bind[i] > 501) S.bind[i] = DEF.bind[i];
    for (int i = B_USE; i < NB && S.bindVer < 39; i++) if (!S.bind[i]) S.bind[i] = DEF.bind[i]; // keys added in v3.9: older files have none; later a cleared key stays cleared
    if (S.bindVer < 40) { // v4.0: three slots (sniper key gone, "Pistol" start weapon became AWP); old default display (exclusive 1920x1440) becomes native borderless
        if (S.gun == 1) S.gun = 0;
        if (S.fullscreen == 1 && S.w == 1920 && S.h == 1440) S.fullscreen = 2, S.w = S.h = 0;
        S.recoil = 1;
    }
    if (S.bindVer < 41 && !S.bind[B_RELOAD]) S.bind[B_RELOAD] = KEY_R; // v4.2: reload key
    if (S.bindVer < 42) for (int i = B_WALL; i < NB; i++) if (!S.bind[i]) S.bind[i] = DEF.bind[i]; // v4.2: Creative build keys
    if (S.bindVer < 43) for (int i = B_WALL; i < NB; i++) S.bind[i] = DEF.bind[i]; // v4.3: build keys Q E C V, edit G
    if (S.bindVer < 44 && VAL) S.siteMap = VMAPS; // v4.9: the Valorant style has its own maps
    if (S.bindVer < 55 && S.quality == 3) S.quality = 4; // v5.5: the new top level replaces "High" once
    if (S.bindVer < 56 && !VAL) S.recoilXh = 1; // v5.6: as in CS2 since September 2026
    if (S.bindVer < 59) S.bind[B_PING] = KEY_Z; // v5.9: the place of the old sniper key
    S.bindVer = 59;
    S.siteMap = map_slot(VAL, S.siteMap) < 0 ? VAL ? VMAPS : 0 : S.siteMap, S.recoilPat = abs(S.recoilPat) % 4, S.recoilXh = !!S.recoilXh, S.chDyn = !!S.chDyn, S.killCam = !!S.killCam, S.speedGraph = !!S.speedGraph, S.sensCs = abs(S.sensCs) % 3;
    if (S.gun == 3) S.gun = 0, S.rifleModel = 2; // "Custom" start weapon moved to the inventory
    val_rifle();
    S.gun = abs(S.gun) % 3, S.gunSound = abs(S.gunSound) % 5, S.hitSound = abs(S.hitSound) % 5;
    save_settings();
}

// ---------- math ----------
static Vector3 forward_dir(float yaw, float pitch) { // yaw + = right, pitch + = up, 0/0 looks -z
    float y = yaw * DEG2RAD, p = pitch * DEG2RAD;
    return (Vector3){sinf(y) * cosf(p), sinf(p), -cosf(y) * cosf(p)};
}
// shortcut: points-per-second for the top rank are estimates from the scoring formula, tune them once real scores come in
static const float RANK_REF[NM] = {800, 400, 350, 800, 900, 180, 200, 900, 600, 350, 700, 0, 100, 60, 200, 120, 100, 800, 0, 230, 150, 150, 25, 130, 60, 130, 0, 0, 0, 110};
static const char *RANKS[18] = {"Bronze I", "Bronze II", "Bronze III", "Silver I", "Silver II", "Silver III", "Gold I", "Gold II", "Gold III",
                                "Platinum I", "Platinum II", "Platinum III", "Diamond I", "Diamond II", "Diamond III", "Master", "Grandmaster", "Legend"};
static const char *rank_name(int mode, int score); // below RLEN
static int kill_points(float ttk, float acc) {
    // shortcut: Aim Lab's real Gridshot formula is not public; this approximates it (faster kills + accuracy = more points).
    return (int)roundf((100 + 200 * fmaxf(0, 1 - ttk)) * acc);
}
static float cm360(float sens, float dpi) { return 360 / (YAW_PER_COUNT * sens) / dpi * 2.54f; }
static Vector3 grid_pos(int i) { return (Vector3){(i % 3 - 1) * SPACING, EYE + (1 - i / 3) * SPACING, -WALL_D}; }
static float frand(void) { return GetRandomValue(0, 10000) / 10000.0f; }
static unsigned drng; // Daily: own generator, so other random calls (particles, sounds) can't change today's targets
static int drand9(void) { drng = drng * 1103515245u + 12345u; return (int)((drng >> 16) % 9); }
static int in_view(Vector3 c, float r, Vector3 p, Vector3 f, float tanX, float tanY, Vector3 right, Vector3 up) { // could a ball at c with radius r be on screen? tan of half the view angle, sideways and up
    Vector3 d = Vector3Subtract(c, p);
    float z = Vector3DotProduct(d, f);
    return z > -r && fabsf(Vector3DotProduct(d, right)) < fmaxf(z, 0) * tanX + r * sqrtf(1 + tanX * tanX) && fabsf(Vector3DotProduct(d, up)) < fmaxf(z, 0) * tanY + r * sqrtf(1 + tanY * tanY);
}
static int today(void) { time_t t = time(0); struct tm *l = localtime(&t); return (l->tm_year + 1900) * 10000 + (l->tm_mon + 1) * 100 + l->tm_mday; }
static int testKeys; // self-test: keys held down, a bit each
static int bind_on(int a, int pressed) { // the wheel has no "held": a notch counts as both
    if (testKeys >> a & 1) return !pressed;
    int k = S.bind[a];
    if (k >= 500) return k == 500 ? GetMouseWheelMove() > 0 : GetMouseWheelMove() < 0;
    if (k >= 400) return pressed ? IsMouseButtonPressed(k - 400) : IsMouseButtonDown(k - 400);
    return k > 0 && (pressed ? IsKeyPressed(k) : IsKeyDown(k));
}
#define BDOWN(a) bind_on(a, 0)
#define BPRESS(a) bind_on(a, 1)
static const char *key_name(int k) {
    static const struct { int k; const char *n; } N[] = {{KEY_SPACE, "SPACE"}, {KEY_LEFT_SHIFT, "SHIFT"}, {KEY_RIGHT_SHIFT, "R SHIFT"}, {KEY_LEFT_CONTROL, "CTRL"}, {KEY_RIGHT_CONTROL, "R CTRL"},
        {KEY_LEFT_ALT, "ALT"}, {KEY_RIGHT_ALT, "R ALT"}, {KEY_TAB, "TAB"}, {KEY_CAPS_LOCK, "CAPS LOCK"}, {KEY_ENTER, "ENTER"}, {KEY_BACKSPACE, "BACKSPACE"}, {KEY_UP, "UP"}, {KEY_DOWN, "DOWN"},
        {KEY_LEFT, "LEFT"}, {KEY_RIGHT, "RIGHT"}, {KEY_GRAVE, "`"}, {KEY_MINUS, "-"}, {KEY_EQUAL, "="}, {KEY_LEFT_BRACKET, "["}, {KEY_RIGHT_BRACKET, "]"}, {KEY_SEMICOLON, ";"},
        {KEY_APOSTROPHE, "'"}, {KEY_COMMA, ","}, {KEY_PERIOD, "."}, {KEY_SLASH, "/"}, {KEY_BACKSLASH, "\\"}, {KEY_INSERT, "INSERT"}, {KEY_DELETE, "DELETE"}, {KEY_HOME, "HOME"}, {KEY_END, "END"},
        {KEY_PAGE_UP, "PAGE UP"}, {KEY_PAGE_DOWN, "PAGE DOWN"}, {400 + MOUSE_BUTTON_LEFT, "MOUSE 1"}, {400 + MOUSE_BUTTON_RIGHT, "MOUSE 2"}, {400 + MOUSE_BUTTON_MIDDLE, "MOUSE 3"},
        {400 + MOUSE_BUTTON_SIDE, "MOUSE 4"}, {400 + MOUSE_BUTTON_EXTRA, "MOUSE 5"}, {500, "WHEEL UP"}, {501, "WHEEL DOWN"}, {0, "-"}};
    for (int i = 0; i < (int)(sizeof N / sizeof N[0]); i++) if (N[i].k == k) return N[i].n;
    if ((k >= KEY_A && k <= KEY_Z) || (k >= KEY_ZERO && k <= KEY_NINE)) return TextFormat("%c", k);
    if (k >= KEY_F1 && k <= KEY_F12) return TextFormat("F%d", k - KEY_F1 + 1);
    if (k >= KEY_KP_0 && k <= KEY_KP_9) return TextFormat("NUM %d", k - KEY_KP_0);
    return TextFormat("KEY %d", k);
}

// ---------- sound synth ----------
static Sound make_sound(float secs, int kind) {
    int n = (int)(44100 * secs);
    short *d = MemAlloc(n * sizeof(short));
    float ph = 0, ph2 = 0, lp = 0;
    for (int i = 0; i < n; i++) {
        float t = i / 44100.0f, s = 0;
        if (kind == 0) { // gunshot: noise crack + falling thump
            float noise = frand() * 2 - 1;
            ph += 2 * PI * (140 * expf(-t * 25) + 45) / 44100;
            s = noise * expf(-t * 38) * 0.8f + sinf(ph) * expf(-t * 18) * 0.9f;
        } else if (kind == 1) { // hit: short soft tock, felt more than heard
            ph += 2 * PI * (1150 - 400 * t / secs) / 44100;
            s = sinf(ph) * expf(-t * 55) * 0.22f + (frand() * 2 - 1) * expf(-t * 500) * 0.15f;
        } else if (kind == 14) { // kill confirm: two quick rounded plucks, a fifth apart
            float u = t < 0.07f ? t : t - 0.07f, f = t < 0.07f ? 660 : 990;
            s = (sinf(2 * PI * f * u) + 0.25f * sinf(4 * PI * f * u)) * expf(-u * 26) * 0.2f;
        } else if (kind == 4) { // pistol: sharper crack, higher thump
            ph += 2 * PI * (200 * expf(-t * 30) + 70) / 44100;
            s = (frand() * 2 - 1) * expf(-t * 55) * 0.9f + sinf(ph) * expf(-t * 28) * 0.7f;
        } else if (kind == 5) { // silenced: low-passed puff
            lp += ((frand() * 2 - 1) - lp) * 0.12f;
            ph += 2 * PI * 90 / 44100;
            s = lp * expf(-t * 30) * 1.6f + sinf(ph) * expf(-t * 35) * 0.5f;
        } else if (kind == 15) { // shot body: sub thump the recordings lack, felt in the chest
            ph += 2 * PI * (95 * expf(-t * 30) + 48) / 44100;
            s = sinf(ph) * expf(-t * 22) * 0.75f + (frand() * 2 - 1) * expf(-t * 90) * 0.12f;
        } else if (kind == 16) { // brass casing on the floor: tiny inharmonic ring
            s = (sinf(2 * PI * 4100 * t) * 0.5f + sinf(2 * PI * 6650 * t) * 0.3f + sinf(2 * PI * 9200 * t) * 0.15f) * expf(-t * 38) * 0.07f + (frand() * 2 - 1) * expf(-t * 600) * 0.04f;
        } else if (kind == 6) { // ding: bell, mellow
            ph += 2 * PI * 1320 / 44100, ph2 += 2 * PI * 3300 / 44100;
            s = sinf(ph) * expf(-t * 11) * 0.18f + sinf(ph2) * expf(-t * 30) * 0.05f;
        } else if (kind == 8) { // footstep: low-passed thud
            lp += ((frand() * 2 - 1) - lp) * 0.08f;
            ph += 2 * PI * 70 / 44100;
            s = lp * expf(-t * 40) * 2.2f + sinf(ph) * expf(-t * 45) * 0.4f;
        } else if (kind == 7) { // click
            ph += 2 * PI * 3000 / 44100;
            s = (frand() * 2 - 1) * expf(-t * 400) * 0.6f + sinf(ph) * expf(-t * 150) * 0.3f;
        } else if (kind == 9) { // knife whoosh: noise swept from dull to bright
            lp += ((frand() * 2 - 1) - lp) * (0.04f + 0.4f * t / secs);
            s = lp * sinf(PI * t / secs) * 1.4f;
        } else if (kind == 10) { // knife draw: rising metallic ring
            ph += 2 * PI * (2200 + 1800 * t / secs) / 44100, ph2 += 2 * PI * 3300 / 44100;
            s = ((frand() * 2 - 1) * 0.25f * expf(-t * 20) + sinf(ph) * 0.3f + sinf(ph2) * 0.15f) * expf(-t * 9);
        } else if (kind == 12) { // grenade boom: low rumble under a noise blast
            lp += ((frand() * 2 - 1) - lp) * 0.05f;
            ph += 2 * PI * (60 * expf(-t * 4) + 30) / 44100;
            s = (lp * 3 + (frand() * 2 - 1) * expf(-t * 30) * 0.6f) * expf(-t * 5) + sinf(ph) * expf(-t * 6) * 0.8f;
        } else if (kind == 13) { // flash pop: sharp crack and a ring
            s = (frand() * 2 - 1) * expf(-t * 80) * 0.9f + sinf(2 * PI * 3800 * t) * expf(-t * 12) * 0.2f;
        } else if (kind == 11) { // headshot dink: helmet ping, inharmonic metal partials over a sharp click
            s = (sinf(2 * PI * 2950 * t) * 0.5f + sinf(2 * PI * 4730 * t) * 0.3f + sinf(2 * PI * 6890 * t) * 0.15f) * expf(-t * 16) * 0.6f + (frand() * 2 - 1) * expf(-t * 300) * 0.3f;
        } else { // ui tick (kind 2) / soft hover (kind 3)
            ph += 2 * PI * (kind == 2 ? 1100 : 2400) / 44100;
            s = sinf(ph) * expf(-t * 120) * (kind == 2 ? 0.22f : 0.06f);
        }
        d[i] = (short)(Clamp(s, -1, 1) * 32000);
    }
    Wave w = {(unsigned)n, 44100, 16, 1, d};
    Sound snd = LoadSoundFromWave(w);
    UnloadWave(w);
    return snd;
}
static Sound wave_sound(Wave w, float db, float lp) { // level the recording (db; boosts soft-clip), lp > 0: one-pole low-pass for far-away copies
    WaveFormat(&w, w.sampleRate, 32, w.channels);
    float g = powf(10, db / 20), *d = w.data, z[2] = {0};
    for (unsigned i = 0; i < w.frameCount * w.channels; i++) {
        float x = d[i] * g;
        if (lp > 0) { float *c = &z[i % w.channels > 0]; *c += (x - *c) * lp, x = *c * 1.6f; }
        d[i] = g > 1 || lp > 0 ? tanhf(x) : x;
    }
    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}
static Sound ogg_sound(const unsigned char *b, const unsigned char *e, float secs, int kind, float db) { // embedded recording at a mix level, synth if it fails to decode
    Wave w = LoadWaveFromMemory(".ogg", b, (int)(e - b));
    if (!w.frameCount) return make_sound(secs, kind);
    Sound snd = wave_sound(w, db, 0);
    return snd;
}

// ---------- rendering ----------
static Model cube, sphere, sphereLo, cyl, smokeBall;
static Shader sh;
static int emLoc;
// Arena themes: walls, sides, floor, ceiling, target board, neon, grid lines, sky (clear color), ceiling lights
typedef struct { Color wall, side, floor, ceil, board, neon, line, clear, lamp; int sky; } Theme; // sky: photo of the Realistic quality, see assets/real/make.py

#define THEME (ONMAP ? MD->th : &THEMES[S.env]) // map modes: the map's own sky and light
static const char *ENV_NAMES[NENV] = {"Midnight", "Studio", "Synthwave", "Sandstone", "Arctic", "Ember", "Dust", "Night"};
static const Theme THEMES[NENV] = {
    {{32, 36, 46, 255}, {26, 29, 38, 255}, {20, 22, 28, 255}, {16, 18, 23, 255}, {38, 43, 56, 255}, {0, 170, 220, 255}, {62, 72, 92, 255}, {11, 12, 17, 255}, {200, 220, 255, 255}},     // Midnight
    {{190, 194, 200, 255}, {172, 176, 184, 255}, {146, 150, 158, 255}, {205, 207, 212, 255}, {222, 224, 228, 255}, {10, 132, 255, 255}, {112, 116, 126, 255}, {176, 180, 186, 255}, {255, 255, 255, 255}}, // Studio
    {{34, 16, 58, 255}, {28, 12, 48, 255}, {16, 8, 30, 255}, {14, 6, 26, 255}, {44, 22, 74, 255}, {255, 60, 200, 255}, {255, 70, 210, 255}, {12, 6, 22, 255}, {80, 220, 255, 255}},          // Synthwave
    {{196, 168, 128, 255}, {178, 150, 112, 255}, {150, 122, 88, 255}, {210, 190, 160, 255}, {222, 204, 172, 255}, {255, 140, 40, 255}, {126, 100, 70, 255}, {188, 160, 122, 255}, {255, 236, 200, 255}}, // Sandstone
    {{196, 216, 232, 255}, {176, 198, 216, 255}, {150, 172, 192, 255}, {214, 228, 240, 255}, {232, 240, 248, 255}, {0, 200, 255, 255}, {120, 150, 176, 255}, {182, 204, 222, 255}, {230, 245, 255, 255}}, // Arctic
    {{40, 16, 14, 255}, {32, 12, 11, 255}, {22, 9, 8, 255}, {16, 6, 6, 255}, {52, 22, 18, 255}, {255, 90, 30, 255}, {150, 50, 24, 255}, {14, 6, 5, 255}, {255, 160, 90, 255}},             // Ember
    {{200, 176, 136, 255}, {184, 160, 122, 255}, {158, 140, 114, 255}, {112, 166, 226, 255}, {214, 196, 160, 255}, {255, 170, 60, 255}, {0, 0, 0, 0}, {176, 200, 222, 255}, {255, 240, 210, 255}}, // Dust: sunlit plaster, sky fog, no grid
    {{70, 74, 92, 255}, {58, 62, 80, 255}, {44, 46, 58, 255}, {16, 22, 44, 255}, {80, 84, 104, 255}, {120, 170, 255, 255}, {0, 0, 0, 0}, {20, 26, 44, 255}, {170, 190, 255, 255}, 5}, // Night: moonlit concrete, dark blue sky
};
#include "real.h"
static const char *VS =
    "#version 330\nin vec3 vertexPosition; in vec3 vertexNormal; in vec2 vertexTexCoord; in vec4 vertexTangent; in vec4 vertexColor; in vec4 vertexBoneIds; in vec4 vertexBoneWeights;\n"
    "uniform mat4 mvp; uniform mat4 matModel; uniform mat4 matNormal; uniform vec2 ol; uniform float alb; uniform float grow; uniform float bones; uniform mat4 boneMatrices[53];\nout vec3 op; out vec3 n; out vec3 wp; out vec2 uv; out vec4 tg; out vec4 vc;\n"
    "void main(){ op=vertexPosition; uv=vertexTexCoord; vc=vertexColor; vec3 vp=vertexPosition;"
    " if(alb<0.0&&grow<1.0){ float g=1.0-clamp(grow*1.8-vertexTangent.w*0.8,0.0,1.0); g*=g; vp=mix(vp,vertexTangent.xyz+vec3(0.0,g*1.5,0.0),g); }"  // Creative pieces: each plank flies to its place while the piece snaps together
    " vec3 vn=vertexNormal; vec4 vt=vertexTangent;"
    " if(bones>0.5){ ivec4 b=ivec4(vertexBoneIds); mat4 m=boneMatrices[b.x]*vertexBoneWeights.x+boneMatrices[b.y]*vertexBoneWeights.y+boneMatrices[b.z]*vertexBoneWeights.z+boneMatrices[b.w]*vertexBoneWeights.w;"  // the hands, the soldiers
    "  vp=vec3(m*vec4(vp,1.0)); vn=mat3(m)*vn; vt=vec4(mat3(m)*vt.xyz,vt.w*sign(determinant(mat3(matModel)))); }"  // a mirrored (left) hand turns its normal map round
    " wp=vec3(matModel*vec4(vp,1.0)); n=normalize(vec3(matNormal*vec4(vn,0.0))); tg=vec4(vec3(matModel*vec4(vt.xyz,0.0)),vt.w);"
    " gl_Position=mvp*vec4(vp,1.0); if(ol.x>0.0){ vec2 d=(mvp*vec4(vn,0.0)).xy; gl_Position.xy+=normalize(d+1e-6)*ol*gl_Position.w; } }\n"; // ol: outline pass, the shape swells by that many pixels (clip space)
static const char *FS =
    "#version 330\nin vec3 op; in vec3 n; in vec3 wp; in vec2 uv; in vec4 tg; in vec4 vc; uniform sampler2D texture0; uniform sampler2D texture1; uniform sampler2D texture2; uniform float rough; uniform float wpn; uniform vec4 paint; uniform vec3 paint2; uniform float nrm; uniform float grid; uniform vec4 colDiffuse; uniform vec3 camPos; uniform float emissive; uniform float fx; uniform float surf; uniform vec3 lineCol; uniform vec3 fogCol; uniform float site; uniform float headLine; uniform vec4 flash; uniform float alb; uniform mat4 lightVP; uniform sampler2D shadowMap; uniform float shOn; uniform float val; uniform vec2 ol; uniform vec3 olCol; uniform float sky; uniform vec3 sunCol; uniform float hdr; uniform float time; uniform int nb; uniform vec3 bc[24]; uniform vec3 bs[24]; uniform vec4 tg3[6]; uniform vec3 tgCol; uniform vec3 neonCol; out vec4 o;\n"
    "float h21(vec2 p){ p=fract(p*vec2(123.34,456.21)); p+=dot(p,p+45.32); return fract(p.x*p.y); }"
    " float vn(vec2 p){ vec2 i=floor(p),f=fract(p); f=f*f*(3.0-2.0*f); return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y); }"
    " float fbm(vec2 p){ float s=0.0,a=0.5; for(int i=0;i<5;i++){ s+=a*vn(p); p=mat2(1.6,1.2,-1.2,1.6)*p; a*=0.5; } return s; }"
    " float scene(vec3 p){ float d=p.y; for(int i=0;i<nb;i++){ vec3 q=abs(p-bc[i])-bs[i]; d=min(d,length(max(q,0.0))+min(max(q.x,max(q.y,q.z)),0.0)); } return max(d,0.0); }"  // distance from p to the nearest map block or the floor
    " vec3 studio(vec3 r,float ro){ float b=0.12+ro*0.9; vec3 c=mix(vec3(0.07,0.066,0.062),vec3(0.36,0.38,0.41),smoothstep(-b,b,r.y));"  // what weapon metal reflects: dark floor, bright sky, a strip light and a soft box, all blurrier on rougher metal
    "  float e=(r.y-0.42+0.25*r.x)/(0.07+ro*0.55); c+=vec3(1.0,0.97,0.92)*(0.12/(0.07+ro*0.55))*1.0*exp(-e*e); float k=dot(r,vec3(-0.557,0.743,0.371));"
    "  return c+vec3(0.95,0.98,1.0)*(1.1-ro*0.8)*smoothstep(0.80-ro*0.7,0.93+ro*0.07,k)+(site>0.5?vec3(0.0):neonCol*0.12*pow(max(-r.z,0.0),3.0)); }"
    " float sunlit(vec3 N,vec3 L){ if(shOn<0.5) return 1.0; vec4 lp=lightVP*vec4(wp+N*0.04,1.0); vec3 q=lp.xyz/lp.w*0.5+0.5;"  // sun shadow map, 5x5 PCF, outer samples weighted by the texel fraction so edges are smooth, not stepped; normal offset stops acne
    "  if(q.x<=0.0||q.x>=1.0||q.y<=0.0||q.y>=1.0||q.z>=1.0) return 1.0; vec2 ts=1.0/vec2(textureSize(shadowMap,0)),tp=q.xy/ts-0.5,f=fract(tp),b=(floor(tp)+0.5)*ts; float sum=0.0;"
    "  for(int x=-2;x<=2;x++) for(int y=-2;y<=2;y++) sum+=(x==-2?1.0-f.x:x==2?f.x:1.0)*(y==-2?1.0-f.y:y==2?f.y:1.0)*step(q.z-0.0006,texture(shadowMap,b+vec2(x,y)*ts).r);"
    "  return mix(1.0,sum/16.0,smoothstep(0.0,0.15,dot(N,L)+0.1)); }"
    REAL_FN
    "void main(){ if(ol.x!=0.0){ o=vec4(ol.x>0.0?olCol:vec3(1.0),1.0); return; } vec3 L=normalize(vec3(0.55,0.8,0.3));"
    " if(sky>0.5&&real>0.5){ vec3 c=skyL(normalize(wp-camPos),0.0); o=vec4(tone(c)*(1.0+hdr*min(max(c.g-2.5,0.0)*0.03,1.0)),1.0); return; }"
    " if(sky>0.5){ vec3 v=normalize(wp-camPos); float h=clamp(v.y,0.0,1.0); vec3 c=mix(fogCol,colDiffuse.rgb,pow(h,0.45)); float sd=max(dot(v,L),0.0);"  // sky dome: haze at the horizon, deeper overhead, sun disc and glow
    "  float cl=0.0; if(fx>1.5&&v.y>0.0){ float day=smoothstep(0.1,0.4,dot(fogCol,vec3(0.33))); vec2 p=v.xz/(v.y+0.12)*1.3+time*0.006; float n=fbm(p);"  // drifting clouds, lit from the sun side; stars at night
    "   cl=smoothstep(0.46,0.78,n)*smoothstep(0.02,0.3,v.y); float lit=clamp(0.9+(n-fbm(p+L.xz*0.18))*2.5,0.5,1.25);"
    "   vec3 sp=floor(v*420.0); c+=vec3(0.8,0.9,1.0)*step(0.9993,h21(sp.xy+sp.z*7.13))*(1.0-day)*(1.0-cl);"
    "   c=mix(c,mix(fogCol*1.7,mix(fogCol,sunCol,0.7),day)*lit,cl*0.8); }"
    "  c+=sunCol*(smoothstep(0.9993,0.9997,sd)*3.0*(1.0-cl)+pow(sd,24.0)*0.35+pow(sd,4.0)*0.08); o=vec4(c,1.0); return; }"
    " vec4 t=texture(texture0,uv); vec4 col=colDiffuse*t; float ro0=rough; if(nrm>1.5&&nrm<2.5){ vec3 k=texture(texture1,uv).rgb; col=vec4(t.rgb*mix(vec3(1.0),colDiffuse.rgb*8.0,k.r),1.0); ro0=k.g; } vec3 N=normalize(n); vec3 V=normalize(camPos-wp);"
    " if(nrm>0.5&&fx>0.5){ vec3 T=normalize(tg.xyz-N*dot(N,tg.xyz)); vec3 B=cross(N,T)*(tg.w<0.0?-1.0:1.0); vec3 m=texture(texture2,uv).xyz; if(nrm>2.5) ro0=m.z,m.z=1.0; m=m*2.0-1.0; N=normalize(T*m.x+B*m.y+N*m.z); }"  // normal map (arms)
    " vec3 A=abs(N);"
    " vec3 pm=vec3(0.0); if(wpn>0.0){ pm=texture(texture2,uv).rgb; col.a=1.0;"  // weapons: mask = finish paint (with its shading), roughness, metal. wpn = length, the finish runs between two colours along it
    "  col.rgb=mix(col.rgb,mix(paint.rgb,paint2,0.5+0.5*sin(op.z/wpn*3.6+op.y*9.0))*pm.r*1.25,paint.a*smoothstep(0.03,0.16,pm.r)); }"
    " if(alb<-1.5) col.rgb=colDiffuse.rgb*(0.45+0.75*vc.b);"  // blueprint: one colour, planks and frame still readable
    " else if(alb<0.0) { vec3 x=texture(texture0,uv,val*2.0).rgb; col.rgb=colDiffuse.rgb*vc.rgb*mix(vec3(0.6),mix(vec3(dot(x,vec3(0.3,0.59,0.11))),x,0.72)*1.85,vc.a); }"  // Creative pieces: laid out by the mesh, vertex alpha = how much photo texture
    " else if(real<0.5&&surf>0.5&&alb>0.0){ vec3 w=A*A; w/=w.x+w.y+w.z; vec3 q=wp*alb;"  // map materials: photo texture laid in world space on every face, so it tiles at its real size
    "  col.rgb=colDiffuse.rgb*1.3*(texture(texture0,q.zy,val*2.5).rgb*w.x+texture(texture0,q.xz,val*2.5).rgb*w.y+texture(texture0,q.xy,val*2.5).rgb*w.z); }"  // val (Valorant style): blurrier mip = flat, painted surfaces
    " else if(real<0.5&&surf>0.5&&fx>1.5){ vec3 w=A*A; w/=w.x+w.y+w.z; vec3 q=wp*0.3;"  // triplanar plaster on walls, worn concrete on floors (detail only, tinted by the arena colors)
    "  float tw=texture(texture1,q.zy).r*w.x+texture(texture1,q.xy).r*w.z; float tf=texture(texture2,q.xz).r;"
    "  col.rgb*=1.0+(0.42-0.3*val)*(mix(tw/(w.x+w.z+1e-4),tf,step(0.5,A.y))-0.5); }"
    REAL_SURF REAL_LIGHT
    " float wr=ro0*0.45; float d=max((dot(N,L)+wr)/(1.0+wr),0.0); float sf=1.0;"  // wrapped diffuse: soft, skin-like on rough surfaces
    " if(shOn>0.5) sf=sunlit(N,L),d*=sf;"
    " if(val>0.5) d=mix(d,smoothstep(0.1,0.42,d)*0.92,0.75);"  // two clean tones, light and shade
    " float s=pow(max(dot(N,normalize(L+V)),0.0),mix(90.0,8.0,ro0))*(1.0-ro0)*(1.0-ro0)*1.4*sf;"
    " float rim=pow(1.0-max(dot(N,V),0.0),2.5);"
    " vec3 amb=mix(vec3(0.46,0.40,0.34),vec3(0.52,0.58,0.68),N.y*0.5+0.5);"  // sky above, warm bounce below
    " amb=mix(amb,mix(vec3(0.60,0.60,0.66),vec3(0.66,0.76,0.86),N.y*0.5+0.5),val);"
    " float ao=alb<0.0?1.55:1.0; if(fx>2.5&&site>0.5&&surf>0.5&&nb>0) ao=1.0-0.4*(1.0-min(scene(wp+N*0.25)/0.25,1.0))-0.45*(1.0-min(scene(wp+N*1.1)/1.1,1.0));"  // High: ambient occlusion straight from the map's boxes, so corners and crate feet darken without noise
    " vec3 c=fx<0.5?col.rgb*(0.6+0.4*d):col.rgb*(amb*0.6*ao+mix(vec3(0.74,0.83,1.0),vec3(1.0,0.93,0.8),site>0.5?smoothstep(0.1,0.4,dot(fogCol,vec3(0.33))):1.0)*0.85*d*(0.5+0.5*ao));"  // fx = graphics quality
    " if(wpn>0.0){ float m=step(0.5,pm.b),ro=clamp(pm.g,0.06,1.0),a=ro*ro; vec3 H=normalize(L+V); float NH=max(dot(N,H),0.0),LH=max(dot(L,H),0.3),q=NH*NH*(a*a-1.0)+1.0,day=site>0.5?mix(0.4,1.0,smoothstep(0.1,0.4,dot(fogCol,vec3(0.33)))):0.9;"  // GGX sun glint plus the studio reflection
    "  vec3 F0=mix(vec3(0.05),col.rgb,m),F=F0+(max(vec3(1.0-ro),F0)-F0)*pow(1.0-max(dot(N,V),0.0),5.0);"
    "  c=c*(1.0-m)+studio(reflect(-V,N),ro)*F*day*(1.0+m)+vec3(1.0,0.95,0.86)*F0*min(a*a/(4.0*q*q*LH*LH*(a+0.5)),5.0)*0.6*d*day; }"
    " else if(fx>1.5) c+=vec3(1.0,0.96,0.9)*s*(site>0.5?0.35:1.0)+col.rgb*rim*emissive;"  // big flat map floors would blow out
    " if(fx>1.5&&flash.w>0.0){ vec3 fd=flash.xyz-wp; c+=col.rgb*vec3(1.0,0.72,0.4)*flash.w*max(dot(N,normalize(fd)),0.0)/(1.0+dot(fd,fd)*0.6); }"  // muzzle flash lights the room
    " c=mix(c,col.rgb,emissive*0.6);"
    // room surfaces: anti-aliased grid (1 m floor, 2 m walls), glow on the wall behind the targets
    " if(surf>0.5&&fx>0.5){ vec2 g=(A.y>0.5?wp.xz:(A.x>0.5?wp.zy:wp.xy))*(A.y>0.5?1.0:0.5);"
    "  vec2 q=abs(fract(g-0.5)-0.5)/fwidth(g); c=mix(c,lineCol,(1.0-min(min(q.x,q.y),1.0))*0.55*grid);"
    "  if(site>0.5&&A.y<0.5&&fx<2.5) c*=0.72+0.28*clamp(wp.y/1.4,0.0,1.0);"  // site: soft contact shadow at the foot of walls
    "  if(fx>1.5&&site<0.5&&wp.z<-9.0){ vec2 dd=vec2(wp.x,wp.y-2.6); c+=lineCol*0.22*exp(-dot(dd,dd)/12.0); }"
    "  if(fx>2.5&&site<0.5&&N.y>0.9){ vec3 R=reflect(-V,N); float t=(-10.86-wp.z)/min(R.z,-0.01); vec3 h=wp+R*t; vec3 rf=vec3(0.0);"  // High, aim rooms: polished floor mirrors the board frame, the wall edge and the targets
    "   rf+=neonCol*1.2*exp(-abs(max(abs(h.x),abs(h.y-2.6))-2.72)*9.0)+neonCol*0.8*exp(-h.y*7.0)*step(abs(h.x),14.0);"
    "   for(int i=0;i<6;i++){ float k=dot(tg3[i].xyz-wp,R); rf+=tgCol*(1.0-smoothstep(tg3[i].w*0.7,tg3[i].w*1.3,length(wp+R*k-tg3[i].xyz)))*step(0.01,tg3[i].w); }"
    "   c+=rf*(0.03+0.4*pow(1.0-max(dot(N,V),0.0),4.0))*step(R.z,-0.01); } }"
    " if(headLine>0.5&&abs(N.y)<0.5&&emissive<0.5){ float hd=abs(wp.y-camPos.y)/fwidth(wp.y); c=mix(c,vec3(1.0,0.85,0.2),(1.0-min(hd/1.5,1.0))*0.8); }"  // head-height line on walls
    " if(fx>1.5) c=mix(c,fogCol,site>0.5?clamp((length(camPos-wp)-14.0)/60.0,0.0,0.35)*(site>1.5?0.35:1.0):clamp((length(camPos-wp)-6.0)/28.0,0.0,0.7));"  // distance fog
    " if(fx>1.5){ c*=1.1; c=c*(2.51*c+0.03)/(c*(2.43*c+0.59)+0.14); c=mix(vec3(dot(c,vec3(0.3,0.59,0.11))),c,mix(1.08,1.24,val));"  // filmic tone curve: deeper shadows, soft highlights
    "  if(val>0.5) c=mix(c*vec3(0.84,1.04,1.12)+vec3(0.02,0.035,0.045),c*vec3(1.03,1.01,0.97),smoothstep(0.1,0.65,dot(c,vec3(0.3,0.59,0.11)))); }"  // teal shade, warm light
    " c+=col.rgb*max(emissive-0.75,0.0)*6.0*hdr;"  // glowing parts go past 1.0 so the bloom pass picks them up
    " o=vec4(c,col.a); }\n";

// Post: the 3D scene goes to a 4x MSAA half-float buffer (so MSAA also works when the picture is stretched), then bloom, vignette, dither.
static const char *BLOOM_FS =
    "#version 330\nin vec2 fragTexCoord; uniform sampler2D texture0; uniform vec2 px; uniform float mode; out vec4 o;\n"
    "void main(){ vec3 s=vec3(0.0); vec2 u=fragTexCoord;"
    " if(mode<1.5){ for(int x=-1;x<=1;x+=2) for(int y=-1;y<=1;y+=2){ vec3 t=texture(texture0,u+vec2(x,y)*px).rgb; s+=mode<0.5?min(max(t-1.0,0.0),4.0):t; } s*=0.25; }" // down, the first time only what is brighter than white
    " else { for(int x=-1;x<=1;x++) for(int y=-1;y<=1;y++) s+=texture(texture0,u+vec2(x,y)*px).rgb*float((2-abs(x))*(2-abs(y)))/16.0; }" // up
    " o=vec4(s,1.0); }\n";
static const char *POST_FS =
    "#version 330\nin vec2 fragTexCoord; uniform sampler2D texture0; uniform sampler2D bloom; uniform float hurt; uniform float vig; out vec4 o;\n"
    "void main(){ vec2 u=fragTexCoord; vec3 c=texture(texture0,u).rgb+texture(bloom,u).rgb*0.55;"
    " c+=max(max(c.r,max(c.g,c.b))-1.0,0.0)*0.3;" // the hottest parts burn to white
    " float v=smoothstep(0.38,0.85,length((u-0.5)*vec2(1.0,0.85))); c*=1.0-vig*v; c=mix(c,vec3(0.55,0.0,0.02),v*hurt);" // soft vignette, red when you are hit or low
    " c+=(fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453)-0.5)/255.0;" // dither: no bands in the sky
    " o=vec4(c,1.0); }\n";
#define NBL 6
static Shader blurSh, postSh;
static int pxLoc, bmLoc, bloomLoc, hurtLoc, vigLoc, hdrLoc;
static RenderTexture msRT, sceneRT, blRT[NBL]; // msRT: renderbuffers only, texture holds just the size
static unsigned msBuf[2];
void *glfwGetProcAddress(const char *name);
static RenderTexture hdr_rt(int w, int h) {
    RenderTexture r = {rlLoadFramebuffer(), {0, w, h, 1, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16}, {0}};
    r.texture.id = rlLoadTexture(NULL, w, h, r.texture.format, 1);
    rlFramebufferAttach(r.id, r.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    SetTextureFilter(r.texture, TEXTURE_FILTER_BILINEAR), SetTextureWrap(r.texture, TEXTURE_WRAP_CLAMP);
    return r;
}
static int post_size(int W, int H) { // (re)makes the buffers for this size; 0 = this GPU can't, draw straight to the screen
    static int bad;
    if (bad || (msRT.id && msRT.texture.width == W && msRT.texture.height == H)) return !bad;
    void (*gen)(int, unsigned *) = glfwGetProcAddress("glGenRenderbuffers"), (*del)(int, const unsigned *) = glfwGetProcAddress("glDeleteRenderbuffers"), (*bind)(unsigned, unsigned) = glfwGetProcAddress("glBindRenderbuffer");
    void (*store)(unsigned, int, unsigned, int, int) = glfwGetProcAddress("glRenderbufferStorageMultisample"); // rlgl has no multisampled buffers
    if (!gen || !del || !bind || !store) return bad = 1, 0;
    if (!postSh.id) {
        blurSh = LoadShaderFromMemory(NULL, BLOOM_FS), postSh = LoadShaderFromMemory(NULL, POST_FS);
        pxLoc = GetShaderLocation(blurSh, "px"), bmLoc = GetShaderLocation(blurSh, "mode"), bloomLoc = GetShaderLocation(postSh, "bloom"), hurtLoc = GetShaderLocation(postSh, "hurt"), vigLoc = GetShaderLocation(postSh, "vig");
    }
    if (msRT.id) {
        rlUnloadFramebuffer(msRT.id), del(2, msBuf), UnloadRenderTexture(sceneRT); // deleting an already deleted name is a no-op in GL
        for (int i = 0; i < NBL; i++) UnloadRenderTexture(blRT[i]);
    }
    gen(2, msBuf);
    bind(0x8D41, msBuf[0]), store(0x8D41, 4, 0x881A, W, H); // GL_RENDERBUFFER, RGBA16F
    bind(0x8D41, msBuf[1]), store(0x8D41, 4, 0x81A6, W, H), bind(0x8D41, 0); // DEPTH_COMPONENT24
    msRT = (RenderTexture){rlLoadFramebuffer(), {0, W, H, 1, 0}, {0}};
    rlFramebufferAttach(msRT.id, msBuf[0], RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_RENDERBUFFER, 0), rlFramebufferAttach(msRT.id, msBuf[1], RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);
    sceneRT = hdr_rt(W, H);
    for (int i = 0; i < NBL; i++) blRT[i] = hdr_rt((int)fmaxf(1, W >> (i + 1)), (int)fmaxf(1, H >> (i + 1)));
    bad = !rlFramebufferComplete(msRT.id) || !rlFramebufferComplete(sceneRT.id);
    rlDisableFramebuffer();
    return !bad;
}
static void post_pass(Texture src, RenderTexture dst, float mode) {
    Vector2 px = {(mode < 1.5f ? 0.5f : 1.0f) / src.width, (mode < 1.5f ? 0.5f : 1.0f) / src.height};
    if (mode < 1.5f) px = Vector2Scale(px, 2);
    BeginTextureMode(dst);
    if (mode > 1.5f) BeginBlendMode(BLEND_ADDITIVE); // adds onto the finer level
    BeginShaderMode(blurSh);
    SetShaderValue(blurSh, pxLoc, &px, SHADER_UNIFORM_VEC2), SetShaderValue(blurSh, bmLoc, &mode, SHADER_UNIFORM_FLOAT);
    DrawTexturePro(src, (Rectangle){0, 0, (float)src.width, (float)-src.height}, (Rectangle){0, 0, (float)dst.texture.width, (float)dst.texture.height}, (Vector2){0, 0}, 0, WHITE);
    EndShaderMode();
    if (mode > 1.5f) EndBlendMode();
    EndTextureMode();
}
static void post_bloom(void) { // resolve the MSAA buffer, then blur down and back up
    rlBindFramebuffer(RL_READ_FRAMEBUFFER, msRT.id), rlBindFramebuffer(RL_DRAW_FRAMEBUFFER, sceneRT.id);
    rlBlitFramebuffer(0, 0, msRT.texture.width, msRT.texture.height, 0, 0, msRT.texture.width, msRT.texture.height, 0x4000); // color
    rlDisableFramebuffer();
    for (int i = 0; i < NBL; i++) post_pass(i ? blRT[i - 1].texture : sceneRT.texture, blRT[i], i > 0);
    for (int i = NBL - 1; i > 0; i--) post_pass(blRT[i].texture, blRT[i - 1], 2);
}
static void post_draw(int W, int H, float hurt) {
    float vig = VHUD ? 0 : 0.3f; // darker corners, not in the Valorant style
    BeginShaderMode(postSh);
    SetShaderValue(postSh, hurtLoc, &hurt, SHADER_UNIFORM_FLOAT), SetShaderValue(postSh, vigLoc, &vig, SHADER_UNIFORM_FLOAT), SetShaderValueTexture(postSh, bloomLoc, blRT[0].texture);
    DrawTexturePro(sceneRT.texture, (Rectangle){0, 0, (float)W, (float)-H}, (Rectangle){0, 0, (float)W, (float)H}, (Vector2){0, 0}, 0, WHITE);
    EndShaderMode();
}

// Soft sprites for flashes, sparks, smoke and fire: one textured quad, spanned by two half-axes
static Texture glowT, starT;
static Vector3 camR, camU, camF; // camera axes this frame
static void make_sprites(void) {
    Image g = GenImageColor(64, 64, BLANK), s = GenImageColor(128, 128, BLANK);
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        float u = (x - 63.5f) / 64, v = (y - 63.5f) / 64, r = sqrtf(u * u + v * v), a = atan2f(v, u), f = Clamp(1 - r, 0, 1);
        if (x < 64 && y < 64) { float r2 = Clamp(1 - Vector2Length((Vector2){(x - 31.5f) / 32, (y - 31.5f) / 32}), 0, 1); ImageDrawPixel(&g, x, y, Fade(WHITE, r2 * r2 * (3 - 2 * r2))); }
        float ray = powf(fabsf(cosf(a * 2.5f)), 6) * (0.75f + 0.25f * sinf(a * 3 + 1)); // five uneven tongues round a hot core
        ImageDrawPixel(&s, x, y, Fade(WHITE, Clamp(f * f * f * 1.6f + ray * f * f * 1.1f, 0, 1)));
    }
    glowT = LoadTextureFromImage(g), starT = LoadTextureFromImage(s);
    SetTextureFilter(glowT, TEXTURE_FILTER_BILINEAR), SetTextureFilter(starT, TEXTURE_FILTER_BILINEAR);
    UnloadImage(g), UnloadImage(s);
}
static void sprites(int on, int add) { // on: see-through quads that don't write depth; add: light (adds up), else smoke
    if (on) { BeginBlendMode(add ? BLEND_ADDITIVE : BLEND_ALPHA), rlDrawRenderBatchActive(), rlDisableDepthMask(), rlDisableBackfaceCulling(); return; }
    rlDrawRenderBatchActive(), EndBlendMode(), rlEnableDepthMask(), rlEnableBackfaceCulling();
}
static void sprite(Texture t, Vector3 p, Vector3 x, Vector3 y, Color c) {
    rlSetTexture(t.id), rlBegin(RL_QUADS), rlColor4ub(c.r, c.g, c.b, c.a);
    for (int i = 0; i < 4; i++) {
        int sx = i == 1 || i == 2 ? 1 : -1, sy = i > 1 ? 1 : -1;
        rlTexCoord2f(0.5f + 0.5f * sx, 0.5f + 0.5f * sy), rlVertex3f(p.x + sx * x.x + sy * y.x, p.y + sx * x.y + sy * y.y, p.z + sx * x.z + sy * y.z);
    }
    rlEnd(), rlSetTexture(0);
}
static void glow(Vector3 p, float r, Color c) { sprite(glowT, p, Vector3Scale(camR, r), Vector3Scale(camU, r), c); }
static void streak3(Vector3 a, Vector3 b, float w, Color c) { // soft line of light from a to b
    Vector3 d = Vector3Scale(Vector3Subtract(b, a), 0.5f);
    sprite(glowT, Vector3Add(a, d), Vector3Scale(Vector3Normalize(Vector3CrossProduct(d, camF)), w), d, c);
}

static int shadowPass, skyLoc, sunLoc; // shadowPass: drawing the depth map from the sun, skip what casts nothing
static int flashLoc, surfLoc, lineLoc, fogLoc, siteLoc, shOnLoc, headLoc, roughLoc, wpnLoc, paintLoc, paint2Loc, nrmLoc, gridLoc;
static int olLoc, olColLoc, valLoc;
static void outline(int on, int W, int H) { // Valorant style: enemies get a red edge. Draw them once with this on: only the back faces, swollen by 2 px
    Vector2 o = {on ? 4.0f / W : 0, on ? 4.0f / H : 0};
    static const Vector3 EC[3] = {{1.25f, 0.16f, 0.2f}, {0.95f, 0.22f, 1.35f}, {1.3f, 1.15f, 0.1f}}; // red, purple, yellow
    SetShaderValue(sh, olLoc, &o, SHADER_UNIFORM_VEC2), SetShaderValue(sh, olColLoc, &EC[S.edgeCol], SHADER_UNIFORM_VEC3);
    rlDrawRenderBatchActive(), rlSetCullFace(on ? RL_CULL_FACE_FRONT : RL_CULL_FACE_BACK);
    if (on) rlDisableDepthMask(); // so the body then covers every inner edge and only the outer one stays
    else rlEnableDepthMask();
}
static void set_em(float e) { SetShaderValue(sh, emLoc, &e, SHADER_UNIFORM_FLOAT); }
static int albLoc, growLoc;
enum { MT_SANDBLK, MT_SAND, MT_WOOD, MT_CONCRETE, MT_ASPHALT, MT_BRICK, MT_PAVE, MT_PLASTER, MT_CONT, NMT };
static Model matCube[NMT]; // unit cube per map material (albedo in texture0)
static const float MT_TILE_[NMT] = {1 / 3.0f, 1 / 4.0f, 1 / 1.6f, 1 / 3.0f, 1 / 4.0f, 1 / 1.8f, 1 / 3.0f, 1 / 2.5f, 1 / 2.4f}; // 1 / meters one texture covers
#define MT_TILE(m) (MT_TILE_[m] * (PAINT && (m) == MT_PLASTER ? 0.5f : 1))
static void set_rough(float f) { SetShaderValue(sh, roughLoc, &f, SHADER_UNIFORM_FLOAT); } // 0 glossy .. 1 matte
static void set_surf(float f) { SetShaderValue(sh, surfLoc, &f, SHADER_UNIFORM_FLOAT), set_rough(f > 0.5f ? 0.92f : 0.6f); } // room surfaces are matte
static void set_bones(int on) { // meshes drawn next bend with their boneMatrices, on the graphics card
    static int loc = -2;
    if (loc == -2) loc = GetShaderLocation(sh, "bones");
    float f = (float)on;
    SetShaderValue(sh, loc, &f, SHADER_UNIFORM_FLOAT);
}
static void set_nrm(float f) { // 1: normal map, 2: hands (normal map, plus a mask in texture1: how much of the colour setting it takes, roughness)
    SetShaderValue(sh, nrmLoc, &f, SHADER_UNIFORM_FLOAT); }
static void box(Vector3 p, Vector3 size, Color c) { DrawModelEx(cube, p, (Vector3){0, 1, 0}, 0, size, c); }
static void ball(Vector3 p, float r, Color c) { DrawModelEx(S.quality >= 2 ? sphere : sphereLo, p, (Vector3){0, 1, 0}, 0, (Vector3){r, r, r}, c); }
static void cylz(float x, float y, float zFront, float len, float r, Color c) { // cylinder along +z from zFront
    DrawModelEx(cyl, (Vector3){x, y, zFront}, (Vector3){1, 0, 0}, 90, (Vector3){r, len, r}, c);
}

// ---------- site map: original attack-site layout (meters), spawn south, site north through two doors ----------
typedef struct { Vector3 c, s; int k; float yaw; } Blk; // center, size, kind: 0 wall (crate if under 4 m), 1 shipping container, 2 barrels, 3 low stone wall, 4 raised floor or step, 5 roof; yaw: turned about y, radians
static const Blk MAP_DUST[] = {
    {{-15.3f, 3, -2}, {0.6f, 6, 40.6f}}, {{15.3f, 3, -2}, {0.6f, 6, 40.6f}}, {{0, 3, -22.3f}, {31, 6, 0.6f}}, {{0, 3, 18.3f}, {31, 6, 0.6f}}, // outer walls
    {{-12, 3, 2}, {6, 6, 1}}, {{-1, 3, 2}, {10, 6, 1}}, {{11, 3, 2}, {8, 6, 1}}, // divider: main door x -9..-6, mid door x 4..7
    {{-4, 3, 6}, {0.6f, 6, 8}}, {{1.5f, 3, 9}, {7, 6, 0.6f}},                  // main hallway wall, spawn wall
    {{6, 1.05f, 11}, {2.2f, 2.1f, 2.2f}}, {{-12, 1.05f, 13}, {2, 2.1f, 2}},       // spawn crates
    {{-6, 1.05f, -6}, {2.2f, 2.1f, 2.2f}}, {{-9, 1.75f, -13}, {2.6f, 3.5f, 2.6f}}, {{3, 1.75f, -9}, {2.2f, 3.5f, 2.2f}}, {{0.8f, 1.05f, -9}, {2.2f, 2.1f, 2.2f}},
    {{8, 3, -15}, {1.6f, 6, 1.6f}}, {{12, 3, -8}, {6, 6, 0.6f}}, {{-2, 1.05f, -17}, {6, 2.1f, 0.8f}}, {{9, 1.05f, -2}, {2.2f, 2.1f, 2.2f}}, // site cover
};
static const Blk MAP_NIGHT[] = { // "Night Yard": three-door divider, tall crates hide the site angles
    {{-15.3f, 3, -2}, {0.6f, 6, 40.6f}}, {{15.3f, 3, -2}, {0.6f, 6, 40.6f}}, {{0, 3, -22.3f}, {31, 6, 0.6f}}, {{0, 3, 18.3f}, {31, 6, 0.6f}}, // outer walls
    {{-11.5f, 3, -2}, {8, 6, 1}}, {{0, 3, -2}, {8, 6, 1}}, {{11.5f, 3, -2}, {8, 6, 1}}, // divider: doors x -7.5..-4 and 4..7.5
    {{-9, 3, 9}, {0.6f, 6, 8}}, {{9, 3, 9}, {6, 6, 4}}, {{0, 1.75f, 6}, {2.6f, 3.5f, 2.6f}}, // spawn side
    {{-6, 1.75f, -8}, {2.6f, 3.5f, 2.6f}}, {{6, 1.75f, -9}, {2.6f, 3.5f, 2.6f}}, {{0, 1.05f, -17}, {5, 2.1f, 1}}, {{-11, 3, -14}, {0.6f, 6, 7}},
    {{11, 3, -15}, {0.6f, 6, 6}}, {{-3, 1.75f, -20}, {2.2f, 3.5f, 2.2f}}, {{4, 1.05f, -6}, {2.2f, 2.1f, 2.2f}}, // site cover
};
static const Blk MAP_HARBOR[] = { // "Harbor": container yard, two doors through a concrete divider, containers as cover
    {{-15.3f, 3, -2}, {0.6f, 6, 40.6f}}, {{15.3f, 3, -2}, {0.6f, 6, 40.6f}}, {{0, 3, -22.3f}, {31, 6, 0.6f}}, {{0, 3, 18.3f}, {31, 6, 0.6f}}, // outer walls
    {{-11.9f, 3, -2}, {6.8f, 6, 1}}, {{-0.25f, 3, -2}, {9.5f, 6, 1}}, {{11.65f, 3, -2}, {7.3f, 6, 1}}, // divider: doors x -8.5..-5 and 4.5..8
    {{-10, 1.6f, 8}, {2.4f, 3.2f, 6}, 1}, {{10.5f, 1.6f, 10}, {6, 3.2f, 2.4f}, 1}, {{2.5f, 0.47f, 9}, {1.4f, 0.94f, 1.4f}, 2}, {{0, 3, 6}, {6, 6, 0.6f}}, // spawn side
    {{-6, 1.6f, -9}, {2.4f, 3.2f, 6}, 1}, {{7, 1.6f, -8}, {6, 3.2f, 2.4f}, 1}, {{-10, 1.6f, -17}, {6, 3.2f, 2.4f}, 1}, {{9, 3.2f, -17}, {2.4f, 6.4f, 6}, 1}, // site containers, one stack of two
    {{-12, 0.47f, -6}, {1.4f, 0.94f, 1.4f}, 2}, {{5, 1.05f, -16}, {2.2f, 2.1f, 2.2f}}, {{-3, 1.05f, -18.5f}, {2.2f, 2.1f, 2.2f}}, {{13, 0.47f, -11}, {1.4f, 0.94f, 2.1f}, 2},
};
static const Blk MAP_TOWN[] = { // "Old Town": brick plaza, three arches into the square, houses and crates as cover
    {{-15.3f, 3, -2}, {0.6f, 6, 40.6f}}, {{15.3f, 3, -2}, {0.6f, 6, 40.6f}}, {{0, 3, -22.3f}, {31, 6, 0.6f}}, {{0, 3, 18.3f}, {31, 6, 0.6f}}, // outer walls
    {{-12.15f, 3, 0}, {6.3f, 6, 1}}, {{-3.75f, 3, 0}, {4.5f, 6, 1}}, {{3.75f, 3, 0}, {4.5f, 6, 1}}, {{12.15f, 3, 0}, {6.3f, 6, 1}}, // divider: arches x -9..-6, -1.5..1.5, 6..9
    {{0, 3, 8}, {5, 6, 0.6f}}, {{-10, 1.05f, 10}, {2.2f, 2.1f, 2.2f}}, {{11, 3, 11}, {4, 6, 4}}, {{-12, 0.47f, 4}, {1.4f, 0.94f, 1.4f}, 2}, // spawn side
    {{-7, 3, -8}, {3, 6, 3}}, {{9, 3, -14}, {3, 6, 4}}, {{5.2f, 1.05f, -8}, {2.2f, 2.1f, 2.2f}}, {{-4, 1.05f, -16.5f}, {2.2f, 2.1f, 2.2f}}, // site: two houses, crates
    {{2, 0.6f, -19}, {5, 1.2f, 0.6f}, 3}, {{-12, 0.6f, -12}, {0.6f, 1.2f, 6}, 3}, {{12, 0.47f, -5}, {1.4f, 0.94f, 1.4f}, 2},
};
static const float SPOTS_HARBOR[][2] = {{-6, -13}, {-9.5f, -14}, {-13, -9}, {7, -11}, {2.5f, -5}, {12, -14}, {11, -20}, {-6, -20}, {0, -20}, {-13, -20}, {1, -10}, {13, -5}};
static const float SPOTS_TOWN[][2] = {{-7, -11}, {-9, -12}, {-13, -6}, {7, -14}, {9, -10}, {12, -19}, {-4, -19}, {0, -14}, {5, -11}, {-1, -6}, {13, -3}, {-9, -20}};
static const float SPOTS_NIGHT[][2] = {{-6, -10.5f}, {6, -11}, {-13, -12}, {13, -13}, {-5, -20}, {0, -19}, {9, -19}, {-9, -5}, {2, -7.5f}, {13, -5}, {-13, -20}, {8, -14}};
static const float SPOTS_DUST[][2] = {{-6, -8.2f}, {-11.5f, -13}, {-9, -16.5f}, {3, -11.5f}, {0.8f, -11}, {12, -10.5f}, {8, -17.5f}, {-2, -19}, {13.5f, -3}, {-13.5f, -1}, {9, -4}, {4, -20}, {-13, -20}};
typedef struct { const Blk *b; int n; const float (*sp)[2]; int ns; Vector3 spawn, spawn2; Vector2 site; const Theme *th; int mWall, mSide, mFloor; Color tint; Vector2 door[2], via[2]; float lane[2]; const VMap *v; int nOut; } MapDef; // v: a Valorant layout, vm_build() fills in the rest; nOut: walls of the outer outline
// spawn2: arena joiner; site: 6x6 m bomb site center; tint: light on the photo materials; bomb rotators: lane x on the spawn side -> door (2 m past it) -> via -> bomb
#define NA(a) (int)(sizeof(a) / sizeof(a[0]))
static const Theme TH_HARBOR = {{190, 190, 192, 255}, {176, 176, 180, 255}, {120, 120, 124, 255}, {150, 172, 200, 255}, {200, 200, 204, 255}, {255, 170, 60, 255}, {0, 0, 0, 0}, {168, 182, 198, 255}, {240, 244, 255, 255}, 3}; // overcast
static const Theme TH_TOWN = {{200, 150, 120, 255}, {190, 160, 130, 255}, {150, 120, 100, 255}, {236, 168, 120, 255}, {214, 190, 160, 255}, {255, 150, 60, 255}, {0, 0, 0, 0}, {214, 172, 146, 255}, {255, 220, 180, 255}, 4}; // late afternoon
static const Theme TH_SPLIT = {{214, 220, 224, 255}, {196, 206, 212, 255}, {126, 134, 142, 255}, {96, 156, 214, 255}, {220, 226, 230, 255}, {40, 200, 190, 255}, {0, 0, 0, 0}, {178, 204, 224, 255}, {255, 246, 226, 255}, 1};
static const Theme TH_CORRODE = {{204, 192, 172, 255}, {186, 172, 152, 255}, {140, 132, 120, 255}, {122, 158, 178, 255}, {214, 200, 180, 255}, {230, 110, 60, 255}, {0, 0, 0, 0}, {204, 206, 196, 255}, {255, 232, 196, 255}, 2};
static const Theme TH_HAVEN = {{226, 204, 172, 255}, {206, 178, 146, 255}, {152, 134, 112, 255}, {110, 170, 222, 255}, {226, 206, 176, 255}, {220, 80, 60, 255}, {0, 0, 0, 0}, {206, 214, 218, 255}, {255, 238, 204, 255}, 0};
static const Theme TH_SALT = {{222, 226, 230, 255}, {206, 214, 222, 255}, {170, 166, 156, 255}, {92, 160, 224, 255}, {226, 226, 224, 255}, {44, 112, 190, 255}, {0, 0, 0, 0}, {194, 214, 228, 255}, {255, 248, 230, 255}, 1}; // sea light
static const Theme TH_IRON = {{186, 176, 172, 255}, {172, 160, 154, 255}, {118, 116, 118, 255}, {146, 160, 178, 255}, {196, 188, 184, 255}, {224, 122, 40, 255}, {0, 0, 0, 0}, {178, 182, 188, 255}, {250, 240, 228, 255}, 3}; // thin cloud
static const Theme TH_SUN = {{226, 196, 150, 255}, {212, 180, 136, 255}, {198, 172, 132, 255}, {104, 164, 220, 255}, {230, 204, 162, 255}, {178, 60, 40, 255}, {0, 0, 0, 0}, {224, 208, 182, 255}, {255, 238, 206, 255}, 0}; // desert noon
static const Theme TH_RELAY = {{208, 218, 228, 255}, {190, 202, 214, 255}, {130, 138, 148, 255}, {120, 168, 220, 255}, {214, 222, 230, 255}, {40, 196, 214, 255}, {0, 0, 0, 0}, {196, 212, 228, 255}, {246, 250, 255, 255}, 2}; // mountain air
static const Theme TH_VANE = {{220, 214, 190, 255}, {202, 192, 164, 255}, {140, 146, 118, 255}, {120, 176, 216, 255}, {222, 214, 188, 255}, {196, 154, 40, 255}, {0, 0, 0, 0}, {204, 216, 210, 255}, {255, 244, 214, 255}, 1};
static const Theme TH_TERR = {{214, 180, 168, 255}, {196, 166, 158, 255}, {140, 132, 130, 255}, {208, 158, 150, 255}, {218, 190, 176, 255}, {190, 64, 128, 255}, {0, 0, 0, 0}, {222, 190, 178, 255}, {255, 224, 196, 255}, 4}; // evening
static const float SKY_WET[6] = {0, 0, 0.7f, 1, 0, 1}, SKY_EXPO[6] = {1, 1.05f, 1.1f, 1.2f, 1, 2.6f}; // puddles under cloud and at night; exposure
static const Color PSKY[6][7] = { // Valorant style, the colours of each sky: sun, shade, more of it from above, zenith, horizon, lit cloud, shaded cloud. Set so that brightness, saturation and tint match the recordings
    {{196, 184, 152}, {150, 138, 140}, {52, 58, 72}, {82, 158, 232}, {192, 226, 244}, {255, 252, 244}, {178, 206, 234}},
    {{192, 186, 160}, {148, 141, 145}, {52, 60, 76}, {74, 156, 236}, {188, 226, 246}, {255, 254, 248}, {174, 204, 236}},
    {{198, 180, 144}, {150, 137, 139}, {54, 56, 68}, {104, 170, 224}, {214, 228, 230}, {255, 248, 232}, {190, 204, 222}},
    {{168, 170, 166}, {160, 156, 162}, {62, 68, 78}, {124, 176, 218}, {206, 224, 234}, {248, 250, 252}, {188, 204, 224}},
    {{210, 164, 124}, {150, 130, 152}, {58, 54, 78}, {104, 134, 214}, {250, 196, 172}, {255, 226, 206}, {196, 156, 196}},
    {{112, 126, 152}, {76, 86, 120}, {34, 42, 62}, {18, 30, 78}, {58, 78, 140}, {112, 134, 190}, {52, 66, 122}},
};
static MapDef MAPS[NMAPS] = {
    {MAP_DUST, NA(MAP_DUST), SPOTS_DUST, NA(SPOTS_DUST), {0, 0, 15}, {4, 0, -20}, {0, -13}, &THEMES[6], MT_SANDBLK, MT_SANDBLK, MT_SAND, {255, 246, 232, 255}, {{-7.5f, 2}, {5.5f, 2}}, {{-7.5f, 0}, {5.5f, -12}}, {-7.5f, 7.6f}},
    {MAP_NIGHT, NA(MAP_NIGHT), SPOTS_NIGHT, NA(SPOTS_NIGHT), {0, 0, 15}, {4, 0, -20}, {0, -12}, &THEMES[7], MT_CONCRETE, MT_CONCRETE, MT_ASPHALT, {118, 126, 160, 255}, {{-5.75f, -2}, {5.75f, -2}}, {{-5.75f, -4}, {8, -12}}, {-5.75f, 5.2f}},
    {MAP_HARBOR, NA(MAP_HARBOR), SPOTS_HARBOR, NA(SPOTS_HARBOR), {0, 0, 15}, {4, 0, -20}, {0, -13}, &TH_HARBOR, MT_CONCRETE, MT_CONCRETE, MT_ASPHALT, {226, 228, 232, 255}, {{-6.75f, -2}, {6.25f, -2}}, {{-3.5f, -5}, {3, -5.5f}}, {-6.75f, 6.25f}},
    {MAP_TOWN, NA(MAP_TOWN), SPOTS_TOWN, NA(SPOTS_TOWN), {0, 0, 15}, {4, 0, -20}, {0, -12}, &TH_TOWN, MT_BRICK, MT_PLASTER, MT_PAVE, {250, 232, 214, 255}, {{-7.5f, 0}, {7.5f, 0}}, {{-4, -4}, {2, -3}}, {-7.5f, 7.5f}},
    {.th = &TH_SPLIT, .mWall = MT_CONCRETE, .mSide = MT_PLASTER, .mFloor = MT_ASPHALT, .tint = {236, 242, 246, 255}, .v = &VM_SPLIT},
    {.th = &TH_CORRODE, .mWall = MT_SANDBLK, .mSide = MT_CONCRETE, .mFloor = MT_PAVE, .tint = {236, 228, 214, 255}, .v = &VM_CORRODE},
    {.th = &TH_HAVEN, .mWall = MT_PLASTER, .mSide = MT_SANDBLK, .mFloor = MT_PAVE, .tint = {255, 240, 218, 255}, .v = &VM_HAVEN},
    {.th = &TH_SALT, .mWall = MT_PLASTER, .mSide = MT_PLASTER, .mFloor = MT_PAVE, .tint = {246, 246, 244, 255}, .v = &VM_SALTWORKS},
    {.th = &TH_IRON, .mWall = MT_BRICK, .mSide = MT_CONCRETE, .mFloor = MT_ASPHALT, .tint = {236, 230, 224, 255}, .v = &VM_IRONYARD},
    {.th = &TH_SUN, .mWall = MT_SANDBLK, .mSide = MT_PLASTER, .mFloor = MT_SAND, .tint = {255, 244, 226, 255}, .v = &VM_SUNKEEP},
    {.th = &TH_RELAY, .mWall = MT_CONCRETE, .mSide = MT_CONCRETE, .mFloor = MT_ASPHALT, .tint = {234, 240, 246, 255}, .v = &VM_RELAY},
    {.th = &TH_VANE, .mWall = MT_PLASTER, .mSide = MT_BRICK, .mFloor = MT_PAVE, .tint = {250, 244, 228, 255}, .v = &VM_VANE},
    {.th = &TH_TERR, .mWall = MT_BRICK, .mSide = MT_PLASTER, .mFloor = MT_PAVE, .tint = {250, 232, 222, 255}, .v = &VM_TERRACE},
};
#define MD (&MAPS[S.siteMap])
#define MAP (MD->b)
#define NMAP (FNITE ? 0 : MD->n) // Creative: open ground, only built pieces
#define BOT_SPOTS (MD->sp)
#define NSPOTS (MD->ns)
#define SITE_SPAWN (MD->spawn)
static int siteI; // Valorant layouts: which plant site this round is about
static Vector2 vm_at(const VMap *v, float px, float py) { return (Vector2){(512 - py) * v->s, (px - 512) * v->s}; } // minimap to world: attackers start south, the A side is east
static Blk vm_bar(Vector2 p, Vector2 q, float w, float h0, float h1, int k) { // upright bar w thick from p to q
    float dx = q.x - p.x, dz = q.y - p.y, l = hypotf(dx, dz);
    Blk b = {{(p.x + q.x) / 2, (h0 + h1) / 2, (p.y + q.y) / 2}, {l, h1 - h0, w}, k, atan2f(-dz, dx)};
    if (fabsf(dx) < 0.01f) b.s.x = w, b.s.z = l, b.yaw = 0; // along an axis: a plain box
    else if (fabsf(dz) < 0.01f) b.yaw = 0;
    return b;
}
static void sm_size(RenderTexture2D *r, int n) { // sun shadow map: depth only, n x n px. 2048 is about 2.5 cm a texel over the small maps
    static int bad;
    if (bad || r->texture.width == n) return;
    if (r->id) rlUnloadTexture(r->depth.id), rlUnloadFramebuffer(r->id);
    r->id = rlLoadFramebuffer(), r->texture.width = r->texture.height = n;
    if (!r->id) { bad = 1; return; }
    rlEnableFramebuffer(r->id);
    r->depth = (Texture2D){rlLoadTextureDepth(n, n, false), n, n, 1, 19};
    rlFramebufferAttach(r->id, r->depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    if (!rlFramebufferComplete(r->id)) r->id = 0, bad = 1; // no shadows on this GPU
    rlDisableFramebuffer();
}
// ---- quality "Realistic": the C side (shader and sky data: real.h) ----
static void load_soldier(void);
static int camoLoc, realLoc, pntLoc, sunDLoc, sunELoc, shcLoc, wetLoc, expoLoc, skyTLoc, noiseLoc, skyNow = -1;
static Texture noiseTex, skyTex, matPic[3][NMT][2]; // per material: colour, relief. [0] the simple look, [1] scanned, [2] painted
static Texture pic(const unsigned char *b, const unsigned char *e) {
    Image im = LoadImageFromMemory(".jpg", b, (int)(e - b));
    Texture2D t = LoadTextureFromImage(im);
    UnloadImage(im), GenTextureMipmaps(&t), SetTextureFilter(t, TEXTURE_FILTER_ANISOTROPIC_16X), SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    return t;
}
static Vector3 sun_dir(void) { // where the light comes from: shadows, shading
    if (!REAL) return Vector3Normalize((Vector3){0.55f, 0.8f, 0.3f});
    const float *d = SKIES[THEME->sky].dir;
    return (Vector3){d[0], d[1], d[2]};
}
static void real_frame(int on) { // once a frame: the right pictures on the map materials, this map's sky on slot 11
    static int cur;
    if (REAL + PAINT != cur) {
        cur = REAL + PAINT;
#define MTS(p, s) p##_sandblk##s, p##_sand##s, p##_wood##s, p##_concrete##s, p##_asphalt##s, p##_brick##s, p##_pave##s, p##_plaster##s, p##_cont##s
        const unsigned char *b[] = {MTS(rc, ), MTS(rn, ), MTS(pc, ), MTS(pn, )}, *e[] = {MTS(rc, _end), MTS(rn, _end), MTS(pc, _end), MTS(pn, _end)};
#undef MTS
        for (int i = 0; i < NMT; i++) {
            MaterialMap *m = matCube[i].materials[0].maps;
            if (!matPic[0][i][0].id) matPic[0][i][0] = m[MATERIAL_MAP_ALBEDO].texture;
            for (int k = 0; cur && !matPic[cur][i][0].id && k < 2; k++) matPic[cur][i][!k] = pic(b[i + (2 * cur - 1 - k) * NMT], e[i + (2 * cur - 1 - k) * NMT]);
            m[MATERIAL_MAP_ALBEDO].texture = matPic[cur][i][0], m[MATERIAL_MAP_NORMAL].texture = matPic[cur][i][1];
        }
    }
    static int once;
    if (cur && !once) once = 1, load_soldier();
    int k = THEME->sky, slot = 11, slotN = 12, pk = PAINT ? 6 : k;
    float f = (float)on, wet = PAINT ? 0 : SKY_WET[k], ex = SKY_EXPO[k], pt = on && PAINT;
    SetShaderValue(sh, realLoc, &f, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, pntLoc, &pt, SHADER_UNIFORM_FLOAT);
    if (!on) return;
    if (!noiseTex.id) {
        Image im = GenImagePerlinNoise(256, 256, 0, 0, 6);
        noiseTex = LoadTextureFromImage(im), UnloadImage(im), GenTextureMipmaps(&noiseTex), SetTextureFilter(noiseTex, TEXTURE_FILTER_TRILINEAR), SetTextureWrap(noiseTex, TEXTURE_WRAP_MIRROR_REPEAT);
    }
    if (pk != skyNow) {
        const unsigned char *b[] = {sky0, sky1, sky2, sky3, sky4, sky5, psky}, *e[] = {sky0_end, sky1_end, sky2_end, sky3_end, sky4_end, sky5_end, psky_end};
        if (skyTex.id) UnloadTexture(skyTex);
        skyTex = pic(b[pk], e[pk]), skyNow = pk;
        SetTextureFilter(skyTex, TEXTURE_FILTER_TRILINEAR), rlTextureParameters(skyTex.id, RL_TEXTURE_WRAP_T, RL_TEXTURE_WRAP_CLAMP);
    }
    Vector3 pl[7]; // sun, then shc
    for (int i = 0; i < 7; i++) {
        const unsigned char *c = &PSKY[k][i].r;
        for (int j = 0; j < 3; j++) (&pl[i].x)[j] = powf(c[j] / 255.0f, 2.2f) * (i == 0 ? 0.86f * PI : i < 3 ? 0.86f / 1.6f : 1);
    }
    SetShaderValue(sh, sunDLoc, SKIES[k].dir, SHADER_UNIFORM_VEC3), SetShaderValue(sh, sunELoc, PAINT ? &pl[0].x : SKIES[k].sun, SHADER_UNIFORM_VEC3), SetShaderValue(sh, wetLoc, &wet, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, expoLoc, &ex, SHADER_UNIFORM_FLOAT);
    SetShaderValueV(sh, shcLoc, PAINT ? (const void *)&pl[1] : SKIES[k].sh, SHADER_UNIFORM_VEC3, PAINT ? 6 : 9);
    rlEnableShader(sh.id), rlActiveTextureSlot(11), rlEnableTexture(skyTex.id), rlSetUniform(skyTLoc, &slot, SHADER_UNIFORM_INT, 1);
    rlActiveTextureSlot(12), rlEnableTexture(noiseTex.id), rlSetUniform(noiseLoc, &slotN, SHADER_UNIFORM_INT, 1), rlActiveTextureSlot(0);
}
static void vm_build(MapDef *m) { // outlines become walls, ramps become steps
    const VMap *v = m->v;
    const float T = 0.5f; // wall thickness
    int n = 0, cap = 1024, poly = 0;
    Blk *b = malloc(cap * sizeof *b);
    for (const short *w = v->edge; *w != -2; w++, poly++) {
        int c = 0;
        while (w[2 * c] != -1) c++;
        for (int i = 0; i < c && n < cap; i++) { // the solid side is on the left of every edge
            const short *o = &w[2 * ((i + c - 1) % c)], *a = &w[2 * i], *e = &w[2 * ((i + 1) % c)], *f = &w[2 * ((i + 2) % c)];
            Vector2 p = vm_at(v, a[0], a[1]), q = vm_at(v, e[0], e[1]), d = Vector2Normalize(Vector2Subtract(q, p)), s = {d.y * T / 2, -d.x * T / 2};
            if ((a[0] - o[0]) * (e[1] - a[1]) > (a[1] - o[1]) * (e[0] - a[0])) p = Vector2Subtract(p, Vector2Scale(d, T)); // inside corner: both walls run on to close it
            if ((e[0] - a[0]) * (f[1] - e[1]) > (e[1] - a[1]) * (f[0] - e[0])) q = Vector2Add(q, Vector2Scale(d, T));
            b[n++] = vm_bar(Vector2Add(p, s), Vector2Add(q, s), T, 0, 10 + poly % 3 * 0.7f, 0);
        }
        w += 2 * c;
        if (!poly) m->nOut = n;
    }
    for (int i = 0; i < v->nmb; i++) {
        const Mb *k = &v->mb[i];
        int st = k->k >= MB_RAMPX ? (int)ceilf(fabsf(k->h1 - k->h0) / 0.25f) : 0;
        for (int j = 0; j < st && n < cap; j++) { // steps of 25 cm at most
            float f0 = (float)j / st, f1 = (j + 1.0f) / st, h = Lerp(k->h0, k->h1, (j + 0.5f) / st);
            int ax = k->k == MB_RAMPX;
            Vector2 p = vm_at(v, ax ? Lerp(k->x0, k->x1, f0) : k->x0, ax ? k->y0 : Lerp(k->y0, k->y1, f0)), q = vm_at(v, ax ? Lerp(k->x0, k->x1, f1) : k->x1, ax ? k->y1 : Lerp(k->y0, k->y1, f1));
            b[n++] = (Blk){{(p.x + q.x) / 2, h / 2, (p.y + q.y) / 2}, {fabsf(q.x - p.x), h, fabsf(q.y - p.y)}, MB_FLOOR};
        }
        if (st || n >= cap) continue;
        Vector2 p = vm_at(v, k->x0, k->y0), q = vm_at(v, k->x1, k->y1);
        b[n++] = k->w ? vm_bar(p, q, k->w * v->s, k->h0, k->h1, k->k) : (Blk){{(p.x + q.x) / 2, (k->h0 + k->h1) / 2, (p.y + q.y) / 2}, {fabsf(q.x - p.x), k->h1 - k->h0, fabsf(q.y - p.y)}, k->k};
    }
    float (*sp)[2] = malloc(v->nsp * sizeof *sp);
    for (int i = 0; i < v->nsp; i++) { Vector2 p = vm_at(v, v->sp[i][0], v->sp[i][1]); sp[i][0] = p.x, sp[i][1] = p.y; }
    Vector2 h = vm_at(v, v->duel[0], v->duel[1]), j = vm_at(v, v->duel[2], v->duel[3]);
    m->b = b, m->n = n, m->sp = (const float (*)[2])sp, m->ns = v->nsp, m->spawn = (Vector3){h.x, 0, h.y}, m->spawn2 = (Vector3){j.x, 0, j.y};
}
#define NSITE (MD->v ? MD->v->nst : 1)
static Rectangle site_rc(int i) { // plant zone, on x and z
    if (!MD->v) return (Rectangle){MD->site.x - 3, MD->site.y - 3, 6, 6};
    const SiteDef *d = &MD->v->st[i];
    Vector2 p = vm_at(MD->v, d->x0, d->y1), q = vm_at(MD->v, d->x1, d->y0);
    return (Rectangle){p.x, p.y, q.x - p.x, q.y - p.y};
}
static BoundingBox blk_bb(const Blk *b) { return (BoundingBox){Vector3Subtract(b->c, Vector3Scale(b->s, 0.5f)), Vector3Add(b->c, Vector3Scale(b->s, 0.5f))}; }
// ---------- custom map (map.glb / map.gltf / map.obj next to the exe): triangles bucketed in a 2D XZ grid so rays only test nearby ones ----------
static Model cmap;
static int cmapOk, mapLive; // mapLive: draw the custom map this frame
static const char *cmapMsg = "Put map.glb / map.gltf / map.obj next to the exe";
static char cmapBuf[96];
#define CUSTOM (S.mode == SITE && S.customMap && cmapOk)
#define GC 4.0f // grid cell size, m
#define NS 1.25f // walk-graph spacing, m
static Vector3 *mtri, *spots; // world-space triangles (3 verts each); walkable floor points of the main play area
static int ntri, nspots, gw, gh, *cellStart, *cellTri;
static float gx0, gz0;
static RayCollision grid_ray(Ray r, float maxd) {
    RayCollision best = {0};
    best.distance = maxd;
    for (float t = 0; t <= best.distance + GC;) { // from cell to cell under the ray, nearest hit wins
        Vector3 p = Vector3Add(r.position, Vector3Scale(r.direction, t));
        int cx = (int)floorf((p.x - gx0) / GC), cz = (int)floorf((p.z - gz0) / GC), c = cz * gw + cx;
        float dx = r.direction.x, dz = r.direction.z, ex = fabsf(dx) > 1e-6f ? (gx0 + (cx + (dx > 0)) * GC - r.position.x) / dx : 1e9f, ez = fabsf(dz) > 1e-6f ? (gz0 + (cz + (dz > 0)) * GC - r.position.z) / dz : 1e9f;
        t = fmaxf(t, fminf(ex, ez)) + 5e-4f; // just into the next one. The triangles overlap their cells by more than that
        if (cx < 0 || cz < 0 || cx >= gw || cz >= gh) continue;
        for (int k = cellStart[c]; k < cellStart[c + 1]; k++) {
            Vector3 *v = &mtri[3 * cellTri[k]];
            RayCollision rc = GetRayCollisionTriangle(r, v[0], v[1], v[2]);
            if (rc.hit && rc.distance < best.distance) best = rc;
        }
    }
    return best;
}
static void build_grid(Vector3 *t, int n) { // takes ownership of t
    free(mtri), free(cellStart), free(cellTri);
    mtri = t, ntri = n;
    float x1 = -1e9f, z1 = -1e9f;
    gx0 = gz0 = 1e9f;
    for (int i = 0; i < 3 * n; i++) gx0 = fminf(gx0, t[i].x), gz0 = fminf(gz0, t[i].z), x1 = fmaxf(x1, t[i].x), z1 = fmaxf(z1, t[i].z);
    gw = (int)((x1 - gx0) / GC) + 1, gh = (int)((z1 - gz0) / GC) + 1;
    cellStart = calloc(gw * gh + 1, sizeof(int)), cellTri = NULL;
    int *fill = NULL;
    for (int pass = 0; pass < 2; pass++) { // count per cell, then fill (CSR layout)
        for (int i = 0; i < n; i++) {
            Vector3 *v = &t[3 * i];
            float o = 2e-3f;
            int ax = (int)fmaxf((fminf(fminf(v[0].x, v[1].x), v[2].x) - o - gx0) / GC, 0), bx = (int)fminf((fmaxf(fmaxf(v[0].x, v[1].x), v[2].x) + o - gx0) / GC, gw - 1);
            int az = (int)fmaxf((fminf(fminf(v[0].z, v[1].z), v[2].z) - o - gz0) / GC, 0), bz = (int)fminf((fmaxf(fmaxf(v[0].z, v[1].z), v[2].z) + o - gz0) / GC, gh - 1);
            for (int z = az; z <= bz; z++)
                for (int x = ax; x <= bx; x++) {
                    if (pass == 0) cellStart[z * gw + x + 1]++;
                    else cellTri[fill[z * gw + x]++] = i;
                }
        }
        if (pass) break;
        for (int c = 0; c < gw * gh; c++) cellStart[c + 1] += cellStart[c];
        cellTri = malloc((cellStart[gw * gh] + 1) * sizeof(int)), fill = malloc(gw * gh * sizeof(int));
        memcpy(fill, cellStart, gw * gh * sizeof(int));
    }
    free(fill);
}
static Vector3 *box_tris(const Blk *b, int n) { // 12 triangles per box (self-test maps)
    static const int FACE[6][4] = {{0, 1, 3, 2}, {4, 6, 7, 5}, {0, 4, 5, 1}, {2, 3, 7, 6}, {0, 2, 6, 4}, {1, 5, 7, 3}};
    Vector3 *t = malloc(n * 36 * sizeof(Vector3)), v[8];
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < 8; i++) v[i] = (Vector3){b[k].c.x + (i & 1 ? 0.5f : -0.5f) * b[k].s.x, b[k].c.y + (i & 2 ? 0.5f : -0.5f) * b[k].s.y, b[k].c.z + (i & 4 ? 0.5f : -0.5f) * b[k].s.z};
        for (int f = 0; f < 6; f++) {
            Vector3 *o = &t[(k * 12 + f * 2) * 3];
            o[0] = v[FACE[f][0]], o[1] = v[FACE[f][1]], o[2] = v[FACE[f][2]], o[3] = v[FACE[f][0]], o[4] = v[FACE[f][2]], o[5] = v[FACE[f][3]];
        }
    }
    return t;
}
static int find(int *par, int i) { while (par[i] != i) i = par[i] = par[par[i]]; return i; }
static void build_spots(float ytop) { // floors with head room on a 1.25 m grid, linked where you can walk; keep the biggest area (drops roofs, skybox)
    int cw = (int)(gw * GC / NS) + 1, ch = (int)(gh * GC / NS) + 1, nn = 0, *colStart = malloc((cw * ch + 1) * sizeof(int));
    Vector3 *nd = malloc(cw * ch * 6 * sizeof(Vector3));
    for (int c = 0; c < cw * ch; c++) { // cast down through each column, every floor under enough clearance is a node
        colStart[c] = nn;
        float x = gx0 + (c % cw + 0.5f) * NS, z = gz0 + (c / cw + 0.5f) * NS, ceil = 1e9f, y = ytop + 1;
        for (int k = 0; k < 6; k++) {
            RayCollision rc = grid_ray((Ray){{x, y, z}, {0, -1, 0}}, 1e5f);
            if (!rc.hit) break;
            if (fabsf(rc.normal.y) > 0.7f && ceil - rc.point.y > EYE + 0.3f) nd[nn++] = rc.point;
            ceil = rc.point.y, y = rc.point.y - 0.05f;
        }
    }
    colStart[cw * ch] = nn;
    int *par = malloc((nn + 1) * sizeof(int)), *cnt = calloc(nn + 1, sizeof(int)), best = -1;
    for (int i = 0; i < nn; i++) par[i] = i;
    for (int c = 0; c < cw * ch; c++)
        for (int j = 0; j < 2; j++) { // link to the +x and +z neighbor columns: small height step and nothing in between
            int nb = j ? c + cw : c + 1;
            if (j ? nb >= cw * ch : c % cw == cw - 1) continue;
            for (int a = colStart[c]; a < colStart[c + 1]; a++)
                for (int b = colStart[nb]; b < colStart[nb + 1]; b++)
                    if (fabsf(nd[b].y - nd[a].y) < 0.8f && !grid_ray((Ray){{nd[a].x, fmaxf(nd[a].y, nd[b].y) + 0.8f, nd[a].z}, {(float)!j, 0, (float)j}}, NS).hit)
                        par[find(par, a)] = find(par, b);
        }
    for (int i = 0; i < nn; i++) if (++cnt[find(par, i)] > (best < 0 ? 0 : cnt[best])) best = find(par, i);
    free(spots), spots = malloc((nn + 1) * sizeof(Vector3)), nspots = 0;
    for (int i = 0; i < nn; i++) if (find(par, i) == best) spots[nspots++] = nd[i];
    free(nd), free(colStart), free(par), free(cnt);
}
static int roomy(Vector3 p) { // no wall within 0.5 m at chest height
    for (int i = 0; i < 4; i++) if (grid_ray((Ray){{p.x, p.y + 1.5f, p.z}, {(float)(i == 0) - (i == 1), 0, (float)(i == 2) - (i == 3)}}, 0.5f).hit) return 0;
    return 1;
}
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
static float top_at(float x, float z, float lim, int floors) { // highest top no higher than lim at (x, z), 0 the ground. floors: skip crates and walls
    float y = 0;
    for (int i = 0; i < NMAP; i++) {
        const Blk *b = &MAP[i];
        float t = b->c.y + b->s.y / 2;
        if (t <= y || t > lim || (floors && b->k != MB_FLOOR)) continue;
        Vector2 q = blk_loc(b, x, z);
        if (fabsf(q.x) <= b->s.x / 2 && fabsf(q.y) <= b->s.z / 2) y = t;
    }
    return y;
}
static float floor_h(float x, float z) { return top_at(x, z, 9, 1); }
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
    for (int i = 0; i < NMAP; i++) {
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
#define THIN(b) ((b)->s.y < 4 && (b)->k < MB_FLOOR) // cover: bullets go through
#define STEP_UP 0.75f // walked over without a jump
#define BODY_H 2.9f
static int in_block(float x, float z, float r) { // something in the way of a body standing on the floor there
    float y = floor_h(x, z);
    for (int i = 0; i < NMAP; i++) {
        const Blk *b = &MAP[i];
        if (b->c.y + b->s.y / 2 <= y + STEP_UP || b->c.y - b->s.y / 2 >= y + BODY_H) continue;
        Vector2 q = blk_loc(b, x, z);
        if (fabsf(q.x) < b->s.x / 2 + r && fabsf(q.y) < b->s.z / 2 + r) return 1;
    }
    return 0;
}
typedef struct {
    Vector3 p; int hp; float seen, react, phase, hitT, deadT, err, shotT; // err: degrees off the head when first seen
    int walk, moving, nwp, iwp; Vector2 wp[4]; float stepT, blindT, defuse, face, ph; int plan; // plan: see team_tick; ph: step phase; walk: roams spots or follows wp[]; blindT: flashed until; face: heading while walking
} Bot;
#define NBOT 16
static struct { int cx, cz, nx, nz, st, side, pumped, blind; float t, react, place, shot; } foe; // the box fight bot's plan. cx, cz: its cell. st 0: boxed in, 1: a wall edited open or being shot, 2: walking to cell (nx, nz). t: next change, react: first shot, place: next piece, blind: tries since it last saw you
static Bot bots[NBOT]; // 1v1 arena: bots[0] is the opponent, driven by the network
// Bots find their way round the Valorant layouts on a grid: steps to the goal are counted outward from it, then each bot goes downhill
#define DOOR_R 2.6f // half a wing
static Blk *vdoor[2]; // the turning doors of the map vdMap; shut 0, open a quarter turn
static int nvd, vdOpen[2], vdMap = -1;
static float vdT[2] = {-9, -9};
static void doors_find(void) {
    vdMap = S.siteMap, nvd = 0;
    for (int i = 0; MD->v && i < MD->n && nvd < 2; i++) if (MAP[i].k == MB_DOOR) vdoor[nvd] = (Blk *)&MAP[i], vdOpen[nvd++] = 0;
}
static void doors_set(float now) { for (int i = 0; i < nvd; i++) { float u = Clamp((now - vdT[i]) / 1.4f, 0, 1); u = u * u * (3 - 2 * u), vdoor[i]->yaw = PI / 2 * (vdOpen[i] ? u : 1 - u); } }
#define NVC 0.8f // cell, m
#define NVN 240
static float navH[NVN * NVN]; // floor height, -1 blocked
static unsigned short navD[NBOT][NVN * NVN]; // cells to bot i's goal
static int navMap = -1;
static int nav_cell(float x, float z) { return (int)Clamp(floorf(z / NVC) + NVN / 2, 1, NVN - 2) * NVN + (int)Clamp(floorf(x / NVC) + NVN / 2, 1, NVN - 2); }
static Vector2 nav_at(int c) { return (Vector2){(c % NVN - NVN / 2 + 0.5f) * NVC, (c / NVN - NVN / 2 + 0.5f) * NVC}; }
static int nav_link(int a, int b) { return navH[a] >= 0 && navH[b] >= 0 && fabsf(navH[a] - navH[b]) <= STEP_UP; }
static void nav_to(int i, float x, float z) { // count from the goal
    static int q[NVN * NVN];
    unsigned short *D = navD[i];
    int n = 0, c = nav_cell(x, z);
    if (navMap != S.siteMap) {
        navMap = S.siteMap;
        float dy[2];
        if (vdMap != S.siteMap) doors_find();
        for (int k = 0; k < nvd; k++) dy[k] = vdoor[k]->yaw, vdoor[k]->yaw = PI / 2; // bots open the doors they come to
        for (int k = 0; k < NVN * NVN; k++) { Vector2 p = nav_at(k); int e = k % NVN < 1 || k % NVN > NVN - 2 || k < NVN || k >= NVN * (NVN - 1); navH[k] = e || in_block(p.x, p.y, 0.38f) ? -1 : floor_h(p.x, p.y); }
        for (int k = 0; k < nvd; k++) vdoor[k]->yaw = dy[k];
    }
    memset(D, 255, sizeof navD[i]);
    for (int r = 1, g = c; r < 5 && navH[c] < 0; r++) for (int k = 0; k < (2 * r + 1) * (2 * r + 1) && navH[c] < 0; k++) { int t = g + k % (2 * r + 1) - r + (k / (2 * r + 1) - r) * NVN; if (t >= 0 && t < NVN * NVN && navH[t] >= 0) c = t; } // goal at a wall or on a crate: the nearest open cell
    D[c] = 0, q[n++] = c;
    for (int k = 0; k < n; k++)
        for (int e = 0; e < 4; e++) { int t = q[k] + (const int[4]){1, -1, NVN, -NVN}[e]; if (D[t] == 65535 && nav_link(q[k], t)) D[t] = D[q[k]] + 1, q[n++] = t; }
}
static Vector2 nav_next(int i, float x, float z) { // centre of the neighbour cell nearest the goal
    int c = nav_cell(x, z), b = c;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        int t = c + dz * NVN + dx;
        if (navD[i][t] < navD[i][b] && (navH[c] < 0 || (nav_link(c, t) && nav_link(c, c + dx) && nav_link(c, c + dz * NVN)))) b = t; // no cutting corners
    }
    return nav_at(b);
}
// the spots this mode uses: on a Valorant layout the ones round this round's site, roaming modes all of them
#define SP0 (MD->v && S.mode != DM ? MD->v->st[siteI].a : 0)
#define SPN (MD->v && S.mode != DM ? MD->v->st[siteI].n : NSPOTS)
static Vector3 spot_at(int i) { return (Vector3){BOT_SPOTS[i][0], MD->v ? floor_h(BOT_SPOTS[i][0], BOT_SPOTS[i][1]) : 0, BOT_SPOTS[i][1]}; }
static Vector3 spot_rnd(void) { return spot_at(SP0 + GetRandomValue(0, SPN - 1)); }
static Vector3 site_start(float *yw) { // where a round starts
    if (!MD->v || S.mode == ARENA) { *yw = 0; return (Vector3){SITE_SPAWN.x, MD->v ? floor_h(SITE_SPAWN.x, SITE_SPAWN.z) : 0, SITE_SPAWN.z}; }
    const SiteDef *d = &MD->v->st[siteI];
    Vector2 p = vm_at(MD->v, d->sx, d->sy);
    *yw = d->yaw;
    return (Vector3){p.x, floor_h(p.x, p.y), p.y};
}
static int netOn, netHost, netLink, dealt, lastDealt, oppDeaths, oppWep, shotCnt, oppShot, lastHead, throwCnt, oppThrow;
static Vector3 throwP, throwV; // last grenade you threw, sent to the 1v1 opponent
static float netSeen, netSendT, deadUntil, oppYaw, oppPitch, oppDuck, oppSpd, oppStepT;
static Vector3 oppPos;
static char joinIp[64] = "127.0.0.1";
static int deaths, heads, php = 100; // php: player health in Site Clear
static float msgT = -9, deathT = -9, clearAt;
static Vector3 killerP; // death cam looks here
typedef struct { Vector3 p, v; float t; int type, live, remote; float age; int by; } Nade; // type 0 HE, 1 flash, 2 smoke, 3 molotov; remote: the 1v1 opponent threw it (they apply its damage); age: how much of its flight is worked out; by: 5v5, who threw it
typedef struct { Vector3 p; float t, r, tick; int type, remote, by; } Area; // smoke cloud or fire on the ground
#define NNADE 16 // in the air at once, and clouds and fires at once
static Nade nades[NNADE];
typedef struct { int map, type; float x, y, z, yaw, pitch; Vector3 hit; } Lineup; // standing at x, y, z and looking there lands at hit
static Lineup lus[256], luBack; // luBack: where you threw last
static int nlu, luSel = -1, luPathOn = 1, luN, luBackOn;
static Vector3 luPath[170];
static const char *luFile = "lineups.csv";
static void lus_save(void), lus_load(void), lu_go(const Lineup *u), lu_path(Vector3 eye), throw_nade(Vector3 eye, float now), nades_tick(float now, Vector3 eye);
static Area areas[NNADE];
static int nadeType, nadeIdx, areaIdx;
static float boomT = -9; // last explosion: fireball
static Vector3 boomP;
static float flashT = -9, flashA, nadeT = -9; // player flashed at / strength; last throw
static float dmgT = -9, parmor = 100; // damage indicator time; player armor (Kevlar + helmet)
static Vector3 dmgFrom;
static void arena_hit(int dmg, int head, Vector3 at, float now);
static int smoke_blocks(Vector3 a, Vector3 b);
static float protT; // deathmatch spawn protection: bots hold fire until then
#define KILLCAM 3.0f // seconds of replay from the killer's eyes after the death cam
static float recT[128]; // your last ~4 s, 30 times a second, for the killcam (recB: the body itself)
static int recN;
static const char *msg = "";
static int gateIn = 1; // standing in a gate: it only takes you once you step in again
static float gateT = -9, doorNear = -9;

static Model barrelM;
static float barrelS = 1, barrelY; // scales the barrel model to 0.93 m tall, lifts its base onto the floor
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
static struct { Mesh m; int mt, far; Color c; float em; } vg[40]; // mt: map material, -1 plain colour, -2 window glass; em: glow; far: outside the walls, casts no shadow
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
enum { G_FLOOR, G_WALL, G_SIDE, G_CRATE, G_CONT, G_DARK, G_CAP, G_TRIM, G_STONE, G_FRAME, G_GLASS, G_LIT, G_SHUT, G_METAL, G_AC, G_BAND, G_PIPE, G_GLOW, G_FOOT, G_ROLL, NG };
static struct { Blk *b; int n, cap; } vgs[NG];
static void vg_put(int k, Blk b) {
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
static unsigned char dtTaken[4096]; // painted style, a bit per side of a wall: low nibble a door is there, high nibble a site letter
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
// Quality "Realistic": windows, shutters, pipes, cables, air conditioners and lamps on the walls. Only drawn: flat, or above reach
static const Blk *dtB;
static int dtSd; // the wall and which of its four sides
static Blk dt_box(float a, float y, float w, float h, float d0, float d1) { // a along the wall, y above ground, d0 to d1 in front of it
    float o = (dtSd & 1 ? 1 : -1) * ((dtSd & 2 ? dtB->s.x : dtB->s.z) / 2 + (d0 + d1) / 2), t = d1 - d0;
    y -= dtB->c.y;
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
static void dt_wall(const Blk *b, int id) {
    float top = b->c.y + b->s.y / 2, bot = b->c.y - b->s.y / 2, row0 = top > 8 ? 5.75f : top - 1.5f;
    for (int sd = 0; sd < 4; sd++) {
        dtB = b, dtSd = sd;
        float L = sd & 2 ? b->s.z : b->s.x;
        if (L < 2 || (PAINT && MD->v && dtTaken[id] >> (4 + sd) & 1)) continue;
        unsigned h = (id * 7919u + sd * 104729u + 12345u) * 2654435761u;
        int low = !PAINT || !(dtTaken[id] >> sd & 1), nb = (int)fmaxf(1, L / 3.3f), kind = h >> 28; // one kind of window per wall, as builders do
        float w = kind & 1 ? 1.15f : 1.7f, wh = kind & 2 ? 1.7f : 1.25f;
#define DT(G, ...) vg_put(G, dt_box(__VA_ARGS__))
        for (int i = 0; i < nb; i++) {
            float a = (i + 0.5f) * L / nb - L / 2;
            for (float y = row0; y + wh / 2 + 0.45f < top; y += 2.9f) {
                h = (h ^ h >> 15) * 2246822519u + 3266489917u;
                int r = h >> 27;
                if (y - wh / 2 - 0.3f < bot || L / nb < w + 0.7f || !dt_free(a, y, w + 0.5f, wh + 0.5f)) continue;
                if (r < (PAINT ? 20 : 5)) { // blind wall, sometimes with a grille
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
        if (!PAINT && L > 5 && bot < 0.5f && top > 4) // cable along the wall
            for (int i = 0; i < nb; i++) { float a = (i + 0.5f) * L / nb - L / 2; if (dt_free(a, 3.95f, L / nb, 0.1f)) DT(G_METAL, a, 3.95f, L / nb, 0.035f, 0, 0.035f); }
#undef DT
    }
}
#define VG_KEY (S.siteMap + (REAL + PAINT) * 100 + VAL * 1000) // the radar picture depends on the style too
static void vg_radar(void) {
    static const Color RC[2][2] = {{{34, 46, 60, 170}, {88, 104, 122, 200}}, {{128, 132, 136, 215}, {176, 180, 182, 225}}};
    Image im = GenImageColor(256, 256, BLANK); // radar: the ground inside the outlines, heavens brighter
    for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) {
        float px = y * 4 + 2, py = 1022 - x * 4;
        if (in_vmap(MD->v, px, py)) ImageDrawPixel(&im, x, y, floor_h((x - 127.5f) * 4 * MD->v->s, (y - 127.5f) * 4 * MD->v->s) > 2 ? RC[VAL][1] : RC[VAL][0]);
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
    vg[nvg].m = m, vg[nvg].mt = mt, vg[nvg].far = far, vg[nvg].em = 0, vg[nvg++].c = c;
}
static void vg_build(void) {
    for (int i = 0; i < nvg; i++) UnloadMesh(vg[i].m);
    nvg = 0, vgMap = VG_KEY;
    for (int i = 0; i < NT; i++) vt[i].n = 0;
    for (int i = 0; i < NG; i++) vgs[i].n = 0;
    if (PAINT) dress();
    if (REAL) for (int i = 0; i < NMAP; i++) if ((MAP[i].k == MB_CRATE || MAP[i].k == MB_ROOF) && MAP[i].s.y >= 4) dt_wall(&MAP[i], i);
#define PUT(G, ...) vg_put(G, blk_part(b, __VA_ARGS__))
    for (int i = 0; i < NMAP && MD->v; i++) {
        const Blk *b = &MAP[i];
        Vector3 z = b->s, o = {0};
        int wall = b->k == MB_CRATE && z.y >= 4, small = b->k <= MB_CONT && !wall;
        if (b->k == MB_BARREL || b->k == MB_DOOR) continue; // real models, doors that turn: drawn on their own
        if (wall) {
            PUT(i < MD->nOut ? G_WALL : G_SIDE, o, z);
            PUT(PAINT ? G_FOOT : G_DARK, (Vector3){0, 0.2f - z.y / 2, 0}, (Vector3){z.x + 0.06f, 0.4f, z.z + 0.06f});
            PUT(G_CAP, (Vector3){0, z.y / 2, 0}, (Vector3){z.x + 0.12f, 0.16f, z.z + 0.12f});
            if (PAINT && z.y > 5) PUT(G_BAND, (Vector3){0, 0.75f - z.y / 2, 0}, (Vector3){z.x + 0.04f, 1.1f, z.z + 0.04f}), PUT(G_TRIM, (Vector3){0, 1.34f - z.y / 2, 0}, (Vector3){z.x + 0.07f, 0.08f, z.z + 0.07f});
            else if (i >= MD->nOut && !PAINT) PUT(G_TRIM, (Vector3){0, 4.2f - z.y / 2, 0}, (Vector3){z.x + 0.05f, 0.22f, z.z + 0.05f}); // painted line round the buildings
        } else if (b->k == MB_FLOOR && z.y > 0.75f && z.x > 1 && z.z > 1) { // raised floor: walls below, a slab on top
            PUT(G_SIDE, o, (Vector3){z.x, z.y - 0.02f, z.z});
            PUT(G_FLOOR, (Vector3){0, z.y / 2 - 0.08f, 0}, (Vector3){z.x + 0.04f, 0.16f, z.z + 0.04f});
        } else if (b->k == MB_FLOOR) PUT(G_FLOOR, o, z);
        else if (b->k == MB_ROOF) PUT(G_SIDE, o, z);
        else if (b->k == MB_LOW) PUT(G_SIDE, o, z), PUT(G_CAP, (Vector3){0, z.y / 2 - 0.04f, 0}, (Vector3){z.x + 0.08f, 0.1f, z.z + 0.08f});
        else {
            PUT(small && b->k == MB_CRATE ? PAINT && i * 7 % 5 < 2 ? G_GLOW : G_CRATE : G_CONT, o, z);
            for (int e = 0; e < 12; e++) { // a beam along every edge
                int a = e / 4, u = (a + 1) % 3, v = (a + 2) % 3;
                float d[3], q[3] = {0.14f, 0.14f, 0.14f}, zz[3] = {z.x, z.y, z.z};
                d[a] = 0, d[u] = (e & 1 ? 0.5f : -0.5f) * zz[u], d[v] = (e & 2 ? 0.5f : -0.5f) * zz[v], q[a] = zz[a] + 0.02f;
                PUT(b->k == MB_CONT ? G_TRIM : G_DARK, (Vector3){d[0], d[1], d[2]}, (Vector3){q[0], q[1], q[2]});
            }
        }
    }
#undef PUT
#define VG(G, ...) vg_add(vgs[G].b, vgs[G].n, __VA_ARGS__)
    Color tn = MD->tint;
    int wood = MD->mWall == MT_SANDBLK || MD->mSide == MT_SANDBLK;
    if (PAINT) {
        const Pal *P = PAL;
        const float w = MD->v ? 1024 * MD->v->s : 0;
        VG(G_STONE, MT_CONCRETE, ColorBrightness(P->wall, 0.35f)), VG(G_FRAME, MT_WOOD, P->wood), VG(G_GLASS, -2, (Color){58, 104, 128, 255}), VG(G_LIT, -3, (Color){255, 196, 120, 255});
        VG(G_SHUT, MT_WOOD, P->roof), VG(G_METAL, -1, P_FRAME), VG(G_AC, -1, (Color){214, 220, 222, 255}), VG(G_PIPE, -1, P->trim), VG(G_DARK, -1, MD->v ? P_FRAME : (Color){62, 66, 78, 255});
        vt_add(T_ROOF, MT_CONT, P->roof, 0), vt_add(T_UNDER, -1, ColorBrightness(P->wood, -0.35f), 0), vt_add(T_BRACE, -1, P_FRAME, 0), vt_add(T_SIGN, -1, (Color){250, 244, 228, 255}, 0), vt_add(T_SIGN1, -1, ColorBrightness(P->band, -0.15f), 0), vt_add(T_AWN, -1, P->trim, 0), vt_add(T_AWN1, -1, ColorBrightness(P->trim, 0.55f), 0);
        vt_add(T_LEAF, -1, (Color){54, 104, 52, 255}, 0), vt_add(T_LEAF1, -1, (Color){96, 152, 58, 255}, 0), vt_add(T_LEAF2, -1, (Color){158, 198, 74, 255}, 0);
        vt_add(T_FAR, MT_PLASTER, P->wall, 1), vt_add(T_FAR1, MT_PLASTER, P->side, 1), vt_add(T_FARROOF, MT_CONT, P->roof, 1);
        VG(G_ROLL, MT_CONT, ColorLerp(P->band, (Color){190, 196, 196, 255}, 0.35f));
        if (!MD->v) return;
        vg_put(G_FLOOR, (Blk){{0, -0.05f, 0}, {w, 0.1f, w}});
        VG(G_FLOOR, MD->mFloor, P->floor), VG(G_WALL, MD->mWall, P->wall), VG(G_SIDE, MD->mSide, P->side), VG(G_CRATE, MT_WOOD, P->wood), VG(G_CONT, MT_CONT, P->band), VG(G_CAP, MT_CONCRETE, ColorBrightness(P->wall, 0.2f)), VG(G_TRIM, -1, P->trim), VG(G_BAND, MT_CONCRETE, P->band), VG(G_FOOT, MT_CONCRETE, ColorBrightness(P->floor, -0.2f));
        VG(G_GLOW, MT_CONCRETE, P_MINT);
        if (vgs[G_GLOW].n) vg[nvg - 1].em = 0.35f;
        vg_radar();
        return;
    }
    VG(G_STONE, MT_CONCRETE, tn), VG(G_FRAME, -1, wood ? (Color){84, 58, 38, 255} : MD->mWall == MT_CONCRETE ? (Color){52, 56, 60, 255} : (Color){206, 202, 190, 255}), VG(G_GLASS, -2, (Color){40, 46, 50, 255}), VG(G_LIT, -3, (Color){255, 196, 120, 255});
    VG(G_SHUT, MT_WOOD, wood ? (Color){104, 140, 150, 255} : (Color){120, 150, 122, 255}), VG(G_METAL, -1, (Color){104, 106, 106, 255}), VG(G_PIPE, -1, (Color){104, 106, 106, 255});
    VG(G_AC, -1, (Color){196, 194, 186, 255});
    if (!MD->v) { VG(G_DARK, -1, (Color){40, 40, 42, 255}); return; }
    int flat = REAL ? MT_CONCRETE : -1;
    Color tr = REAL ? ColorLerp(MD->v->trim, (Color){120, 116, 108, 255}, 0.45f) : MD->v->trim; // old paint
    float w = 1024 * MD->v->s;
    vg_put(G_FLOOR, (Blk){{0, -0.05f, 0}, {w, 0.1f, w}});
    VG(G_FLOOR, MD->mFloor, MD->v->floor), VG(G_WALL, MD->mWall, MD->v->wall), VG(G_SIDE, MD->mSide, MD->v->side), VG(G_CRATE, MT_WOOD, tn), VG(G_CONT, MT_CONT, ColorLerp(tr, tn, 0.35f));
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
        int nx = (int)fmaxf(1, roundf(b->s.x / 0.7f)), nz = (int)fmaxf(1, roundf(b->s.z / 0.7f));
        for (int k = 0; b->k == MB_BARREL && k < nx * nz; k++)
            DrawModelEx(barrelM, (Vector3){b->c.x - b->s.x / 2 + (k % nx + 0.5f) * b->s.x / nx, b->c.y - b->s.y / 2 + barrelY, b->c.z - b->s.z / 2 + (k / nx + 0.5f) * b->s.z / nz}, (Vector3){0, 1, 0}, (float)(k * 137 % 360), (Vector3){barrelS, barrelS, barrelS}, barrel_col(k + i));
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
        if (MD->v || REAL) draw_vmap();
        if (!MD->v && !shadowPass) mbox((Vector3){0, -0.05f, -2}, (Vector3){31, 0.1f, 41}, PAINT ? PAL->floor : tn, MD->mFloor);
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
                mbox(c, z, PAINT ? PAL->wood : tn, MT_WOOD);
                for (int a = 0; a < 3; a++)
                    for (int u = -1; u <= 1; u += 2)
                        for (int v = -1; v <= 1; v += 2) {
                            Vector3 o = c, sz = {0.14f, 0.14f, 0.14f};
                            float *op = &o.x, *sp = &sz.x, *zp = &z.x;
                            sp[a] = zp[a] + 0.02f, op[(a + 1) % 3] += u * zp[(a + 1) % 3] / 2, op[(a + 2) % 3] += v * zp[(a + 2) % 3] / 2;
                            box(o, sz, PAINT ? P_FRAME : ColorTint(frame, tn));
                        }
                continue;
            }
            mbox(c, z, !PAINT ? tn : i < 4 ? PAL->wall : PAL->side, i < 4 ? MD->mWall : MD->mSide);
            Vector3 p1 = {c.x, 0.2f, c.z}, s1 = {z.x + 0.06f, 0.4f, z.z + 0.06f}, p2 = {c.x, c.y + z.y / 2, c.z}, s2 = {z.x + 0.12f, 0.16f, z.z + 0.12f};
            if (PAINT) mbox(p1, s1, PAL->band, MT_CONCRETE), mbox(p2, s2, ColorBrightness(PAL->wall, 0.2f), MT_CONCRETE);
            else if (REAL) mbox(p1, s1, ColorBrightness(plinth, 0.2f), MT_CONCRETE), mbox(p2, s2, cap, MT_CONCRETE);
            else box(p1, s1, plinth), box(p2, s2, cap);
        }
        set_surf(0);
        if (shadowPass) return;
        Color paint = PAINT ? (Color){240, 228, 190, 255} : (Color){196, 70, 40, 255}; // bomb site marking on the floor
        for (int i = 0; i < NSITE; i++) {
            Rectangle q = site_rc(i);
            float x = q.x + q.width / 2, z = q.y + q.height / 2;
            for (int sd = -1; sd <= 1; sd += 2) box((Vector3){x + sd * q.width / 2, 0.012f, z}, (Vector3){0.18f, 0.02f, q.height}, paint), box((Vector3){x, 0.012f, z + sd * q.height / 2}, (Vector3){q.width, 0.02f, 0.18f}, paint);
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

// ---------- game state ----------
enum { MENU, SETTINGS, COUNTDOWN, PLAY, RESULTS, PAUSE, INVENTORY, DOWNLOADS, PROGRESS };
#define LPRESS (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !uiEat)
static int uiEat, clickHold; // clickHold: the menu click that started play is still held, don't shoot it
 // screen changed this frame: later widgets ignore the click (DisableCursor warps the mouse onto them)
enum { T_AIM, T_FN, T_GUNS, T_XH, T_KEYS, T_DISP, T_GFX, T_AUDIO, T_TRAIN, NTAB }; // settings tabs
static int state = MENU, settingsReturn = MENU, pausedFrom = PLAY, tab = 0;
static Vector3 tp[6], trackV;
static float laneV[6], laneT[6]; // Target Switch: speed along each lane, next turn // target positions; tracking velocity
static int alive[6], thp[6], kills, streak, bestStreak, spiderOut, score, hits, shotsFired, lastPts, newBest, skipDelta;
void raw_mouse_grab(void *hwnd); // net.c: Windows raw mouse counts (exact sensitivity, no pointer acceleration)
int raw_mouse_take(float *x, float *y);
static void grab_mouse(void) { DisableCursor(), raw_mouse_grab(GetWindowHandle()); }
static int wep, lastWep = 1, swingHeavy, swingSide = 1; // weapon: 0 AK, 1 pistol, 2 knife, 3 AWP, 4 shotgun. Slots: 1 primary (AK or AWP), 2 pistol (Fortnite: shotgun), 3 knife
#define SLOT2 (FNITE ? 4 : 1) // what slot 2 holds
static int scope, sprayN, ammo[5]; // scope: 0 off, 1 / 2 zoom levels
static float boltT, reloadT, lastShotT = -9, fireT, zoomFov; // boltT: sniper, shotgun ready again; reloadT: 0 = not reloading
static Vector2 rc; // recoil in degrees (x right, y up): bullets go here, the view shows a part of it (RVIEW)
// Valorant rifle: Vandal, or Hush (the Phantom's numbers) when the second spray pattern is picked
static int gk[5], ownPist; // which gun sits in each slot where you buy them; ownPist: the bought pistol
static int gkind(int w) { // Valorant has several guns for a slot. Rifle: 0 Vandal, 1 Hush, 2 Stag, 3 Wasp; pistol: 1 Anvil; sniper: 1 Kestrel
    if (!VAL || FNITE) return w || S.recoilPat != 1 ? 0 : 1;
    return BUYS ? gk[w] : w == 0 ? S.recoilPat : w == 1 ? S.pistolModel == 2 : w == 3 ? S.sniperModel == 2 : 0;
}
#define GID(w) ((w) + 8 * gkind(w)) // gun number: the slot, and which gun of that slot
static int mag(int w);
static const float RELOADS[2][5] = {{2.467f, 2.2f, 0, 3.667f, 4.2f}, {3.067f, 2.2f, 0, 3.667f, 4.2f}}; // AK, M4
#define RELOAD(w) (VAL ? (w) == 4 && FNITE ? 4.2f : VG[gun_i(w)].reload : RELOADS[S.recoilPat][w])
#define ARMOR0 (VAL && !FNITE ? 50 : 100) // heavy shields / Kevlar + helmet / Fortnite shield
static const char *gun_name(int g) { // g: gun number
    int w = g & 7, k = g >> 3;
    return w == 4 ? "BREAKER" : w == 3 ? !VAL ? "AWP" : k ? "KESTREL" : "HERON" : w == 1 ? k ? "ANVIL" : VAL && !(S.pistolModel & 1) ? "MOTH" : "PISTOL" : VAL ? (const char *[]){"VANDAL", "HUSH", "STAG", "WASP"}[k] : S.rifleModel ? "AK-47" : "M4A1";
}
static float cs_fov(void);
static float val_zoom(void), val_run(int scoped);
static float scope_fov(void) { // across the screen. Valorant: the gun's zoom of 103. CS2: 40 and 10 degrees across a 4:3 frame
    return VAL ? 2 * atanf(tanf(51.5f * DEG2RAD) / val_zoom()) * RAD2DEG : 2 * atanf(tanf(cs_fov() * DEG2RAD / 2) * tanf((scope == 1 ? 20 : 5) * DEG2RAD)) * RAD2DEG;
}
static float bloom; // pistol: spread grows with fast follow-up shots
#define AMMO (ONMAP || S.mode == SPRAY)
#define SCOPED (wep == 3 && scope && (gkind(3) || GetTime() >= boltT)) // the Kestrel stays at your eye between shots
#define BOLT (VAL ? 1 / (VLW->rate * (gkind(3) && scope ? 0.8f : 1)) : 1.455f) // sniper: seconds a shot, Operator 0.6 a second, AWP 41 a minute
static float drawT = -9, swingT = -9; // last weapon switch, last knife attack
static float inspT = -9, errSum, aimYaw, aimPitch; // inspect start; pre-aim error sum; view at last kill
static int errN, missN, overN, missR, missLo; // miss analysis
static float yaw, pitch, t0, lastKill, ttkSum, kick, kickSide, hitT = -9, dispScore, spawnT[6], nextT, turnT, fadeT, pausedAt, resultT;
static Vector2 sway;
typedef struct { Vector3 p, v; float life, dust; Color c; } Particle; // dust > 0: a soft puff that grows to that radius, else a spark
typedef struct { Vector3 p, v, ax; float t, spin; int smoke, tink; } Shell; // brass casing kicked out to the right, or a muzzle smoke puff
static Shell shells[24];
static int shellIdx;
static Vector2 punch, punchV; // view punch (deg): the camera jolts up and settles on a spring, aim is untouched
static float vmK, vmKV; // viewmodel recoil spring: gun snaps back into the shoulder and settles
static Particle parts[192];
static int partIdx;
typedef struct { Vector3 p; float t, r; } Pop; // expanding fade-out shell where a target died
static Pop pops[8];
typedef struct { Vector3 a, b; float t; } Tracer;
static Tracer tracers[8];
static int tracerIdx;

// ---------- movement ----------
// Meters (1 Source unit = 0.0254 m). CS2: its console variables. AK 215 u/s, sv_accelerate 5.5, sv_friction 5.2, sv_stopspeed 80, sv_jump_impulse 301.99338, sv_gravity 800.
// Valorant: run speed from the weapon files, stopping times published by Riot (VSTOP), jump 0.91 m high and 0.65 s long as measured from footage.
#define MV (FNITE ? 3 : S.movement || ONMAP || S.mode == COUNTER ? 1 + S.style : 0) // maps always move; Creative: builder preset
typedef struct { float maxSpeed, accel, friction, stopSpeed, jump, gravity, accurate; } Move; // accurate = fraction of max speed
static const Move MOVES[4] = {{0}, {5.461f, 5.5f, 5.2f, 2.032f, 7.6706f, 20.32f, 0.34f}, {5.4f, 33.75f, 0, 0, 5.6f, 17.2f, 0.28f},
                               {7.31f, 18, 12, 4.9f, 12.2f, 32.5f, 0.3f}}; // builder (Creative): only maxSpeed and accurate are read here, the rest is move_builder
#define BUILDER (MV == 3)
static Vector3 pos, vel; // feet position (y = jump height) and velocity
static float footT, moveFrac, jumpH, duck, walkPh, vmTilt, landT = -9, landV, stamina, jumpBuf = -9; // stamina: CS2 sv_stamina*, 0..80; jumpBuf: time of the last jump press
// jumpH: feet above the floor; walkPh: step phase; vmTilt: strafe lean of the gun
static int airborne;
static float tag; // just shot: 1, back to 0 in 0.25 s (Valorant) or 1.5 s (CS2). Hits slow you down in both games
static float mvT, landAt, pressT = -9, duckT = -9, duckSp = 8; // the clock of move_player, and on it: the last landing, jump press and crouch press. duckSp: crouch spam gets slower
static Vector2 landVel;
static int jumpHit, ducked; // jump pressed since the last step; the crouch key is down and counts
static int player_hurt(int dmg, Vector3 from, float now);
static void box_reset(void), team_tick(float now), box_tick(float now, float dt, Vector3 eye), edsh_spawn(float now), bot_hit(Bot *b, int dmg, int kind, Vector3 at, Vector3 eye, float now), gates_doors(float now), site_reset(void), arena_reset(void), arena_start(const char *join), dm_respawn(void), bomb_plant(float now, Vector3 at), bots_tick(float now, float dt, Vector3 eye);
static void cs_landed(float fall);
static void land(float vy) {
    stamina = VAL ? 0 : fminf(0.05f * -vy / 0.0254f, 80), landAt = mvT, landVel = (Vector2){vel.x, vel.z}; // since January 2026 only the landing slows you, by how hard it was and how long ago; jumping costs nothing
    if (!VAL && !FNITE && vy < -2) cs_landed(-vy / 0.0254f);
    if (vy < -3) landV = Clamp(-vy / 12, 0, 1), landT = (float)GetTime();
}
static float slowLost, slowK = 1; // slow motion: the game clock runs slowK as fast; slowLost: seconds it is behind
#define GetTime() (GetTime() - slowLost)
static struct { Vector3 a, b; float t; } bcam; // bullet camera on the kill that wins the round: along the bullet from a to b, t real seconds since the shot, 0 = off
static int bcamHead;
#define BCAM_FLY 0.9f
#define BCAM_END 2.4f
static struct { float v[256], top, stop; unsigned char on[256]; int n; } spd; // speed graph: share of the run speed, 64 a second. on: 1 shot, 2 shot while moving, 4 in the air; top: when you last ran at full speed, stop: how long the last stop took
static Vector3 bcam_at(void) { return Vector3Lerp(bcam.a, bcam.b, sinf(fminf(bcam.t / BCAM_FLY, 1) * PI / 2)); }
static float adsK; // 0 hip .. 1 looking down the sights
static float land_dip(void) { float k = ((float)GetTime() - landT) / 0.28f; return k < 1 ? landV * sinf(k * PI) : 0; } // 0..1, down and back up
// Builder movement (Creative). Tuning in cm and seconds
#define MB_WALK UC(548) // run: measured (Fortnite Wiki)
#define MB_BACK 0.85f // backwards: a guess, not published
#define MB_CROUCH 0.763f // crouched: measured, 418
#define MB_SPRINT UC(739) // shift: tactical sprint, measured
#define MB_STAM_DRAIN 15 // energy (0..100) per second of sprinting: 6.67 s, measured
#define MB_STAM_REGEN 45 // per second, once you stop sprinting for MB_STAM_DELAY (Epic's settings page; matches the measured 6.2 s to refill)
#define MB_STAM_DELAY 4.0f
#define MB_STAM_JUMP 10 // a sprinting jump costs energy: true, but the amount is a guess
#define MB_JUMP UC(216) // jump apex: jumping off 4 and 5 walls hurts like walking off 0.56 walls more (fall damage chart)
#define MB_SPRINT_JUMP 1.2f // jump height while sprinting (Epic)
#define MB_GRAV UC(2600) // measured (Vanden Heuvel's physics lab)
#define MB_FALL UC(3700) // fastest fall
#define MB_ACCEL 18 // ground acceleration (wish speed fractions per second): instant starts
#define MB_FRICTION 12 // ground friction: instant stops and turns
#define MB_AIR 0.3f // air control, as a share of the ground acceleration
#define MB_SLIDE_DECAY UC(250) // slide slows this much per second on flat ground; downhill it speeds up
#define MB_SLIDE_MAX UC(1300) // to this: Epic says there is a limit, not how much
#define MB_HURDLE UC(130) // jump key while running at something this low, or a window: over it, speed kept
#define PC_STEP UC(45) // walked over without jumping
static int sliding;
static float stepLag; // eyes trail a step-up and catch up, so hurdles don't jolt the view
static float pc_top(void) { return pos.y + PH * (1 - 0.28f * duck); } // top of the head
static int pc_far(const Piece *p, float x, float z) { return p->wait || fabsf(x - (p->cx + 0.5f) * BW) > 1.1f * BW || fabsf(z - (p->cz + 0.5f) * BW) > 1.1f * BW; }
static float part_out(const Part *q, float x, float z, float y0, float y1, float side, Vector2 *n) { // distance from (x, z) to what the plate fills between heights y0 and y1, seen from above; 1e9 none, below 0 inside. n: the way out; side: the side of a wall to leave it on, 0 = the nearest
    if (q->kind == 1) { // slab
        if (q->o.y + q->t / 2 <= y0 || q->o.y - q->t / 2 >= y1) return 1e9f;
        float px = x - q->o.x, pz = z - q->o.z, in = -1e9f, best = 1e9f;
        Vector2 bn = {0}, on = {0};
        for (int e = 0; e < q->n; e++) {
            Vector2 a = q->p[e], b = q->p[(e + 1) % q->n], w = Vector2Subtract(b, a), o = Vector2Normalize((Vector2){w.y, -w.x});
            float s = (px - a.x) * o.x + (pz - a.y) * o.y, k = Clamp(((px - a.x) * w.x + (pz - a.y) * w.y) / (w.x * w.x + w.y * w.y), 0, 1), dx = px - a.x - w.x * k, dz = pz - a.y - w.y * k, d = sqrtf(dx * dx + dz * dz);
            if (s > in) in = s, bn = o;
            if (d < best) best = d, on = d > 1e-5f ? (Vector2){dx / d, dz / d} : o;
        }
        *n = in > 0 ? on : bn;
        return in > 0 ? best : in;
    }
    Vector2 c[8], d[8];
    int m = poly_clip(q->p, q->n, 0, 1, y1 - q->o.y, c);
    m = poly_clip(c, m, 0, -1, q->o.y - y0, d);
    if (m < 3) return 1e9f;
    float a = 1e9f, b = -1e9f, ux = q->u.x, uz = q->u.z, px = (x - q->o.x) * ux + (z - q->o.z) * uz, pn = (z - q->o.z) * ux - (x - q->o.x) * uz; // along it, across it
    for (int i = 0; i < m; i++) a = fminf(a, d[i].x), b = fmaxf(b, d[i].x);
    if (b - a < 1e-4f) return 1e9f;
    float dx = px - Clamp(px, a, b), dn = pn - Clamp(pn, -q->t / 2, q->t / 2), l = sqrtf(dx * dx + dn * dn);
    if (l < 1e-5f || (side && dx == 0 && dn * side < 0)) { float s = side ? side : pn < 0 ? -1 : 1; *n = (Vector2){-uz * s, ux * s}; return s * pn - q->t / 2; }
    *n = (Vector2){(dx * ux - dn * uz) / l, (dx * uz + dn * ux) / l};
    return l;
}
static float part_top(const Part *q, float x, float z) { // height of its top next to (x, z)
    if (q->kind == 1) return q->o.y + q->t / 2;
    float a = 1e9f, b = -1e9f, top = -1e9f;
    for (int i = 0; i < q->n; i++) a = fminf(a, q->p[i].x), b = fmaxf(b, q->p[i].x);
    float u = Clamp((x - q->o.x) * q->u.x + (z - q->o.z) * q->u.z, a, b);
    for (int i = 0; i < q->n; i++) {
        Vector2 c = q->p[i], d = q->p[(i + 1) % q->n];
        if (fminf(c.x, d.x) <= u + 1e-4f && fmaxf(c.x, d.x) >= u - 1e-4f) top = fmaxf(top, fabsf(d.x - c.x) < 1e-4f ? fmaxf(c.y, d.y) : Lerp(c.y, d.y, Clamp((u - c.x) / (d.x - c.x), 0, 1)));
    }
    return q->o.y + top;
}
static float pc_top_at(float x, float z, float lim, float r, int plates) { // highest piece top (or the ground) within r of (x, z) that is no higher than lim; plates: walls, floors and rails only
    float best = 0;
    for (int k = 0; k < npc; k++) {
        if (pc_far(&pcs[k], x, z)) continue;
        if (pcs[k].type >= P_RAMP && !plates) { float h = pc_height(&pcs[k], x, z); if (h <= lim) best = fmaxf(best, h); }
        Part q[NPART];
        Vector2 nn;
        for (int i = pc_parts(&pcs[k], q) - 1; i >= 0; i--) { float t = part_top(&q[i], x, z); if (t <= lim && t > best && part_out(&q[i], x, z, -1e6f, 1e6f, 0, &nn) < r) best = t; }
    }
    return best;
}
static float pc_floor_at(float x, float z, float lim) { return pc_top_at(x, z, lim, PR * 0.75f, 0); }
static float pc_floor(void) { return pc_floor_at(pos.x, pos.z, pos.y + PC_STEP); }
static int pc_room(float x, float z, float y0, float y1) { // nothing solid between heights y0 and y1 for a capsule at (x, z)
    for (int k = 0; k < npc; k++) {
        if (pc_far(&pcs[k], x, z)) continue;
        if (pcs[k].type >= P_RAMP) { float h = pc_height(&pcs[k], x, z); if (h > y0 + 0.05f && h - BT < y1) return 0; }
        Part q[NPART];
        Vector2 nn;
        for (int i = pc_parts(&pcs[k], q) - 1; i >= 0; i--) if (part_out(&q[i], x, z, y0 + 0.05f, y1, 0, &nn) < PR) return 0;
    }
    return 1;
}
static int pc_blocked(float x, float z) { // a ramp, a cone or a floor over your head cuts through the body at (x, z)
    float y = vel.y > 0 ? pos.y : fmaxf(pos.y, pc_floor_at(x, z, pos.y + PC_STEP)), top = y + pc_top() - pos.y; // as high as the slope there takes you
    for (int k = 0; k < npc; k++) {
        if (pc_far(&pcs[k], x, z)) continue;
        if (pcs[k].type == P_FLOOR) {
            Part q[NPART];
            Vector2 o;
            for (int i = pc_parts(&pcs[k], q) - 1; i >= 0; i--) if (q[i].kind == 1 && part_out(&q[i], x, z, y + PC_STEP, top, 0, &o) < 0) return 1;
        }
        if (pcs[k].type < P_RAMP) continue;
        float h = pc_height(&pcs[k], x, z);
        if (h > y + PC_STEP && h - BT < top) return 1;
    }
    return 0;
}
static void door_turn(Piece *p, float x, float z) { p->open = p->open & 1 ? p->open & 2 : 1 | (p->dir ? z > p->cz * BW : x < p->cx * BW) << 1, p->openT = (float)GetTime(); } // opens away from (x, z), or shuts
static void pc_push(Piece *p, float ox, float oz) { // out of the piece's plates level with the body, back to the side you came from; holes are open
    Part q[NPART];
    for (int i = 0, n = pc_parts(p, q); i < n; i++) {
        float side = q[i].kind == 1 ? 0 : (oz - q[i].o.z) * q[i].u.x - (ox - q[i].o.x) * q[i].u.z < 0 ? -1 : 1;
        Vector2 o;
        float d = part_out(&q[i], pos.x, pos.z, pos.y + PC_STEP, pc_top(), side, &o), vn = vel.x * o.x + vel.z * o.y;
        if (d >= PR || (q[i].kind == 1 && d < 0)) continue; // right under a floor: pc_blocked stops you
        if (q[i].kind == 2 && (sliding || BDOWN(B_WALK) || S.mode == COURSE) && vn < -MB_WALK * MB_CROUCH) { door_turn(p, ox, oz); continue; } // sprint or slide into a door: it bursts open; on the course running does it too
        pos.x += o.x * (PR - d), pos.z += o.y * (PR - d);
        if (vn < 0) vel.x -= o.x * vn, vel.z -= o.y * vn;
    }
}
static void pc_collide(float ox, float oz) { // ox, oz: position before this step's horizontal move. Never leaves you inside a piece
    for (int k = 0; k < npc && vel.y > 0; k++) { // head into a piece while rising: stop under it
        if (pc_far(&pcs[k], pos.x, pos.z)) continue;
        if (pcs[k].type >= P_RAMP) { float h = pc_height(&pcs[k], pos.x, pos.z) - BT; if (h > pos.y + PC_STEP && h < pc_top()) pos.y -= pc_top() - h, vel.y = 0; }
        Part q[NPART];
        Vector2 o;
        for (int i = pc_parts(&pcs[k], q) - 1; i >= 0; i--) { // free up to the middle of the body, blocked at the head: it is above you
            float mid = (pos.y + pc_top()) / 2, bot = q[i].kind == 1 ? q[i].o.y - q[i].t / 2 : mid;
            float d = part_out(&q[i], pos.x, pos.z, mid, pc_top(), 0, &o);
            if (d >= PR * 0.9f || (q[i].kind == 1 && d > 0) || part_out(&q[i], pos.x, pos.z, pos.y + PC_STEP, mid, 0, &o) < PR) continue; // a floor's edge beside your head: round it, up through the hole
            for (int b = 0; b < 6 && q[i].kind != 1; b++) if (part_out(&q[i], pos.x, pos.z, mid, Lerp(mid, pc_top(), (b + 1) / 6.0f), 0, &o) >= PR * 0.9f) bot = Lerp(mid, pc_top(), (b + 1) / 6.0f);
            pos.y -= pc_top() - bot, vel.y = 0;
        }
    }
    for (int k = 0; k < npc; k++) if (!pc_far(&pcs[k], pos.x, pos.z)) pc_push(&pcs[k], ox, oz);
    if (pc_blocked(pos.x, pos.z) && !pc_blocked(ox, oz)) { // ramp sides and undersides: undo the move on the blocked axis, slide along the other (already inside: let you walk out)
        if (!pc_blocked(ox, pos.z)) pos.x = ox, vel.x = 0;
        else if (!pc_blocked(pos.x, oz)) pos.z = oz, vel.z = 0;
        else pos.x = ox, pos.z = oz, vel.x = vel.z = 0;
    }
    pos.x = Clamp(pos.x, -140, 140), pos.z = Clamp(pos.z, -140, 140);
    float fl = pc_floor();
    if (vel.y <= 0 && pos.y - fl < UC(30)) { // snap to slopes and small drops: full speed up and down ramps, no bump at seams
        if (fl - pos.y > UC(15)) stepLag += fl - pos.y;
        if (pos.y > fl) land(vel.y);
        pos.y = fl;
    }
}
static int pc_overlap(const Piece *g) { // it cuts through your body
    Part q[NPART];
    Vector2 o;
    if (g->type >= P_RAMP) { float h = pc_height(g, pos.x, pos.z); if (h > pos.y + UC(5) && h - BT < pc_top()) return 1; }
    for (int i = pc_parts(g, q) - 1; i >= 0; i--) if (part_out(&q[i], pos.x, pos.z, pos.y + UC(5), pc_top(), 0, &o) < PR - UC(2)) return 1;
    return 0;
}
static void pc_new_push(Piece *g) { // a floor up to your waist or a slope through you lifts you onto it; anything else built into you stays yellow and open until you are out of it
    float h = -1e9f;
    if (g->type == P_FLOOR) {
        Part q[NPART];
        Vector2 o;
        for (int i = pc_parts(g, q) - 1; i >= 0; i--) if (q[i].kind == 1 && part_out(&q[i], pos.x, pos.z, -1e6f, 1e6f, 0, &o) < PR) h = g->lv * BH;
    } else if (g->type != P_WALL) h = pc_height(g, pos.x, pos.z);
    if (h > pos.y && h <= (g->type == P_FLOOR ? pos.y + UC(100) : pc_top() + UC(40))) stepLag += h + UC(1) - pos.y, pos.y = h + UC(1), vel.y = fmaxf(vel.y, 0);
    g->wait = pc_overlap(g);
}
static float fall_damage(float w) { return w < 3.7f ? 0 : w < 5 ? 19 + 30 * (w - 4) : 49 + 50 * (w - 5); } // w walls high, from a player's chart: 4 walls 19, 5 walls 49, 6 walls 99
static float floor_at(void) { // floor height under the player; steps up to 0.75 m count as floor, in the air 0.3
    if (FNITE) return pc_floor();
    if (!CUSTOM) return ONMAP ? top_at(pos.x, pos.z, pos.y + (airborne ? 0.3f : STEP_UP), 0) : 0;
    RayCollision rc = grid_ray((Ray){{pos.x, pos.y + 0.75f, pos.z}, {0, -1, 0}}, 80);
    return rc.hit ? rc.point.y : -1e9f;
}
static int shotsMoving, movPct; // movPct: how fast you ran at the last inaccurate shot, 0 in the air
static float movT = -9;
static Sound sStep[6];
static void doors_reset(void) { doors_find(), vdT[0] = vdT[1] = -9, doors_set(0); }
static void step_sound(void) { Sound s = sStep[GetRandomValue(0, 5)]; SetSoundPitch(s, 0.9f + frand() * 0.2f), PlaySound(s); }
static float hspeed(void) { return sqrtf(vel.x * vel.x + vel.z * vel.z); }
static float wep_speed(int scoped) { // CS2 run speeds over the AK's 215 u/s: knife 250, pistol 240, M4 225, AWP 200 (100 scoped)
    if (MV == 2) return wep == 2 ? 1.25f : val_run(scoped); // Valorant over the rifle's 5.4 m/s (80 % of the knife's 6.75): Ghost 85 %, Operator 76 % (72 % scoped), rifles 76 % while aiming
    if (wep == 2) return 1.163f;
    if (MV != 1) return 1;
    return wep == 1 ? 1.116f : wep == 3 ? (scoped ? 0.465f : 0.93f) : S.recoilPat ? 1.047f : 1;
}
static float sprintSt = 100, sprintT, hurdleT, hurdleL, hurdleY, fallTop, groundT = -9, splatT = -9;
static int wasAir, chain; // chain: jumps in quick succession
static Vector3 hurdleA, hurdleB;
static int try_hurdle(Vector3 f, float now) { // jump at a low wall, rail or window while running: a flat hop over it that lands behind it. 0: nothing to hurdle
    float sp = hspeed();
    if (sp < UC(250)) return 0;
    for (float d = PR; d < PR + UC(110); d += UC(8)) {
        float x = pos.x + f.x * d, z = pos.z + f.z * d, top = pc_top_at(x, z, pos.y + MB_HURDLE, UC(4), 1), e = d + fmaxf(d, PR + UC(30));
        if (top < pos.y + PC_STEP) continue;
        if (!pc_room(x, z, top + UC(5), top + UC(115))) return 0; // tucked up
        if (!pc_room(pos.x + f.x * e, pos.z + f.z * e, pos.y + PC_STEP, pos.y + PH)) return 0;
        hurdleT = now, hurdleL = e / fmaxf(sp, MB_WALK), hurdleY = top + UC(5), hurdleA = pos, hurdleB = (Vector3){pos.x + f.x * e, pos.y, pos.z + f.z * e};
        return 1;
    }
    return 0;
}
#include "feel.h"
static int mag(int w) { return w == 2 ? 0 : w == 4 ? 5 : VAL ? VG[gun_i(w)].mag : w ? w > 2 ? 5 : 12 : 30; }
static float val_run(int scoped) { return VLW->pace[scoped && VLW->pace[1]] / 0.8f; }
static float val_zoom(void) { return VLW->zoom[scope > 1 && VLW->zoom[1]]; }
static void move_builder(float dt) {
    float now = (float)GetTime();
    Vector3 f = forward_dir(yaw, 0), rt = {-f.z, 0, f.x};
    float fw = (float)(BDOWN(B_FWD) - BDOWN(B_BACK)), sw = (float)(BDOWN(B_RIGHT) - BDOWN(B_LEFT));
    Vector3 wish = Vector3Add(Vector3Scale(f, fw), Vector3Scale(rt, sw));
    float wl = Vector3Length(wish);
    if (wl > 0) wish = Vector3Scale(wish, 1 / wl);
    stamina = 0, stepLag *= expf(-dt * 14);
    if (hurdleT) { // over the obstacle and down behind it
        float k = (now - hurdleT) / hurdleL;
        if (k < 1) { pos = Vector3Lerp(hurdleA, hurdleB, k), pos.y += (hurdleY - hurdleA.y) * fminf(1, 1.7f * sinf(k * PI)), airborne = 1; return; }
        vel = Vector3Scale(Vector3Subtract(hurdleB, hurdleA), 1 / hurdleL), vel.y = 0, hurdleT = 0, pos = hurdleB, fallTop = pos.y;
    }
    int crouch = BDOWN(B_CROUCH);
    if (now - splatT < 1.2f) crouch = 1, fw = wl = 0, wish = (Vector3){0}; // knocked down
    float fl = pc_floor();
    int ground = pos.y <= fl + 0.001f && vel.y <= 0;
    int sprint = BDOWN(B_WALK) && fw > 0 && sprintSt > 0 && !crouch && !sliding;
    if (sprint && ground && hspeed() > 0.5f) sprintSt = fmaxf(0, sprintSt - MB_STAM_DRAIN * dt), sprintT = now;
    else if (now - sprintT > MB_STAM_DELAY) sprintSt = fminf(100, sprintSt + MB_STAM_REGEN * dt);
    if (ground && !sliding && BPRESS(B_CROUCH) && BDOWN(B_WALK) && hspeed() > MB_WALK * 0.9f) sliding = 1; // crouch while sprinting: slide
    if (sliding && (!crouch || BPRESS(B_JUMP) || BPRESS(B_JUMP2) || BPRESS(B_WALK) || hspeed() < MB_WALK * MB_CROUCH)) sliding = 0; // jump or sprint cancels
    int low = 0, tall = 1; // duck by yourself where only a crouched body fits, as on a ramp under a half-open floor, and get up when there is room
    if (npc) {
        float sp = hspeed(), k = ground && sp > 0.5f ? UC(45) / sp : 0, x = pos.x + vel.x * k, z = pos.z + vel.z * k, y = ground ? pc_floor_at(x, z, pos.y + PC_STEP) : pos.y, h = pc_top() - pos.y;
        low = ground && !pc_room(x, z, y, y + h) && pc_room(x, z, y, y + PH * 0.72f), tall = pc_room(pos.x, pos.z, pos.y, pos.y + h + UC(8)) && (!ground || pc_room(x, z, y, y + h + UC(8)) || !pc_room(x, z, y, y + PH * 0.72f));
    }
    duck = Clamp(duck + (crouch || low ? dt : tall ? -dt : 0) * 8, 0, 1);
    if (BPRESS(B_JUMP) || BPRESS(B_JUMP2) || BDOWN(B_JUMP) || BDOWN(B_JUMP2)) jumpBuf = now; // holding jump keeps hopping
    if (ground && (BPRESS(B_JUMP) || BPRESS(B_JUMP2)) && fw > 0 && try_hurdle(f, now)) return;
    if (ground && now - jumpBuf < 0.016f && now - splatT > 1.2f) { // jump keeps your speed; higher out of a sprint
        int sj = sprint || now - sprintT < 0.1f;
        chain = now - groundT < 0.1f ? chain + (chain < 3) : 0; // jump fatigue: hop after hop gets lower. Epic has it, the amounts are guesses
        vel.y = sqrtf(2 * MB_GRAV * MB_JUMP * (sj ? MB_SPRINT_JUMP : 1)) * (1 - 0.1f * chain), ground = 0, jumpBuf = -9, sliding = 0;
        if (sj) sprintSt = fmaxf(0, sprintSt - MB_STAM_JUMP), sprintT = now;
    }
    float wishSpeed = (sprint ? MB_SPRINT : MB_WALK) * (fw < 0 ? MB_BACK : 1) * (crouch && duck > 0.5f ? MB_CROUCH : 1);
    if (ground && sliding) { // keeps its line; slows on the flat, speeds up downhill
        float sp = hspeed();
        Vector3 d = {vel.x / sp, 0, vel.z / sp};
        float sl = (pc_floor_at(pos.x + d.x * 0.2f, pos.z + d.z * 0.2f, pos.y + PC_STEP) - fl) / 0.2f; // rise per unit along the slide
        sp += (sl < -0.05f ? MB_GRAV * 0.6f * -sl / sqrtf(1 + sl * sl) : -MB_SLIDE_DECAY) * dt;
        sp = fminf(sp, MB_SLIDE_MAX), vel.x = d.x * sp, vel.z = d.z * sp;
    } else {
        if (ground) { float sp = hspeed(); if (sp > 0) { float k = fmaxf(sp - fmaxf(sp, UC(300)) * MB_FRICTION * dt, 0) / sp; vel.x *= k, vel.z *= k; } }
        float add = wishSpeed - (vel.x * wish.x + vel.z * wish.z), most = fmaxf(hspeed(), wishSpeed);
        if (wl > 0 && add > 0) { float as = fminf(MB_ACCEL * (ground ? 1 : MB_AIR) * dt * wishSpeed, add); vel.x += as * wish.x, vel.z += as * wish.z; }
        if (hspeed() > most) { float k = most / hspeed(); vel.x *= k, vel.z *= k; } // turning in the air steers, it never adds speed
    }
    if (!ground) {
        vel.y = fmaxf(vel.y - MB_GRAV * dt, -MB_FALL), pos.y += vel.y * dt;
        if (pos.y <= fl) land(vel.y), pos.y = fl, vel.y = 0, groundT = now;
    }
    float ox = pos.x, oz = pos.z;
    pos.x += vel.x * dt, pos.z += vel.z * dt;
    pc_collide(ox, oz);
    fl = pc_floor();
    float hs = hspeed();
    jumpH = pos.y - fl, airborne = jumpH > 0.001f;
    if (airborne) fallTop = wasAir ? fmaxf(fallTop, pos.y) : pos.y;
    else if (wasAir) {
        int dm = (int)roundf(fall_damage((fallTop - pos.y) / BH)), dead = dm > 0 && dm >= php;
        php = dead ? 1 : php - dm;
        if (dead) splatT = now, vel = (Vector3){0}, msg = "Splat", msgT = now; // a deadly fall leaves 1 health and knocks you flat (Fortnite v40.40)
    }
    wasAir = airborne;
    moveFrac = hs / MB_WALK;
    if (!airborne) walkPh += dt * hs * 1.5f;
    vmTilt = Lerp(vmTilt, (vel.x * rt.x + vel.z * rt.z) / MB_WALK, Clamp(dt * 8, 0, 1));
    if (!airborne && moveFrac > 0.6f && !sliding && (footT += dt * hs / 2.2f) > 1) footT = 0, step_sound();
}
static float vstop(float f, int counter) { // Valorant: how fast you lose speed at this part of the run speed (parts a second). Riot's times from a full run to 61 % / 25 % / standing: 55 / 104 / 160 ms with the opposite key, 65 / 110 / 170 without
    static const float V[2][3] = {{6, 8, 4.167f}, {7.091f, 7.347f, 4.464f}};
    return V[counter][f > 0.61f ? 0 : f > 0.25f ? 1 : 2];
}
static float eye_y(void) { return EYE * (1 - 0.28f * duck) + pos.y - (VAL || FNITE ? 0.05f : 0.02f) * land_dip() - stepLag; } // CS2 dips the view by angle instead, see cs_landed
static int ropeOn; // 1 + the rope you hang on
static int rope_near(void) { // the rope in reach, -1 none
    for (int i = 0; i < 2 && ONMAP && MD->v && !FNITE && !CUSTOM; i++) {
        const short *r = MD->v->rope[i];
        if (r[2] && pos.y < r[2] / 100.0f - 0.6f && Vector2Distance((Vector2){pos.x, pos.z}, vm_at(MD->v, r[0], r[1])) < 1.4f) return i;
    }
    return -1;
}
static int rope_move(float dt, int up, int grab, int jump, int quiet) { // Use: hold on. Forward and back climb, jump lets go. 1: you hang
    int n = ropeOn ? ropeOn - 1 : grab ? rope_near() : -1;
    if (n < 0 || !MD->v || !MD->v->rope[n][2]) return ropeOn = 0;
    const short *r = MD->v->rope[n];
    Vector2 q = vm_at(MD->v, r[0], r[1]), l = Vector2Normalize(Vector2Subtract(vm_at(MD->v, r[0], r[1] + r[3]), q)), at = Vector2Subtract(q, Vector2Scale(l, 0.5f)); // l: towards the ledge
    float top = r[2] / 100.0f, fl = floor_h(at.x, at.y);
    if (Vector2Distance((Vector2){pos.x, pos.z}, at) > 3) return ropeOn = 0; // moved elsewhere: a new round
    if (!ropeOn) step_sound();
    ropeOn = n + 1, stepLag = 0;
    if (jump) { Vector3 f = forward_dir(yaw, 0); vel = (Vector3){f.x * 4, 2.5f, f.z * 4}; return ropeOn = 0; }
    at = Vector2MoveTowards((Vector2){pos.x, pos.z}, at, dt * 6);
    vel = (Vector3){0, up * (quiet ? 2.4f : 4.3f), 0}, pos = (Vector3){at.x, pos.y + vel.y * dt, at.y};
    if (up && !quiet && (footT += dt * 4.3f / 1.3f) > 1) footT = 0, step_sound();
    if (pos.y >= top) { pos.y = top, vel = (Vector3){l.x * 4.5f, 3, l.y * 4.5f}; return ropeOn = 0; } // over the edge
    if (pos.y <= fl) { pos.y = fl, vel.y = 0; if (up < 0) return ropeOn = 0; }
    return 1;
}
static void move_player(float dt) {
    if (BUILDER) { move_builder(dt); return; }
    const Move *mv = &MOVES[MV];
    int cs = MV != 2, crouch = BDOWN(B_CROUCH), walk = BDOWN(B_WALK), pressed = jumpHit;
    Vector3 f = forward_dir(yaw, 0), rt = {-f.z, 0, f.x};
    Vector3 wish = Vector3Add(Vector3Scale(f, (float)(BDOWN(B_FWD) - BDOWN(B_BACK))), Vector3Scale(rt, (float)(BDOWN(B_RIGHT) - BDOWN(B_LEFT))));
    mvT += dt, jumpHit = 0;
    if (cs) { // sv_timebetweenducks 0.4; every crouch costs crouch speed, which comes back at 3 a second
        if (!crouch) ducked = 0;
        else if (!ducked && mvT - duckT < 0.4f) crouch = 0;
        else if (!ducked) ducked = 1, duckT = mvT, duckSp = fmaxf(duckSp - 2, 1.5f);
        duckSp = fminf(duckSp + 3 * dt, 8);
    }
    duck = Clamp(duck + (crouch ? dt * (cs ? duckSp : 3.7f) : -dt * (cs ? 8 : 3.7f)), 0, 1); // Valorant 0.27 s, measured from footage
    if (rope_move(dt, BDOWN(B_FWD) - BDOWN(B_BACK), BPRESS(B_USE), pressed, walk)) {
        airborne = vel.y != 0, moveFrac = fabsf(vel.y) / mv->maxSpeed, jumpH = 0, vmTilt *= expf(-8 * dt); // climbing you miss, hanging still you do not
        return;
    }
    if (pressed) { // a fresh press only: holding jump never hops again. CS2: a press within 1/64 s of the last one is ignored (sv_jump_spam_penalty_time)
        if (!cs || mvT - pressT > 1 / 64.0f) jumpBuf = mvT;
        else pressed = 0;
        pressT = mvT;
    }
    stamina = fmaxf(0, stamina - 60 * dt); // sv_staminarecoveryrate 60
    stepLag *= expf(-dt * 14);
    float wl = Vector3Length(wish), top = mv->maxSpeed * wep_speed(SCOPED || ADS), mod = Lerp(walk ? cs ? 0.52f : 0.56f : 1, cs ? 0.34f : 0.33f, duck), slow = 1 - stamina / 100; // shift = walk; crouching overrides it
    if (cs) top *= (1 - 0.6f * tag) * slow * slow; // a rifle hit leaves 40 % (m_flFlinchVelocityModifierLarge)
    else if (tag > 0) top = Clamp((1 - tag) * 5, 0.15f * top, top); // the weapon files' tagging curve: up to 5 m/s within 0.25 s, never under 15 %
    tag = fmaxf(0, tag - dt / (cs ? 1.5f : 0.25f));
    if (wl > 0) wish = Vector3Scale(wish, 1 / wl);
    float fl = floor_at(), wishSpeed = top * mod;
    if (cs && pressed && vel.y < 0 && pos.y > fl && pos.y - fl < 0.0508f) land(vel.y), pos.y = fl, vel.y = 0; // within 2 units of the floor counts as landed
    int ground = pos.y <= fl + 0.001f && vel.y <= 0;
    if (ground && jumpBuf > landAt - 0.0039f) { // sv_bhop_time_window: a press within 3.9 ms of a landing faster than your run speed is a bunny hop and keeps that speed. Any other waits for the next 1/64 s tick
        int hop = cs && jumpBuf - landAt < 0.0039f && Vector2Length(landVel) > top;
        if (hop) vel.x = landVel.x, vel.z = landVel.y;
        if (hop || !cs || mvT - landAt >= 1 / 64.0f) {
            vel.y = mv->jump * (cs ? 1 - stamina / 100 : 1), ground = 0, jumpBuf = -9;
            float k = cs ? 7.264f / fmaxf(hspeed(), 0.01f) : 1; // never over 286 units a second out of a jump
            if (k < 1) vel.x *= k, vel.z *= k;
        }
    }
    if (ground && !cs) { // Valorant: towards the speed you ask for at a set rate, no slope to coast down
        Vector2 v = {vel.x, vel.z}, to = {wish.x * wishSpeed * (wl > 0), wish.z * wishSpeed * (wl > 0)};
        float run = mv->maxSpeed * wep_speed(SCOPED || ADS), sp = Vector2Length(v), along = v.x * to.x + v.y * to.y;
        v = Vector2MoveTowards(v, to, dt * (wl > 0 && along >= 0 && sp <= wishSpeed + 0.01f ? mv->accel : run * vstop(sp / run, wl > 0 && along < 0))); // shortcut: Riot has not published how fast you speed up, this is as fast as the opposite key stops you
        vel.x = v.x, vel.z = v.y;
    } else {
        float sp = hspeed();
        if (ground && sp > 0) { float k = fmaxf(sp - fmaxf(sp, mv->stopSpeed) * mv->friction * dt, 0) / sp; vel.x *= k, vel.z *= k; }
        float add = (ground ? wishSpeed : fminf(wishSpeed, 0.762f)) - (vel.x * wish.x + vel.z * wish.z); // air: wishspeed capped at 30 u/s
        if (wl > 0 && add > 0) { // sv_airaccelerate 12. On the ground by the weapon's run speed; walking and crouching by a share of the knife's 250 u/s
            float as = fminf((ground ? mv->accel * (mod < 1 ? 6.35f * mod : top) : 12 * wishSpeed) * dt, add);
            vel.x += as * wish.x, vel.z += as * wish.z;
        }
        sp = hspeed();
        float most = cs ? ground ? top : 1e9f : fmaxf(mv->maxSpeed * wep_speed(0), 0.01f); // Valorant: strafing in the air steers, but never gains speed, so no bunny hopping
        if (sp > most) vel.x *= most / sp, vel.z *= most / sp;
    }
    if (!ground) {
        vel.y -= mv->gravity * dt, pos.y += vel.y * dt;
        if (pos.y <= fl) land(vel.y), pos.y = fl, vel.y = 0;
    }
    pos.x += vel.x * dt, pos.z += vel.z * dt;
    if (CUSTOM) { // 8 rays at knee and chest height push the player 0.45 m off walls and cancel velocity into them
        for (int h = 0; h < 2; h++)
            for (int i = 0; i < 8; i++) {
                Vector3 d = {cosf(i * PI / 4), 0, sinf(i * PI / 4)};
                RayCollision rc = grid_ray((Ray){{pos.x, pos.y + (h ? 2.0f : 0.9f), pos.z}, d}, 0.45f);
                if (!rc.hit) continue;
                float push = 0.45f - rc.distance, vd = vel.x * d.x + vel.z * d.z;
                pos.x -= d.x * push, pos.z -= d.z * push;
                if (vd > 0) vel.x -= d.x * vd, vel.z -= d.z * vd;
            }
        fl = floor_at();
        if (fl < -1e8f) { site_reset(); return; } // fell out of the map
        if (vel.y <= 0 && (ground ? pos.y - fl < 0.45f : pos.y <= fl)) { if (!ground) land(vel.y), vel.y = 0; pos.y = fl; } // follow steps, slopes and small drops
    } else if (ONMAP) { // push the 0.4 m player circle out of every block along the shallower axis (box-shaped corners: fine at this scale)
        for (int i = 0; i < NMAP; i++) { // circle vs box: push out along the contact normal, keep the speed along the wall so corners slide instead of stopping you dead
            const Blk *b = &MAP[i];
            if (b->c.y + b->s.y / 2 <= pos.y + (airborne ? 0.3f : STEP_UP) || b->c.y - b->s.y / 2 >= pos.y + BODY_H) continue; // stepped onto, or overhead
            Vector2 o = blk_loc(b, pos.x, pos.z);
            float hx = b->s.x / 2, hz = b->s.z / 2, dx = o.x - Clamp(o.x, -hx, hx), dz = o.y - Clamp(o.y, -hz, hz), d = sqrtf(dx * dx + dz * dz), nx, nz, push;
            if (d >= 0.4f) continue;
            if (d > 1e-5f) nx = dx / d, nz = dz / d, push = 0.4f - d;
            else { // centre inside the box: out along the shallower axis
                float px = hx + 0.4f - fabsf(o.x), pz = hz + 0.4f - fabsf(o.y);
                nx = px < pz ? copysignf(1, o.x) : 0, nz = px < pz ? 0 : copysignf(1, o.y), push = fminf(px, pz);
            }
            if (b->yaw) { float c = cosf(b->yaw), s = sinf(b->yaw), t = nx * c + nz * s; nz = nz * c - nx * s, nx = t; } // back to world
            float vn = vel.x * nx + vel.z * nz;
            pos.x += nx * push, pos.z += nz * push;
            if (vn < 0) vel.x -= nx * vn, vel.z -= nz * vn;
        }
        fl = floor_at();
        if (vel.y <= 0 && (ground ? pos.y - fl < 0.45f : pos.y <= fl) && pos.y != fl) { if (!ground) land(vel.y); else stepLag += fl - pos.y; pos.y = fl, vel.y = 0; } // up and down steps, the view eases after
    } else {
        if (fabsf(pos.x) > 12) pos.x = Clamp(pos.x, -12, 12), vel.x = 0;
        if (pos.z < -6 || pos.z > 6) pos.z = Clamp(pos.z, -6, 6), vel.z = 0;
    }
    float hs = hspeed();
    moveFrac = hs / mv->maxSpeed, jumpH = pos.y - fl, airborne = jumpH > 0.001f;
    if (!airborne) walkPh += dt * hs * 1.5f; // bob only on the ground
    vmTilt = Lerp(vmTilt, (vel.x * rt.x + vel.z * rt.z) / mv->maxSpeed, Clamp(dt * 8, 0, 1));
    if (!airborne && hs > 0.6f * mv->maxSpeed * wep_speed(SCOPED || ADS) && (footT += dt * hs / (cs ? 1.64f : 2.2f)) > 1) footT = 0, step_sound(); // walking (shift) is silent. CS2: a step every 0.3 s at full speed
}
// Weapon models, embedded in the exe. raylib has no load-from-memory for models, so its file callback serves the bytes.
static Vector3 magOff, magRot; // reload pose: magazine offset, rotation (deg about its front lip); zero = in place
static float boltZ, boltR; // bolt or slide: pulled back (units), bolt handle turned up (deg)
enum { WP_PISTOL, WP_AK, WP_M4, WP_AWP, WP_VANDAL, WP_HUSH, WP_MOTH, WP_HERON, WP_PUMP, WP_ANVIL, WP_WASP, WP_KESTREL, WP_STAG, WP_KNIFE, NWP = WP_KNIFE + 5 }; // knives follow in S.knife order. Parts (meshes): 0 body, 1 magazine (shotgun: a shell), 2 bolt (pistols: silencer, shotgun: pump), 3 pistol slide; butterfly: handle, blade, latch
static Model wpModel[NWP], handM, botM; // rigged hand; bot body
static BoundingBox wpBox[NWP][4]; // per part
#define RIFLE wp_of(0, 0) // what bots hold
#define PIST(mi) ((mi) == WP_PISTOL || (mi) == WP_MOTH || (mi) == WP_ANVIL)
#define SNIP(mi) ((mi) == WP_AWP || (mi) == WP_HERON || (mi) == WP_KESTREL)
#define GUN_PARTS(mi) ((mi) == WP_PISTOL && S.pistolModel ? 11 : 15) // no silencer
static int wp_of(int g, int knife) { // the model of a gun number
    int w = g & 7, k = g >> 3;
    return w == 0 ? VAL ? (int[]){WP_VANDAL, WP_HUSH, WP_STAG, WP_WASP}[k] : S.rifleModel ? WP_AK : WP_M4 : w == 1 ? k ? WP_ANVIL : VAL && !(S.pistolModel & 1) ? WP_MOTH : WP_PISTOL : w == 2 ? WP_KNIFE + knife : w == 3 ? !VAL ? WP_AWP : k ? WP_KESTREL : WP_HERON : WP_PUMP;
}
static ModelAnimation *botA;
static int botAN, botHand = -1, bArm[2][3] = {{-1, -1, -1}, {-1, -1, -1}}; // [right, left][upper arm, forearm, hand]
static Transform botPose[128];
static int bone_under(int j, int root) { // j is root or one of its descendants
    for (; j >= 0; j = botM.bones[j].parent) if (j == root) return 1;
    return 0;
}
static void bot_turn(int root, Vector3 pv, Quaternion q) { // rotate a bone and everything below it about pv
    for (int j = 0; j < botM.boneCount; j++)
        if (bone_under(j, root)) botPose[j].translation = Vector3Add(pv, Vector3RotateByQuaternion(Vector3Subtract(botPose[j].translation, pv), q)), botPose[j].rotation = QuaternionNormalize(QuaternionMultiply(q, botPose[j].rotation));
}
static void bot_ik(int side, Vector3 target, Vector3 pole) { // two-bone IK: wrist to target, elbow bent toward pole
    const int *b = bArm[side];
    Vector3 A = botPose[b[0]].translation, B = botPose[b[1]].translation, C = botPose[b[2]].translation;
    float l1 = Vector3Distance(A, B), l2 = Vector3Distance(B, C), d = Clamp(Vector3Distance(A, target), 0.05f, (l1 + l2) * 0.999f);
    Vector3 dir = Vector3Normalize(Vector3Subtract(target, A)), p = Vector3Subtract(pole, A);
    p = Vector3Normalize(Vector3Subtract(p, Vector3Scale(dir, Vector3DotProduct(p, dir))));
    float ca = Clamp((l1 * l1 + d * d - l2 * l2) / (2 * l1 * d), -1, 1), sa = sqrtf(1 - ca * ca);
    Vector3 Bn = Vector3Add(A, Vector3Add(Vector3Scale(dir, l1 * ca), Vector3Scale(p, l1 * sa)));
    bot_turn(b[0], A, QuaternionFromVector3ToVector3(Vector3Normalize(Vector3Subtract(B, A)), Vector3Normalize(Vector3Subtract(Bn, A))));
    B = botPose[b[1]].translation, C = botPose[b[2]].translation;
    bot_turn(b[1], B, QuaternionFromVector3ToVector3(Vector3Normalize(Vector3Subtract(C, B)), Vector3Normalize(Vector3Subtract(target, B))));
}
static Model solM; // the players of the Realistic quality, same skeleton
#define SOLDIER (REAL && solM.meshCount)
static void bot_bones(void) { Transform *p = botPose; UpdateModelAnimationBones(SOLDIER ? solM : botM, (ModelAnimation){botM.boneCount, 1, botM.bones, &p}, 0); } // botPose to the shader
static ModelAnimation *bot_anim(const char *n) { // by name, first one if missing
    for (int i = 0; i < botAN; i++) if (strstr(botA[i].name, n)) return &botA[i];
    return botA;
}
static const unsigned char *embedP;
static int embedN;
static unsigned char *embed_file(const char *name, int *size) {
    (void)name;
    unsigned char *d = RL_MALLOC(embedN);
    memcpy(d, embedP, embedN), *size = embedN;
    return d;
}
static void load_weapons(void) {
    embedP = md_hands, embedN = (int)(md_hands_end - md_hands);
    SetLoadFileDataCallback(embed_file);
    handM = LoadModel("hands.glb");
    embedP = md_bot, embedN = (int)(md_bot_end - md_bot);
    botM = LoadModel("bot.glb"), botA = LoadModelAnimations("bot.glb", &botAN);
    SetLoadFileDataCallback(NULL);
    for (int m = 0; m < botM.materialCount; m++) botM.materials[m].shader = sh;
    static const char *an[3] = {"DEF-upper_arm", "DEF-forearm", "DEF-hand"};
    for (int i = 0; i < botM.boneCount; i++) {
        if (!strcmp(botM.bones[i].name, "DEF-hand.R")) botHand = i;
        for (int s = 0; s < 2; s++)
            for (int k = 0; k < 3; k++) if (!strcmp(botM.bones[i].name, TextFormat("%s.%c", an[k], s ? 'L' : 'R'))) bArm[s][k] = i;
    }
    if (botM.boneCount > 53) botAN = 0; // more than the shader holds: fall back to the capsule bots
    for (int m = 0; m < handM.materialCount; m++) {
        MaterialMap *mp = handM.materials[m].maps;
        handM.materials[m].shader = sh;
        mp[MATERIAL_MAP_METALNESS] = mp[MATERIAL_MAP_OCCLUSION], mp[MATERIAL_MAP_OCCLUSION] = (MaterialMap){0}; // the mask goes to the shader's texture1
        for (int k = 0; k < 3; k++) if (mp[k].texture.id > 1) GenTextureMipmaps(&mp[k].texture), SetTextureFilter(mp[k].texture, TEXTURE_FILTER_ANISOTROPIC_8X);
    }
    const unsigned char *b[NWP] = {wp_pistol, wp_ak47, wp_m4, wp_awp, wp_vandal, wp_hush, wp_moth, wp_heron, wp_breaker, wp_anvil, wp_wasp, wp_kestrel, wp_stag, wp_karambit, wp_butterfly, wp_bayonet, wp_dagger, wp_kukri}, *e[NWP] = {wp_pistol_end, wp_ak47_end, wp_m4_end, wp_awp_end, wp_vandal_end, wp_hush_end, wp_moth_end, wp_heron_end, wp_breaker_end, wp_anvil_end, wp_wasp_end, wp_kestrel_end, wp_stag_end, wp_karambit_end, wp_butterfly_end, wp_bayonet_end, wp_dagger_end, wp_kukri_end};
    for (int i = 0; i < NWP; i++) { // modelled in the game's frame: muzzle / blade to -z, origin where the hand code wants it
        embedP = b[i], embedN = (int)(e[i] - b[i]);
        SetLoadFileDataCallback(embed_file);
        wpModel[i] = LoadModel("weapon.glb");
        SetLoadFileDataCallback(NULL);
        for (int m = 0; m < wpModel[i].meshCount && m < 4; m++) wpBox[i][m] = GetMeshBoundingBox(wpModel[i].meshes[m]);
        for (int m = 0; m < wpModel[i].materialCount; m++) {
            MaterialMap *mp = wpModel[i].materials[m].maps;
            wpModel[i].materials[m].shader = sh;
            if (!mp[MATERIAL_MAP_OCCLUSION].texture.id) { Image im = GenImageColor(1, 1, (Color){0, 140, 0, 255}); mp[MATERIAL_MAP_OCCLUSION].texture = LoadTextureFromImage(im), UnloadImage(im); } // modded file without a mask: plain plastic
            mp[MATERIAL_MAP_NORMAL] = mp[MATERIAL_MAP_OCCLUSION], mp[MATERIAL_MAP_OCCLUSION] = (MaterialMap){0}; // the mask goes to the shader's texture2
            for (int k = 0; k < 2; k++) {
                Texture *t = &mp[k ? MATERIAL_MAP_NORMAL : MATERIAL_MAP_ALBEDO].texture;
                if (t->id && t->id != rlGetTextureIdDefault()) GenTextureMipmaps(t), SetTextureFilter(*t, TEXTURE_FILTER_ANISOTROPIC_8X);
            }
        }
    }
}
static void load_soldier(void) {
    embedP = md_soldier, embedN = (int)(md_soldier_end - md_soldier);
    SetLoadFileDataCallback(embed_file), solM = LoadModel("soldier.glb"), SetLoadFileDataCallback(NULL);
    if (solM.boneCount != botM.boneCount) solM.meshCount = 0; // a mod with another skeleton: the simple figure stays
    for (int i = 0; i < solM.materialCount; i++) {
        solM.materials[i].shader = sh;
        for (int k = 0; k < 2; k++) {
            Texture *t = &solM.materials[i].maps[k ? MATERIAL_MAP_NORMAL : MATERIAL_MAP_ALBEDO].texture;
            if (t->id && t->id != rlGetTextureIdDefault()) GenTextureMipmaps(t), SetTextureFilter(*t, TEXTURE_FILTER_ANISOTROPIC_8X);
        }
    }
}
static void ring3d(Vector3 c, float r0, float r1, Color col) { // flat ring facing the player (+z)
    rlBegin(RL_TRIANGLES);
    rlColor4ub(col.r, col.g, col.b, col.a);
    for (int i = 0; i < 40; i++) {
        float a = i * 2 * PI / 40, b = (i + 1) * 2 * PI / 40;
        rlVertex3f(c.x + cosf(a) * r0, c.y + sinf(a) * r0, c.z), rlVertex3f(c.x + cosf(a) * r1, c.y + sinf(a) * r1, c.z), rlVertex3f(c.x + cosf(b) * r1, c.y + sinf(b) * r1, c.z);
        rlVertex3f(c.x + cosf(a) * r0, c.y + sinf(a) * r0, c.z), rlVertex3f(c.x + cosf(b) * r1, c.y + sinf(b) * r1, c.z), rlVertex3f(c.x + cosf(b) * r0, c.y + sinf(b) * r0, c.z);
    }
    rlEnd();
}
static int popIdx;
typedef struct { Vector3 p, n; float t; int blood; } Decal; // n: surface normal
static Decal decals[64];
static int decalIdx;

static void go(int s) { state = s, fadeT = (float)GetTime(), uiEat = 1; }

static void burst(Vector3 p, Color c, int n, float speed) {
    for (int i = 0; i < n; i++) {
        Vector3 d = Vector3Normalize((Vector3){frand() - 0.5f, frand() - 0.5f, frand() * 0.6f});
        parts[partIdx++ % 192] = (Particle){p, Vector3Add(Vector3Scale(d, speed * (0.4f + frand())), (Vector3){0, 1.5f, 0}), 0.45f, 0, c};
    }
}
static void puff(Vector3 p, Vector3 n, Color c, float r) { // dust off a surface, drifting along its normal
    for (int i = 0; i < 3; i++) parts[partIdx++ % 192] = (Particle){p, Vector3Add(Vector3Scale(n, 0.5f + frand()), (Vector3){(frand() - 0.5f) * 0.6f, (frand() - 0.2f) * 0.6f, (frand() - 0.5f) * 0.6f}), 0.45f + 0.35f * frand(), r * (0.7f + 0.6f * frand()), c};
}

// New spot for target i, apart from the others. Gridshot uses the 3x3 grid, Spidershot alternates center / out.
// ---------- Creative: build and edit controls ----------
static void build_sound(Vector3 p), build_tick(void), play_hit(int i); // below the sound setup
static int cr_key(int a) { // Creative: this action's key is also a build or edit key, which wins (Q, E, G are shared by default)
    for (int i = B_WALL; i < NB && FNITE; i++) if (S.bind[a] && S.bind[a] == S.bind[i]) return 1;
    return 0;
}
static int buildP = -1, buildMat, buildRot, editI = -1, editMask, editPaint = -1, editPath[8], editPathN, editFace, preEdit[4], preDir; // buildP: piece in hand (-1 = weapon); editI NPC: the blueprint; editPaint: what a held click paints, -1 none; editPath: a ramp edit's drag over its 3x3 grid; preEdit: blueprints edited before placing, as if you faced +x
#define NOBUILD (S.mode == COURSE || S.mode == EDSH) // edits only
#define BUILDING (FNITE && (buildP >= 0 || editI >= 0))
static float turboT; // next try while the button is held
static Vector2 editAt; // last grid point dragged over
static struct { Piece p; float t; } gone[8]; // slots of pieces just destroyed
static int goneN;
static int drillN; // Fortnite drills: edits made or pieces placed this round
int editing(void) { return editI; }
static const char *PIECE_NAMES[4] = {"WALL", "FLOOR", "RAMP", "CONE"}, *MAT_NAMES[3] = {"WOOD", "BRICK", "METAL"};
#define PITCH_UP 15 // looking above this: one level up
#define PITCH_DOWN -45 // below this: ramps one level down in your own cell ("build under me"), the rest too if their slot at your level is taken
#define PITCH_OWN 50 // looking up past this: your own cell (cone or floor over your head)
static int facing(void) { Vector3 f = forward_dir(yaw, 0); return fabsf(f.x) > fabsf(f.z) ? (f.x > 0 ? 0 : 2) : f.z > 0 ? 1 : 3; }
static int turn_edit(int type, int e, int k) { // an edit turned k quarters (+x to +z); walls: mirrored when seen from the other side
    if (type == P_WALL) return k % 4 == 1 || k % 4 == 2 ? wall_mirror(e) : e;
    for (k %= 4; k > 0; k--) {
        int o = 0;
#define TURN(t) ((t) % 2 * 2 + 1 - (t) / 2)
        if (type == P_RAMP && e & 2) o = (e & 3) | TURN(e >> 2 & 3) << 2 | TURN(e >> 4 & 3) << 4 | TURN(e >> 6 & 3) << 6;
        else { int sh = type == P_RAMP ? 2 : 0; for (int t = 0; t < 4; t++) if (e >> sh >> t & 1) o |= 1 << TURN(t); o = o << sh | (sh ? e & 3 : 0); }
#undef TURN
        e = o;
    }
    return e;
}
static int ghost_turn(int type) { return type == P_WALL ? (facing() == 1 || facing() == 2) ^ (buildRot & 1) : (facing() + buildRot) % 4; } // the way a pre-edited shape comes out; R turns it, mirrors a wall
static int thirdP; // third-person camera (Creative starts in it)
#define TP (thirdP && ONMAP && !deadUntil)
#define FOV (TP ? 80 : S.fov) // horizontal; Fortnite locks 80
#define CAM_BACK UC(420) // Epic gives no numbers for theirs: set by eye, whole body on the left of the crosshair, head just under it
#define CAM_SIDE UC(60)
#define CAM_UP UC(17)
static float camD = CAM_BACK, camS = 1; // how far back it is, how much of the shoulder offset it has: both snap in at walls and ease out again
static Vector3 tp_side(void) { return Vector3Add(Vector3Scale(Vector3Normalize(Vector3CrossProduct(forward_dir(yaw, 0), (Vector3){0, 1, 0})), CAM_SIDE), (Vector3){0, CAM_UP, 0}); }
static Ray view_ray(Vector3 eye) { // what the crosshair points along; third person: starts beside your head, so nothing behind you counts
    Vector3 d = forward_dir(yaw, pitch);
    return (Ray){TP ? Vector3Add(eye, Vector3Scale(tp_side(), camS)) : eye, d};
}
static float map_hit(Ray r);
static void tp_move(Vector3 eye, Vector3 head, float dt) { // first out to the shoulder, then straight back: a wall beside you no longer pulls the camera into your head
    Vector3 o = tp_side(), f = forward_dir(yaw, pitch), rt = Vector3Normalize(Vector3CrossProduct(f, (Vector3){0, 1, 0})), up = Vector3CrossProduct(rt, f);
    float l = Vector3Length(o), s = Clamp((map_hit((Ray){head, Vector3Scale(o, 1 / l)}) - 0.35f) / l, 0, 1), d = CAM_BACK;
    camS = s < camS ? s : Lerp(camS, s, Clamp(dt * 8, 0, 1));
    Vector3 p = Vector3Add(head, Vector3Scale(o, camS));
    for (int i = 0; i < 4; i++) d = fminf(d, map_hit((Ray){Vector3Add(p, Vector3Add(Vector3Scale(rt, i % 2 ? 0.25f : -0.25f), Vector3Scale(up, i / 2 ? 0.25f : -0.25f))), Vector3Negate(f)}) - 0.35f); // the corners of the picture, so no wall gets cut open
    if (f.y > 0 && !CUSTOM) d = fminf(d, (eye.y + o.y * camS - 0.3f) / f.y); // looking up: stay above the ground
    d = fmaxf(0.4f, d), camD = d < camD ? d : Lerp(camD, d, Clamp(dt * 8, 0, 1));
}
int pc_find(const Piece *g);
static int pc_reach(const Piece *g);
static Piece pc_ghost(void) { // the slot under the crosshair, facing snapped to N / E / S / W. Epic hasn't published theirs; this follows what guides describe
    Vector3 f = forward_dir(yaw, 0);
    int ax = fabsf(f.x) > fabsf(f.z), sx = ax ? (f.x > 0 ? 1 : -1) : 0, sz = ax ? 0 : (f.z > 0 ? 1 : -1), cx = (int)floorf(pos.x / BW), cz = (int)floorf(pos.z / BW), sg = sx + sz;
    int base = (int)floorf((pos.y + UC(50)) / BH), next = base, down = pitch < PITCH_DOWN;
    float u = ax ? pos.x / BW - cx : pos.z / BW - cz;
    if (sg < 0) u = 1 - u; // 0..1: how far through your cell you are, the way you face
    // the crosshair's own line. a: the axis you face, b: across it. From the camera's shoulder in third person, so pieces go where the crosshair is and not where your eyes look
    Ray v = view_ray((Vector3){pos.x, pos.y + EYE * (1 - 0.28f * duck), pos.z});
    int a = ax ? 0 : 2, b = 2 - a, own = ax ? cz : cx, col;
    const float *o = &v.position.x, *d = &v.direction.x, *me = &pos.x;
    float a0 = (o[a] - me[a]) * sg, da = fmaxf(d[a] * sg, 0.01f), gd = d[1] < -0.01f ? a0 + (o[1] - pos.y) / -d[1] * da : 1e9f; // gd: how far ahead it meets your ground
    RayCollision hit = pc_ray(v, 2 * BW);
    int wallHit = hit.hit && pcs[pcHit].type == P_WALL;
#define ACROSS(dist) (o[b] + Clamp(d[b] / da * ((dist) - a0), -UC(230), UC(230))) // where it is across, that far ahead. Capped: turning round inside a cell boxes you in and builds nothing else
#define COLUMN(dist) (wallHit && (int)floorf((&hit.point.x)[b] / BW - d[b] * 0.02f) == own ? own : ACROSS(dist) > (own + 1 + SIDEM) * BW ? own + 1 : ACROSS(dist) < (own - SIDEM) * BW ? own - 1 : own) // beside you too, unless a wall stops the crosshair on your side
#define SIDEM 0.3f // that part of a tile past the edge: 90s and boxes are built from the edge of a cell with a loose aim, and must stay in it
    for (int k = 0; k < npc; k++) if (pcs[k].type >= P_RAMP && !pcs[k].wait && pcs[k].cx == cx && pcs[k].cz == cz) { // on a ramp or cone: the next cell's floor is where the ramp ends
        float h = pc_height(&pcs[k], pos.x, pos.z), e = pc_height(&pcs[k], ax ? (cx + (sx > 0 ? 0.99f : 0.01f)) * BW : pos.x, ax ? pos.z : (cz + (sz > 0 ? 0.99f : 0.01f)) * BW);
        if (h > pos.y - UC(250) && h < pos.y + UC(5) && e > -1e6f) next = (int)floorf((e + UC(50)) / BH);
    }
    Piece g = {buildP, buildMat, 0, cx, cz, base, 0, 0, 0, 0};
#define COL (*(ax ? &g.cz : &g.cx))
    if (buildP == P_WALL) { // the edge you face; so close that it would cut through you: the far edge of the next cell. A level up when the crosshair passes over its top
        int far = (1 - u) * BW < PR + WT / 2 - UC(2);
        float w = (1 - u + far) * BW;
        g.cx += sx * far + (sx > 0), g.cz += sz * far + (sz > 0), g.dir = !ax;
        g.lv = (far ? next : base) + (o[1] - pos.y + d[1] / da * (fmaxf(w, UC(200)) - a0) > BH);
        COL = col = COLUMN(w);
        if (col != own && !(pc_supported(&g) && pc_reach(&g))) COL = own;
        if (pc_find(&g) >= 0) g.lv += down ? -1 : airborne; // taken: looking down the one below, in the air the one above
    } else { // the cell the crosshair is over, one ahead at most: ramps from 0.6 of a cell away, floors 0.75, cones a whole one
        static const float AHEAD[4] = {0, 0.75f, 0.6f, 1};
        float reach = fminf(gd / BW, AHEAD[buildP]);
        int step = u + reach >= 1 && pitch < PITCH_OWN && !(buildP == P_RAMP && down);
        col = COLUMN(reach * BW);
        if (step) { // a wall in the crosshair's way keeps it on your side; over the wall or through a hole in it reaches the next cell
            if ((int)floorf((o[b] + d[b] * ((1 - u) * BW - a0) / da) / BW) != col) { // it leaves the cell sideways: look straight ahead
                Ray q = {{0, o[1], 0}, {sx * cosf(pitch * DEG2RAD), d[1], sz * cosf(pitch * DEG2RAD)}};
                (&q.position.x)[a] = o[a], (&q.position.x)[b] = col == own ? me[b] : (col + 0.5f) * BW;
                hit = pc_ray(q, 2 * BW), wallHit = hit.hit && pcs[pcHit].type == P_WALL;
            }
            if (wallHit && ((&hit.point.x)[a] - me[a]) * sg < (1 - u) * BW + WT) step = 0;
        }
        Piece ahead = g;
        for (int st = step, c = col, first = 1; st >= 0; first = 0) { // nothing holds that slot's floor or cone: the one in your own column, then your own cell's, if that one holds
            g.cx = cx + st * sx, g.cz = cz + st * sz, COL = c, g.lv = base;
            if (pitch > PITCH_UP) { g.lv++; if (buildP == P_RAMP && pitch < PITCH_OWN && !pc_supported(&g)) g.lv--; } // from the ground a ramp starts in front of you even when you look up
            if (st && g.lv < next) g.lv = next;
            if (down && (buildP == P_RAMP || pc_find(&g) >= 0)) g.lv--;
            if (first || (c == own && ahead.cx + ahead.cz != g.cx + g.cz && st == step)) ahead = g;
            if (c == own ? buildP == P_RAMP || pc_supported(&g) : pc_supported(&g) && pc_reach(&g)) break;
            if (c != own) c = own; else st--;
        }
        if (!pc_supported(&g) || (g.cx + g.cz != ahead.cx + ahead.cz && pc_find(&g) >= 0)) g = ahead;
    }
#undef COL
#undef SIDEM
#undef COLUMN
#undef ACROSS
    int turn = ghost_turn(buildP);
    if (buildP == P_RAMP) g.dir = (turn + preDir) % 4; // rising away from you
    g.edit = turn_edit(buildP, preEdit[buildP], turn);
    g.lv = (int)Clamp(g.lv, 0, 60);
    return g;
}
int pc_find(const Piece *g) { // a piece already in that slot: a cell holds one floor, one ramp, one cone; an edge one wall
    for (int k = 0; k < npc; k++)
        if (pcs[k].type == g->type && pcs[k].cx == g->cx && pcs[k].cz == g->cz && pcs[k].lv == g->lv && (g->type != P_WALL || pcs[k].dir == g->dir)) return k;
    return -1;
}
#define ZONE 3 // Box Fight: this many tiles to each side of the middle one
static int pc_reach(const Piece *g) { Vector3 c = Vector3Scale(Vector3Add(pc_box(g).min, pc_box(g).max), 0.5f); return hypotf(c.x - pos.x, c.z - pos.z) <= REACH * BW; }
static int in_zone(const Piece *g) { // Box Fight: inside the border walls, two levels and a roof
    int w = g->type == P_WALL;
    return S.mode != BOXF || (abs(2 * g->cx - (w && !g->dir)) <= 2 * ZONE + 1 && abs(2 * g->cz - (w && g->dir)) <= 2 * ZONE + 1 && g->lv <= 1 + (g->type == P_FLOOR || g->type == P_CONE));
}
static int pc_valid(const Piece *g) { return in_zone(g) && pc_reach(g) && pc_find(g) < 0 && pc_supported(g); }
static void pc_gone(const Piece *p, float now) { gone[goneN].p = *p, gone[goneN].t = now, goneN = (goneN + 1) % 8; }
static void pc_damage(int k, float dmg, Vector3 at, float now);
static int pc_place(Piece g, float now) { // adds the piece, moves you out of it; 0 if the slot can't take it (no sound)
    if (!pc_valid(&g)) return 0;
    for (int i = 0; i < 8; i++) if (gone[i].t && now - gone[i].t < 0.15f && gone[i].p.type == g.type && gone[i].p.cx == g.cx && gone[i].p.cz == g.cz && gone[i].p.lv == g.lv && gone[i].p.dir == g.dir) return 0; // a destroyed piece's slot stays shut for 0.15 s
    if (npc == NPC) pc_damage(0, 1e9f, grid_pt(&pcs[0], 0.5f, 0.5f), now);
    g.t = now, g.dmg = g.die = 0, pcs[npc++] = g;
    pc_new_push(&pcs[npc - 1]);
    return 1;
}
typedef struct { EK k; int i; } EKI;
static int eki_cmp(const void *a, const void *b) { EK x = ((const EKI *)a)->k, y = ((const EKI *)b)->k; return (x > y) - (x < y); }
static void pc_collapse(Vector3 at, float now) { // flood from the ground through shared edges; everything not reached falls, nearest first, 0.05 s apart
    static int par[NPC], lst[NPC];
    static EKI ek[NPC * NEK];
    int ne = 0, nl = 0;
    for (int k = 0; k < npc; k++) {
        par[k] = k;
        EK e[NEK];
        int n = pcs[k].die ? 0 : pc_edges(&pcs[k], e);
        for (int i = 0; i < n; i++) ek[ne].k = e[i], ek[ne++].i = k;
    }
    qsort(ek, ne, sizeof *ek, eki_cmp);
    for (int a = 1; a < ne; a++) if (ek[a].k == ek[a - 1].k) { int x = ek[a].i, y = ek[a - 1].i; while (par[x] != x) x = par[x]; while (par[y] != y) y = par[y]; par[x] = y; }
    static unsigned char gnd[NPC];
    memset(gnd, 0, sizeof gnd);
    for (int k = 0; k < npc; k++) if (!pcs[k].die && pcs[k].lv == 0) { int r = k; while (par[r] != r) r = par[r]; gnd[r] = 1; }
    for (int k = 0; k < npc; k++) { int r = k; while (par[r] != r) r = par[r]; if (!pcs[k].die && !gnd[r]) lst[nl++] = k; }
    for (int a = 1; a < nl; a++) for (int b = a; b > 0; b--) { // nearest to the break first
        BoundingBox p = pc_box(&pcs[lst[b]]), q = pc_box(&pcs[lst[b - 1]]);
        if (Vector3Distance(at, Vector3Scale(Vector3Add(q.min, q.max), 0.5f)) <= Vector3Distance(at, Vector3Scale(Vector3Add(p.min, p.max), 0.5f))) break;
        int t = lst[b]; lst[b] = lst[b - 1], lst[b - 1] = t;
    }
    for (int a = 0; a < nl; a++) pcs[lst[a]].die = now + 0.05f * (a + 1);
}
static void pc_tick(float now) { // collapsing pieces go when their time comes
    int w = 0;
    for (int k = 0; k < npc; k++) {
        if (pcs[k].wait) pcs[k].t = now, pcs[k].wait = pc_overlap(&pcs[k]); // starts to build once you are out of it
        if (!pcs[k].die || now < pcs[k].die) { if (editI == k) editI = w; pcs[w++] = pcs[k]; continue; }
        BoundingBox b = pc_box(&pcs[k]);
        burst(Vector3Scale(Vector3Add(b.min, b.max), 0.5f), PC_COL[pcs[k].mat], 10, 3), pc_gone(&pcs[k], now);
        if (editI == k) editI = -1;
    }
    npc = w;
}
static void pc_damage(int k, float dmg, Vector3 at, float now) {
    if (S.mode != COURSE && S.mode != EDSH && k >= nfix) pcs[k].dmg += dmg; // the course only opens by editing
    burst(at, PC_COL[pcs[k].mat], 4, 2);
    if (pc_hp(&pcs[k], now) > 0 || pcs[k].die) return;
    burst(at, PC_COL[pcs[k].mat], 18, 4);
    pc_gone(&pcs[k], now), editI = editI == k ? -1 : editI == NPC ? NPC : editI - (editI > k);
    memmove(pcs + k, pcs + k + 1, (--npc - k) * sizeof *pcs), pc_collapse(at, now);
}
static int pc_edit_at(Vector3 eye, Vector3 dir, Vector2 *at) { // where the crosshair meets the edit grid's plane, 0..1 inside it
    const Piece *p = &pcs[editI];
    int ax = p->type != P_WALL ? 1 : p->dir ? 2 : 0;
    const float *e = &eye.x, *d = &dir.x, pl = ax == 1 ? p->lv * BH : ax ? p->cz * BW : p->cx * BW;
    if (fabsf(d[ax]) < 1e-4f) return 0;
    float t = (pl - e[ax]) / d[ax];
    if (t < 0 || t > 40) return 0;
    Vector3 h = Vector3Add(eye, Vector3Scale(dir, t));
    *at = (Vector2){ax ? h.x / BW - p->cx : h.z / BW - p->cz, ax == 1 ? h.z / BW - p->cz : h.y / BH - p->lv};
    return 1;
}
static int grid_tile(const Piece *p, Vector2 a) { // edit tile at a, -1 off the grid
    if (a.x < 0 || a.x >= 1 || a.y < 0 || a.y >= 1) return -1;
    int n = pc_n(p), i = n - 1, j = n - 1;
    while (a.x < grid_line(p, i)) i--;
    while (a.y < grid_line(p, j)) j--;
    return j * n + i;
}
static int pc_edit_tile(Vector3 eye, Vector3 dir) { Vector2 a; return pc_edit_at(eye, dir, &a) ? grid_tile(&pcs[editI], a) : -1; }
static void ramp_drag(int t, Vector2 a) { // one more tile under a ramp drag. Through the blank centre: turns the whole ramp. Round the rim: the flights
    int n = editPathN, *q = editPath, last = n ? q[n - 1] : -1, di = abs(t % 3 - last % 3), dj = abs(t / 3 - last / 3);
    if (n && t == last) return;
    if (n && q[0] == 4) { // from the centre: the side you leave it by, corners count as the nearer side
        if (t != 4) q[1] = fabsf(a.x - 0.5f) > fabsf(a.y - 0.5f) ? (a.x > 0.5f ? 5 : 3) : a.y > 0.5f ? 7 : 1, editPathN = 2;
        return;
    }
    if (t == 4) { if (!n) q[0] = 4, editPathN = 1; else if (n == 1 && last % 2) q[0] = 4, q[1] = 8 - last, editPathN = 2; return; } // in from one side: on to the other
    if (n == 1 && last % 2 && t % 2 == 0) { q[0] = t; return; } // clipped a side tile first: starts at the corner
    for (int i = 0; i < n; i++) if (q[i] == t) return;
    if (n && di + dj == 2 && last != 4 && n < 7) { // cut a corner or skipped a side tile: the tile between them comes first
        int w = di == 1 ? (last % 2 ? (last / 3 == 1 ? t / 3 * 3 + last % 3 : last / 3 * 3 + t % 3) : -1) : (last + t) / 2;
        if (w < 0 || w == 4) return;
        for (int i = 0; i < n; i++) if (q[i] == w) return;
        q[editPathN++] = w;
    } else if (n && di + dj != 1) return;
    if (editPathN < 7) q[editPathN++] = t;
}
static int edit_shape(int *edit, int *dir) { // what the selection gives: 1 and its edit bits / ramp direction, or 0: Fortnite has no such shape
    const Piece *p = &pcs[editI];
    int mir, m = editMask, *q = editPath, c[4], n = 0;
    *edit = m, *dir = p->dir;
    if (p->type == P_WALL) return wall_shape(m, &mir) != NULL;
    if (p->type != P_RAMP) return m != 15; // floors, cones: anything but all four
    if (!editPathN) { *edit = editMask ? p->edit : 0; return 1; } // editMask 0 after a reset: the full ramp
    if (q[0] == 4) { *edit = 0, *dir = editPathN < 2 ? 0 : q[1] == 5 ? 0 : q[1] == 7 ? 1 : q[1] == 3 ? 2 : 3; return editPathN == 2; }
    for (int i = 0; i < editPathN && n < 4; i++) if (q[i] % 2 == 0) c[n++] = q[i] / 6 * 2 + q[i] % 3 / 2;
    if (n < 2) return 0;
    *dir = tile_dir(c[0], c[1]), *edit = n == 2 ? 1 | (1 << c[0] | 1 << c[1]) << 2 : (n == 3 ? 2 : 3) | c[0] << 2 | c[1] << 4 | c[2] << 6;
    return 1;
}
static int pc_apply_edit(void) { // takes effect at once, HP and growth kept. 0 = not a shape: nothing changes, the edit stays open
    int e, d;
    Piece *p = &pcs[editI];
    if (!edit_shape(&e, &d)) return 0;
    int cone = editI < NPC && p->type == P_CONE && p->edit != e;
    if (p->edit != e || p->dir != d) p->edit = e, p->dir = d, p->open = 0;
    if (cone) pc_collapse(grid_pt(p, 0.5f, 0.5f), (float)GetTime()); // what stood on its raised side falls
    if (editI == NPC) preEdit[p->type] = turn_edit(p->type, e, p->type == P_WALL ? editFace : 4 - editFace), preDir = p->type == P_RAMP ? (d + 4 - editFace) % 4 : preDir; // the next ones come out like this until you reset it
    editI = -1;
    return 1;
}
static void edit_open(int k) { editI = k, editMask = pcs[k].edit, editPaint = -1, editPathN = 0; }
static void edit_drag(Vector2 a) { // the selection button is held, the crosshair moved from editAt to a: takes every tile on the way, so fast flicks skip none
    const Piece *p = &pcs[editI];
    int n = editPaint < 0 ? 1 : (int)(Vector2Distance(a, editAt) / 0.04f) + 1;
    for (int i = 1; i <= n; i++) {
        Vector2 b = n > 1 ? Vector2Lerp(editAt, a, (float)i / n) : a;
        int t = grid_tile(p, b);
        if (t < 0) continue;
        if (p->type == P_RAMP) { if (editPaint < 0) editPaint = 1, editPathN = 0; ramp_drag(t, b); }
        else { if (editPaint < 0) editPaint = !(editMask >> t & 1); editMask = editPaint ? editMask | 1 << t : editMask & ~(1 << t); }
    }
    editAt = a;
}
static int door_near(Vector3 eye) { // the door in front of you, -1 none
    Vector3 f = forward_dir(yaw, pitch);
    float best = UC(260);
    int at = -1, mir;
    for (int k = 0; k < npc; k++) {
        const WShape *w = pcs[k].type == P_WALL ? wall_shape(pcs[k].edit, &mir) : NULL;
        if (!w || w->door < 0) continue;
        float u = mir ? 1 - w->door - DOORW / 2 : w->door + DOORW / 2;
        Vector3 d = Vector3Subtract(grid_pt(&pcs[k], u, 0.3f), eye);
        float l = Vector3Length(d);
        if (l < best && Vector3DotProduct(d, f) > 0.4f * l) best = l, at = k;
    }
    return at;
}
static void creative_tick(Vector3 eye, float now) { // build keys pick a piece, LMB places (turbo while held), RMB material, reload key turns it; G edits
    Ray vr = view_ray(eye);
    Vector2 a;
    pc_tick(now);
    for (int i = 0; i < 4 && !NOBUILD; i++)
        if (BPRESS(B_WALL + i)) buildP = i, editI = -1, turboT = now, build_tick();
    if (editI >= 0) {
        int down = IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !clickHold, on = pc_edit_at(vr.position, vr.direction, &a), done = 0;
        if (down && on) edit_drag(a);
        else if (!down && editPaint >= 0) editPaint = -1, done = S.editRelease; // let go: confirm
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) editMask = 0, editPathN = 0, editPaint = -1, build_tick(); // back to the full piece
        if (IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) done = S.editRelease;
        if (done || BPRESS(B_EDIT)) {
            if (pc_apply_edit()) build_tick(), drillN += NOBUILD;
            else if (done) { if (pcs[editI].type == P_RAMP) editPathN = 0; } // red: not a shape, keep selecting
            else editI = -1, build_tick(); // the edit key leaves without a change
            return;
        }
        if (Vector3Distance(eye, grid_pt(&pcs[editI], 0.5f, 0.5f)) > 3 * BW) editI = -1; // walked away
        return;
    }
    if (BPRESS(B_EDIT)) { // the piece you aim at, within reach; else the blueprint in your hand, before you place it
        RayCollision rc = pc_ray(vr, REACH * BW + Vector3Distance(vr.position, eye) + BW / 2);
        if (rc.hit && !pcs[pcHit].die && pcHit >= nfix && !pcs[pcHit].foe) edit_open(pcHit), build_tick(); // your own only
        else if (buildP >= 0) pcs[NPC] = pc_ghost(), editFace = ghost_turn(buildP), edit_open(NPC), build_tick();
        return;
    }
    int d = (BPRESS(B_INSPECT) && !cr_key(B_INSPECT)) || (BPRESS(B_USE) && !cr_key(B_USE)) ? door_near(eye) : -1;
    if (d >= 0) door_turn(&pcs[d], pos.x, pos.z), inspT = -9, build_sound(grid_pt(&pcs[d], 0.5f, 0.3f));
    if (buildP < 0) return;
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) buildMat = (buildMat + 1) % 3, build_tick();
    if (BPRESS(B_RELOAD)) buildRot = (buildRot + 1) % 4, build_tick();
    int press = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !clickHold && (press || now >= turboT)) { // turbo building: the first repeat after 0.15 s, then every 0.05 s, into any new valid slot
        Piece g = pc_ghost();
        if (pc_place(g, now)) drillN += S.mode == CLIMB, turboT = now + (press ? 0.15f : 0.05f), build_sound(grid_pt(&g, 0.5f, 0.5f));
        else if (press) turboT = now;
    }
}
static float drillBest, closeSum; // fastest wall or level, seconds; Edit and Shoot: time spent closing
static int drillC; // and how often
static void course_grow(int tiles, float now) { // the lane runs toward -z over tile x 0: two metal sides and a wooden wall at the far end per tile
    while (npc < 3 * tiles) {
        int z = -(npc / 3);
        for (int i = 0; i < 3; i++) pcs[npc++] = (Piece){P_WALL, i < 2 ? 2 : 0, i == 2, i == 1, z, 0, 0, 0, now};
    }
}
static void drill_tick(float now) { // Edit Course: kills = walls passed. 90s Climb: kills = highest level stood on, over the 3 x 3 tiles round the start
    int up = S.mode == CLIMB, in = fabsf(pos.x - BW / 2) < (up ? 1.5f : 0.5f) * BW && (!up || fabsf(pos.z - BW / 2) < 1.5f * BW);
    int n = up ? airborne ? 0 : (int)floorf(pos.y / BH + 0.03f) : (int)floorf(-pos.z / BW) + 1;
    if (S.mode != COURSE && S.mode != CLIMB) return;
    if (!up) course_grow(kills + 7, now);
    if (!in || (up ? n <= kills : n != kills + 1)) return; // walls count in order: running round the outside skips none
    float t = now - lastKill;
    drillBest = kills ? fminf(drillBest, t) : t;
    kills++, streak = kills, lastKill = now, ttkSum += t, score += lastPts = 100 + (int)(100 * fmaxf(0, 1 - t / 4)), hitT = now;
    play_hit(kills);
}
#define SPOT 0.7f // degrees: a chest at 20 m
// ---------- Spray Control and Counter-Strafe ----------
static struct { Vector3 p[30]; float err[30], sum, best, all; int n, done, end; } spr; // the bullets of this spray on the wall, their distance from the spot in degrees. end: sprays finished, all: sum of their averages
static struct { float stop, pend, last, sum, log[8]; int run, n, good, early; } cst; // stop: when you got slow enough to shoot straight, pend: fired before that, last: s after the stop, below 0 too early, -9 without a run
static int spray_shot(Vector3 eye, Ray ray, float now) { // 1 if it hit the spot
    if (sprayN <= 1 || spr.done || spr.n == 30) spr.n = spr.done = 0, spr.sum = 0;
    float e = Vector3Angle(ray.direction, Vector3Subtract((Vector3){0, EYE, WALL_Z}, eye)) * RAD2DEG;
    spr.p[spr.n] = Vector3Add(eye, Vector3Scale(ray.direction, (WALL_Z - eye.z) / fminf(ray.direction.z, -0.05f))), spr.err[spr.n++] = e, spr.sum += e;
    if (e < 1.2f) score += lastPts = (int)((1.2f - e) * (8 + spr.n)); // late bullets are worth more: they are the hard ones
    if (e < SPOT) hits++, streak++, bestStreak = streak > bestStreak ? streak : bestStreak, hitT = now, play_hit(spr.n);
    return e < SPOT;
}
static void spray_tick(float now) { // over once you let go or the magazine is empty. Under 10 bullets is a burst, not a spray
    if (!spr.n || spr.done || now - lastShotT < 0.35f) return;
    spr.done = 1;
    if (spr.n < 10) return;
    float a = spr.sum / spr.n;
    spr.best = spr.end ? fminf(spr.best, a) : a, spr.all += a, kills = ++spr.end;
}
static void strafe_log(float t) { cst.last = t, cst.log[cst.n++ % 8] = t, cst.sum += fabsf(t), cst.good += t >= 0 && t < 0.1f, cst.early += t < 0, cst.run = 0, cst.pend = 0; }
static void strafe_tick(float now) {
    float f = hspeed() / (MOVES[MV].maxSpeed * wep_speed(0));
    if (f > 0.7f && !cst.pend) cst.run = 1, cst.stop = 0;
    else if (f <= STILL && cst.run && !cst.stop) { cst.stop = now; if (cst.pend) strafe_log(cst.pend - now); }
    if (cst.pend && now - cst.pend > 0.3f) strafe_log(-0.3f);
}
static void strafe_shot(float now) { if (!cst.run || cst.pend) cst.last = -9; else if (cst.stop) strafe_log(now - cst.stop); else cst.pend = now, cst.last = -0.3f; }
static int strafe_pts(void) { return cst.last < 0 ? 20 : 50 + (int)(150 * Clamp(1.2f - cst.last / 0.25f, 0, 1)); } // full marks up to 50 ms after the stop
static float trad(void) { return S.mode == 9 ? fmaxf(0.14f, 0.42f * powf(0.92f, (float)streak)) : MODES[S.mode].r; } // precision: shrinks with the streak
static float timed_life(void) { return fmaxf(0.8f, 1.2f - streak * 0.02f); }
static void spawn(int i, float at) {
    const Mode *M = &MODES[S.mode];
    Vector3 c = {0, EYE, -WALL_D}, p;
    if (SPIDER) spiderOut = !spiderOut;
    alive[i] = 0;
    for (int tries = 0, ok = 0; !ok && tries < 100; tries++) {
        p = GRID ? grid_pos(S.mode == DAILY ? drand9() : GetRandomValue(0, 8)) : SPIDER && !spiderOut ? c : S.mode == 8 ? (Vector3){(frand() * 2 - 1) * 2.0f, EYE - 1.0f + frand() * 2.4f, -WALL_D} : (Vector3){(frand() * 2 - 1) * 2.0f, EYE + (frand() * 2 - 1) * 2.0f, -WALL_D};
        ok = !SPIDER || !spiderOut || Vector3Distance(p, c) > 1.4f;
        for (int j = 0; j < M->n && S.mode != SWITCHM; j++) ok &= !alive[j] || (Vector3Distance(p, tp[j]) > 2 * trad() + 0.3f && (S.mode != 8 || fabsf(p.x - tp[j].x) > 0.9f)); // heads: own column, bodies never cover a head
    }
    if (S.mode == COUNTER) p = (Vector3){(kills % 2 ? 1 : -1) * (0.7f + 1.2f * frand()), EYE + 0.2f * frand(), -WALL_D};
    if (S.mode == 7) p.y = EYE; // strafe track moves on a level line
    if (S.mode == SWITCHM) p.y = EYE + (i - 1.5f) * 1.1f, laneT[i] = 0; // a lane each: they never cross
    tp[i] = p, alive[i] = 1, thp[i] = 5, spawnT[i] = at;
}
static void layout(float at) { // all targets of the selected mode
    memset(alive, 0, sizeof alive), spiderOut = 1, turnT = 0;
    for (int i = 0; i < MODES[S.mode].n; i++) spawn(i, at);
}

// ---------- 5v5: who is in it. Players 0-3 your team, 4-8 the others (the bots[] of that number), 9 you ----------
#define ME 9
#define TEAM(i) ((i) > 3 && (i) < ME) // 0 yours, 1 theirs
#define MATES(i, j) (S.mode == TAC && TEAM(i) == TEAM(j))
typedef struct {
    Vector3 eye, v, at, look, hold; // at: where the other team saw it last. look: turned to until lookT. hold: the angle it watches
    float yaw, pitch, seenT, lookT, fireT, goT;
    int up, gun, armor, nade[4], money, k, d, a, hurt, tgt, burst, job, stand, miss, post, rk, sc; // rk: kills this round, sc: combat score of the match. gun: weapon number. hurt: a bit for everyone who hit it (assists). job: attack: which way in, defence: which site. miss: grenades it found no throw for
} Plr;
static Plr pl[10];
static struct { int atk, carry, who, on, half, spec, shots, pick, by, gun, lost[2]; float live, prog, dropT, beep, specT, steps, sayT; int bars, clutch[2], worth[2], callBy; const char *call; char los[10][10]; } tac; // bars: the barriers of the buy phase stand. atk: the attacking team. carry: who has the bomb, -1 nobody. who: plants or defuses, prog 0..1. live: the round starts. spec: the mate you watch. pick: weapon at your feet. by, gun: what killed you
#define SPEC (S.mode == TAC && tac.spec >= 0) // you watch a mate: the view, the health and the weapon are theirs
static struct { int site, st; float go, util, think; } side[2]; // what each team is up to, see tac.h
static int killGun = -1; // what the feed shows for a kill by a grenade: 5 HE, 6 fire
static void tac_round(float now), tac_shift(float d), tac_dead(int v, int by, int gun, int head, float now), tac_hurt(int v, int dmg, int head, int by, int gun, Vector3 at, float now), tac_mark(int by, int v, int lost, int head), tac_ping(Vector3 eye, float now);
static float tac_fire(Vector3 p, float now);
static int tac_test(void);

static float bot_strafe(const Bot *b, float now) {
    if (b->deadT || b->walk) return 0;
    if (S.mode == RANGE) return 0;
    if (S.mode == PEEK) { // 3.2 s cycle per bot: a jiggle (two quick short peeks) or a wide swing that holds
        float c = fmodf(now + b->phase * 2, 3.2f), wide = sinf(b->phase * 7 + floorf((now + b->phase * 2) / 3.2f)) > 0;
        if (wide) return c < 0.25f ? -1.3f + 2.6f * c / 0.25f : c < 1.4f ? 1.3f : c < 1.65f ? 1.3f - 2.6f * (c - 1.4f) / 0.25f : -1.3f;
        return -0.9f + (c < 0.6f ? 0.9f * sinf(c / 0.3f * PI) * (sinf(c / 0.3f * PI) > 0) : 0);
    }
    return 0.35f * Clamp(1.6f * sinf(now * 1.7f + b->phase), -1, 1); // ADAD: move, pause at each end
}
static Vector3 bot_head(const Bot *b, float now) { // strafes across your line of sight
    if (S.mode == TAC) return (Vector3){b->p.x, b->p.y + EYE, b->p.z};
    if (FOE) return (Vector3){b->p.x, b->p.y + EYE * (1 - 0.28f * oppDuck), b->p.z};
    Vector3 d = Vector3Normalize((Vector3){pos.x - b->p.x, 0, pos.z - b->p.z});
    float o = bot_strafe(b, now);
    return (Vector3){b->p.x - d.z * o, b->p.y + EYE, b->p.z + d.x * o};
}
static int bot_ray(Ray ray, float now, float *best, int *head) { // nearest living bot closer than *best, -1 none
    int bi = -1;
    for (int i = 0; i < NBOT; i++) {
        if (bots[i].hp <= 0 || MATES(ME, i)) continue; // no friendly fire: bullets pass your team
        Vector3 h = bot_head(&bots[i], now);
        RayCollision rh = GetRayCollisionSphere(ray, h, 0.3f), rb = GetRayCollisionBox(ray, (BoundingBox){{h.x - 0.42f, h.y - EYE, h.z - 0.42f}, {h.x + 0.42f, h.y - 0.3f, h.z + 0.42f}});
        if (rh.hit && rh.distance < *best) *best = rh.distance, bi = i, *head = 1;
        if (rb.hit && rb.distance < *best) *best = rb.distance, bi = i, *head = 0;
    }
    return bi;
}
static void aim_angles(Vector3 eye, float now, float *ay, float *ap) { // third person: shots leave the eyes toward what the crosshair is on: wall, piece, ground or bot
    if (!TP) return;
    Ray v = view_ray(eye);
    RayCollision m = map_ray(v);
    float t = m.hit ? fminf(m.distance, 200) : 200;
    int head;
    bot_ray(v, now, &t, &head);
    Vector3 d = Vector3Normalize(Vector3Subtract(Vector3Add(v.position, Vector3Scale(v.direction, t)), eye));
    *ay = atan2f(d.x, -d.z) * RAD2DEG, *ap = asinf(Clamp(d.y, -1, 1)) * RAD2DEG;
}
static float bot_rt(void) { return S.botLevel == 0 ? 0.75f + frand() * 0.3f : S.botLevel == 2 ? 0.25f + frand() * 0.15f : 0.45f + frand() * 0.3f; } // easy, normal, hard
static Vector3 bombP;
// Bomb Plant economy, CS-style: start $800, +$300 a kill, +$3500 a won round, +$1900 a lost one. Dying loses what you bought
static int money = 800, ownGun = -1, ownArmor, nadeCnt[4], buyOpen; // ownGun: gun number of the bought primary, -1 none; ownArmor: points
static unsigned bought; // what you bought this round, by shop number: that much can go back
static float roundT; // when this bomb round started: buying is open for 20 s
#define PRIM (BUYS ? (ownGun < 0 ? -1 : ownGun & 7) : S.gun == 1 && !HOLDFIRE && S.mode != SPRAY ? 3 : 0) // primary weapon; Bomb Plant: what you bought, -1 none
static const int PRICES[2][7] = {{2700, 4750, 1000, 300, 200, 300, 400}, {2900, 4700, 1000, 300, 200, 300, 400}}; // rifle, sniper, kevlar + helmet, HE, flash, smoke, molotov
#define PRICE PRICES[S.style]
typedef struct { const char *name; int price, gun, armor, nade, col; } Ware; // gun: gun number or -1; armor: points; nade: 1 + the type; col: column of the menu
static const Ware SHOP_CS[7] = {{0, 2700, 0}, {0, 4750, 3}, {"Kevlar + Helmet", 1000, -1, 100, 0, 1}, {"HE Grenade", 300, -1, 0, 1, 2}, {"Flashbang", 200, -1, 0, 2, 2}, {"Smoke", 300, -1, 0, 3, 2}, {"Molotov", 400, -1, 0, 4, 2}},
    SHOP_VAL[15] = {{0, 0, 1}, {0, 800, 9}, {0, 1600, 24, 0, 0, 1}, {0, 850, 4, 0, 0, 1}, {0, 2250, 16, 0, 0, 2}, {0, 2900, 8, 0, 0, 2}, {0, 2900, 0, 0, 0, 2}, {0, 950, 11, 0, 0, 3}, {0, 4700, 3, 0, 0, 3}, {"Light Shields", 400, -1, 25, 0, 4}, {"Heavy Shields", 1000, -1, 50, 0, 4}, {"Frag", 300, -1, 0, 1, 5}, {"Flash", 200, -1, 0, 2, 5}, {"Smoke", 300, -1, 0, 3, 5}, {"Incendiary", 400, -1, 0, 4, 5}};
#define SHOP (VAL ? SHOP_VAL : SHOP_CS)
#define NSHOP (VAL ? 15 : 7)
static int gun_price(int g) { for (int i = 0; i < NSHOP; i++) if (SHOP[i].gun == g) return SHOP[i].price; return 0; }
#define MY_GUN (ownGun >= 0 ? ownGun : 1 + 8 * ownPist)
static void own_gun(int g) { if ((g & 7) == 1) ownPist = g >> 3; else ownGun = g; gk[g & 7] = g >> 3; } // it takes the place of what was in that slot
static void own_none(void) { ownGun = -1, ownPist = ownArmor = gk[1] = 0, memset(nadeCnt, 0, sizeof nadeCnt); }
static const char *buy_name(int i) { return SHOP[i].name ? SHOP[i].name : gun_name(SHOP[i].gun); }
#define CASH (VAL ? "%d cr" : "$%d")
static int swaps(int i) { // Valorant: what you bought this round and would lose by buying i. It is paid back
    for (int k = 0; VAL && k < NSHOP; k++) if (k != i && bought >> k & 1 && (SHOP[i].gun >= 0 ? SHOP[k].gun >= 0 && ((SHOP[k].gun & 7) == 1) == ((SHOP[i].gun & 7) == 1) : SHOP[i].armor && SHOP[k].armor)) return k;
    return -1;
}
#define BUY_T (VAL && S.mode == TAC ? FREEZE : 20.0f) // seconds to buy
static int buy_ok(int i) { // 0 can buy, 1 owned / at the limit, 2 too poor
    const Ware *w = &SHOP[i];
    int got = w->gun >= 0 ? w->gun == ownGun || w->gun == 1 + 8 * ownPist : w->armor ? VAL ? parmor >= w->armor : ownArmor : nadeCnt[w->nade - 1] >= (w->nade == 2 ? 2 : 1), k = swaps(i); // CS limits: 2 flashes, 1 of the rest
    return got ? 1 : money + (k < 0 ? 0 : SHOP[k].price) < w->price ? 2 : 0;
}
static void bomb_round(int won) { // money for the round; dying strips your gear
    money = (int)fminf(VAL ? 9000 : 16000, money + (won ? VAL ? 3000 : 3500 : 1900));
    if (!won && (S.mode != MATCH || php <= 0)) own_none();
}
static float bombT, plantP; // bomb mode: plant time (0 = not planted), plant progress 0..1
// ---------- Match: score, the bots' money ----------
static struct { int you, them, done, won, nb; float over; const char *why; } mt; // over: when the next round starts, 0 while this one runs
static struct { int money, rifle, armor, flash; } tb[4]; // what each bot owns; lost when it dies
static struct { Vector3 at; float t, go, best, by, bp; int st, shots, up, k, who; } tm; // what the bots know and plan, see team_tick
#define BOT_RIFLE(i) (S.mode != MATCH || tb[i].rifle)
static void bots_buy(void) { // a full buy, or nothing and a full buy next round. Everything they have when the match is at stake
    for (int i = 0; i < mt.nb; i++) {
        int need = (tb[i].rifle ? 0 : PRICE[0]) + (tb[i].armor ? 0 : PRICE[2]), last = mt.you == WINS - 1;
        if (tb[i].money >= need) tb[i].money -= need, tb[i].rifle = tb[i].armor = 1;
        else if (last && !tb[i].armor && tb[i].money >= PRICE[2]) tb[i].money -= PRICE[2], tb[i].armor = 1;
        if (!tb[i].flash && (tb[i].rifle || last || mt.you + mt.them == 0) && tb[i].money >= PRICE[4]) tb[i].money -= PRICE[4], tb[i].flash = 1;
    }
}
static void round_over(int won, const char *why, float now) {
    if (S.mode == BOMB) { msg = why, msgT = now, bomb_round(won), site_reset(); return; }
    if (mt.over) return;
    mt.you += won, mt.them += !won, mt.won = won, mt.why = why, mt.over = fmaxf(now + 3.5f, deadUntil), score += won ? 500 : 0, buyOpen = 0, msgT = -9;
    for (int i = 0; i < mt.nb; i++) tb[i].money = (int)fminf(VAL ? 9000 : 16000, tb[i].money + (won ? 1900 : VAL ? 3000 : 3500));
    bomb_round(won);
}
static void match_tick(float now) {
    int up = 0;
    for (int i = 0; i < NBOT; i++) up += bots[i].hp > 0;
    if (mt.over && now >= mt.over) { mt.over = 0, deadUntil = 0; if (mt.you == WINS || mt.them == WINS) mt.done = 1; else site_reset(); }
    else if (mt.over) return;
    else if (deadUntil) round_over(0, "They got you", now);
    else if (!up) round_over(1, "Site cleared", now);
    else if (!bombT && now - roundT > ROUND_T) round_over(0, "Out of time", now);
}
static int rangeN, rangeUp; // Skill Test: bots so far, one is up now
static float rangeT; // when it came up or went away
static char rangeHit[30];
static void range_start(void) { // the spot with the widest view over the map, always the same one
    float best = -1;
    memset(rangeHit, 0, sizeof rangeHit), rangeN = rangeUp = 0, rangeT = (float)GetTime() + CD;
    for (int i = 0; i < NSPOTS; i++) {
        Vector3 p = spot_at(i), e = {p.x, p.y + EYE, p.z};
        float d[24];
        for (int k = 0; k < 24; k++) d[k] = fminf(map_ray_to((Ray){e, forward_dir(k * 15, 0)}, 30).distance, 30);
        for (int k = 0; k < 24; k++) {
            float s = 0;
            for (int j = -3; j <= 3; j++) s += d[(k + j + 24) % 24];
            if (s > best + 0.01f) best = s, pos = p, yaw = k * 15;
        }
    }
    vel = (Vector3){0}, pitch = 0, lastKill = (float)GetTime();
}
static void range_tick(float now) {
    static float yaw0;
    Bot *b = &bots[rangeN % 4]; // a slot of its own, so the last ones still fall
    if (!rangeN && !rangeUp) yaw0 = yaw;
    if (rangeUp && b->hp <= 0) rangeHit[rangeN - 1] = 1, rangeUp = 0, rangeT = now;
    else if (rangeUp && now - rangeT > RANGE_UP) *b = (Bot){0}, streak = 0, rangeUp = 0, rangeT = now;
    if (rangeUp || now - rangeT < 0.5f) return;
    if (rangeN == 30) { t0 = now - RLEN; return; } // all gone: round over
    Vector3 e = {pos.x, pos.y + EYE, pos.z}, p = pos;
    for (int t = 0; t < 400; t++) { // in the open in front of you, further round if there is no room
        float a = (yaw0 + (frand() - 0.5f) * (t < 200 ? 80 : 360)) * DEG2RAD, r = (t < 200 ? 8 : 3) + 20 * frand();
        p = (Vector3){pos.x + sinf(a) * r, 0, pos.z - cosf(a) * r}, p.y = MD->v ? floor_h(p.x, p.z) : 0;
        if (!in_block(p.x, p.z, 0.45f) && clear_line(e, (Vector3){p.x, p.y + EYE, p.z}) && clear_line(e, (Vector3){p.x, p.y + 0.6f, p.z})) break;
    }
    bots[++rangeN % 4] = (Bot){p, 100, 0, 0, frand() * 6}, bots[rangeN % 4].seen = now, rangeUp = 1, rangeT = now;
}
static void site_reset(void) { // player back to spawn, bots on random distinct spots (count and behavior per mode)
    if (BUYS && VAL && ownArmor) ownArmor = (int)parmor; // what the last round left of it
    clearAt = 0, php = 100, parmor = ARMOR0;
    memset(nades, 0, sizeof nades), memset(areas, 0, sizeof areas);
    if (BUYS && ownGun >= 0) gk[ownGun & 7] = ownGun >> 3; // watching a mate may have changed them
    if (BUYS) gk[1] = ownPist, bought = 0, roundT = (float)GetTime(), buyOpen = 0, parmor = ownArmor, wep = PRIM >= 0 ? PRIM : 1, lastWep = 2, drawT = roundT;
    if (CUSTOM) { // random roomy spawn; bots 12-70 m away and out of its sight (relaxed if the map has no such spots)
        Vector3 sp = spots[GetRandomValue(0, nspots - 1)], c = {0};
        for (int i = 0; i < 50 && !roomy(sp); i++) sp = spots[GetRandomValue(0, nspots - 1)];
        int nb = 0;
        for (int tries = 0; nb < 4 && tries < 4000; tries++) {
            Vector3 b = spots[GetRandomValue(0, nspots - 1)];
            float d = Vector3Distance(b, sp);
            int ok = d > (tries < 3000 ? 12 : 4) && d < 70 && roomy(b);
            for (int j = 0; j < nb; j++) ok &= Vector3Distance(b, bots[j].p) > 3;
            if (!ok || (tries < 3000 && clear_line(Vector3Add(b, (Vector3){0, EYE, 0}), Vector3Add(sp, (Vector3){0, EYE, 0})))) continue;
            bots[nb++] = (Bot){b, 100, 0, bot_rt(), frand() * 6}, c = Vector3Add(c, b);
        }
        for (int i = nb; i < NBOT; i++) bots[i] = (Bot){0}; // unused slot: dead, no corpse
        c = Vector3Scale(c, 1.0f / (nb ? nb : 1));
        pos = sp, vel = (Vector3){0, 0, 0}, pitch = 0, lastKill = (float)GetTime();
        yaw = atan2f(c.x - sp.x, -(c.z - sp.z)) * RAD2DEG; // face the bots' side of the map
        return;
    }
    if (S.mode == RANGE) { memset(bots, 0, sizeof bots), bombT = plantP = 0, range_start(); return; }
    if (S.mode == TAC) {
        if (S.siteMap < VMAPS) S.siteMap = VAL ? 10 : 7; // ten players need a big map
        bombT = plantP = 0, tac_round((float)GetTime());
        return;
    }
    siteI = MD->v ? (siteI + 1) % NSITE : 0; // another site every time
    int s0 = SP0, ns = SPN, idx[ns], nb = S.mode == LINEUP ? 0 : S.mode == MATCH ? 2 + S.botLevel : S.mode == PREFIRE ? ns : S.mode == DM ? MD->v ? 12 : 8 : 4; // prefire: every spot; deathmatch: 8 roamers, 12 on the big layouts
    for (int i = 0; i < ns; i++) idx[i] = i;
    memset(bots, 0, sizeof bots), bombT = plantP = 0;
    for (int i = 0; i < nb; i++) {
        int j = GetRandomValue(i % ns, ns - 1), t = idx[i % ns];
        idx[i % ns] = idx[j], idx[j] = t;
        bots[i] = (Bot){spot_at(s0 + idx[i % ns]), 100, 0, S.mode == PREFIRE ? bot_rt() + 0.25f : bot_rt(), frand() * 6};
        bots[i].walk = S.mode == DM || S.mode == SOUND;
    }
    if (S.mode == MATCH && MD->v) for (int i = 0; i < nb; i++) { // a big map: spread over all the sites, none in view of your start
        const SiteDef *d = &MD->v->st[(siteI + i) % NSITE];
        float y;
        Vector3 st = site_start(&y), p;
        for (int t = 0, ok = 0; t < 40 && !ok; t++) {
            p = spot_at(d->a + GetRandomValue(0, d->n - 1)), ok = !clear_line(Vector3Add(p, (Vector3){0, EYE, 0}), Vector3Add(st, (Vector3){0, EYE, 0}));
            for (int j = 0; j < i; j++) ok &= Vector3Distance(p, bots[j].p) > 3;
        }
        bots[i].p = p;
    }
    if (S.mode == MATCH) mt.nb = nb, memset(&tm, 0, sizeof tm), tm.shots = shotCnt, tm.up = nb, tm.t = -99, bots_buy(), msg = mt.you == WINS - 1 || mt.them == WINS - 1 ? "Match point" : "Plant on the site or clear it", msgT = roundT;
    pos = site_start(&yaw), vel = (Vector3){0, 0, 0}, pitch = 0, lastKill = (float)GetTime();
    if (S.mode == DM) dm_respawn(); // the fixed spawn is in view of the roamers
}
static float ang_to(Vector3 from, Vector3 to) { return acosf(Clamp(Vector3DotProduct(forward_dir(yaw, pitch), Vector3Normalize(Vector3Subtract(to, from))), -1, 1)) * RAD2DEG; }
typedef struct { float t, err; int head, gun, by, who; } Feed; // by, who: 5v5, players
static Feed feed[4];
static int nfeed;
static float bot_react(const Bot *b, Vector3 h, Vector3 eye) { return b->react + Vector3Distance(h, eye) * 0.025f + (b->walk ? 0.2f : 0); } // slower at range: 17 m adds ~0.4 s

static int histN; // last 30 rounds of this mode from history.csv: score, accuracy
static float histS[30], histA[30];
static float level(int mode, float sc, float secs) { return RANK_REF[mode] ? 100 * sqrtf(Clamp(sc / secs / RANK_REF[mode], 0, 1)) : 0; } // 0..100: points per second vs the mode's top level
static const char *rank_of(float lv) { return RANKS[(int)(0.1799f * lv)]; }
static const char *rank_name(int mode, int score) {
    if (!RANK_REF[mode] || score <= 0) return "";
    int m = S.mode;
    S.mode = mode;
    float secs = RLEN;
    S.mode = m;
    return rank_of(level(mode, (float)score, secs));
}
// skill profile: six skills, each a moving average over every round ever played (history.csv)
#define NSK 6
static const char *SK_NAMES[NSK] = {"Flicking", "Precision", "Tracking", "Switching", "Reaction", "Combat"};
static const int SK_OF[NM] = {0, 0, 1, 0, 2, 4, 5, 2, 1, 1, 0, -1, 5, 5, 5, 5, 5, 0, -1, 3, -1, -1, 5, -1, 5, 5, -1, -1, -1, 4}, SK_DRILL[NSK] = {0, 2, 4, SWITCHM, 5, SITE}; // skill a mode trains; the drill to practice a skill with
static float skill[NSK]; // level 0..100, 0 = no rounds yet
#define NWARM 6
static const int WARM[NWARM] = {0, 4, 2, SWITCHM, 5, 1};
static float warmLv[NWARM];
// progress page: every skill's average level per week, index = weeks ago. Weeks start on Monday
#define WMAX 104
static struct { float sum; int n; } wkS[NSK][WMAX];
static int wkAll[WMAX], wkSpan, histAll; // rounds of any kind; weeks back to the first one; rounds in the whole file
static int day_no(int y, int m, int d) { // days since 1970-01-01, whatever the time zone
    y -= m <= 2;
    int e = y / 400, n = y - e * 400;
    return e * 146097 + n * 365 + n / 4 - n / 100 + (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1 - 719468;
}
static int week_of(int ymd) { return (day_no(ymd / 10000, ymd / 100 % 100, ymd % 100) + 3) / 7; }
static const char *week_name(int ago) { // its Monday
    static char s[4][16];
    static int k;
    time_t t = ((time_t)(week_of(today()) - ago) * 7 - 3) * 86400;
    strftime(s[k = (k + 1) % 4], 16, "%d %b", gmtime(&t));
    return s[k] + (*s[k] == '0');
}
static void hist_add(const char *line, int thisWk) { // one line of history.csv
    char md[64];
    int sc, m = 0, y = 0, mo = 0, d = 0;
    float ac, secs = 60; // old files have no round_s column
    if (sscanf(line, "%*[^,],%63[^,],%d,%f,%*d,%*f,%*d,%*f,%f", md, &sc, &ac, &secs) < 3 || !(secs >= 1)) return;
    while (m < NM && strcmp(md, MODES[m].name)) m++;
    if (m == NM) return;
    float *sk = SK_OF[m] < 0 ? 0 : &skill[SK_OF[m]], lv = level(m, (float)sc, secs);
    if (sk) *sk = *sk > 0 ? Lerp(*sk, lv, 0.25f) : lv;
    histAll++;
    if (sscanf(line, "%d-%d-%d", &y, &mo, &d) == 3 && y > 1999 && y < 3000 && mo > 0 && mo < 13 && d > 0 && d < 32) {
        int w = thisWk - week_of(y * 10000 + mo * 100 + d);
        if (w >= 0 && w < WMAX) { // not from a wrong clock
            wkAll[w]++, wkSpan = w >= wkSpan ? w + 1 : wkSpan;
            if (sk) wkS[SK_OF[m]][w].sum += lv, wkS[SK_OF[m]][w].n++;
        }
    }
    if (m != S.mode || (!ROUNDS && fabsf(secs - RLEN) > 1)) return; // graph: same mode, same round length
    if (histN == 30) memmove(histS, histS + 1, 29 * sizeof(float)), memmove(histA, histA + 1, 29 * sizeof(float)), histN--;
    histS[histN] = (float)sc, histA[histN++] = ac;
}
static void hist_clear(void) { histN = wkSpan = histAll = 0, memset(skill, 0, sizeof skill), memset(wkS, 0, sizeof wkS), memset(wkAll, 0, sizeof wkAll); }
static void load_hist(void) {
    hist_clear();
    FILE *f = fopen(data_path("history.csv"), "r");
    if (!f) return;
    char line[256];
    int w = week_of(today());
    while (fgets(line, sizeof line, f)) hist_add(line, w);
    fclose(f);
}
static int weakest(const float *lv, int n) { // lowest level above 0, -1 if all are 0
    int w = -1;
    for (int i = 0; i < n; i++) if (lv[i] > 0 && (w < 0 || lv[i] < lv[w])) w = i;
    return w;
}
static int demoB; // the build behind the Fortnite tab stands; a round clears it
static void start_round(void) {
    float now = (float)GetTime();
    if (S.mode == DAILY) drng = (unsigned)today();
    layout(now + CD);
    if (S.mode == 5) alive[0] = 0, nextT = now + CD + 0.5f; // reflex: first target after the countdown
    save_settings();
    score = hits = kills = shotsFired = streak = bestStreak = errN = missN = overN = missR = missLo = nfeed = 0, errSum = 0, inspT = -9, ttkSum = dispScore = 0, yaw = pitch = 0, t0 = now, skipDelta = 1;
    memset(nades, 0, sizeof nades), memset(areas, 0, sizeof areas), flashT = dmgT = -9, parmor = ARMOR0, recN = 0;
    memset(parts, 0, sizeof parts), memset(decals, 0, sizeof decals), memset(pops, 0, sizeof pops), memset(tracers, 0, sizeof tracers), memset(shells, 0, sizeof shells), punch = punchV = (Vector2){0, 0}, vmK = vmKV = 0;
    pos = vel = (Vector3){0, 0, 0}, shotsMoving = 0, moveFrac = 0, jumpH = duck = stamina = deadUntil = hurdleT = sliding = 0, tag = 0, sprintSt = 100, airborne = 0, vmTilt = 0, landT = jumpBuf = splatT = -9, deaths = heads = 0, msgT = deathT = -9;
    wep = BUYS ? 0 : PRIM, lastWep = SLOT2, drawT = now, swingT = -9, scope = 0, boltT = reloadT = 0, gun_reset(), memset(&spd, 0, sizeof spd), bcam.t = 0;
    for (int i = 0; i < 5; i++) ammo[i] = mag(i);
    if (S.mode == LINEUP) lus_load(), luBackOn = 0;
    if (BUYS) money = 800, own_none(), memset(&mt, 0, sizeof mt), memset(tb, 0, sizeof tb);
    for (int i = 0; i < 4; i++) tb[i].money = 800;
    php = 100, memset(bots, 0, sizeof bots); // nobody left over from the last mode
    if (BOTS) site_reset();
    doors_reset(), gateIn = 1;
    if (S.mode == ARENA) arena_reset(), vdOpen[0] = vdOpen[1] = 1, doors_set(1e9f); // 1v1: stay open, the other game can't see them turn
    npc = nfix = demoB = 0, buildP = editI = -1, buildRot = preDir = 0, memset(preEdit, 0, sizeof preEdit), memset(gone, 0, sizeof gone);
    thirdP = FNITE; // the other modes start in first person
    if (FNITE) pos = (Vector3){BW / 2, 0, BW / 2}; // middle of a tile, not on a corner of the grid
    drillN = 0, drillBest = 0, memset(&spr, 0, sizeof spr), memset(&cst, 0, sizeof cst);
    if (S.mode == COURSE) pos.z = BW * 0.8f, course_grow(6, now - 99);
    if (S.mode == BOXF || S.mode == EDSH) box_reset();
    grab_mouse(), clickHold = 1;
    go(COUNTDOWN);
}

static void warm_go(int i) { warm = i, S.mode = WARM[i], start_round(); }

static void resume(void) {
    float d = (float)GetTime() - pausedAt; // shift all timers by the paused time
    t0 += d, lastKill += d, nextT += d, turnT += d, skipDelta = 1;
    for (int i = 0; i < 6; i++) spawnT[i] += d, laneT[i] += d;
    if (clearAt) clearAt += d;
    if (mt.over) mt.over += d;
    tm.t += d, tm.go += d, tac_shift(d);
    if (cst.stop) cst.stop += d;
    if (cst.pend) cst.pend += d;
    boltT += d, drawT += d, swingT += d, inspT += d, lastShotT += d, splatT += d;
    for (int i = 0; i < npc; i++) pcs[i].t += d, pcs[i].die += pcs[i].die ? d : 0; // building up, falling down
    if (bombT) bombT += d;
    roundT += d, protT += d, nadeT += d, reloadT += reloadT ? d : 0;
    for (int i = 0; i < 128; i++) recT[i] += d; // killcam timeline
    for (int i = 0; i < NNADE; i++) nades[i].t += d, areas[i].t += areas[i].t > 0 ? d : 0;
    flashT += d, dmgT += d;
    for (int i = 0; i < NBOT; i++) { // bots must not finish aiming (or falling) during the pause
        Bot *b = &bots[i];
        if (b->seen) b->seen += d;
        if (b->hitT) b->hitT += d;
        if (b->deadT) b->deadT += d;
        b->blindT += d, b->shotT += d;
    }
    msgT += d, deathT += d, landT += d, foe.t += d, foe.react += d, foe.place += d, foe.shot += d;
    if (deadUntil) deadUntil += d;
    grab_mouse(), clickHold = 1, go(pausedFrom);
}

// Custom models: first of these files found next to the exe (rifle slot, sniper slot). Formats are the ones raylib loads.
static const char *CUSTOM_FILES[2][6] = {{"gun.glb", "gun.gltf", "gun.obj", "gun.iqm", "gun.m3d", "gun.vox"}, {"sniper.glb", "sniper.gltf", "sniper.obj", "sniper.iqm", "sniper.m3d", "sniper.vox"}};
static Model customGun, customSn;
static char usePath[3][192]; // gun, sniper, map picked in Downloads (downloads/active.txt); tried before the files next to the exe
static float customEm[64], snEm[64]; // per raylib material: 1 = glows
static const char *customName, *customError, *snName, *snError;

// raylib's glTF loader reads only TEXCOORD_0/1, ignores KHR_texture_transform and never shows emissive.
// Re-read the UV set each base texture uses, apply its transform, turn untextured emissive materials into glow.
static void fix_gltf(const char *path, Model *md, float *em) { // KHR_texture_transform, texcoord sets and emissive colors raylib skips
    cgltf_options o = {0};
    cgltf_data *d = NULL;
    if (cgltf_parse_file(&o, path, &d) != cgltf_result_success) return;
    if (cgltf_load_buffers(&o, d, path) == cgltf_result_success) {
        for (int m = 0; m < (int)d->materials_count && m + 1 < md->materialCount && m + 1 < 64; m++) {
            cgltf_material *mt = &d->materials[m];
            float *e = mt->emissive_factor, mx = fmaxf(fmaxf(e[0], e[1]), e[2]);
            if (mt->pbr_metallic_roughness.base_color_texture.texture || mx <= 0.01f) continue;
            md->materials[m + 1].maps[MATERIAL_MAP_ALBEDO].color = (Color){(unsigned char)(255 * e[0] / mx), (unsigned char)(255 * e[1] / mx), (unsigned char)(255 * e[2] / mx), 255};
            if (em) em[m + 1] = 1;
        }
        int mi = 0; // same walk order as raylib: nodes, then triangle primitives
        for (size_t i = 0; i < d->nodes_count; i++) {
            cgltf_mesh *me = d->nodes[i].mesh;
            if (!me) continue;
            for (size_t p = 0; p < me->primitives_count && mi < md->meshCount; p++) {
                cgltf_primitive *pr = &me->primitives[p];
                if (pr->type != cgltf_primitive_type_triangles) continue;
                Mesh *mesh = &md->meshes[mi++];
                cgltf_texture_view *tv = pr->material ? &pr->material->pbr_metallic_roughness.base_color_texture : NULL;
                if (!tv || !tv->texture || !mesh->texcoords || (tv->texcoord == 0 && !tv->has_transform)) continue;
                int set = tv->has_transform && tv->transform.has_texcoord ? tv->transform.texcoord : tv->texcoord;
                cgltf_accessor *acc = NULL;
                for (size_t a = 0; a < pr->attributes_count; a++)
                    if (pr->attributes[a].type == cgltf_attribute_type_texcoord && pr->attributes[a].index == set) acc = pr->attributes[a].data;
                if (!acc || (int)acc->count != mesh->vertexCount) continue;
                cgltf_texture_transform t = tv->has_transform ? tv->transform : (cgltf_texture_transform){{0, 0}, 0, {1, 1}};
                float cr = cosf(t.rotation), sr = sinf(t.rotation);
                for (int v = 0; v < mesh->vertexCount; v++) {
                    float uv[2] = {0};
                    cgltf_accessor_read_float(acc, v, uv, 2);
                    float u = uv[0] * t.scale[0], w = uv[1] * t.scale[1];
                    mesh->texcoords[2 * v] = t.offset[0] + cr * u + sr * w;
                    mesh->texcoords[2 * v + 1] = t.offset[1] - sr * u + cr * w;
                }
                UpdateMeshBuffer(*mesh, 1, mesh->texcoords, mesh->vertexCount * 2 * sizeof(float), 0);
            }
        }
    }
    cgltf_free(d);
}
static void load_custom_map(void) {
    static const char *FILES[3] = {"map.glb", "map.gltf", "map.obj"};
    for (int f = -1; f < 3; f++) {
        const char *fn = f < 0 ? usePath[2] : FILES[f];
        if (!*fn || !FileExists(fn)) continue;
        if (IsFileExtension(fn, ".obj")) { // raylib's OBJ loader crashes without UVs/normals
            char *t = LoadFileText(fn);
            int ok = t && strstr(t, "vt ") && strstr(t, "vn ");
            UnloadFileText(t);
            if (!ok) { cmapMsg = "map.obj needs UVs and normals: re-export with them, or use .glb"; return; }
        }
        cmap = LoadModel(fn);
        if (!cmap.meshCount) { cmapMsg = "Could not read the map file"; return; }
        if (!IsFileExtension(fn, ".obj")) fix_gltf(fn, &cmap, NULL);
        // shortcut: units and up axis are guessed (maps are wider than tall; over 600 wide = Source units). Add a scale setting if a map comes out wrong.
        BoundingBox bb = GetModelBoundingBox(cmap);
        Vector3 sz = Vector3Subtract(bb.max, bb.min);
        float sc = fmaxf(fmaxf(sz.x, sz.y), sz.z) > 600 ? EYE / 64 : EYE / 1.63f; // CS2 eye height: 64 units = 1.63 m
        sc *= S.mapScale; // user multiplier, Training tab
        cmap.transform = MatrixMultiply(sz.z < sz.y ? MatrixRotateX(-PI / 2) : MatrixIdentity(), MatrixScale(sc, sc, sc));
        int n = 0;
        for (int i = 0; i < cmap.meshCount; i++) n += cmap.meshes[i].triangleCount;
        Vector3 *t = malloc((n + 1) * 3 * sizeof(Vector3));
        float top = -1e9f;
        n = 0;
        for (int i = 0; i < cmap.meshCount; i++) {
            Mesh *me = &cmap.meshes[i];
            for (int k = 0; k < me->triangleCount; k++) {
                int ok = 1;
                for (int j = 0; j < 3; j++) {
                    int vi = me->indices ? me->indices[3 * k + j] : 3 * k + j;
                    if (vi >= me->vertexCount) { ok = 0; break; }
                    t[3 * n + j] = Vector3Transform((Vector3){me->vertices[3 * vi], me->vertices[3 * vi + 1], me->vertices[3 * vi + 2]}, cmap.transform);
                    top = fmaxf(top, t[3 * n + j].y);
                }
                n += ok;
            }
        }
        if (!n) { free(t), cmapMsg = "The map has no triangles"; return; }
        build_grid(t, n);
        build_spots(top);
        if (nspots < 30) { cmapMsg = "No walkable floor found in the map"; return; }
        for (int m = 0; m < cmap.materialCount; m++) cmap.materials[m].shader = sh;
        snprintf(cmapBuf, sizeof cmapBuf, "Using %s: %d triangles, %d spots", GetFileName(fn), n, nspots), cmapMsg = cmapBuf, cmapOk = 1;
        TraceLog(LOG_INFO, "MAP: %s", cmapBuf);
        return;
    }
}
static void load_custom(int k) { // k 0: gun.* (rifle slot), 1: sniper.* (sniper slot)
    Model *md = k ? &customSn : &customGun;
    const char **name = k ? &snName : &customName, **err = k ? &snError : &customError;
    if (*name || *err) return;
    for (int i = -1; i < 6; i++) {
        const char *f = i < 0 ? usePath[k] : CUSTOM_FILES[k][i];
        if (!*f || !FileExists(f)) continue;
        if (IsFileExtension(f, ".obj")) { // raylib's OBJ loader crashes without UVs/normals: check first
            char *t = LoadFileText(f);
            int ok = t && strstr(t, "vt ") && strstr(t, "vn ");
            UnloadFileText(t);
            if (!ok) { *err = "The .obj needs UVs and normals: re-export with them, or use .glb"; return; }
        }
        *md = LoadModel(f), *name = f;
        if (IsFileExtension(f, ".glb;.gltf")) fix_gltf(f, md, k ? snEm : customEm);
        // auto-fit: center, turn the longest horizontal axis to z, scale to rifle length (~1 unit, sniper 1.15). Sliders fine-tune from here.
        BoundingBox bb = GetModelBoundingBox(*md);
        Vector3 sz = Vector3Subtract(bb.max, bb.min), c = Vector3Scale(Vector3Add(bb.min, bb.max), 0.5f);
        float len = fmaxf(fmaxf(sz.x, sz.y), sz.z) / (k ? 1.15f : 1);
        md->transform = MatrixMultiply(MatrixMultiply(md->transform, MatrixTranslate(-c.x, -c.y, -c.z)), MatrixScale(1 / len, 1 / len, 1 / len));
        if (sz.x > sz.z) md->transform = MatrixMultiply(md->transform, MatrixRotateY(PI / 2));
        for (int m = 0; m < md->materialCount; m++) md->materials[m].shader = sh; // game lighting, textures sampled
        return;
    }
}
#define QUIET (wep == 1 ? !gkind(1) && !(S.pistolModel & 1) : wep == 0 && VAL && gkind(0) & 1) // silenced: Moth, Hush, Wasp
static void load_custom_gun(void) { if (S.rifleModel == 2) load_custom(0); if (S.sniperModel == 1) load_custom(1); }

// Finishes: the paint runs from a to b along the weapon. 0 = the models as built
typedef struct { Color a, b; } Skin;
#define NSKIN 5
static const Skin SKINS[NSKIN] = {
    {{58, 62, 72, 255}, {0, 200, 255, 255}},
    {{236, 226, 204, 255}, {222, 176, 96, 255}},
    {{255, 70, 165, 255}, {60, 150, 255, 255}},
    {{190, 24, 34, 255}, {84, 12, 26, 255}},
    {{104, 116, 138, 255}, {58, 64, 80, 255}},
};
static BoundingBox wp_box(void) { // the equipped weapon, for framing its preview
    int mi = wp_of(GID(wep), S.knife);
    BoundingBox a = wpBox[mi][0], b = PIST(mi) && GUN_PARTS(mi) & 4 ? wpBox[mi][2] : wep == 2 ? S.knife == 1 ? wpBox[mi][1] : a : wpBox[mi][1];
    if (PIST(mi)) a.max.y = fmaxf(a.max.y, wpBox[mi][3].max.y);
    return (BoundingBox){Vector3Min(a.min, b.min), Vector3Max(a.max, b.max)};
}
#define BORE 0.0299f // height of the barrel in every gun
static Matrix part_mtx(int mi, int i) { // where a moving part of a gun is now
    if (mi >= WP_KNIFE || !i || (PIST(mi) && i == 2)) return MatrixIdentity();
    if (i > 1) return MatrixMultiply(MatrixMultiply(MatrixTranslate(0, -BORE, 0), MatrixRotateZ(boltR * DEG2RAD)), MatrixTranslate(0, BORE, boltZ));
    Vector3 lip = {0, 0.01f, -0.04f}; // front top of the mag well: rifle mags rock in about it
    return MatrixMultiply(MatrixMultiply(MatrixTranslate(-lip.x, -lip.y, -lip.z), MatrixRotateXYZ(Vector3Scale(magRot, DEG2RAD))), MatrixTranslate(lip.x + magOff.x, lip.y + magOff.y, lip.z + magOff.z));
}
static void draw_wp(int mi, int parts, int finish) { // parts: one bit per mesh
    Model *md = &wpModel[mi];
    const Skin *k = &SKINS[finish];
    float len = PIST(mi) ? 0.3f : mi >= WP_KNIFE ? 0.2f : 0.6f, off = 0;
    Vector4 a = ColorNormalize(k->a), b = ColorNormalize(k->b);
    a.w = finish > 0;
    set_em(0);
    SetShaderValue(sh, wpnLoc, &len, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, paintLoc, &a, SHADER_UNIFORM_VEC4), SetShaderValue(sh, paint2Loc, &b, SHADER_UNIFORM_VEC3);
    for (int i = 0; i < md->meshCount; i++) if (parts >> i & 1) DrawMesh(md->meshes[i], md->materials[md->meshMaterial[i]], part_mtx(mi, i));
    SetShaderValue(sh, wpnLoc, &off, SHADER_UNIFORM_FLOAT);
}

static void caps(Vector3 a, Vector3 b, float r, Color c) { // rounded rod from a to b
    Vector3 d = Vector3Subtract(b, a);
    float len = Vector3Length(d);
    if (len > 1e-5f) {
        Vector3 n = Vector3Scale(d, 1 / len), ax = Vector3CrossProduct((Vector3){0, 1, 0}, n);
        if (Vector3Length(ax) < 1e-5f) ax = (Vector3){1, 0, 0};
        DrawModelEx(cyl, a, Vector3Normalize(ax), acosf(Clamp(n.y, -1, 1)) * RAD2DEG, (Vector3){r, len, r}, c);
    }
    ball(a, r, c), ball(b, r, c);
}
// Hands: one rigged right hand (17 bones: forearm, hand, thumb 1-3 .. little finger 1-3), skinned in the vertex shader, mirrored for the left.
// How each weapon is held comes from grips.h: fitted to the gun's surface offline, so fingers wrap it and do not go through it.
#include "grips.h"
#ifndef RIK_R
#define RIK_R ((Vector3){0.02f, -0.12f, 0.2f}) // bot wrists in the AKM frame: right behind the grip, left under the handguard
#define RIK_L ((Vector3){-0.04f, -0.07f, -0.16f})
#endif
static int bone_of(const Model *m, const char *n) {
    for (int i = 0; i < m->boneCount; i++) if (!strcmp(m->bones[i].name, n)) return i;
    return -1;
}
static Grip grip_mix(Grip a, Grip b, float t) {
    a.p = Vector3Lerp(a.p, b.p, t), a.q = QuaternionSlerp(a.q, b.q, t);
    for (int i = 0; i < 20; i++) a.a[i] = Lerp(a.a[i], b.a[i], t);
    return a;
}
static Grip grip_on(Grip g, Matrix m, int left) { // carried along by a moving part
    Quaternion q = QuaternionFromMatrix(m);
    g.p.x *= left ? -1 : 1, g.p = Vector3Transform(g.p, m), g.p.x *= left ? -1 : 1;
    if (left) q.y = -q.y, q.z = -q.z;
    g.q = QuaternionMultiply(q, g.q);
    return g;
}
static int iconPass; // drawing the HUD silhouettes: side view, muzzle right
static int preview; // inventory preview: centered, turning, no hands
static float vmSpin;
static Vector3 elbow[2]; // right, left: where the forearms come from (world)
static void draw_hand(const Grip *g, int left) { // in the weapon frame
    if (preview || handM.meshCount < 3 || handM.boneCount != 17) return;
    const Transform *b = handM.bindPose;
    Quaternion q[17];
    Vector3 t[17];
    rlPushMatrix();
    if (left) rlScalef(-1, 1, 1), rlDisableBackfaceCulling();
    rlTranslatef(g->p.x, g->p.y, g->p.z), rlMultMatrixf(MatrixToFloat(QuaternionToMatrix(g->q))), rlScalef(HAND_SC, HAND_SC, HAND_SC);
    Vector3 rest = Vector3Normalize(b[0].translation), e = Vector3Normalize(Vector3Transform(elbow[left], MatrixInvert(rlGetMatrixTransform())));
    float bend = Vector3Angle(rest, e);
    q[1] = QuaternionIdentity(), t[1] = b[1].translation;
    q[0] = QuaternionSlerp(QuaternionIdentity(), QuaternionFromVector3ToVector3(rest, e), bend > 0.9f ? 0.9f / bend : 1), t[0] = Vector3RotateByQuaternion(b[0].translation, q[0]); // wrists stop at 50 degrees
    for (int k = 2; k < 17; k++) {
        int j = (k - 2) % 3, p = j ? k - 1 : 1;
        const float *a = g->a + (k - 2) / 3 * 4;
        Quaternion c = QuaternionFromAxisAngle(HINGE[k - 2][0], -a[j] * DEG2RAD);
        if (!j) c = QuaternionMultiply(QuaternionFromAxisAngle(HINGE[k - 2][1], a[3] * DEG2RAD), c);
        t[k] = Vector3Add(t[p], Vector3RotateByQuaternion(Vector3Subtract(b[k].translation, b[p].translation), q[p])), q[k] = QuaternionMultiply(q[p], c);
    }
    set_em(0), set_nrm(2), set_bones(1);
    for (int m = 0; m < 3; m++) { // sleeve, then glove or bare hand
        if (m == (S.hands == 1 ? 1 : 2)) continue;
        Mesh *ms = &handM.meshes[m];
        for (int k = 0; k < 17; k++) ms->boneMatrices[k] = MatrixMultiply(MatrixMultiply(MatrixTranslate(-b[k].translation.x, -b[k].translation.y, -b[k].translation.z), QuaternionToMatrix(q[k])), MatrixTranslate(t[k].x, t[k].y, t[k].z));
        Material mt = handM.materials[handM.meshMaterial[m]];
        mt.maps[MATERIAL_MAP_ALBEDO].color = S.hands == 2 && m ? (Color){70, 54, 36, 255} : PAINT && ONMAP ? m ? (Color){58, 60, 66, 255} : (Color){66, 68, 74, 255} : (Color){32, 32, 32, 255}; // 32 = as painted
        DrawMesh(*ms, mt, MatrixIdentity());
    }
    set_nrm(0), set_bones(0);
    rlPopMatrix();
    if (left) rlEnableBackfaceCulling();
}

// ---- viewmodel animation: keyframe tracks and what each hand holds when ----
typedef struct { float t, v[6]; } Key; // t 0..1; x, y, z and pitch, yaw, roll in degrees
static float sstep(float a, float b, float x) { x = Clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static void track(const Key *k, float u, float *o) { // monotone cubic through the keys (the last one has t 1): smooth, never overshoots a key
    int i = 0, last = 0;
    while (k[last].t < 1) last++;
    while (i < last - 1 && u > k[i + 1].t) i++;
    float h = k[i + 1].t - k[i].t, x = Clamp((u - k[i].t) / h, 0, 1), x2 = x * x, x3 = x2 * x;
    for (int c = 0; c < 6; c++) {
        float d = (k[i + 1].v[c] - k[i].v[c]) / h, a = 0, b = 0, p = i ? (k[i].v[c] - k[i - 1].v[c]) / (k[i].t - k[i - 1].t) : 0, n = i < last - 1 ? (k[i + 2].v[c] - k[i + 1].v[c]) / (k[i + 2].t - k[i + 1].t) : 0;
        if (p * d > 0) a = 2 * p * d / (p + d);
        if (n * d > 0) b = 2 * n * d / (n + d);
        o[c] = k[i].v[c] * (2 * x3 - 3 * x2 + 1) + k[i + 1].v[c] * (3 * x2 - 2 * x3) + h * (a * (x3 - 2 * x2 + x) + b * (x3 - x2));
    }
}
typedef struct { float t0, t1; int g; Vector3 arc; } Hold; // between t0 and t1 the hand goes over to grip g, swinging out by arc on the way. t1 0 ends a list
enum { AWAY = NGRIP }; // off the screen, hand open
static Grip hand_grip(int mi, int g, int left) { // a grip, on the part it holds
    Grip a = GRIPS[mi][g == AWAY ? L_FORE : g];
    if (g == AWAY) { a.p = Vector3Add(a.p, (Vector3){0.16f, -0.5f, 0.2f}); for (int i = 0; i < 20; i++) a.a[i] *= 0.45f; }
    else if (g == L_MAG) a = grip_on(a, part_mtx(mi, 1), left);
    else if (g == L_BOLT || g == R_BOLT || (g == L_FORE && mi == WP_PUMP)) a = grip_on(a, part_mtx(mi, PIST(mi) ? 3 : 2), left);
    return a;
}
static Grip hand_at(int mi, const Hold *h, float u, int left) {
    Grip a = hand_grip(mi, left ? L_FORE : R_GRIP, left);
    for (; h->t1 > 0 && u > h->t0; h++) {
        float w = sstep(h->t0, h->t1, u);
        a = grip_mix(a, hand_grip(mi, h->g, left), w), a.p = Vector3Add(a.p, Vector3Scale(h->arc, sinf(w * PI)));
    }
    return a;
}
// Reloads, u 0..1. gun: view space; mag: weapon frame. ev: when the three sounds play (mag out, mag in, bolt)
typedef struct { Key gun[12], mag[13]; Hold left[6]; float ev[3]; } Reload;
#define CLEAR {-0.02f, 0.02f, 0.04f} // hand swings clear of the gun
static const Reload RL_AK = {
    {{0}, {.10f, {-.035f, .055f, -.01f, 9, 6, -26}}, {.16f, {-.04f, .06f, -.01f, 12, 7, -30}}, {.22f, {-.045f, .05f, -.02f, 5, 9, -34}}, {.36f, {-.05f, .075f, -.02f, 11, 9, -33}}, {.50f, {-.05f, .07f, -.02f, 9, 8, -35}}, {.545f, {-.048f, .09f, -.03f, 13, 7, -31}},
     {.60f, {-.05f, .065f, -.02f, 7, 9, -26}}, {.71f, {-.07f, .035f, -.06f, 2, 16, 16}}, {.775f, {-.068f, .032f, -.02f, 7, 17, 20}}, {.82f, {-.07f, .036f, -.07f, 0, 15, 14}}, {1}},
    {{0}, {.13f, {0}}, {.19f, {0, -.012f, 0, 26}}, {.32f, {-.10f, -.60f, .12f, 40, 0, 10}}, {.38f, {-.10f, -.60f, .12f, 40, 0, 10}}, {.49f, {0, -.014f, 0, 24}}, {.545f, {0}}, {1}},
    {{.03f, .12f, L_MAG, CLEAR}, {.57f, .69f, L_BOLT, {.03f, .12f, .02f}}, {.83f, .96f, L_FORE, {.05f, .07f, .02f}}},
    {.17f, .53f, .76f}};
static const Reload RL_BOX = { // M4, Vandal: straight in, then a palm on the bolt release
    {{0}, {.10f, {-.035f, .055f, -.01f, 9, 6, -26}}, {.17f, {-.04f, .06f, -.01f, 13, 7, -32}}, {.22f, {-.045f, .05f, -.02f, 6, 9, -34}}, {.36f, {-.05f, .075f, -.02f, 12, 9, -34}}, {.52f, {-.05f, .07f, -.02f, 9, 8, -35}}, {.565f, {-.048f, .095f, -.03f, 14, 7, -31}},
     {.63f, {-.05f, .065f, -.02f, 8, 8, -30}}, {.735f, {-.045f, .06f, -.02f, 7, 7, -30}}, {.77f, {-.032f, .055f, -.03f, 5, 2, -22}}, {.84f, {-.03f, .035f, -.02f, 5, 3, -14}}, {1}},
    {{0}, {.15f, {0}}, {.21f, {0, -.07f, .01f}}, {.32f, {-.10f, -.62f, .12f, 25, 0, 10}}, {.38f, {-.10f, -.62f, .12f, 25, 0, 10}}, {.50f, {0, -.09f, .012f, 0}}, {.565f, {0}}, {1}},
    {{.03f, .12f, L_MAG, CLEAR}, {.60f, .73f, L_SLAP, {.05f, -.01f, .02f}}, {.79f, .94f, L_FORE, {.05f, -.03f, 0}}},
    {.18f, .55f, .755f}};
static const Reload RL_AWP = { // new magazine, then the bolt (bolt_cycle)
    {{0}, {.09f, {-.04f, .06f, .0f, 8, 6, -22}}, {.14f, {-.045f, .065f, .0f, 11, 7, -27}}, {.19f, {-.05f, .055f, -.01f, 6, 8, -29}}, {.30f, {-.055f, .08f, -.01f, 11, 8, -29}}, {.42f, {-.055f, .075f, -.01f, 9, 8, -30}}, {.46f, {-.053f, .095f, -.02f, 13, 7, -27}}, {.54f, {-.03f, .03f, 0, 6, 4, -6}}, {.66f, {0}}, {1}},
    {{0}, {.12f, {0}}, {.17f, {0, -.06f, 0}}, {.27f, {-.10f, -.60f, .12f, 25, 0, 10}}, {.32f, {-.10f, -.60f, .12f, 25, 0, 10}}, {.42f, {0, -.08f, 0}}, {.46f, {0}}, {1}},
    {{.03f, .10f, L_MAG, CLEAR}, {.49f, .59f, L_FORE, {.05f, -.03f, 0}}},
    {.14f, .45f, .72f}};
static const Reload RL_PISTOL = {
    {{0}, {.10f, {-.02f, .035f, .02f, 14, 8, 14}}, {.17f, {-.02f, .045f, .02f, 20, 9, 18}}, {.24f, {-.025f, .035f, .02f, 13, 9, 20}}, {.40f, {-.03f, .055f, .02f, 20, 10, 22}}, {.50f, {-.03f, .05f, .02f, 18, 10, 22}}, {.545f, {-.03f, .075f, .01f, 24, 9, 20}},
     {.62f, {-.025f, .045f, .02f, 14, 8, 16}}, {.755f, {-.012f, .025f, .012f, 8, 4, 8}}, {.79f, {-.01f, .02f, 0, 2, 3, 6}}, {.85f, {-.005f, .015f, .008f, 5, 2, 3}}, {1}},
    {{0}, {.13f, {0}}, {.30f, {-.12f, -.60f, .16f, 0, 0, 14}}, {.36f, {-.12f, -.60f, .16f, 0, 0, 14}}, {.49f, {0, -.15f, .036f}}, {.545f, {0}}, {1}},
    {{.02f, .12f, L_MAG, {.05f, -.05f, .02f}}, {.58f, .74f, L_FORE, {.05f, -.05f, 0}}},
    {.13f, .53f, .775f}};
#define SHELL_T(k) (.05f + .15f * (k)) // five shells pushed in from below, one every .15; the empty hand fetches the next
#define SHELL(k) {SHELL_T(k), {-.05f, -.24f, .10f, 0, 0, 0}}, {SHELL_T(k) + .085f, {0}}
static const Reload RL_PUMP = {
    {{0}, {.05f, {-.035f, .06f, .0f, 10, 8, -24}}, {.135f, {-.04f, .072f, .0f, 13, 8, -27}}, {.2f, {-.04f, .06f, .0f, 10, 8, -25}}, {.285f, {-.04f, .072f, .0f, 13, 8, -27}}, {.35f, {-.04f, .06f, .0f, 10, 8, -25}}, {.435f, {-.04f, .072f, .0f, 13, 8, -27}},
     {.585f, {-.04f, .068f, .0f, 12, 8, -27}}, {.735f, {-.04f, .072f, .0f, 13, 8, -27}}, {.88f, {-.02f, .03f, .02f, 4, 4, -8}}, {1}},
    {{0}, SHELL(0), SHELL(1), SHELL(2), SHELL(3), SHELL(4), {1}},
    {{.01f, .05f, L_MAG, CLEAR}, {.76f, .86f, L_FORE, {.05f, -.03f, 0}}},
    {.135f, .435f, .90f}};
static const Reload *reload_of(int w) { return w == 4 ? &RL_PUMP : w == 3 ? &RL_AWP : w == 1 ? &RL_PISTOL : wp_of(0, 0) == WP_AK ? &RL_AK : &RL_BOX; }
static float bolt_cycle(float x) { // AWP, x 0..1: the hand goes to the knob, up, back, forward, down and home. Sets the bolt, returns how much of the hand is on it
    boltR = 62 * (sstep(.24f, .33f, x) - sstep(.66f, .74f, x)), boltZ = 0.115f * (sstep(.33f, .43f, x) - sstep(.54f, .64f, x));
    return sstep(.08f, .24f, x) - sstep(.76f, .94f, x);
}
static const Key INSPECT[] = {{0}, {.16f, {-.05f, .045f, .03f, -6, 34, 22}}, {.42f, {-.06f, .055f, .03f, -10, 46, 30}}, {.60f, {-.17f, .05f, -.06f, 4, -58, -6}}, {.84f, {-.18f, .06f, -.07f, 9, -70, -16}}, {1}}; // left side, then swung round to the right side
static const Hold INSPECT_L[] = {{.40f, .56f, AWAY, {.04f, 0, 0}}, {.84f, .97f, L_FORE, {.04f, 0, 0}}, {0}};
static const Key PI_INSPECT[] = {{0}, {.16f, {-.03f, .04f, .04f, -4, 40, 16}}, {.42f, {-.035f, .05f, .04f, -8, 58, 22}}, {.60f, {-.09f, .045f, .02f, 6, -52, -4}}, {.84f, {-.10f, .055f, .02f, 10, -66, -14}}, {1}};
#define VSTILL (VHUD && wep < 3) // Valorant: the gun itself hardly moves when it fires, the slide and the bolt do
static float act_u(float t) { // how far into the reload the gun and hands are, below 0: not. Valorant rifles come up as at the end of one: muzzle high, a hand on the bolt
    if (reloadT) return 1 - (reloadT - t) / RELOAD(wep);
    float u = (t - drawT) / DEPLOY;
    return VHUD && !preview && wep == 0 && DEPLOY > 0.5f && u < 1 && (S.rifleModel != 2 || gkind(0) > 1) ? 0.58f + 0.42f * u : -1;
}
static void guns_and_hands(int mi, float t) { // t: seconds
    int w = PIST(mi) ? 1 : SNIP(mi) ? 3 : mi == WP_PUMP ? 4 : 0, parts = GUN_PARTS(mi) & (mi == WP_PUMP ? 13 : 15); // the shell shows only in the loading hand
    float u = act_u(t), since = t - lastShotT, up = t - drawT, o[6], onBolt = 0;
    Grip l = GRIPS[mi][L_FORE], r = GRIPS[mi][R_GRIP];
    if (!preview) {
        boltZ = mi == WP_PUMP ? 0.05f * (sstep(.24f, .36f, since) - sstep(.44f, .58f, since)) : mi == WP_AK || PIST(mi) ? (mi == WP_AK ? 0.07f : 0.045f) * (sstep(0, .015f, since) - (VAL ? sstep(.05f, .085f, since) : sstep(.025f, .08f, since))) : 0; // cycles with every shot
        if (u >= 0) {
            const Reload *k = reload_of(w);
            track(k->mag, u, o), magOff = (Vector3){o[0], o[1], o[2]}, magRot = (Vector3){o[3], o[4], o[5]};
            if (mi == WP_AK) boltZ = 0.075f * (sstep(.71f, .77f, u) - sstep(.785f, .81f, u));
            if (mi == WP_PUMP) boltZ = 0.05f * (sstep(.87f, .90f, u) - sstep(.92f, .95f, u)), parts |= u < .75f && fmodf(u + .1f, .15f) < .09f ? 2 : 0;
            if (PIST(mi) && !ammo[1]) boltZ = 0.045f * (1 - sstep(.77f, .79f, u)); // locked open until the thumb drops it
            if (SNIP(mi)) onBolt = bolt_cycle((u - .54f) / .46f);
            l = hand_at(mi, k->left, u, 1);
        } else {
            if (PIST(mi) && AMMO && !ammo[1]) boltZ = 0.045f;
            l = hand_grip(mi, L_FORE, 1);
            if (SNIP(mi)) onBolt = bolt_cycle((t - boltT + 1.5f) / 1.4f);
            if (t - inspT < 3) l = hand_at(mi, INSPECT_L, (t - inspT) / 3, 1);
            else if (up < .55f) l = grip_mix(hand_grip(mi, AWAY, 1), l, fmaxf(sstep(.08f, .5f, up), since < up ? 1 : 0)); // the support hand joins as the gun comes up
        }
        if (onBolt > 0) r = grip_mix(r, hand_grip(mi, R_BOLT, 0), onBolt), r.p.x += 0.05f * sinf(onBolt * PI);
        float pull = since < 1 ? expf(-since * 18) : 0; // trigger
        r.a[4] += 2 * pull, r.a[5] += (10 * pull - 4) * (1 - onBolt);
    }
    draw_wp(mi, parts, S.gunSkin);
    draw_hand(&r, 0), draw_hand(&l, 1);
}

// Knives, knife frame: pommel behind the fist (+z), blade forward (-z), edge down.
static const char *KNIFE_NAMES[5] = {"Karambit", "Butterfly", "M9 Bayonet", "Dagger", "Kukri"};
static void draw_balisong(float a, int finish) { // a: 1 open, 0 closed, blade lying between the handles
    float th, tb, pin = 0.0063f; // safe handle and blade angle; the tang pins sit this far off the blade's middle
    if (a < 0.45f) { float u = a / 0.45f; th = 180 * u * u * (3 - 2 * u), tb = 180; } // the safe handle swings out first
    else { float u = (a - 0.45f) / 0.55f; u = u * u * (3 - 2 * u); th = tb = 180 + 180 * u; } // then blade and handle come round together
    rlPushMatrix();
    rlTranslatef(0, -pin, 0); // on the pin of the held (bite) handle
    rlPushMatrix();
    rlRotatef(180, 0, 0, 1), draw_wp(WP_KNIFE + 1, 1, finish); // its channel faces out when open, the blade when closed
    rlTranslatef(0, 0.0055f, 0.13f), rlRotatef(35 + 80 * sinf(Clamp(a, 0, 1) * PI), 1, 0, 0), draw_wp(WP_KNIFE + 1, 4, finish); // latch dangles
    rlPopMatrix();
    rlRotatef(tb, 1, 0, 0), rlTranslatef(0, pin, 0), draw_wp(WP_KNIFE + 1, 2, finish);
    rlTranslatef(0, pin, 0), rlRotatef(th - tb, 1, 0, 0), draw_wp(WP_KNIFE + 1, 1, finish);
    rlPopMatrix();
}
static void draw_knife(float a, float roll, float open) { // open: fingers loosen for tricks, 0..1
    if (preview) { // the bare knife, side on
        if (S.knife == 1) draw_balisong(1, S.gunSkin);
        else draw_wp(WP_KNIFE + S.knife, 1, S.gunSkin);
        return;
    }
    // Hammer grip like a real arm: forearm comes in from the lower right, knuckles up, blade across the screen to the upper left.
    int kb = S.knife == 0; // karambit: reverse claw grip, index through the ring, blade out past the pinky, tip up
    Vector3 gy = Vector3Normalize(kb ? (Vector3){0.78f, 0.4f, 0.25f} : (Vector3){-0.85f, 0.4f, -0.33f}), f = Vector3Normalize((Vector3){0.5f, -0.6f, 0.62f}); // where the blade and the elbow point
    Vector3 gx = Vector3Normalize(Vector3CrossProduct(gy, f)), gz = Vector3CrossProduct(gx, gy);
    if (kb) gx = Vector3Negate(gx), gz = Vector3Negate(gz);
    Matrix km = {gx.x, gz.x, -gy.x, 0, gx.y, gz.y, -gy.y, 0, gx.z, gz.z, -gy.z, 0, 0, 0, 0, 1};
    rlMultMatrixf(MatrixToFloat(km));
    Grip g = GRIPS[WP_KNIFE + S.knife][R_GRIP];
    for (int i = kb ? 8 : 0; i < 20; i++) if (i % 4 != 3) g.a[i] *= 1 - 0.55f * open; // the karambit stays on the index finger
    draw_hand(&g, 0);
    if (kb) rlRotatef(roll, 1, 0, 0), draw_wp(WP_KNIFE, 1, S.gunSkin); // twirls round the finger in the ring
    else if (rlRotatef(roll, 0, 0, 1), S.knife == 1) draw_balisong(a, S.gunSkin);
    else draw_wp(WP_KNIFE + S.knife, 1, S.gunSkin);
}

typedef struct { Vector3 p, v, eye; float yaw, pitch, duck, ph; int wep, air, knife; Color suit, joint; } Body; // a player for draw_body: feet, velocity, eye; ph: step phase
static int legB[8] = {-2}; // thigh, shin, foot (L, R) bone indices, found on first use
static void leg_bend(float th, int keepFeet) { // crouch / tuck: thighs forward by th, shins back by 2 th, feet flat; keepFeet lowers the body so the feet stay down
    if (legB[0] == -2) {
        static const char *nm[6] = {"DEF-thigh.L", "DEF-thigh.R", "DEF-shin.L", "DEF-shin.R", "DEF-foot.L", "DEF-foot.R"};
        for (int k = 0; k < 6; k++) { legB[k] = -1; for (int j = 0; j < botM.boneCount; j++) if (!strcmp(botM.bones[j].name, nm[k])) legB[k] = j; }
    }
    for (int k = 0; k < 6; k++) if (legB[k] < 0 || th <= 0) return;
    float f0 = fminf(botPose[legB[4]].translation.y, botPose[legB[5]].translation.y);
    for (int sd = 0; sd < 2; sd++) {
        bot_turn(legB[sd], botPose[legB[sd]].translation, QuaternionFromAxisAngle((Vector3){1, 0, 0}, -th));
        bot_turn(legB[2 + sd], botPose[legB[2 + sd]].translation, QuaternionFromAxisAngle((Vector3){1, 0, 0}, 2 * th));
        bot_turn(legB[4 + sd], botPose[legB[4 + sd]].translation, QuaternionFromAxisAngle((Vector3){1, 0, 0}, -th));
    }
    if (keepFeet) {
        float dy = f0 - fminf(botPose[legB[4]].translation.y, botPose[legB[5]].translation.y);
        for (int j = 0; j < botM.boneCount; j++) botPose[j].translation.y += dy;
    }
}
// Helmet, plate carrier, belt and knee pads on the figure. Placed on the bind pose (meters, facing +z), then carried along by the bone they sit on.
static void on_bone(const char *bone) {
    int b = bone_of(&botM, bone);
    rlPushMatrix();
    if (b < 0) return;
    Transform a = botM.bindPose[b], t = botPose[b];
    Matrix inv = MatrixMultiply(MatrixTranslate(-a.translation.x, -a.translation.y, -a.translation.z), QuaternionToMatrix(QuaternionInvert(a.rotation)));
    rlMultMatrixf(MatrixToFloat(MatrixMultiply(inv, MatrixMultiply(QuaternionToMatrix(t.rotation), MatrixTranslate(t.translation.x, t.translation.y, t.translation.z)))));
}
static void blob(float x, float y, float z, float rx, float ry, float rz, Color c) { DrawModelEx(sphere, (Vector3){x, y, z}, (Vector3){0, 1, 0}, 0, (Vector3){rx, ry, rz}, c); }
static void draw_gear(Color vest, float flash) {
    Color v = ColorLerp(vest, WHITE, flash), d = ColorLerp(ColorBrightness(vest, -0.45f), WHITE, flash), p = ColorLerp(ColorBrightness(vest, -0.2f), WHITE, flash);
    set_em(0), set_rough(0.85f);
    on_bone("DEF-head");
    blob(0, 1.725f, -0.012f, 0.108f, 0.112f, 0.128f, v);                                      // helmet shell
    caps((Vector3){-0.07f, 1.722f, 0.092f}, (Vector3){0.07f, 1.722f, 0.092f}, 0.012f, d);      // brim
    box((Vector3){0, 1.765f, 0.108f}, (Vector3){0.036f, 0.034f, 0.02f}, d);                    // night-vision mount
    for (int s = -1; s <= 1; s += 2) blob(s * 0.1f, 1.665f, -0.005f, 0.02f, 0.042f, 0.036f, d), caps((Vector3){s * 0.092f, 1.63f, 0}, (Vector3){s * 0.03f, 1.565f, 0.06f}, 0.005f, d); // headset, chin strap
    rlPopMatrix();
    on_bone("DEF-spine.003");
    blob(0, 1.31f, 0.0f, 0.185f, 0.21f, 0.148f, d);                                            // carrier
    box((Vector3){0, 1.325f, 0.128f}, (Vector3){0.25f, 0.27f, 0.045f}, v), box((Vector3){0, 1.32f, -0.15f}, (Vector3){0.27f, 0.31f, 0.05f}, v); // plates
    for (int k = -1; k <= 1; k++) box((Vector3){k * 0.078f, 1.25f, 0.165f}, (Vector3){0.066f, 0.125f, 0.036f}, p), box((Vector3){k * 0.078f, 1.305f, 0.168f}, (Vector3){0.068f, 0.03f, 0.038f}, d); // magazine pouches with flaps
    for (int s = -1; s <= 1; s += 2) caps((Vector3){s * 0.1f, 1.45f, 0.11f}, (Vector3){s * 0.115f, 1.455f, -0.13f}, 0.024f, d); // shoulder straps
    box((Vector3){0.1f, 1.42f, 0.14f}, (Vector3){0.045f, 0.085f, 0.03f}, d);                   // radio
    rlPopMatrix();
    on_bone("DEF-hips");
    blob(0, 0.985f, -0.02f, 0.178f, 0.036f, 0.14f, d);                                         // belt
    for (int s = -1; s <= 1; s += 2) box((Vector3){s * 0.165f, 0.94f, 0.0f}, (Vector3){0.05f, 0.11f, 0.09f}, p);
    rlPopMatrix();
    for (int s = 0; s < 2; s++) {
        on_bone(s ? "DEF-shin.L" : "DEF-shin.R");
        blob(s ? 0.089f : -0.089f, 0.5f, 0.045f, 0.05f, 0.072f, 0.036f, d);                    // knee pads
        rlPopMatrix();
    }
    set_rough(0.6f);
}
static int fitI; // Valorant style: which outfit the next soldier wears, 0 .. 4 friends, 5 .. enemies
static void draw_soldier(Color suit, float flash, int legs) { // meshes: shirt, trousers, vest, helmet, gloves, boots, hood, gear, lens. legs: only what you see of yourself
    Color cloth = ColorLerp(ColorLerp(suit, (Color){104, 102, 92, 255}, 0.6f), WHITE, flash), vest = ColorLerp(ColorBrightness(ColorLerp(suit, (Color){84, 78, 66, 255}, 0.45f), -0.15f), WHITE, flash), legsC = cloth;
    if (PAINT) { // clear plain colours, a different agent every time: top, trousers, vest and helmet
        static const Color FIT[2][5][3] = {{{{226, 232, 234}, {58, 72, 92}, {40, 150, 160}}, {{70, 120, 168}, {52, 58, 72}, {232, 226, 210}}, {{46, 62, 86}, {150, 140, 124}, {86, 190, 176}}, {{120, 176, 184}, {60, 66, 86}, {48, 78, 122}}, {{212, 196, 168}, {54, 82, 98}, {60, 112, 146}}},
                                           {{{236, 226, 214}, {66, 58, 72}, {202, 62, 64}}, {{92, 60, 118}, {48, 46, 60}, {236, 168, 66}}, {{52, 50, 62}, {166, 130, 100}, {214, 92, 52}}, {{198, 92, 70}, {74, 64, 70}, {70, 66, 84}}, {{226, 178, 96}, {84, 52, 62}, {130, 56, 92}}}};
        const Color *f = FIT[fitI > 4][fitI % 5];
        cloth = ColorLerp(f[0], WHITE, flash), legsC = ColorLerp(f[1], WHITE, flash), vest = ColorLerp(ROUNDS || fitI < 5 ? f[2] : ColorLerp(f[2], RED, Clamp((suit.r - 58) / 92.0f, 0, 1)), WHITE, flash), cloth.a = legsC.a = vest.a = 255; // vest turns red while it aims at you
    }
    set_bones(1), set_nrm(3), set_em(0);
    for (int m = 0; m < solM.meshCount; m++) {
        if (legs && m != 1 && m != 5) continue;
        Material mt = solM.materials[solM.meshMaterial[m]];
        float c = m < 2 && !PAINT ? 1 : m < 4 ? 0.5f : 0;
        SetShaderValue(sh, camoLoc, &c, SHADER_UNIFORM_FLOAT);
        mt.maps[MATERIAL_MAP_ALBEDO].color = !m ? cloth : m < 2 ? legsC : m < 4 ? vest : WHITE;
        DrawMesh(solM.meshes[m], mt, solM.transform);
    }
    float z = 0;
    SetShaderValue(sh, camoLoc, &z, SHADER_UNIFORM_FLOAT), set_nrm(0), set_bones(0);
}
static void draw_body(const Body *B, float now, int mode) { // mode 0: shadow (whole body), 1: first person (head, chest and arms gone: look down to see legs and feet), 2: whole body seen from outside
    if (!botAN || !botM.meshCount) return;
    Vector3 f = forward_dir(B->yaw, 0);
    float hs = sqrtf(B->v.x * B->v.x + B->v.z * B->v.z), ry = atan2f(f.x, f.z) * RAD2DEG, off = 0;
    if (hs > 0.5f) { // legs face the way you move (within 70 deg either side of the view), backwards walks facing forward
        float mv = fmodf(atan2f(B->v.x, B->v.z) * RAD2DEG - ry + 540, 360) - 180;
        if (fabsf(mv) > 110) mv = fmodf(mv + 360, 360) - 180;
        off = Clamp(mv, -70, 70);
    }
    int moving = hs > 0.5f && !B->air;
    ModelAnimation *an = moving ? bot_anim("Walk") : B->wep == 2 ? bot_anim("Idle") : bot_anim("Aim");
    float sc = EYE / 1.7f;
    int fr = moving ? (int)(B->ph / 1.5f / 2.1f * an->frameCount) % an->frameCount : (int)(now * 60) % an->frameCount;
    for (int j = 0; j < botM.boneCount; j++) botPose[j] = an->framePoses[fr][j];
    leg_bend(B->duck * 61 * DEG2RAD, 1); // 61 deg drops the head the 28 % the crouch hitbox does
    if (B->air) leg_bend(35 * DEG2RAD, 0); // knees up in the air
    int mi = wp_of(B->wep, B->knife >= 0 && B->knife < 5 ? B->knife : 2);
    int gun = wpModel[mi].meshCount && bArm[0][2] >= 0 && bArm[1][2] >= 0 && mode != 1;
    Matrix rm = MatrixIdentity();
    if (gun) { // weapon frame (-z forward) pointing where they look; hands placed on it by IK like the bots
        Vector3 shR = botPose[bArm[0][0]].translation, shL = botPose[bArm[1][0]].translation, out = Vector3Normalize(Vector3Subtract(shR, shL));
        Vector3 pk = Vector3Add(Vector3Lerp(shR, shL, 0.2f), (Vector3){0, -0.05f, 0.06f});
        Vector3 tg = Vector3RotateByAxisAngle((Vector3){0, (B->eye.y - B->p.y + 10 * tanf(B->pitch * DEG2RAD)) / sc, 10 / sc}, (Vector3){0, 1, 0}, -off * DEG2RAD);
        Vector3 fa = Vector3Normalize(Vector3Subtract(tg, pk));
        if (B->wep == 2) fa = Vector3Normalize(Vector3Add(fa, (Vector3){0, -0.6f, 0})); // knife held low, point forward
        Vector3 z = Vector3Negate(fa), y = Vector3Normalize(Vector3Subtract((Vector3){0, 1, 0}, Vector3Scale(fa, fa.y))), x = Vector3CrossProduct(y, z);
        Vector3 o = B->wep == 1 ? Vector3Add(Vector3Lerp(shR, shL, 0.5f), Vector3Add(Vector3Scale(fa, 0.5f), (Vector3){0, -0.04f, 0})) // pistol: both arms out, at eye line
                  : B->wep == 2 ? Vector3Add(shR, Vector3Add(Vector3Scale(fa, 0.42f), (Vector3){0, -0.12f, 0}))                       // knife: right hand, forward and low
                                : Vector3Subtract(pk, Vector3Add(Vector3Scale(y, -0.03f), Vector3Scale(z, 0.5f)));                     // rifle butt (0, -0.03, 0.5) on the shoulder
        rm = (Matrix){x.x, y.x, z.x, o.x, x.y, y.y, z.y, o.y, x.z, y.z, z.z, o.z, 0, 0, 0, 1};
        Vector3 hr = B->wep == 1 ? (Vector3){0, -0.06f, 0.04f} : B->wep == 2 ? (Vector3){0, 0, 0.07f} : RIK_R, hl = B->wep == 1 ? (Vector3){-0.03f, -0.07f, 0.03f} : RIK_L;
        bot_ik(0, Vector3Transform(hr, rm), Vector3Add(Vector3Add(pk, Vector3Scale(out, 0.6f)), (Vector3){0, -1, 0}));
        if (B->wep != 2) bot_ik(1, Vector3Transform(hl, rm), Vector3Add(Vector3Subtract(pk, Vector3Scale(out, 0.4f)), (Vector3){0, -1, 0}));
    }
    if (mode == 1) // first person: the camera sits in the head, so head, chest and arms collapse to a point (hips and legs stay)
        for (int j = 0; j < botM.boneCount; j++) {
            const char *n = botM.bones[j].name;
            if (strstr(n, "head") || strstr(n, "neck") || strstr(n, "spine.") || strstr(n, "shoulder") || strstr(n, "arm") || strstr(n, "hand") || strstr(n, "f_") || strstr(n, "thumb")) botPose[j].scale = (Vector3){0, 0, 0};
        }
    bot_bones();
    rlPushMatrix();
    rlTranslatef(B->p.x, B->p.y, B->p.z);
    rlRotatef(ry + off, 0, 1, 0);
    if (mode == 1) rlTranslatef(0, 0, -0.1f - 0.45f * Clamp(-B->pitch / 80, 0, 1)); // body behind the eyes, further back the more you look down: legs and feet show, the cut-off waist stays out of view
    rlScalef(sc, sc, sc);
    if (SOLDIER) draw_soldier(B->suit, 0, mode == 1);
    else set_bones(1);
    for (int m = 0; !SOLDIER && m < botM.meshCount; m++) {
        if (mode == 1 && botM.meshMaterial[m] == 2) continue; // first person: no glowing joints in your view
        Material mt = botM.materials[botM.meshMaterial[m]];
        int jn = botM.meshMaterial[m] == 2;
        mt.maps[MATERIAL_MAP_ALBEDO].color = jn ? B->joint : botM.meshMaterial[m] == 1 ? B->suit : mt.maps[MATERIAL_MAP_ALBEDO].color; // 1 uniform (tinted), 2 gloves (glow), 3+ skin / hair / eyes as loaded
        set_em(jn && mode == 2 ? 0.8f : 0);
        DrawMesh(botM.meshes[m], mt, botM.transform);
    }
    set_em(0), set_bones(0);
    if (mode == 2 && !SOLDIER) draw_gear(ColorBrightness(B->suit, -0.25f), 0);
    if (gun) {
        rlMultMatrixf(MatrixToFloat(rm));
        if (mi == WP_KNIFE) rlTranslatef(0, 0, 0.12f), rlRotatef(180, 1, 0, 0); // karambit: blade forward too, or the sleeve hides it
        if (mi == WP_KNIFE + 1) draw_balisong(1, S.gunSkin);
        else draw_wp(mi, mi < WP_KNIFE ? GUN_PARTS(mi) & (mi == WP_PUMP ? 13 : 15) : 1, S.gunSkin);
    }
    rlPopMatrix();
}
static Body self_body(Vector3 eye) { return (Body){pos, vel, eye, yaw, pitch, duck, walkPh, GID(wep), airborne, S.knife, {70, 78, 64, 255}, {40, 150, 255, 255}}; } // olive suit, blue joints: not a bot
static Body recB[128];
static Vector3 oppVel;
static float oppPh;
static struct { Vector3 a, b; float t; } trail[32]; // where the outer blade (middle, tip) was, newest first
static void slash_trail(Matrix vm, Vector3 mid, Vector3 tip, float t) { // ribbon swept by the blade
    if (t - trail[0].t > 1 / 250.0f || t < trail[0].t) {
        Matrix inv = MatrixInvert(vm);
        memmove(trail + 1, trail, sizeof trail - sizeof *trail);
        trail[0].a = Vector3Transform(mid, inv), trail[0].b = Vector3Transform(tip, inv), trail[0].t = t;
    }
    rlPushMatrix(), rlLoadIdentity(), rlMultMatrixf(MatrixToFloat(vm)), sprites(1, 1);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < 31 && trail[i + 1].t >= swingT && t - trail[i + 1].t < 0.11f; i++) {
        Vector3 q[4] = {trail[i].a, trail[i].b, trail[i + 1].b, trail[i + 1].a};
        for (int k = 0; k < 6; k++) {
            int c = (int[]){0, 1, 2, 0, 2, 3}[k];
            float al = 1 - (t - trail[c < 2 ? i : i + 1].t) / 0.11f;
            rlColor4f(0.85f, 0.93f, 1, c == 1 || c == 2 ? 0.5f * fmaxf(al, 0) : 0), rlVertex3f(q[c].x, q[c].y, q[c].z); // bright at the tip, nothing at the middle
        }
    }
    rlEnd(), sprites(0, 1), rlPopMatrix();
}
static void draw_charm(int mi, Vector3 at, float t) { // a pendulum on the left of the gun: gravity, the string and whatever the gun does move it
    static Vector3 p, v, a0;
    static float ct;
    static const float L = 0.034f;
    Matrix gm = rlGetMatrixTransform();
    Vector3 side = Vector3Normalize((Vector3){-gm.m0, -gm.m1, -gm.m2}), a = Vector3Subtract(Vector3Transform(wep == 1 ? (Vector3){-0.034f, 0.042f, 0.012f} : wep == 3 ? (Vector3){-0.045f, 0.045f, -0.15f} : wep == 4 ? (Vector3){-0.05f, 0.04f, -0.13f} : (Vector3){-0.045f, 0.055f, 0.02f}, gm), at); // seen from the eye: running does not drag it behind
    float dt = t - ct;
    ct = t;
    if (dt < 0 || dt > 0.1f || Vector3Distance(a, a0) > 0.3f) p = (Vector3){a.x, a.y - L, a.z}, v = (Vector3){0}, dt = 0;
    int n = (int)ceilf(dt * 400);
    for (int i = 1; i <= n; i++) {
        float h = dt / n;
        Vector3 q = Vector3Lerp(a0, a, (float)i / n), o = p;
        v = Vector3Scale(v, expf(-2.5f * h)), v.y -= 9.8f * h, p = Vector3Add(p, Vector3Scale(v, h));
        float in = 0.007f - Vector3DotProduct(Vector3Subtract(p, q), side);
        if (in > 0) p = Vector3Add(p, Vector3Scale(side, in)), o = Vector3Add(o, Vector3Scale(side, in)); // lies against the gun, not in it
        p = Vector3Add(q, Vector3Scale(Vector3Normalize(Vector3Subtract(p, q)), L)), v = Vector3Scale(Vector3Subtract(p, o), 1 / h);
    }
    a0 = a;
    Vector3 y = Vector3Normalize(Vector3Subtract(a, p)), z = Vector3Normalize(Vector3CrossProduct(forward_dir(yaw + 90 - 25, 0), y)), x = Vector3CrossProduct(y, z), w = Vector3Add(at, p); // turned a little towards you
    rlPushMatrix(), rlLoadIdentity(), set_em(0), set_nrm(0), set_rough(0.35f);
    Matrix m = {x.x, y.x, z.x, w.x, x.y, y.y, z.y, w.y, x.z, y.z, z.z, w.z, 0, 0, 0, 1};
    rlMultMatrixf(MatrixToFloat(m)), rlScalef(0.8f, 0.8f, 0.8f);
    caps((Vector3){0, L / 0.8f, 0}, (Vector3){0, 0.004f, 0}, 0.0011f, (Color){40, 42, 48, 255});
    if (S.charm == 1) { // rubber duck
        Color d = {255, 206, 40, 255};
        blob(0, -0.012f, 0, 0.0105f, 0.0085f, 0.0125f, d), ball((Vector3){0, 0, 0.005f}, 0.0072f, d), blob(0, -0.0085f, -0.0125f, 0.004f, 0.003f, 0.005f, d);
        blob(0, -0.0012f, 0.0125f, 0.0036f, 0.0016f, 0.0036f, (Color){255, 120, 30, 255});
        for (int s = -1; s <= 1; s += 2) ball((Vector3){s * 0.0044f, 0.0022f, 0.0102f}, 0.0014f, (Color){20, 20, 24, 255}), blob(s * 0.0098f, -0.011f, -0.001f, 0.002f, 0.0045f, 0.007f, (Color){240, 180, 24, 255});
    } else if (S.charm == 2) { // die: 5, 3 and 1 up
        box((Vector3){0, -0.008f, 0}, (Vector3){0.017f, 0.017f, 0.017f}, (Color){236, 238, 242, 255});
        for (int s = -1; s <= 1; s += 2) for (int i = -2; i <= 2; i++) if (s < 0 || !(i % 2)) ball((Vector3){(i % 2 ? i : i / 2) * 0.0045f, -0.008f + (i % 2 ? -i : i / 2) * 0.0045f, s * 0.0085f}, 0.0016f, C_RED), ball((Vector3){s * 0.0085f, -0.008f + (i % 2 ? -i : i / 2) * 0.0045f, (i % 2 ? i : i / 2) * 0.0045f}, 0.0016f, (Color){30, 32, 40, 255});
    } else for (int i = 0; i < 4; i++) blob(0, -0.009f, 0, 0.0125f - 0.0032f * i, 0.0125f - 0.0032f * i, 0.002f + 0.0006f * i, i % 2 ? WHITE : C_RED); // target
    set_rough(0.6f), rlPopMatrix();
}
static void draw_gun(Vector3 at, float t, int flash) {
    rlPushMatrix();
    rlTranslatef(at.x, at.y, at.z);
    rlRotatef(-yaw, 0, 1, 0);
    rlRotatef(pitch + (VSTILL ? vpun.y : 0), 1, 0, 0); // Valorant: the gun goes up with the view, on screen it stays
    Matrix vm = rlGetMatrixTransform(); // view space: the slash trail lives here, so it turns with you
    magOff = magRot = (Vector3){0}, boltZ = boltR = 0;
    elbow[0] = Vector3Transform(wep == 2 ? (Vector3){0.42f, -0.45f, -0.03f} : (Vector3){0.34f, -0.46f, -0.02f}, vm), elbow[1] = Vector3Transform((Vector3){-0.16f, -0.46f, -0.16f}, vm);
    int knife = wep == 2, sniper = wep == 3, custom = (wep == 0 && S.rifleModel == 2 && customName && gkind(0) < 2) || (sniper && S.sniperModel == 1 && snName && !gkind(3));
    int silenced = QUIET && wep == 1, mi = wp_of(GID(wep), S.knife);
    int rifle = wep == 0 || wep > 2; // long guns share the rifle position
    if (custom || knife) flash = 0; // shortcut: muzzle position of a custom model is unknown, so no flash
    float dk = Clamp((t - drawT) / (knife ? 0.5f : VSTILL ? 0.24f : fmaxf(0.4f, DEPLOY * 0.85f)), 0, 1), de = 1 - (1 - dk) * (1 - dk) * (1 - dk); // deploy: comes up from below the screen
    float bx = knife ? 0.12f : custom ? 0.21f : sniper ? 0.19f : rifle ? 0.17f : 0.12f, by = knife ? -0.09f : custom ? -0.21f : sniper ? -0.18f : rifle ? -0.165f : -0.12f, bz = knife ? -0.4f : custom ? -0.56f : sniper ? -0.45f : rifle ? -0.51f : -0.47f; // low-right and held out at arm's length like CS2, so the gun takes less of the screen
    if (VSTILL && !knife && !custom) bx = rifle ? 0.135f : 0.115f, by = rifle ? -0.1f : -0.08f, bz = rifle ? -0.33f : -0.35f; // Valorant: higher and closer
    float ik = (t - inspT) / (knife || custom ? 2.2f : 3), ie = (knife || custom) && ik < 1 ? sinf(ik * PI) : 0, o[6]; // inspect: turn the gun to show its side, then back
    Vector3 mid = Vector3Scale(Vector3Add(wp_box().min, wp_box().max), 0.3f); // 0.6 scale / 2
    if (preview) rlRotatef(vmSpin, 0, 1, 0), rlRotatef(-8, 0, 0, 1), rlTranslatef(0, custom ? 0 : -mid.y, custom ? 0.08f : -mid.z); // inventory: turn on the spot about the middle of the weapon
    else {
    float ads = 1 - adsK, wb = walkPh * (VAL || FNITE ? 1 : 0.78f), top = -wp_box().max.y * 0.6f + (mi == WP_M4 || mi == WP_HUSH ? 0.027f : 0.009f); // wb: CS2 bobs once in 0.98 s at full speed. top: red dot or front post on the crosshair
    bx *= ads, by = Lerp(by, top, adsK), bz = Lerp(bz, -0.4f, adsK);
    float mb = fminf(moveFrac, 1) * (1 - 0.5f * duck) * (VAL ? 0.75f : 1) * (0.25f + 0.75f * ads), jv = airborne ? Clamp(vel.y / 7.67f, -1, 1) : 0; // CS2-style figure-8 bob; jv: +1 takeoff .. -1 falling
    rlTranslatef(bx + sway.x + sinf(wb) * 0.011f * mb - vmTilt * 0.012f * ads, by + sinf(t * 1.6f) * 0.004f + sway.y - fabsf(sinf(wb)) * 0.014f * mb - jv * 0.025f - jumpH * 0.012f - land_dip() * 0.035f - (1 - de) * 0.2f, bz + kick * (VSTILL ? kick * 0.006f : 0.02f) + vmK * 0.07f + fabsf(jv) * 0.012f);
    rlRotatef(-(1 - de) * 40, 1, 0, 0);
    if (!FNITE) rlRotatef(rc.y * (1 - RVIEW), 1, 0, 0), rlRotatef(-rc.x * (1 - RVIEW), 0, 1, 0); // the barrel points where the bullets go
    rlRotatef(-vmTilt * 6 * ads + sinf(wb) * 1.6f * mb, 0, 0, 1), rlRotatef(land_dip() * 6 + jv * 5, 1, 0, 0); // lean into strafes and steps; gun lags down on takeoff, lifts while falling, nods on landing
    rlRotatef(vmK * (wep > 2 ? 14 : rifle ? 8 : 16) + kick * (VSTILL ? 0.3f : 2) + sway.y * 120, 1, 0, 0);
    float bk = sniper ? (t - boltT + BOLT) / BOLT : 1; // bolt cycle: roll the gun over and pull the bolt
    if (sniper && reloadT) bk = (1 - (reloadT - t) / RELOAD(3) - .54f) / .46f;
    if (bk > 0 && bk < 1) { // the bolt side turned up to you
        float e = sstep(.06f, .26f, bk) * (1 - sstep(.74f, .96f, bk)), pull = sstep(.33f, .43f, bk) - sstep(.54f, .64f, bk);
        rlTranslatef(-0.075f * e, 0.075f * e - 0.01f * pull, -0.07f * e + 0.018f * pull), rlRotatef(-8 * e, 0, 1, 0), rlRotatef(5 * e + 3 * pull, 1, 0, 0), rlRotatef(15 * e, 0, 0, 1);
    }
    rlRotatef(-sway.x * 120 + kickSide * kick * (VSTILL ? 0.3f : 2), 0, 1, 0);
    rlRotatef(ie * 42, 0, 1, 0), rlRotatef(ie * 25, 0, 0, 1), rlRotatef(-ie * 10, 1, 0, 0);
    if (!custom) rlRotatef((rifle ? 4 : 3) * ads, 0, 1, 0), rlRotatef((rifle ? -5 : -3) * ads, 0, 0, 1); // cant: show the left side, like modern shooters
    float au = act_u(t);
    if (!knife && (au >= 0 || (ik < 1 && !custom))) {
        track(au >= 0 ? reload_of(wep)->gun : rifle ? INSPECT : PI_INSPECT, au >= 0 ? au : ik, o);
        if (VSTILL && rifle && au >= 0) o[3] += 20 * (sstep(.04f, .2f, au) - sstep(.58f, .78f, au)); // Valorant: muzzle to the sky while the magazine changes
        rlTranslatef(o[0], o[1], o[2]), rlRotatef(o[4], 0, 1, 0), rlRotatef(o[3], 1, 0, 0), rlRotatef(o[5], 0, 0, 1);
    }
    }
    float roll = 0, flip = 1, open = 0, toss = 0, tilt = 0; // toss: knife thrown up (m); tilt: turned to show the edge (deg)
    if (knife) {
        float s = (t - swingT) / (swingHeavy ? 0.7f : 0.35f);
        if (s >= 0 && s < 1 && !swingHeavy) { // slash: sweep across, alternating sides
            float ev = sstep(0, 0.12f, s) * (1 - sstep(0.5f, 1, s)), w = sstep(0.08f, 0.45f, s); // wind up, cut right across the view, come back
            rlTranslatef((swingSide * (0.1f - 0.2f * w) - 0.05f) * ev, 0.05f * ev, -0.08f * ev);
            rlRotatef(swingSide * (100 * w - 40) * ev, 0, 1, 0), rlRotatef(swingSide * (15 - 40 * w) * ev, 0, 0, 1);
        } else if (s >= 0 && s < 1) { // heavy: pull back, then stab forward
            float z = s < 0.3f ? 0.06f * s / 0.3f : s < 0.45f ? 0.06f - 0.2f * (s - 0.3f) / 0.15f : -0.14f * (1 - (s - 0.45f) / 0.55f);
            rlTranslatef(-0.03f * fmaxf(-z, 0) / 0.14f, 0.04f * fmaxf(-z, 0) / 0.14f, z);
            rlRotatef(-20 * fmaxf(-z, 0) / 0.14f, 1, 0, 0);
        }
        if (dk < 1) roll = S.knife == 1 ? 0 : (S.knife ? -360 : -720) * (1 - de), flip = dk, open = 1 - de; // draw: spin in / butterfly flips open from closed
        else if (ik >= 0 && ik < 1) {
            float sm = Clamp((ik - 0.25f) / 0.5f, 0, 1);
            if (S.knife == 1) { // butterfly: close, open again, then toss it up for an aerial spin and catch
                float c = Clamp((ik - 0.1f) / 0.22f, 0, 1), o = Clamp((ik - 0.34f) / 0.24f, 0, 1), ar = Clamp((ik - 0.62f) / 0.28f, 0, 1);
                flip = ik < 0.34f ? 1 - c : o, toss = 0.16f * sinf(ar * PI), roll = 720 * ar * ar * (3 - 2 * ar);
            }
            else if (S.knife == 2) { // bayonet: toss it up, one flip in the air, catch
                float a = Clamp((ik - 0.15f) / 0.55f, 0, 1);
                toss = 0.11f * sinf(a * PI), roll = 360 * a * a * (3 - 2 * a);
            } else if (S.knife == 3) { // dagger: flip into a reverse grip, hold it, flip back
                float a1 = Clamp((ik - 0.15f) / 0.2f, 0, 1), a2 = Clamp((ik - 0.7f) / 0.2f, 0, 1);
                roll = 180 * a1 * a1 * (3 - 2 * a1) - 180 * a2 * a2 * (3 - 2 * a2), toss = 0.03f * (sinf(a1 * PI) + sinf(a2 * PI));
            } else if (S.knife == 4) { // kukri: slow turn to run the light along the edge, then a short twist back
                tilt = 70 * sm * (1 - Clamp((ik - 0.8f) / 0.2f, 0, 1)), roll = 30 * sinf(Clamp((ik - 0.2f) / 0.6f, 0, 1) * PI);
            }
            else { // karambit: two spins round the index finger, a catch, then one back the other way
                float a1 = Clamp((ik - 0.12f) / 0.4f, 0, 1), a2 = Clamp((ik - 0.6f) / 0.25f, 0, 1);
                roll = 720 * a1 * a1 * (3 - 2 * a1) - 360 * a2 * a2 * (3 - 2 * a2);
            }
            open = sinf(Clamp((ik - 0.15f) / 0.7f, 0, 1) * PI); // fingers loosen to let it turn
        }
    }
    rlScalef(0.6f, 0.6f, 0.6f);
    if (custom) {
        Model *cm = sniper ? &customSn : &customGun;
        float *ce = sniper ? snEm : customEm;
        // shortcut: the rifle and sniper custom models share the scale / position / rotation sliders; give each its own if both get used
        Matrix tf = MatrixMultiply(cm->transform, MatrixMultiply(MatrixMultiply(MatrixScale(S.cScale, S.cScale, S.cScale), MatrixRotateY(S.cRot * DEG2RAD)), MatrixTranslate(S.cX, S.cY, S.cZ)));
        for (int pass = 0; pass < 2; pass++) // opaque first, see-through parts (glass) after
            for (int i = 0; i < cm->meshCount; i++) {
                int m = cm->meshMaterial[i];
                if ((cm->materials[m].maps[MATERIAL_MAP_ALBEDO].color.a < 255) != pass) continue;
                set_em(m < 64 ? ce[m] : 0);
                DrawMesh(cm->meshes[i], cm->materials[m], tf);
            }
    } else if (knife) {
        rlPushMatrix(), rlTranslatef(0, toss, 0), rlRotatef(tilt, 0, 1, 0);
        draw_knife(flip, roll, open);
        static const Vector2 TIP[5] = {{0.07f, 0.184f}, {-0.002f, -0.137f}, {-0.003f, -0.205f}, {0, -0.208f}, {-0.061f, -0.246f}}; // y, z in the model
        Matrix km = rlGetMatrixTransform();
        Vector3 tip = {0, TIP[S.knife].x, TIP[S.knife].y}, half = {0, tip.y * 0.3f, S.knife ? tip.z * 0.35f : 0.12f};
        if (!preview && !swingHeavy && t - swingT < 0.35f) slash_trail(vm, Vector3Transform(half, km), Vector3Transform(tip, km), t);
        rlPopMatrix();
    } else guns_and_hands(mi, t);
    if (VAL && !FNITE && S.charm && !knife && !custom && !preview) draw_charm(mi, at, t);
    if (flash) { // muzzle flash: a star across the bore, two crossed tongues along it and a soft glow, turned and sized differently each shot
        float k = kick * kick, r = (silenced || mi == WP_HUSH || mi == WP_WASP ? 0.05f : sniper || wep == 4 ? 0.26f : rifle ? 0.17f : 0.12f) * k * (0.85f + 0.3f * fabsf(kickSide)), an = kickSide * PI, ln = r * 1.7f;
        float muzzle = wpBox[mi][silenced || mi == WP_ANVIL ? 2 : 0].min.z - 0.01f;
        Vector3 m = {0, 0.03f, muzzle};
        Color hot = {255, 200, 120, 200}, or = {255, 140, 50, 255};
        sprites(1, 1);
        if (VSTILL) { // Valorant: a short flame out of the barrel, no star
            float f = (silenced || mi == WP_HUSH || mi == WP_WASP ? 0.35f : 1) * (0.8f + 0.2f * fabsf(kickSide));
            for (int i = 0; i < 4; i++) { float a2 = an + i * PI / 4; sprite(glowT, (Vector3){0, 0.03f, muzzle - 0.05f * f}, (Vector3){0.028f * f * cosf(a2), 0.028f * f * sinf(a2), 0}, (Vector3){0.02f * f * sinf(a2 * 3), 0.02f * f * cosf(a2 * 2), 0.075f * f}, i % 2 ? hot : or); }
            sprite(glowT, m, (Vector3){0.022f * f, 0, 0}, (Vector3){0, 0.022f * f, 0}, Fade(WHITE, 0.7f)), r = 0;
        }
        sprite(glowT, m, (Vector3){r * 2.4f, 0, 0}, (Vector3){0, r * 2.4f, 0}, Fade(or, 0.22f));
        sprite(starT, m, (Vector3){r * cosf(an), r * sinf(an), 0}, (Vector3){-r * sinf(an), r * cosf(an), 0}, hot);
        for (int i = 0; i < 2; i++) sprite(glowT, (Vector3){0, 0.03f, muzzle - ln * 0.7f}, i ? (Vector3){r * 0.22f, 0, 0} : (Vector3){0, r * 0.22f, 0}, (Vector3){0, 0, ln}, Fade(hot, 0.45f));
        sprite(glowT, m, (Vector3){r * 0.3f, 0, 0}, (Vector3){0, r * 0.3f, 0}, Fade(WHITE, 0.6f));
        sprites(0, 1);
    }
    if (!custom && (mi == WP_M4 || mi == WP_HUSH)) { // red dot sight, drawn last for blending
        set_em(1);
        ring3d((Vector3){0, 0.094f, 0.02f}, 0.0052f, 0.0062f, (Color){255, 50, 70, 255}), ball((Vector3){0, 0.094f, 0.02f}, 0.0013f, (Color){255, 50, 70, 255});
        set_em(0.4f), box((Vector3){0, 0.093f, 0.03f}, (Vector3){0.033f, 0.034f, 0.001f}, (Color){120, 200, 255, 26}), set_em(0);
    }
    magOff = magRot = (Vector3){0}, boltZ = boltR = 0; // bodies draw the same guns
    rlPopMatrix();
}

// ---------- UI ----------
static float U; // UI scale (1080p = 1)
static Font F;
static Sound sThump, sTink, sTick, sHover, gunS[3][4], hitS[3], sWhoosh, sWhoosh2, sStab, sShing, sKnHit, sSnipe, sBolt, sRl[2][3], rShot[3], rStep; // knife, gun, reload sounds: CC0 recordings; r* = opponent copies
static void ui(Sound s) { if (S.uiSounds) PlaySound(s); }
// Custom sounds: first of these files found next to the exe. 4 aliases so fast shots overlap instead of cutting off.
static const char *SHOT_FILES[] = {"shoot.wav", "shoot.ogg", "shoot.mp3", "shoot.flac"}, *KILL_FILES[] = {"kill.wav", "kill.ogg", "kill.mp3", "kill.flac"};
static Sound shotC[4], killC[4];
static FilePathList songs;
static const char *shotName, *killName;
static const char *load_user_sound(const char **files, Sound *out) {
    for (int i = 0; i < 4; i++) {
        if (!FileExists(files[i])) continue;
        Sound b = LoadSound(files[i]);
        if (!IsSoundValid(b)) continue;
        out[0] = b;
        for (int k = 1; k < 4; k++) out[k] = LoadSoundAlias(b);
        return files[i];
    }
    return NULL;
}
static void load_custom_sounds(void) {
    if (!shotName && S.gunSound == 4) shotName = load_user_sound(SHOT_FILES, shotC);
    if (!killName && S.hitSound == 4) killName = load_user_sound(KILL_FILES, killC);
}
static void play_gun(int i) {
    int quiet = QUIET, k = gkind(wep), big = wep == 1 && k; // the Anvil: the sniper's crack, shorter
    if ((wep > 2 || big) && S.gunSound == 0) SetSoundPitch(sSnipe, (big ? 1.45f : wep == 4 ? 1.3f : k ? 1.15f : 0.98f) + frand() * 0.04f), PlaySound(sSnipe);
    else if (S.gunSound < 3) { // pistol out: pistol crack. Slight pitch spread so a spray isn't one sample looping
        Sound s = gunS[S.gunSound ? S.gunSound : quiet ? 2 : wep == 1][i % 4];
        SetSoundPitch(s, (quiet && !wep ? k == 3 ? 1.02f : 0.84f : k == 2 ? 0.86f : 0.96f) + frand() * 0.08f), PlaySound(s);
    }
    else if (S.gunSound == 4 && shotName) PlaySound(shotC[i % 4]);
    if (S.gunSound < 2 && !(quiet && wep)) SetSoundVolume(sThump, quiet ? 0.35f : wep > 2 ? 1 : wep == 1 ? 0.55f : 0.8f), SetSoundPitch(sThump, (wep == 1 ? 1.25f : wep > 2 ? 0.8f : 1) * (0.95f + frand() * 0.1f)), PlaySound(sThump); // low end under every shot (not the silenced, muted or custom sound)
}
static float killFxT = -9;
static int killN, killHead;
static Sound sKill, sDink, sBoom, sPop;
static void head_fx(Vector3 at) { // CS2 headshot: dink plus a spray of sparks off the helmet
    PlaySound(sDink);
    if (S.quality >= 2) burst(at, (Color){255, 230, 150, 255}, 10, 6);
}
static void kill_fx(int head, float now) { // Valorant-style kill banner; kills within 4 s chain up to 5
    killN = now - killFxT < 4 ? (killN < 5 ? killN + 1 : 5) : 1, killFxT = now, killHead = head;
    SetSoundPitch(sKill, VAL ? 0.9f + 0.12f * killN : 1), PlaySound(sKill);
}
static void play_hit(int i) {
    Sound s = S.hitSound < 3 ? hitS[S.hitSound] : S.hitSound == 4 && killName ? killC[i % 4] : (Sound){0};
    if (!s.frameCount) return;
    SetSoundPitch(s, 1 + fminf(streak, 12) * 0.025f); // rises with the streak
    PlaySound(s);
}
#define HSET 170 // hover slots: settings tabs and rows
#define HTABS 200 // home: tabs, cards
#define HCARDS 204
#define HMAP (HCARDS + NM) // map chips
#define NHOV (HMAP + NMAPS)
static float hov[NHOV];
static int wasOver[NHOV], dragId = -1, typeId = -1, bindWait = -1;
static const Color TG_COLORS[6] = {{0, 212, 255, 255}, {255, 70, 80, 255}, {255, 220, 40, 255}, {40, 255, 130, 255}, {255, 80, 220, 255}, {235, 240, 248, 255}};
static const char *TG_NAMES[6] = {"Cyan", "Red", "Yellow", "Green", "Pink", "White"};
static char tbuf[16];
static const Color CH_COLORS[6] = {{0, 255, 140, 255}, {0, 230, 255, 255}, {255, 240, 0, 255}, {255, 70, 220, 255}, {255, 70, 70, 255}, {255, 255, 255, 255}};
static const char *CH_NAMES[7] = {"Green", "Cyan", "Yellow", "Pink", "Red", "White", "Custom"};
static Color ch_col(void) { return S.chColor < 6 ? CH_COLORS[S.chColor] : (Color){(unsigned char)S.chCol[0], (unsigned char)S.chCol[1], (unsigned char)S.chCol[2], 255}; }
static void ch_set(int r, int g, int b) { // one of the presets if it is exactly that
    S.chColor = 0;
    while (S.chColor < 6 && (CH_COLORS[S.chColor].r != r || CH_COLORS[S.chColor].g != g || CH_COLORS[S.chColor].b != b)) S.chColor++;
    if (S.chColor == 6) S.chCol[0] = r, S.chCol[1] = g, S.chCol[2] = b;
}
static const int RES[][2] = {{1024, 768}, {1280, 720}, {1280, 960}, {1280, 1024}, {1440, 1080}, {1600, 900}, {1680, 1050},
                             {1920, 1080}, {1920, 1440}, {2560, 1080}, {2560, 1440}, {3440, 1440}, {3840, 2160}};
#define NRES (int)(sizeof(RES) / sizeof(RES[0]))
static const int FPS_OPTS[8] = {0, 60, 75, 120, 144, 165, 240, 360};

static void txt(const char *s, float x, float y, float size, Color c) { DrawTextEx(F, s, (Vector2){x, y}, size * U, 1, c); }
static float tw(const char *s, float size) { return MeasureTextEx(F, s, size * U, 1).x; }
static void ctxt(const char *s, float cx, float y, float size, Color c) { txt(s, cx - tw(s, size) / 2, y, size, c); }
static int clicked(Rectangle r) { return LPRESS && CheckCollisionPointRec(GetMousePosition(), r); }

// Apple-style kit: radii in pixels, dark "material" panels, pill buttons, iOS switches, segmented controls.
static void quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col) { DrawTriangle(a, d, c, col), DrawTriangle(a, c, b, col); } // clockwise from top left
#define CUT(r, rad) (rad >= 12 * U && r.height >= 40 * U ? fminf(rad, 14 * U) : 0) // Valorant style: square corners, big plates lose their lower right one
static void rrect(Rectangle r, float rad, Color c) {
    float k = CUT(r, rad), x = r.x + r.width, y = r.y + r.height;
    if (VHUD) { DrawRectangleRec((Rectangle){r.x, r.y, r.width, r.height - k}, c); if (k) quad((Vector2){r.x, y - k}, (Vector2){x, y - k}, (Vector2){x - k, y}, (Vector2){r.x, y}, c); return; }
    DrawRectangleRounded(r, fminf(1, 2 * rad / fminf(r.width, r.height)), 16, c);
}
static void rline(Rectangle r, float rad, float th, Color c) {
    float k = CUT(r, rad), x = r.x + r.width, y = r.y + r.height;
    if (VHUD) { Vector2 p[6] = {{r.x, r.y}, {x, r.y}, {x, y - k}, {x - k, y}, {r.x, y}, {r.x, r.y}}; for (int i = 0; i < 5; i++) DrawLineEx(p[i], p[i + 1], th, c); return; }
    DrawRectangleRoundedLinesEx(r, fminf(1, 2 * rad / fminf(r.width, r.height)), 16, th, c);
}
#define C_GLASS (VHUD ? (Color){17, 29, 41, 255} : (Color){28, 28, 32, 255})
#define C_MAIN (VHUD ? (Color){255, 70, 85, 255} : C_ACCENT) // the button that starts something
static void panel(Rectangle r, float alpha) {
    rrect(r, 18 * U, Fade(C_GLASS, alpha));
    rline(r, 18 * U, 1, Fade(WHITE, 0.08f));
}

static int hover_track(int id, Rectangle r) { // returns hover, plays a soft tick on enter
    int over = CheckCollisionPointRec(GetMousePosition(), r);
    if (over && !wasOver[id]) ui(sHover);
    wasOver[id] = over;
    hov[id] = Lerp(hov[id], (float)over, Clamp(GetFrameTime() * 14, 0, 1));
    return over;
}

static int button(int id, const char *label, float x, float y, float w, int primary) {
    Rectangle r = {x, y, w, 58 * U};
    int over = hover_track(id, r);
    float h = hov[id], s = over && IsMouseButtonDown(MOUSE_BUTTON_LEFT) ? 0.97f : 1; // press-in
    Rectangle rr = {r.x + r.width * (1 - s) / 2, r.y + r.height * (1 - s) / 2, r.width * s, r.height * s};
    rrect(rr, rr.height / 2, primary ? ColorBrightness(C_MAIN, 0.15f * h) : Fade(WHITE, 0.1f + 0.07f * h));
    ctxt(label, rr.x + rr.width / 2, rr.y + 13 * U, 30, WHITE);
    if (over && LPRESS) { ui(sTick); return 1; }
    return 0;
}

static void group(float x, float y, float w, int n, float rh) { // iOS grouped list background with separators
    rrect((Rectangle){x, y, w, n * rh}, 14 * U, Fade(C_GLASS, 0.88f));
    for (int i = 1; i < n; i++) DrawRectangle((int)(x + 20 * U), (int)(y + i * rh), (int)(w - 20 * U), 1, Fade(WHITE, 0.07f));
}

static void row_base(Rectangle row, const char *label, const char *hint) {
    if (CheckCollisionPointRec(GetMousePosition(), row)) rrect((Rectangle){row.x + 4 * U, row.y + 4 * U, row.width - 8 * U, row.height - 8 * U}, 10 * U, Fade(WHITE, 0.035f));
    if (label) txt(label, row.x + 20 * U, row.y + (hint ? 9 : 19) * U, 26, C_TEXT);
    if (hint) txt(hint, row.x + 20 * U, row.y + 37 * U, 18, C_MUTED);
}

// Drag, scroll or click the number to type a value.
static void slider(int id, Rectangle row, const char *label, const char *hint, float *v, float mn, float mx, float step, const char *fmt) {
    row_base(row, label, hint);
    Vector2 m = GetMousePosition();
    Rectangle vb = {row.x + row.width - 112 * U, row.y + 13 * U, 92 * U, row.height - 26 * U};
    Rectangle tr = {row.x + row.width * 0.45f, row.y + row.height / 2 - 2 * U, vb.x - 28 * U - row.x - row.width * 0.45f, 4 * U};
    if (clicked((Rectangle){tr.x - 12 * U, row.y, tr.width + 24 * U, row.height})) dragId = id, typeId = -1;
    if (dragId == id) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) *v = mn + roundf(Clamp((m.x - tr.x) / tr.width, 0, 1) * (mx - mn) / step) * step;
        else dragId = -1;
    }
    if (CheckCollisionPointRec(m, row) && typeId != id) *v = Clamp(*v + GetMouseWheelMove() * step, mn, mx);
    if (clicked(vb)) typeId = id, tbuf[0] = 0, ui(sTick);
    else if (typeId == id) {
        int c, len = (int)strlen(tbuf);
        while ((c = GetCharPressed()))
            if (len < 10 && ((c >= '0' && c <= '9') || c == '.' || c == '-')) tbuf[len++] = (char)c, tbuf[len] = 0;
        if (IsKeyPressed(KEY_BACKSPACE) && len) tbuf[len - 1] = 0;
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || LPRESS) {
            float f;
            if (sscanf(tbuf, "%f", &f) == 1) *v = Clamp(f, mn, mx);
            typeId = -1;
        }
    }
    float t = Clamp((*v - mn) / (mx - mn), 0, 1);
    Vector2 k = {tr.x + tr.width * t, tr.y + tr.height / 2};
    rrect(tr, 2 * U, Fade(WHITE, 0.16f));
    rrect((Rectangle){tr.x, tr.y, fmaxf(tr.height, tr.width * t), tr.height}, 2 * U, C_ACCENT);
    DrawCircleV((Vector2){k.x, k.y + 2 * U}, 13 * U, Fade(BLACK, 0.3f)); // knob shadow
    DrawCircleV(k, (dragId == id ? 13 : 11.5f) * U, WHITE);
    rrect(vb, 9 * U, Fade(WHITE, typeId == id ? 0.14f : 0.07f));
    if (typeId == id) rline(vb, 9 * U, 2, C_ACCENT);
    const char *s = typeId == id ? TextFormat("%s%s", tbuf, ((int)(GetTime() * 2) % 2) ? "|" : " ") : TextFormat(fmt, *v);
    ctxt(s, vb.x + vb.width / 2, vb.y + (vb.height - 24 * U) / 2, 24, typeId == id ? C_ACCENT : C_TEXT);
}

// Popup-style value: click the right half for next, the left arrow for previous.
static int cycler(int id, Rectangle row, const char *label, const char *hint, const char *val, int *idx, int n) {
    row_base(row, label, hint);
    Rectangle vb = {row.x + row.width - 280 * U, row.y + 13 * U, 260 * U, row.height - 26 * U};
    Rectangle l = {vb.x, vb.y, 50 * U, vb.height};
    int over = hover_track(id, vb), changed = 0;
    if (clicked(l)) *idx = (*idx - 1 + n) % n, changed = 1;
    else if (clicked(vb)) *idx = (*idx + 1) % n, changed = 1;
    if (changed) ui(sTick);
    rrect(vb, 9 * U, Fade(WHITE, 0.07f + 0.05f * hov[id]));
    txt("<", vb.x + 16 * U, vb.y + 7 * U, 24, over ? C_ACCENT : C_MUTED);
    txt(">", vb.x + vb.width - 28 * U, vb.y + 7 * U, 24, over ? C_ACCENT : C_MUTED);
    ctxt(val, vb.x + vb.width / 2, vb.y + 7 * U, 24, C_TEXT);
    return changed;
}

static float segX[NHOV], segW[NHOV], knob[NHOV];
static int seg(int id, Rectangle row, const char *label, const char *hint, const char **opts, int *idx, int n) {
    row_base(row, label, hint);
    float w[NMAPS], tot = 0;
    for (int i = 0; i < n; i++) tot += w[i] = tw(opts[i], 20) + 32 * U;
    Rectangle c = {row.x + row.width - 20 * U - tot - 6 * U, row.y + row.height / 2 - 19 * U, tot + 6 * U, 38 * U};
    rrect(c, 10 * U, Fade(WHITE, 0.08f));
    int changed = 0;
    float x = c.x + 3 * U, a = Clamp(GetFrameTime() * 16, 0, 1);
    for (int i = 0; i < n; i++, x += w[i - 1]) {
        if (clicked((Rectangle){x, c.y, w[i], c.height}) && *idx != i) *idx = i, changed = 1, ui(sTick);
        if (i == *idx) {
            if (segW[id] == 0) segX[id] = x - c.x, segW[id] = w[i]; // first frame: no slide
            segX[id] = Lerp(segX[id], x - c.x, a), segW[id] = Lerp(segW[id], w[i], a);
        }
    }
    rrect((Rectangle){c.x + segX[id], c.y + 3 * U, segW[id], c.height - 6 * U}, 8 * U, Fade(WHITE, 0.24f)); // sliding thumb
    x = c.x + 3 * U;
    for (int i = 0; i < n; i++) ctxt(opts[i], x + w[i] / 2, c.y + 8 * U, 20, i == *idx ? WHITE : Fade(C_TEXT, 0.7f)), x += w[i];
    return changed;
}

static int toggle(int id, Rectangle row, const char *label, const char *hint, int *v) { // iOS switch; the whole row toggles
    row_base(row, label, hint);
    int changed = clicked(row);
    if (changed) *v = !*v, ui(sTick);
    knob[id] = Lerp(knob[id], (float)!!*v, Clamp(GetFrameTime() * 14, 0, 1));
    Rectangle sw = {row.x + row.width - 20 * U - 58 * U, row.y + row.height / 2 - 17 * U, 58 * U, 34 * U};
    rrect(sw, sw.height / 2, ColorLerp(Fade(WHITE, 0.18f), (Color){48, 209, 88, 255}, knob[id]));
    Vector2 k = {sw.x + 17 * U + knob[id] * 24 * U, sw.y + 17 * U};
    if (VHUD) DrawRectangleRec((Rectangle){k.x - 13 * U, k.y - 13 * U, 26 * U, 26 * U}, WHITE);
    else DrawCircleV((Vector2){k.x, k.y + 1.5f * U}, 14 * U, Fade(BLACK, 0.25f)), DrawCircleV(k, 14 * U, WHITE);
    return changed;
}

static void crosshair(float cx, float cy, float k, float open) { // open: extra gap in pixels
    Color c = ch_col();
    float t = roundf(S.chThick) * k, l = roundf(S.chLen) * k, g = roundf(S.chGap) * k + roundf(open);
    cx = floorf(cx), cy = floorf(cy);
    Rectangle r[5];
    int n = 0;
    if (l > 0) {
        r[n++] = (Rectangle){cx - g - l, cy - t / 2, l, t}, r[n++] = (Rectangle){cx + g, cy - t / 2, l, t};
        r[n++] = (Rectangle){cx - t / 2, cy - g - l, t, l}, r[n++] = (Rectangle){cx - t / 2, cy + g, t, l};
    }
    if (S.chDot) r[n++] = (Rectangle){cx - t / 2, cy - t / 2, t, t};
    if (S.chOutline)
        for (int i = 0; i < n; i++) DrawRectangleRec((Rectangle){r[i].x - k, r[i].y - k, r[i].width + 2 * k, r[i].height + 2 * k}, Fade(BLACK, 0.85f));
    for (int i = 0; i < n; i++) DrawRectangleRec(r[i], c);
}

static int cs_code(const char *s, unsigned char *b) { // CS2 crosshair share code to bytes: base 57, last character first. Returns their number, 0 if it isn't one. "CSGO-" codes hold 18, today's "CS" codes 32
    static const char *D57 = "ABCDEFGHJKLMNOPQRSTUVWXYZabcdefhijkmnopqrstuvwxyz23456789", *p;
    int old = !strncmp(s, "CSGO-", 5), n = old ? 18 : 32, len = 0, sum = 0, d[44];
    for (s += old ? 5 : 2; *s && len < 44; s++) if (*s != '-') { if (!(p = strchr(D57, *s))) break; d[len++] = (int)(p - D57); }
    if (len != (old ? 25 : 44)) return 0;
    memset(b, 0, n);
    while (len--) for (int i = n - 1, c = d[len]; i >= 0; i--) c += b[i] * 57, b[i] = c & 255, c >>= 8;
    for (int i = 1; i < n; i++) sum += b[i];
    return b[0] == (sum & 255) ? n : 0;
}
static int ch_import(const char *s, int h) { // a crosshair copied out of CS2 or Valorant, as near as ours gets: whole pixels, nearest color. h: screen height. 0: not a code
    unsigned char b[32];
    int n, r = 255, g = 255, bl = 255, dot = 0, out = 1;
    float len = 6, gap = 3, th = 2; // Valorant's defaults: a code leaves out what was not changed
    while (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t') s++;
    if (!strncmp(s, "CS", 2)) {
        if (!(n = cs_code(s, b))) return 0;
        const unsigned char *c = b + 5;
        if (n == 32) { // since September 2026
            float k = h / fmaxf(b[2] | b[3] << 8, 240);
            dot = b[4] & 64, out = b[13] >> 6, th = (b[13] & 63) * k, gap = (short)(b[14] | b[15] << 8) * k, len = b[16] * k;
        } else if (b[1] == 1) { // CS:GO and CS2 until then: sizes in 480ths of the screen
            static const unsigned char PC[5][3] = {{255, 0, 0}, {0, 255, 0}, {255, 255, 0}, {0, 0, 255}, {0, 255, 255}};
            c = (b[10] & 7) < 5 ? PC[b[10] & 7] : b + 4;
            dot = b[13] & 16, out = b[10] & 8, th = b[12] / 10.0f * h / 480, gap = 4 + (signed char)b[2] / 10.0f, len = b[14] / 10.0f * h / 480;
        } else {
            float k = h / fmaxf(b[14] | b[15] << 8, 240);
            c = b + 3, dot = b[2] & 64, out = b[1] == 3 ? b[2] & 32 : b[13] & 48, th = (b[12] >> 7 | (b[13] & 15) << 1) * k, gap = b[7] * k, len = b[8] * k;
        }
        r = c[0], g = c[1], bl = c[2];
    } else if (*s == '0' && (s = strstr(s, ";P;"))) { // Valorant: key;value pairs, P = the normal crosshair, then A (aiming) and S (sniper)
        static const int VC[8] = {0xFFFFFF, 0x00FF00, 0x7FFF00, 0xDFFF00, 0xFFFF00, 0x00FFFF, 0xFF00FF, 0xFF0000};
        char k[8], v[16];
        int rgb = 0xFFFFFF, cust = -1, used;
        float z = 2;
        for (s += 3; sscanf(s, "%7[^;];%15[^;]%n", k, v, &used) == 2 && strcmp(k, "A") && strcmp(k, "S"); s += used + (s[used] == ';')) {
            float f = (float)atof(v);
            unsigned hex = 0;
            if (!strcmp(k, "c")) rgb = f >= 0 && f < 8 ? VC[(int)f] : -1;
            else if (!strcmp(k, "u") && sscanf(v, "%8x", &hex) == 1) cust = (int)(strlen(v) > 6 ? hex >> 8 : hex);
            else if (!strcmp(k, "h")) out = f != 0;
            else if (!strcmp(k, "d")) dot = f != 0;
            else if (!strcmp(k, "z")) z = f;
            else if (!strcmp(k, "0t")) th = f;
            else if (!strcmp(k, "0l")) len = f;
            else if (!strcmp(k, "0o")) gap = f;
            else if (!strcmp(k, "0b") && f == 0) len = -1;
        }
        if (len < 0) th = z; // inner lines off: a dot
        if (rgb < 0) rgb = cust < 0 ? 0xFFFFFF : cust;
        r = rgb >> 16 & 255, g = rgb >> 8 & 255, bl = rgb & 255;
    } else return 0;
    ch_set(r, g, bl);
    S.chLen = Clamp(roundf(len), 0, 20), S.chGap = Clamp(roundf(gap), 0, 20), S.chThick = Clamp(roundf(th), 1, 8), S.chDot = !!dot, S.chOutline = !!out;
    return 1;
}

static const char *ch_code(void) { // AM1-color-length-gap-thickness-dot-outline; the color is a preset's number or RRGGBB
    static char s[48];
    Color c = ch_col();
    snprintf(s, sizeof s, S.chColor < 6 ? "AM1-%X-%.0f-%.0f-%.0f-%d-%d" : "AM1-%06X-%.0f-%.0f-%.0f-%d-%d", S.chColor < 6 ? S.chColor : c.r << 16 | c.g << 8 | c.b, S.chLen, S.chGap, S.chThick, S.chDot, S.chOutline);
    return s;
}
static int ch_paste(const char *s, int h) { // any of the three kinds of code
    int d, o;
    unsigned v;
    float l, g, t;
    char c[7];
    if (!s) return 0;
    if (sscanf(s, " AM1-%6[0-9A-Fa-f]-%f-%f-%f-%d-%d", c, &l, &g, &t, &d, &o) != 6 || sscanf(c, "%x", &v) != 1) return ch_import(s, h);
    if (strlen(c) == 6) ch_set(v >> 16, v >> 8 & 255, v & 255); else S.chColor = v % 6;
    S.chLen = Clamp(l, 0, 20), S.chGap = Clamp(g, 0, 20), S.chThick = Clamp(t, 1, 8), S.chDot = !!d, S.chOutline = !!o; // untrusted text: clamp every field
    return 1;
}

// fullscreen: 0 windowed, 1 exclusive fullscreen (switches the monitor mode), 2 borderless (game renders at S.w x S.h, stretched to the monitor)
static void apply_window(void) {
    if (IsWindowFullscreen()) ToggleFullscreen();
    if (IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) ToggleBorderlessWindowed();
    if (S.fullscreen == 2) { ToggleBorderlessWindowed(), ClearWindowState(FLAG_WINDOW_TOPMOST); return; } // raylib makes borderless always-on-top: Alt-Tab to another game would leave this window over it
    int m = GetCurrentMonitor(), mw = GetMonitorWidth(m), mh = GetMonitorHeight(m);
    int w = S.fullscreen ? S.w : S.w < mw ? S.w : mw - 80, h = S.fullscreen ? S.h : S.h < mh - 80 ? S.h : mh - 120; // a window as big as the monitor hides its title bar and the taskbar cuts the UI: shrink it to fit
    SetWindowSize(w, h);
    if (S.fullscreen) ToggleFullscreen();
    else SetWindowPosition((mw - w) / 2, (mh - h) / 2);
}

static float cs_fov(void) { // CS2: 90 deg across a 4:3 frame, so wider screens see more (106.26 at 16:9). Uses the render aspect (4:3 stretched gives 90)
    float a = S.fullscreen == 2 && S.w && S.h ? (float)S.w / S.h : (float)GetScreenWidth() / GetScreenHeight();
    return 2 * atanf(0.75f * a) * RAD2DEG;
}
static void set_style(int st) { // look, HUD, movement and gunplay follow S.style; this also takes over that game's sensitivity unit and FOV
    if (!netOn && (S.siteMap < VMAPS ? st : map_slot(st, S.siteMap) < 0)) S.siteMap = MAP_ORDER[st][0]; // that game's maps
    S.style = st, val_rifle();
    if (S.sensCs < 2) S.sensCs = !st, S.recoilXh = !st, S.fov = st ? 103 : cs_fov(); // a Fortnite sensitivity and view stay
    if (!S.env || S.env == (st ? 6 : 4)) S.env = st ? 4 : 6; // each style's own arena and gun finish, unless you picked another
    if (S.gunSkin == (st ? 0 : 4)) S.gunSkin = st ? 4 : 0;
    for (int i = 0; i < 5; i++) ammo[i] = mag(i);
    parmor = fminf(parmor, ARMOR0), scope = 0;
    save_settings();
}
static void apply_vsync(void) { if (S.vsync) SetWindowState(FLAG_VSYNC_HINT); else ClearWindowState(FLAG_VSYNC_HINT); }
static int prevW, prevH, prevFs, prevMap, prevSite;
static void open_settings(int from) { settingsReturn = from, prevW = S.w, prevH = S.h, prevFs = S.fullscreen, prevMap = S.customMap, prevSite = S.siteMap, typeId = dragId = bindWait = -1, go(SETTINGS); }
static void fix_prim(void) { // the primary may have changed (AK <-> AWP) under the gun in your hands
    int p = PRIM < 0 ? 1 : PRIM;
    if ((wep == 0 || wep == 3) && wep != p) wep = p, drawT = (float)GetTime();
    if ((lastWep == 0 || lastWep == 3) && lastWep != p) lastWep = p;
}
static void close_settings(void) {
    save_settings(), fix_prim(), typeId = dragId = -1;
    if (S.w != prevW || S.h != prevH || S.fullscreen != prevFs) apply_window(); // shortcut: CS2 FOV is set when switching to CS2, not re-fit after a resolution change; the FOV hint shows the right value
    if (BOTS && settingsReturn == PAUSE && (S.customMap != prevMap || S.siteMap != prevSite)) site_reset(); // map swapped mid-round: respawn on the new one
    go(settingsReturn);
}

static int invCat = -1, invHover = -1, invReturn = MENU; // invCat -1: loadout overview, else the item picker for that slot
static void piece_icon(int t, float x, float y, float k, float a);
static void set_icon(int i, Vector2 c, float r) { // the tab's sign, drawn in white, r = half its size
#define V(X, Y) ((Vector2){c.x + (X) * r, c.y + (Y) * r})
#define BAR(X, Y, W_, H_) DrawRectangleRec((Rectangle){c.x + (X) * r, c.y + (Y) * r, (W_) * r, (H_) * r}, WHITE)
#define LN(A, B) DrawLineEx(A, B, 0.2f * r, WHITE)
    if (i == T_AIM) DrawRing(c, r * 0.55f, r * 0.78f, 0, 360, 32, WHITE), DrawCircleV(c, r * 0.2f, WHITE), LN(V(0, -1), V(0, -0.6f)), LN(V(0, 1), V(0, 0.6f)), LN(V(-1, 0), V(-0.6f, 0)), LN(V(1, 0), V(0.6f, 0));
    else if (i == T_FN) piece_icon(2, c.x, c.y, r * 0.95f, 1);
    else if (i == T_GUNS) for (int k = -1; k < 2; k++) BAR(k * 0.6f - 0.2f, -0.35f, 0.4f, 1.15f), DrawCircleV(V(k * 0.6f, -0.4f), r * 0.2f, WHITE), DrawTriangle(V(k * 0.6f - 0.2f, -0.45f), V(k * 0.6f + 0.2f, -0.45f), V(k * 0.6f, -0.95f), WHITE); // rounds
    else if (i == T_XH) BAR(-0.95f, -0.12f, 0.65f, 0.24f), BAR(0.3f, -0.12f, 0.65f, 0.24f), BAR(-0.12f, -0.95f, 0.24f, 0.65f), BAR(-0.12f, 0.3f, 0.24f, 0.65f);
    else if (i == T_KEYS) { rline((Rectangle){c.x - r, c.y - 0.65f * r, 2 * r, 1.3f * r}, 0.25f * r, 0.18f * r, WHITE); for (int k = 0; k < 6; k++) BAR(-0.65f + k % 3 * 0.5f, -0.35f + k / 3 * 0.35f, 0.25f, 0.2f); BAR(-0.4f, 0.33f, 0.8f, 0.14f); }
    else if (i == T_DISP) rline((Rectangle){c.x - r, c.y - 0.8f * r, 2 * r, 1.25f * r}, 0.2f * r, 0.18f * r, WHITE), BAR(-0.12f, 0.45f, 0.24f, 0.35f), BAR(-0.5f, 0.75f, 1, 0.18f);
    else if (i == T_GFX) { rline((Rectangle){c.x - r, c.y - 0.75f * r, 2 * r, 1.5f * r}, 0.2f * r, 0.18f * r, WHITE), DrawCircleV(V(-0.45f, -0.25f), 0.2f * r, WHITE), DrawTriangle(V(0.3f, -0.3f), V(-0.4f, 0.6f), V(0.85f, 0.6f), WHITE); }
    else if (i == T_AUDIO) BAR(-0.9f, -0.3f, 0.4f, 0.6f), DrawTriangle(V(0, -0.8f), V(-0.7f, 0), V(0, 0.8f), WHITE), DrawRing(V(0.1f, 0), 0.4f * r, 0.58f * r, -50, 50, 16, WHITE), DrawRing(V(0.1f, 0), 0.75f * r, 0.93f * r, -50, 50, 16, WHITE);
    else DrawRing(V(0, 0.1f), 0.68f * r, 0.88f * r, 0, 360, 32, WHITE), BAR(-0.2f, -1, 0.4f, 0.2f), LN(V(0, 0.1f), V(0.3f, -0.3f)); // stopwatch
#undef V
#undef BAR
#undef LN
}
static void sens_row(Rectangle row, int g) { // the sensitivity as game g counts it. Stored as Valorant's; written back only on a change, so it never drifts
    static const char *L[3] = {"Valorant sensitivity", "CS2 sensitivity", "Fortnite sensitivity"}, *H[3] = {"Same number as in Valorant", "Same number as in CS2", "Percent, as in Fortnite's mouse settings (X and Y the same)"}, *F[3] = {"%.3f", "%.2f", "%.1f %%"};
    static const float MN[3] = {0.05f, 0.15f, 0.5f}, MX[3] = {3, 9.5f, 38}, ST[3] = {0.01f, 0.01f, 0.1f};
    float v = S.sens * SENS_K[g];
    slider(0, row, L[g], H[g], &v, MN[g], MX[g], ST[g], F[g]);
    if (v != S.sens * SENS_K[g]) S.sens = v / SENS_K[g];
}
static void bind_catch(void) { // a key box waits: the next key, mouse button 2-5 or wheel step is it. DELETE clears, ESC cancels
    if (bindWait < 0) return;
    int k = GetKeyPressed(), mb[4] = {MOUSE_BUTTON_RIGHT, MOUSE_BUTTON_MIDDLE, MOUSE_BUTTON_SIDE, MOUSE_BUTTON_EXTRA};
    float wh = GetMouseWheelMove();
    int nk = k == KEY_DELETE ? 0 : k && k != KEY_ESCAPE ? k : wh > 0 ? 500 : wh < 0 ? 501 : -1;
    for (int i = 0; i < 4; i++) if (IsMouseButtonPressed(mb[i])) nk = 400 + mb[i];
    if (nk < 0) return;
    int bld = bindWait >= B_WALL;
    for (int i = 0; i < NB; i++) if (nk && S.bind[i] == nk && (i >= B_WALL) == bld) S.bind[i] = 0; // one action per key. Build keys may share one with a weapon key: they win in Creative
    S.bind[bindWait] = nk, bindWait = -1, ui(sTick);
}
static void bind_row(Rectangle r, int i, const char *label) {
    Rectangle kb = {r.x + r.width - 186 * U, r.y + 8 * U, 170 * U, r.height - 16 * U};
    row_base(r, NULL, NULL), txt(label, r.x + 20 * U, r.y + r.height / 2 - 13 * U, 25, C_TEXT);
    int over = hover_track(100 + i, kb);
    if (clicked(kb)) bindWait = i, ui(sTick);
    rrect(kb, 9 * U, bindWait == i ? Fade(C_ACCENT, 0.35f) : Fade(WHITE, 0.07f + 0.05f * hov[100 + i]));
    ctxt(bindWait == i ? "PRESS A KEY" : key_name(S.bind[i]), kb.x + kb.width / 2, kb.y + kb.height / 2 - 12 * U, 22, bindWait == i || over ? C_ACCENT : C_TEXT);
}
static const char *TAB_NAMES[NTAB] = {"Aim", "Fortnite", "Weapons", "Crosshair", "Keys", "Display", "Graphics", "Audio", "Training"};
static void settings_screen(int W, int H) {
    static const char *SUB[NTAB] = {"Sensitivity, view and which game it plays like", "Building, editing and their keys", "Recoil and your custom gun", "Shape, color and share codes", "Click a box, then press a key, a mouse button or scroll. DELETE clears, ESC cancels", "Window, resolution and frame rate", "Looks of the room and what shows on screen", "Volume, shots, kills and music", "Rounds, bots and maps"};
    static const Color IC[NTAB] = {{10, 132, 255, 255}, {112, 92, 255, 255}, {255, 69, 58, 255}, {255, 159, 10, 255}, {120, 122, 134, 255}, {48, 176, 88, 255}, {191, 90, 242, 255}, {255, 55, 95, 255}, {40, 170, 200, 255}};
    static float resetT = -9;
    float pw = fminf(1320 * U, W - 80 * U), px = W / 2 - pw / 2, py = H * 0.07f, sbw = 270 * U, cx = px + sbw + 34 * U, cw = pw - sbw - 34 * U;
    panel((Rectangle){px - 24 * U, py - 24 * U, pw + 48 * U, H - 2 * py + 48 * U}, 0.86f); // window
    rrect((Rectangle){px - 12 * U, py - 12 * U, sbw + 12 * U, H - 2 * py + 24 * U}, 14 * U, Fade(WHITE, 0.03f)); // sidebar
    txt("Settings", px + 8 * U, py, 40, C_TEXT);
    for (int i = 0; i < NTAB; i++) {
        Rectangle r = {px, py + 66 * U + i * 56 * U, sbw - 12 * U, 50 * U};
        int over = hover_track(HSET + i, r);
        if (over && LPRESS && tab != i) tab = i, typeId = dragId = bindWait = -1, ui(sTick);
        rrect(r, 10 * U, tab == i ? Fade(WHITE, 0.16f) : Fade(WHITE, 0.07f * hov[HSET + i]));
        if (tab == i) rrect((Rectangle){r.x, r.y + 12 * U, 4 * U, r.height - 24 * U}, 2 * U, C_ACCENT);
        Rectangle t = {r.x + 14 * U, r.y + 8 * U, 34 * U, 34 * U};
        rrect(t, 9 * U, IC[i]), set_icon(i, (Vector2){t.x + t.width / 2, t.y + t.height / 2}, 10 * U);
        txt(TAB_NAMES[i], r.x + 62 * U, r.y + 12 * U, 25, tab == i ? WHITE : Fade(C_TEXT, 0.8f));
    }
    Rectangle sf = {px, H - py - 62 * U, sbw - 12 * U, 62 * U}; // where they are saved, click to open it
    int sfo = hover_track(HSET + NTAB, sf);
    rrect(sf, 10 * U, Fade(WHITE, 0.07f * hov[HSET + NTAB]));
    txt("Changes save automatically", px + 8 * U, sf.y + 8 * U, 18, C_MUTED), txt("Open the settings folder", px + 8 * U, sf.y + 32 * U, 20, sfo ? C_ACCENT : Fade(C_TEXT, 0.8f));
    if (sfo && LPRESS) ui(sTick), OpenURL(dataDir);
    txt(TAB_NAMES[tab], cx, py - 6 * U, 40, C_TEXT), txt(SUB[tab], cx + 2 * U, py + 38 * U, 20, C_MUTED);
    float ry = py + 76 * U, rh = 64 * U, rw = tab == T_XH ? cw * 0.58f : cw;
#define ROW(i) ((Rectangle){cx, ry + (i) * rh, rw, rh})
    if (tab == T_AIM) {
        group(cx, ry, rw, 6, rh);
        int was = S.sensCs;
        seg(16, ROW(0), "Sensitivity from", "Type the number from the game you play. Also sets that game's field of view", (const char *[]){"Valorant", "CS2", "Fortnite"}, &S.sensCs, 3);
        if (S.sensCs != was) S.fov = S.sensCs == 1 ? cs_fov() : S.sensCs ? 80 : 103;
        sens_row(ROW(1), S.sensCs);
        slider(1, ROW(2), "Mouse DPI", "Only used for the cm/360 readout", &S.dpi, 100, 6400, 50, "%.0f");
        slider(2, ROW(3), "Field of view", TextFormat("Horizontal. Valorant 103, Fortnite 80, CS2 on this screen %.0f", cs_fov()), &S.fov, 70, 130, 1, "%.0f");
        int st = S.style;
        seg(14, ROW(4), "Game style", st ? "Look, HUD, movement and gunplay like Valorant" : "Look, HUD, movement and gunplay like CS2", (const char *[]){"CS2", "Valorant"}, &st, 2);
        if (st != S.style) set_style(st);
        toggle(159, ROW(5), "Movement in aim drills", "WASD, Shift walk, Space jump. Shots while running are inaccurate. Maps always move", &S.movement);
        Rectangle info = {cx, ry + 6 * rh + 24 * U, rw, 150 * U};
        rrect(info, 14 * U, Fade(C_GLASS, 0.88f));
        const char *lab[3] = {"eDPI", "cm / 360", "inches / 360"};
        const char *val[3] = {TextFormat("%.0f", S.sens * S.dpi), TextFormat("%.1f", cm360(S.sens, S.dpi)), TextFormat("%.1f", cm360(S.sens, S.dpi) / 2.54f)};
        for (int i = 0; i < 3; i++) {
            txt(lab[i], info.x + 24 * U + i * info.width / 3, info.y + 16 * U, 20, C_MUTED);
            txt(val[i], info.x + 24 * U + i * info.width / 3, info.y + 40 * U, 52, i == 1 ? C_ACCENT : C_TEXT);
        }
        txt(TextFormat("Same feel    Valorant %.3f    CS2 / Apex %.3f    Fortnite %.1f %%    Overwatch 2 %.2f", S.sens, S.sens * CS_SENS, S.sens * FN_SENS, S.sens * 10.6061f), info.x + 24 * U, info.y + 108 * U, 22, C_MUTED); // yaw 0.07, 0.022, 0.005555, 0.0066 deg/count
    } else if (tab == T_FN) {
        bind_catch();
        group(cx, ry, rw, 4, rh);
        sens_row(ROW(0), 2);
        float b = S.sensB * 100, e = S.sensE * 100;
        slider(HSET + 20, ROW(1), "While building", "Times the sensitivity above, with a piece in hand", &b, 10, 300, 1, "%.0f %%"), S.sensB = b / 100;
        slider(HSET + 21, ROW(2), "While editing", "Times the sensitivity above, in an edit", &e, 10, 300, 1, "%.0f %%"), S.sensE = e / 100;
        toggle(HSET + 22, ROW(3), "Confirm edit on release", "Let go of the mouse button to confirm. Off: press the edit key", &S.editRelease);
        static const int K[8] = {B_WALL, B_FLOOR, B_RAMP, B_CONE, B_EDIT, B_RELOAD, B_WALK, B_THIRD};
        static const char *KN[8] = {"Wall", "Floor", "Ramp", "Cone", "Edit", "Turn the piece (reload)", "Sprint (walk)", "Third / first person"};
        float hw = cw / 2 - 8 * U, y0 = ry + 4 * rh + 20 * U, kh = 58 * U;
        group(cx, y0, hw, 4, kh), group(cx + hw + 16 * U, y0, hw, 4, kh);
        for (int i = 0; i < 8; i++) bind_row((Rectangle){cx + i / 4 * (hw + 16 * U), y0 + i % 4 * kh, hw, kh}, K[i], KN[i]);
        txt("Click a key box, then press a key, a mouse button or scroll.", cx, y0 + 4 * kh + 16 * U, 20, C_MUTED);
        txt("Third person uses 80 degrees, as Fortnite does. Build keys may double as weapon keys: in Creative building wins.", cx, y0 + 4 * kh + 42 * U, 20, C_MUTED);
    } else if (tab == T_GUNS) {
        load_custom_gun(); // picks up a file dropped in while the game runs
        int cust = (S.rifleModel == 2 && customName) || (S.sniperModel == 1 && snName);
        group(cx, ry, rw, cust ? 9 : 4, rh);
        seg(62, ROW(0), "Recoil", S.recoil ? "Every gun kicks and spreads like the real one, except in hold-fire drills" : "Aim drills: no kick, no spread. Map modes always have both", (const char *[]){"Off", "On"}, &S.recoil, 2);
        seg(64, ROW(1), VAL ? "Rifle" : "Spray pattern", VAL ? "Vandal: one-tap at any range. Hush: less kick. Stag: single shots. Wasp: fast and light" : "The rifle's kick and speed", VAL ? (const char *[]){"Vandal", "Hush", "Stag", "Wasp"} : (const char *[]){"AK", "M4"}, &S.recoilPat, VAL ? 4 : 2), val_rifle();
        toggle(65, ROW(2), "Recoil crosshair", "Crosshair follows where the spray lands. On in today's CS2, not in Valorant", &S.recoilXh);
        Rectangle lr = ROW(3), lb = {lr.x + lr.width - 280 * U, lr.y + 13 * U, 260 * U, lr.height - 26 * U};
        row_base(lr, "Models, knife, gloves, finish", "Pick them with a preview in the Loadout");
        int over = hover_track(HSET + 23, lb);
        rrect(lb, 9 * U, Fade(WHITE, 0.07f + 0.08f * hov[HSET + 23])), ctxt("Open Loadout", lb.x + lb.width / 2, lb.y + 7 * U, 24, over ? C_ACCENT : C_TEXT);
        if (over && LPRESS) ui(sTick), invReturn = SETTINGS, invCat = -1, go(INVENTORY);
        if (cust) {
            slider(39, ROW(4), "Custom scale", "Auto-fitted to rifle size. 1 = default", &S.cScale, 0.1f, 3, 0.01f, "%.2f");
            slider(40, ROW(5), "Custom position X", "Left / right", &S.cX, -1, 1, 0.01f, "%.2f");
            slider(41, ROW(6), "Custom position Y", "Down / up", &S.cY, -1, 1, 0.01f, "%.2f");
            slider(42, ROW(7), "Custom position Z", "Forward (-) / back (+)", &S.cZ, -1, 1, 0.01f, "%.2f");
            slider(43, ROW(8), "Custom rotation", "Try 180 if the gun faces backwards", &S.cRot, 0, 360, 15, "%.0f");
        }
    } else if (tab == T_KEYS) {
        bind_catch();
        float hw = cw / 2 - 8 * U, krh = 54 * U;
        group(cx, ry, hw, 11, krh), group(cx + hw + 16 * U, ry, hw, 11, krh);
        for (int i = 0; i < B_WALL; i++) bind_row((Rectangle){cx + i / 11 * (hw + 16 * U), ry + i % 11 * krh, hw, krh}, i, BIND_NAMES[i]);
        txt("Build keys are on the Fortnite tab.", cx, ry + 11 * krh + 14 * U, 20, C_MUTED);
        txt("Jump on WHEEL DOWN makes bunny hops possible: press jump the moment you land.", cx, ry + 11 * krh + 40 * U, 20, C_MUTED);
    } else if (tab == T_TRAIN) {
        rh = 58 * U;
        group(cx, ry, rw, 10, rh);
        const char *ml[2] = {"First to 13", "First to 5"}, *cd[4] = {"0", "1", "2", "3"}, *rl[3] = {"30 s", "60 s", "120 s"}, *bl[3] = {"Easy", "Normal", "Hard"};
        seg(54, ROW(0), "Countdown", "Seconds before a round starts", cd, &S.countdown, 4);
        seg(55, ROW(1), "Round length", "All modes. Best scores are kept per mode, not per length", rl, &S.roundLen, 3);
        seg(56, ROW(2), "Bot difficulty", "How fast bots react", bl, &S.botLevel, 3);
        { int k = map_slot(VAL, S.siteMap); if (k < 0) k = 0; if (cycler(63, ROW(3), "Map", "Combat modes and 1v1 (both players pick the same)", MAP_NAMES[S.siteMap], &k, map_count(VAL))) S.siteMap = MAP_ORDER[VAL][k]; }
        toggle(53, ROW(4), "Custom map in Site Clear", cmapMsg, &S.customMap);
        slider(58, ROW(5), "Custom map scale", "Multiplies the auto size. Applies on restart", &S.mapScale, 0.25f, 4, 0.05f, "%.2f");
        toggle(68, ROW(6), "Warn about moving shots", "Says under the crosshair how fast you ran when a shot was off because of it", &S.shotHint);
        toggle(HSET + 24, ROW(7), "Speed graph", "Your speed over the last 4 seconds, and which shots were exact. Always on in Counter-Strafe", &S.speedGraph);
        seg(HSET + 27, ROW(9), "5v5 match length", "First to 5: sides change after 4 rounds, about 10 minutes", ml, &S.shortM, 2);
        toggle(HSET + 25, ROW(8), "Bullet camera", "Slow motion along the shot that wins a round against bots", &S.killCam);
    } else if (tab == T_DISP) {
        group(cx, ry, rw, 5, rh);
        const char *dm[3] = {"Windowed", "Fullscreen", "Borderless"}, *dh[3] = {"A normal window, shrunk to fit the screen", "Exclusive. Switches the monitor resolution, slower Alt-Tab", "Windowed fullscreen: instant Alt-Tab. Other resolutions stretch"};
        seg(3, ROW(0), "Display mode", dh[S.fullscreen], dm, &S.fullscreen, 3);
        int ri = -1;
        for (int i = 0; i < NRES; i++) if (RES[i][0] == S.w && RES[i][1] == S.h) ri = i;
        if (cycler(4, ROW(1), "Resolution", S.fullscreen == 2 ? "Render resolution. 4:3 = stretched like Valorant" : "Applied when you leave settings", TextFormat("%d x %d", S.w, S.h), &ri, NRES)) S.w = RES[ri][0], S.h = RES[ri][1];
        int fi = 0;
        for (int i = 0; i < 8; i++) if (FPS_OPTS[i] == S.fps) fi = i;
        if (cycler(5, ROW(2), "FPS limit", NULL, S.fps ? TextFormat("%d", S.fps) : "Unlimited", &fi, 8)) S.fps = FPS_OPTS[fi], SetTargetFPS(S.fps);
        if (toggle(47, ROW(3), "VSync", "Smoother, no tearing. Off = lowest input delay", &S.vsync)) apply_vsync();
        toggle(6, ROW(4), "Show FPS", "Also the average and the slowest frame, in milliseconds", &S.showFps);
    } else if (tab == T_GFX) {
        rh = 60 * U, group(cx, ry, rw, 9, rh);
        const char *q[5] = {"Minimal", "Low", "Medium", "High", "Realistic"};
        const char *qh[5] = {"Flat colors, no room, no effects", "Lit room, no extras", "Sun shadows, glow, smooth edges, particles, bullet holes", "Floor reflections and corner shading too", "Scanned surfaces, real skies and light. Needs a good graphics card"};
        seg(31, ROW(0), "Quality", qh[S.quality], q, &S.quality, 5);
        cycler(34, ROW(1), "Arena", "Room of the aim drills. Grid and glow need Low / Medium", ENV_NAMES[S.env], &S.env, NENV);
        cycler(33, ROW(2), "Target color", NULL, TG_NAMES[S.targetColor], &S.targetColor, 6);
        Rectangle sw = ROW(2);
        DrawCircleV((Vector2){sw.x + sw.width - 312 * U, sw.y + sw.height / 2}, 13 * U, TG_COLORS[S.targetColor]);
        toggle(48, ROW(3), "Hit marker", "X on the crosshair when you hit", &S.hitMarker);
        toggle(49, ROW(4), "Points popup", "+points next to the crosshair", &S.pointsPopup);
        toggle(50, ROW(5), "Score counter", "Score box in the top left while playing", &S.scoreHud);
        toggle(57, ROW(6), "Head-height line", "Gold line on the walls at your eye level, on the maps", &S.headLine);
        const char *ec[3] = {"Red", "Purple", "Yellow"}, *cn[4] = {"Off", "Duck", "Die", "Target"};
        seg(HSET + 28, ROW(7), "Enemy edge", "Valorant style: colour of the line around enemies", ec, &S.edgeCol, 3);
        seg(HSET + 29, ROW(8), "Gun charm", "Valorant style: hangs from your gun and swings as you move", cn, &S.charm, 4);
    } else if (tab == T_AUDIO) {
        group(cx, ry, rw, 6, rh);
        slider(7, ROW(0), "Master volume", NULL, &S.volume, 0, 100, 1, "%.0f");
        SetMasterVolume(S.volume / 100);
        load_custom_sounds(); // picks up a file dropped in while the game runs
        const char *gs[5] = {"Rifle", "Pistol", "Silenced", "Off", "Custom"}, *hs[5] = {"Chime", "Ding", "Click", "Off", "Custom"};
        const char *gh = S.gunSound != 4 ? NULL : shotName ? TextFormat("Loaded %s", shotName) : "Put shoot.wav / .ogg / .mp3 next to the exe";
        if (cycler(35, ROW(1), "Gun sound", gh, gs[S.gunSound], &S.gunSound, 5)) load_custom_sounds(), play_gun(0);
        const char *hh = S.hitSound != 4 ? NULL : killName ? TextFormat("Loaded %s", killName) : "Put kill.wav / .ogg / .mp3 next to the exe";
        if (cycler(36, ROW(2), "Kill sound", hh, hs[S.hitSound], &S.hitSound, 5)) load_custom_sounds(), play_hit(0);
        toggle(37, ROW(3), "Menu sounds", NULL, &S.uiSounds);
        slider(44, ROW(4), "Music volume", songs.count ? TextFormat("%d songs in the music folder", songs.count) : "Put songs in a folder called music next to the exe", &S.musicVol, 0, 100, 1, "%.0f");
        toggle(45, ROW(5), "Shuffle", NULL, &S.shuffle);
    } else {
        rh = 52 * U;
        group(cx, ry, rw, 10, rh);
        cycler(8, ROW(0), "Color", NULL, CH_NAMES[S.chColor], &S.chColor, 7);
        Color c0 = ch_col();
        float rgb[3] = {c0.r, c0.g, c0.b};
        for (int i = 0; i < 3; i++) slider(160 + i, ROW(1 + i), (const char *[]){"Red", "Green", "Blue"}[i], NULL, &rgb[i], 0, 255, 1, "%.0f");
        if (rgb[0] != c0.r || rgb[1] != c0.g || rgb[2] != c0.b) S.chColor = 6, memcpy(S.chCol, rgb, sizeof rgb); // stays Custom while you drag past a preset
        toggle(9, ROW(4), "Center dot", NULL, &S.chDot);
        toggle(10, ROW(5), "Outline", NULL, &S.chOutline);
        slider(11, ROW(6), "Line length", NULL, &S.chLen, 0, 20, 1, "%.0f");
        slider(12, ROW(7), "Gap", NULL, &S.chGap, 0, 20, 1, "%.0f");
        slider(13, ROW(8), "Thickness", NULL, &S.chThick, 1, 8, 1, "%.0f");
        toggle(HSET + 26, ROW(9), "Show the real spread", "Opens up as shots get less exact", &S.chDyn);
        Rectangle pv = {cx + rw + 16 * U, ry, cw - rw - 16 * U, 10 * rh};
        rrect(pv, 14 * U, (Color){44, 46, 54, 255});
        txt("Preview", pv.x + 20 * U, pv.y + 14 * U, 20, C_MUTED);
        crosshair(pv.x + pv.width / 2, pv.y + pv.height * 0.38f, 4, 0);
        txt("Actual size", pv.x + 20 * U, pv.y + pv.height * 0.72f, 20, C_MUTED);
        crosshair(pv.x + pv.width / 2, pv.y + pv.height * 0.86f, 1, 0);
        static float chMsgT = -9;
        static const char *chMsg = "";
        float by = ry + 10 * rh + 24 * U;
        if (button(66, "Copy code", cx, by, 240 * U, 0)) SetClipboardText(ch_code()), chMsg = "Copied to clipboard", chMsgT = (float)GetTime();
        if (button(67, "Paste code", cx + 256 * U, by, 240 * U, 0)) chMsg = ch_paste(GetClipboardText(), H) ? "Crosshair loaded" : "No crosshair code in the clipboard", chMsgT = (float)GetTime();
        txt(GetTime() - chMsgT < 2.5f ? chMsg : TextFormat("Your code  %s", ch_code()), cx + 520 * U, by + 18 * U, 22, C_MUTED);
        txt("Paste also takes the codes Valorant and CS2 give you for a crosshair, color included.", cx, by + 74 * U, 20, C_MUTED);
    }
#undef ROW
    int sure = GetTime() - resetT < 4;
    if (button(38, sure ? "Click again" : "Reset Defaults", cx + cw - 260 * U, H - py - 58 * U, 260 * U, 0) && !sure) resetT = (float)GetTime();
    else if (sure && hov[38] > 0 && LPRESS && CheckCollisionPointRec(GetMousePosition(), (Rectangle){cx + cw - 260 * U, H - py - 58 * U, 260 * U, 58 * U})) { // keeps display mode, scores, stats
        resetT = -9;
        Settings keep = S;
        S = DEF;
        S.w = keep.w, S.h = keep.h, S.fullscreen = keep.fullscreen, S.mode = keep.mode, S.trained = keep.trained;
        memcpy(S.best, keep.best, sizeof S.best), memcpy(S.recent, keep.recent, sizeof S.recent), memcpy(S.plays, keep.plays, sizeof S.plays);
        SetTargetFPS(S.fps), SetMasterVolume(S.volume / 100), apply_vsync();
    }
    if (IsKeyPressed(KEY_ESCAPE) && bindWait >= 0) bindWait = -1;
    else if (button(30, "Done", cx, H - py - 58 * U, 200 * U, 1) || (IsKeyPressed(KEY_ESCAPE) && typeId < 0)) close_settings();
    if (IsKeyPressed(KEY_ESCAPE)) typeId = -1;
}

// ---------- media player: songs from the "music" folder next to the exe. M = play/pause, N = next, B = previous ----------
int sys_media(char *title, int tn, char *app, int an); // net.c: another app's now playing (Windows)
int media_parse(const char *exe, const char *title, char *out, int on, char *app, int an); // net.c: one window title
void sys_media_key(int k);                            // net.c: 0 previous, 1 play/pause, 2 next media key
int cover_start(const char *query, const char *path); // net.c: fetch the playing song's cover on a thread; request id or 0 while busy
int cover_url(const char *json, char *out, int on);   // net.c: cover link out of a Deezer search reply
extern volatile int coverDone, coverOk;
static Texture coverTex;
static int coverReq, coverShown;
static char coverFor[128];
static Music mus;
static int song = -1, musOn, sysOn;
static char sysTitle[128], sysApp[32];
static float sysPoll = -9;
#define EXT_MEDIA (!musOn && (sysOn || !songs.count)) // the card and M / N / B drive the system's player (Spotify, YouTube...)
static volatile float musLevel; // peak of the last mixed audio block, drives the visualizer
static void mus_tap(void *buf, unsigned int frames) {
    float *s = buf, pk = 0;
    for (unsigned int i = 0; i < frames * 2; i++) pk = fmaxf(pk, fabsf(s[i])); // mixer format: float stereo
    musLevel = pk;
}
static void play_song(int i) {
    if (!songs.count || !IsAudioDeviceReady()) return; // no sound card: stream calls would block
    if (IsMusicValid(mus)) DetachAudioStreamProcessor(mus.stream, mus_tap), UnloadMusicStream(mus);
    song = (i % (int)songs.count + songs.count) % songs.count;
    mus = LoadMusicStream(songs.paths[song]);
    musOn = IsMusicValid(mus);
    if (!musOn) return;
    mus.looping = false;
    SetMusicVolume(mus, S.musicVol / 100);
    AttachAudioStreamProcessor(mus.stream, mus_tap);
    PlayMusicStream(mus);
}
static void next_song(int dir) {
    if (S.shuffle && songs.count > 1 && dir > 0) play_song(song + 1 + GetRandomValue(0, songs.count - 2));
    else play_song(song < 0 ? 0 : song + dir);
}
static void play_pause(void) {
    if (!IsMusicValid(mus)) next_song(1);
    else if (musOn) PauseMusicStream(mus), musOn = 0;
    else ResumeMusicStream(mus), musOn = 1;
}
static void media_cmd(int k) { // 0 previous, 1 play/pause, 2 next
    if (EXT_MEDIA) sys_media_key(k), sysPoll = (float)GetTime() - 0.6f; // look again shortly: the title changes
    else if (k == 1) play_pause();
    else next_song(k ? 1 : -1);
}
static void update_music(void) {
    float t = (float)GetTime();
    if (t - sysPoll > 1) sysPoll = t, sysOn = !musOn && sys_media(sysTitle, sizeof sysTitle, sysApp, sizeof sysApp);
    if (sysOn && strcmp(coverFor, sysTitle)) { // new song: fetch its cover
        int id = (MakeDirectory("downloads"), cover_start(sysTitle, TextFormat("%sdownloads/cover.img", GetApplicationDirectory())));
        if (id) coverReq = id, snprintf(coverFor, sizeof coverFor, "%s", sysTitle);
    }
    if (coverDone == coverReq && coverReq != coverShown) { // finished: show it, or drop the last song's
        coverShown = coverReq;
        if (coverTex.id) UnloadTexture(coverTex), coverTex = (Texture){0};
        int n = 0;
        unsigned char *d = coverOk ? LoadFileData("downloads/cover.img", &n) : NULL;
        if (d && n > 4) {
            Image im = LoadImageFromMemory(d[0] == 0x89 ? ".png" : ".jpg", d, n); // players hand out PNG or JPEG
            if (im.data) coverTex = LoadTextureFromImage(im), SetTextureFilter(coverTex, TEXTURE_FILTER_BILINEAR), UnloadImage(im);
        }
        UnloadFileData(d);
    }
    if (IsKeyPressed(KEY_M)) media_cmd(1);
    if (IsKeyPressed(KEY_N)) media_cmd(2);
    if (IsKeyPressed(KEY_B) && !(state == PLAY && (BUYS || S.mode == LINEUP) && S.bind[B_BUY] == KEY_B)) media_cmd(0); // B is also the buy menu in Bomb Plant and the way back in Grenade Practice
    if (!IsMusicValid(mus)) return;
    UpdateMusicStream(mus);
    SetMusicVolume(mus, S.musicVol / 100);
    if (musOn && !IsMusicStreamPlaying(mus)) next_song(1); // track ended
    if (!musOn) musLevel *= 0.9f;
}
static int icon_btn(int id, Vector2 c, float r) {
    int over = hover_track(id, (Rectangle){c.x - r, c.y - r, 2 * r, 2 * r});
    DrawCircleV(c, r, Fade(WHITE, 0.12f * hov[id]));
    return over && LPRESS;
}
static void tri(Vector2 c, float s, int dir, Color col) { // play-style triangle pointing right (dir 1) or left (-1)
    if (dir > 0) DrawTriangle((Vector2){c.x - s * 0.45f, c.y - s * 0.55f}, (Vector2){c.x - s * 0.45f, c.y + s * 0.55f}, (Vector2){c.x + s * 0.55f, c.y}, col);
    else DrawTriangle((Vector2){c.x + s * 0.45f, c.y - s * 0.55f}, (Vector2){c.x - s * 0.55f, c.y}, (Vector2){c.x + s * 0.45f, c.y + s * 0.55f}, col); // counter-clockwise
}
static void app_glyph(const char *app, Vector2 c, float r) { // simple mark of the app that plays, drawn in white on its color tile
    Color w = WHITE, k = Fade(BLACK, 0.85f);
    if (!strcmp(app, "Spotify")) { // circle with three arcs
        DrawCircleV(c, r, w);
        for (int i = 0; i < 3; i++) DrawRing((Vector2){c.x, c.y + r * (0.95f + 0.12f * i)}, r * (0.95f - 0.2f * i), r * (0.95f - 0.2f * i) + r * (0.16f - 0.03f * i), 205 + 8 * i, 335 - 8 * i, 24, k);
    } else if (!strcmp(app, "YouTube")) rrect((Rectangle){c.x - r * 1.2f, c.y - r * 0.82f, r * 2.4f, r * 1.64f}, r * 0.45f, w), tri((Vector2){c.x + r * 0.08f, c.y}, r * 0.8f, 1, (Color){255, 0, 51, 255});
    else if (!strcmp(app, "YouTube Music")) DrawCircleV(c, r, w), DrawRing(c, r * 0.6f, r * 0.72f, 0, 360, 32, (Color){255, 0, 51, 255}), tri((Vector2){c.x + r * 0.06f, c.y}, r * 0.5f, 1, (Color){255, 0, 51, 255});
    else if (!strcmp(app, "SoundCloud")) { // cloud
        DrawCircleV((Vector2){c.x + r * 0.35f, c.y + r * 0.05f}, r * 0.6f, w), DrawCircleV((Vector2){c.x - r * 0.35f, c.y + r * 0.25f}, r * 0.4f, w), rrect((Rectangle){c.x - r * 0.95f, c.y + r * 0.2f, r * 1.9f, r * 0.45f}, r * 0.2f, w);
        for (int i = 0; i < 4; i++) DrawRectangleRec((Rectangle){c.x - r * (1.05f - 0.22f * i), c.y - r * (0.05f + 0.1f * i), r * 0.1f, r * (0.7f + 0.1f * i)}, w);
    } else if (!strcmp(app, "Twitch")) { // speech box with two bars
        DrawRectangleRec((Rectangle){c.x - r * 0.8f, c.y - r * 0.9f, r * 1.6f, r * 1.4f}, w), DrawTriangle((Vector2){c.x - r * 0.4f, c.y + r * 0.5f}, (Vector2){c.x - r * 0.4f, c.y + r}, (Vector2){c.x, c.y + r * 0.5f}, w);
        DrawRectangleRec((Rectangle){c.x - r * 0.25f, c.y - r * 0.55f, r * 0.15f, r * 0.55f}, (Color){145, 70, 255, 255}), DrawRectangleRec((Rectangle){c.x + r * 0.15f, c.y - r * 0.55f, r * 0.15f, r * 0.55f}, (Color){145, 70, 255, 255});
    } else if (!strcmp(app, "VLC")) { // traffic cone
        DrawTriangle((Vector2){c.x, c.y - r}, (Vector2){c.x - r * 0.6f, c.y + r * 0.7f}, (Vector2){c.x + r * 0.6f, c.y + r * 0.7f}, w);
        DrawRectangleRec((Rectangle){c.x - r * 0.4f, c.y - r * 0.05f, r * 0.8f, r * 0.2f}, (Color){255, 136, 0, 255}), rrect((Rectangle){c.x - r * 0.85f, c.y + r * 0.62f, r * 1.7f, r * 0.3f}, r * 0.1f, w);
    } else { // music note: own radio, foobar2000, anything else
        DrawCircleV((Vector2){c.x - r * 0.35f, c.y + r * 0.55f}, r * 0.35f, w), DrawRectangleRec((Rectangle){c.x - r * 0.07f, c.y - r * 0.85f, r * 0.14f, r * 1.4f}, w);
        DrawTriangle((Vector2){c.x - r * 0.07f, c.y - r * 0.85f}, (Vector2){c.x + r * 0.07f, c.y - r * 0.2f}, (Vector2){c.x + r * 0.6f, c.y - r * 0.45f}, w);
    }
}
static void media_player(float x, float y, float w) { // Now Playing card
    Rectangle r = {x, y, w, 104 * U};
    panel(r, 0.8f);
    Rectangle art = {x + 16 * U, y + 16 * U, 72 * U, 72 * U};
    int ext = EXT_MEDIA;
    Color ac = ext ? (!sysOn ? Fade(WHITE, 0.1f) : !strcmp(sysApp, "Spotify") ? (Color){30, 215, 96, 255} : strstr(sysApp, "YouTube") ? (Color){255, 0, 51, 255} : !strcmp(sysApp, "Twitch") ? (Color){145, 70, 255, 255} : !strcmp(sysApp, "foobar2000") ? (Color){60, 60, 70, 255} : (Color){255, 136, 0, 255}) : (Color){255, 45, 85, 255};
    rrect(art, 12 * U, ac);
    float t = (float)GetTime(), lv = ext ? (sysOn ? 0.35f : 0) : musLevel; // no access to other apps' audio: gentle bars
    int cov = ext && sysOn && coverTex.id && !strcmp(coverFor, sysTitle);
    if (cov) { // the song's own cover, app mark in the corner
        float sq = fminf(coverTex.width, coverTex.height);
        DrawTexturePro(coverTex, (Rectangle){(coverTex.width - sq) / 2, (coverTex.height - sq) / 2, sq, sq}, art, (Vector2){0, 0}, 0, WHITE);
        DrawCircleV((Vector2){art.x + art.width - 4 * U, art.y + art.height - 4 * U}, 13 * U, ac);
        app_glyph(sysApp, (Vector2){art.x + art.width - 4 * U, art.y + art.height - 4 * U}, 8 * U);
    } else if (!ext || sysOn) app_glyph(ext ? sysApp : "", (Vector2){art.x + art.width / 2, art.y + 30 * U}, 17 * U); // which app plays
    for (int i = 0; i < 4 && !cov; i++) { // visualizer bars, low under the app mark
        float h = (3 + 12 * sqrtf(lv) * (0.45f + 0.55f * fabsf(sinf(t * (5 + i * 1.7f) + i)))) * U;
        rrect((Rectangle){art.x + 15 * U + i * 12 * U, art.y + art.height - 8 * U - h, 7 * U, h}, 2 * U, Fade(WHITE, 0.92f));
    }
    float tx = art.x + art.width + 16 * U, cx = x + w - 150 * U, avail = cx - tx - 10 * U;
    static char name[128], sub[96];
    snprintf(name, sizeof name, "%s", ext ? (sysOn ? sysTitle : "Nothing playing") : song >= 0 ? GetFileNameWithoutExt(songs.paths[song]) : "Not Playing");
    snprintf(sub, sizeof sub, "%s", ext ? (sysOn ? TextFormat("Playing in %s", sysApp) : "Spotify, YouTube or a music folder") : TextFormat("AimMaster Radio   %d / %d%s", song + 1, songs.count, S.shuffle ? "   Shuffle" : ""));
    for (int n = (int)strlen(name); n > 3 && tw(name, 25) > avail; n--) strcpy(name + n - 4, "..."); // truncate to fit
    for (int n = (int)strlen(sub); n > 3 && tw(sub, 18) > avail; n--) strcpy(sub + n - 4, "...");
    txt(name, tx, y + 18 * U, 25, C_TEXT);
    txt(sub, tx, y + 46 * U, 18, C_MUTED);
    Rectangle bar = {tx, y + 78 * U, avail, 4 * U};
    rrect(bar, 2 * U, Fade(WHITE, 0.16f));
    if (!ext && IsMusicValid(mus)) {
        float len = GetMusicTimeLength(mus), pos = GetMusicTimePlayed(mus);
        if (len > 0) rrect((Rectangle){bar.x, bar.y, fmaxf(bar.height, bar.width * pos / len), bar.height}, 2 * U, WHITE);
        if (len > 0 && clicked((Rectangle){bar.x, bar.y - 8 * U, bar.width, 20 * U})) SeekMusicStream(mus, len * (GetMousePosition().x - bar.x) / bar.width);
    }
    Color ic = WHITE;
    Vector2 p = {cx + 22 * U, y + 52 * U}, pp = {cx + 72 * U, y + 52 * U}, n = {cx + 122 * U, y + 52 * U};
    if (icon_btn(70, p, 22 * U)) media_cmd(0);
    tri((Vector2){p.x - 5 * U, p.y}, 14 * U, -1, ic), tri((Vector2){p.x + 6 * U, p.y}, 14 * U, -1, ic);
    if (icon_btn(71, pp, 25 * U)) media_cmd(1);
    if (musOn || (ext && sysOn)) rrect((Rectangle){pp.x - 9 * U, pp.y - 11 * U, 6 * U, 22 * U}, 2 * U, ic), rrect((Rectangle){pp.x + 3 * U, pp.y - 11 * U, 6 * U, 22 * U}, 2 * U, ic);
    else tri((Vector2){pp.x + 2 * U, pp.y}, 22 * U, 1, ic);
    if (icon_btn(72, n, 22 * U)) media_cmd(2);
    tri((Vector2){n.x - 6 * U, n.y}, 14 * U, 1, ic), tri((Vector2){n.x + 5 * U, n.y}, 14 * U, 1, ic);
}

// ---------- Downloads: free models from the internet, listed in catalog.txt (data/catalog.txt: add your own) ----------
int dl_start(const char *spec); // net.c: "path=url ..." fetched on a thread; 0 while busy
extern volatile int dlBusy, dlDone, dlTotal, dlFail;
typedef struct { int kind; char name[64], credit[96], thumb[256], id[64], main[96], files[8192]; Texture tex; int texTried; } DlItem; // kind: 0 gun, 1 sniper, 2 map
static DlItem *dli;
static int ndl = -1, dlJob = -1, thumbsAsked; // dlJob: item downloading, -2 thumbnails
static const char *DL_KIND[3] = {"gun", "sniper", "map"}, *DL_LABEL[3] = {"RIFLE SLOT", "SNIPER SLOT", "MAP"};
static char dlMsg[128];
static int catalog_parse(const char *txt, int n, DlItem *out, int max) { // items read; skips # comments and bad lines
    int c = 0;
    for (const char *l = txt, *end = txt + n; l < end && c < max;) {
        const char *e = l;
        while (e < end && *e != '\n') e++;
        static char line[8800];
        char *f[5];
        snprintf(line, sizeof line, "%.*s", (int)(e - l), l), line[strcspn(line, "\r")] = 0, l = e + 1;
        int nf = 0;
        for (char *p = line; p && nf < 5;) {
            f[nf++] = p;
            if (nf < 5 && (p = strchr(p, '|'))) *p++ = 0;
        }
        if (line[0] == '#' || nf < 5) continue;
        DlItem *d = &out[c];
        memset(d, 0, sizeof *d), d->kind = -1;
        for (int k = 0; k < 3; k++) if (!strcmp(f[0], DL_KIND[k])) d->kind = k;
        const char *eq = strchr(f[4], '=');
        if (d->kind < 0 || !eq || strstr(f[4], "..") || strchr(f[4], '\\')) continue; // files stay inside the item's folder
        snprintf(d->name, sizeof d->name, "%s", f[1]), snprintf(d->credit, sizeof d->credit, "%s", f[2]), snprintf(d->thumb, sizeof d->thumb, "%s", f[3]), snprintf(d->files, sizeof d->files, "%s", f[4]);
        snprintf(d->main, sizeof d->main, "%.*s", (int)(eq - f[4]), f[4]), snprintf(d->id, sizeof d->id, "%s", GetFileNameWithoutExt(d->main));
        if (strchr(d->main, '/') || strchr(d->main, ':') || !d->id[0]) continue;
        c++;
    }
    return c;
}
static void active_load(void) { // downloads/active.txt: "gun|path" lines
    if (!FileExists("downloads/active.txt")) return;
    char *t = LoadFileText("downloads/active.txt");
    for (char *l = t; l && *l;) {
        char *e = l + strcspn(l, "\r\n"), *bar = strchr(l, '|');
        for (int k = 0; k < 3; k++)
            if (bar && bar < e && (size_t)(bar - l) == strlen(DL_KIND[k]) && !strncmp(l, DL_KIND[k], bar - l)) snprintf(usePath[k], sizeof usePath[k], "%.*s", (int)(e - bar - 1), bar + 1);
        l = e + strspn(e, "\r\n");
    }
    UnloadFileText(t);
}
static void active_save(void) { SaveFileText("downloads/active.txt", (char *)TextFormat("gun|%s\nsniper|%s\nmap|%s\n", usePath[0], usePath[1], usePath[2])); }
static const char *dl_main(const DlItem *d) { return TextFormat("downloads/%s/%s", d->id, d->main); }
static void dl_use(DlItem *d) { // point the slot at the download and load it now
    int k = d->kind;
    snprintf(usePath[k], sizeof usePath[k], "%s", dl_main(d)), active_save();
    if (k < 2) {
        Model *md = k ? &customSn : &customGun;
        const char **nm = k ? &snName : &customName, **er = k ? &snError : &customError;
        if (*nm) UnloadModel(*md);
        *nm = *er = NULL;
        if (k) S.sniperModel = 1, S.gun = 1;
        else S.rifleModel = 2, S.gun = 0;
        load_custom(k);
        snprintf(dlMsg, sizeof dlMsg, *nm ? "%s is now your %s" : "Could not load %s", d->name, k ? "sniper" : "rifle");
    } else {
        if (cmap.meshCount) UnloadModel(cmap), cmap = (Model){0};
        cmapOk = 0, S.customMap = 1, load_custom_map();
        if (cmapOk) S.mode = SITE;
        else usePath[2][0] = 0, active_save(), load_custom_map(); // keep the old map, not one that can't load
        snprintf(dlMsg, sizeof dlMsg, cmapOk ? "%s loaded. Play Site Clear on it" : "%s: %s", d->name, cmapMsg);
    }
    save_settings();
}
static void progress_screen(int W, int H) { // one small graph per skill: they share both axes, so they compare at a glance
    float x0 = W * 0.05f, gap = 16 * U, cw = (W - 2 * x0 - 2 * gap) / 3, y0 = 300 * U, ch = (H - 48 * U - y0 - gap) / 2;
    txt("Progress", x0, 40 * U, 64, C_TEXT);
    txt("Your average level per week, 0 to 100. Every round you play is also in history.csv", x0, 112 * U, 22, C_MUTED);
    if (button(163, "Back", W - x0 - 180 * U, 48 * U, 180 * U, 0) || IsKeyPressed(KEY_ESCAPE)) { go(MENU); return; }
    int row = 0, sp = wkSpan < 8 ? 8 : wkSpan;
    while (row < WMAX - 1 && wkAll[row + !wkAll[0]]) row++; // this week may still be empty
    const char *l[4] = {"Rounds played", "Time trained", "Rounds this week", "Weeks in a row"};
    const char *v[4] = {TextFormat("%d", histAll), S.trained < 7200 ? TextFormat("%.0f min", S.trained / 60) : TextFormat("%.1f h", S.trained / 3600), TextFormat("%d", wkAll[0]), TextFormat("%d", row)};
    for (int i = 0; i < 4; i++) {
        Rectangle r = {x0 + i * (W - 2 * x0 + gap) / 4, 164 * U, (W - 2 * x0 + gap) / 4 - gap, 116 * U};
        panel(r, 0.75f), txt(l[i], r.x + 22 * U, r.y + 14 * U, 20, C_MUTED), txt(v[i], r.x + 22 * U, r.y + 42 * U, 52, C_TEXT);
    }
    for (int i = 0; i < NSK; i++) {
        Rectangle c = {x0 + i % 3 * (cw + gap), y0 + i / 3 * (ch + gap), cw, ch}, g = {c.x + 62 * U, c.y + 92 * U, cw - 92 * U, ch - 134 * U};
        float step = g.width / (sp - 1);
        int new = -1, old = -1, at = -1;
        panel(c, 0.75f);
        txt(SK_NAMES[i], c.x + 22 * U, c.y + 14 * U, 28, C_TEXT);
        for (int j = 0; j < 3; j++) { // axis
            float y = g.y + g.height * j / 2;
            const char *a = TextFormat("%d", 100 - 50 * j);
            DrawRectangle((int)g.x, (int)y, (int)g.width, 1, Fade(WHITE, 0.1f)), txt(a, g.x - 14 * U - tw(a, 18), y - 9 * U, 18, C_MUTED);
        }
        txt(week_name(sp - 1), g.x, g.y + g.height + 12 * U, 18, C_MUTED), txt("This week", g.x + g.width - tw("This week", 18), g.y + g.height + 12 * U, 18, C_MUTED);
        for (int w = 0; w < sp; w++) if (wkS[i][w].n) new = new < 0 ? w : new, old = w;
        if (new < 0) { ctxt(TextFormat("No rounds yet. %s trains it", MODES[SK_DRILL[i]].name), g.x + g.width / 2, g.y + g.height / 2 - 34 * U, 20, C_MUTED); continue; }
#define WY(w) (g.y + g.height * (1 - wkS[i][w].sum / wkS[i][w].n / 100))
#define WX(w) (g.x + g.width - (w) * step)
        const char *lv = TextFormat("%.0f", skill[i]), *rk = rank_of(skill[i]);
        txt(lv, c.x + cw - 22 * U - tw(lv, 34), c.y + 11 * U, 34, C_TEXT), txt(rk, c.x + cw - 34 * U - tw(lv, 34) - tw(rk, 20), c.y + 22 * U, 20, C_MUTED);
        if (old > new) txt(TextFormat("%+.0f since %s", wkS[i][new].sum / wkS[i][new].n - wkS[i][old].sum / wkS[i][old].n, week_name(old)), c.x + 22 * U, c.y + 50 * U, 19, C_MUTED);
        for (int w = old, p = old; w >= new; w--) if (wkS[i][w].n) { // weeks without a round: a fainter line across
            DrawLineEx((Vector2){WX(p), WY(p)}, (Vector2){WX(w), WY(w)}, fmaxf(2, 2.5f * U), Fade(C_ACCENT, p - w > 1 ? 0.35f : 1)), p = w;
            if (CheckCollisionPointRec(GetMousePosition(), c) && (at < 0 || fabsf(GetMousePosition().x - WX(w)) < fabsf(GetMousePosition().x - WX(at)))) at = w;
        }
        for (int w = old; w >= new; w--) if (wkS[i][w].n && (sp <= 30 || w == new || w == at)) DrawCircle((int)WX(w), (int)WY(w), 7 * U, (Color){24, 26, 32, 255}), DrawCircle((int)WX(w), (int)WY(w), 4.5f * U, w == at ? WHITE : C_ACCENT);
        if (at >= 0) { // what the mouse is nearest to
            const char *t = TextFormat("Week of %s:  level %.0f,  %d round%s", week_name(at), wkS[i][at].sum / wkS[i][at].n, wkS[i][at].n, wkS[i][at].n > 1 ? "s" : "");
            float w = tw(t, 20) + 28 * U, x = Clamp(WX(at) - w / 2, c.x + 8 * U, c.x + cw - w - 8 * U), y = WY(at) - 54 * U < c.y + 6 * U ? WY(at) + 18 * U : WY(at) - 54 * U;
            DrawRectangle((int)WX(at), (int)g.y, 1, (int)g.height, Fade(WHITE, 0.3f));
            rrect((Rectangle){x, y, w, 38 * U}, 9 * U, (Color){52, 56, 68, 255}), txt(t, x + 14 * U, y + 9 * U, 20, C_TEXT);
        }
#undef WX
#undef WY
    }
}
static void downloads_screen(int W, int H) {
    (void)H;
    if (ndl < 0) dli = calloc(30, sizeof *dli), ndl = catalog_parse((const char *)cat_txt, (int)(cat_txt_end - cat_txt), dli, 30);
    float x0 = W * 0.05f;
    txt("Downloads", x0, 40 * U, 64, C_TEXT);
    txt("Free models from the internet. Download, then Use. Add more in data/catalog.txt", x0, 112 * U, 22, C_MUTED);
    if (button(96, "Back", W - x0 - 180 * U, 48 * U, 180 * U, 0) || IsKeyPressed(KEY_ESCAPE)) { go(MENU); return; }
    if (dlJob != -1 && !dlBusy) { // a job just ended
        int j = dlJob;
        dlJob = -1;
        if (j >= 0 && dlFail) snprintf(dlMsg, sizeof dlMsg, "%s: %d of %d files failed. Check the connection and try again", dli[j].name, dlFail, dlTotal);
        else if (j >= 0) dl_use(&dli[j]);
    }
    if (!thumbsAsked && !dlBusy) { // thumbnails: one job for every missing one
        static char spec[8192];
        int n = 0;
        spec[0] = 0;
        for (int i = 0; i < ndl; i++)
            if (dli[i].thumb[0] && !FileExists(TextFormat("downloads/thumbs/%s.png", dli[i].id)) && strlen(spec) + strlen(dli[i].thumb) + 96 < sizeof spec) strcat(spec, TextFormat("%sdownloads/thumbs/%s.png=%s", n++ ? " " : "", dli[i].id, dli[i].thumb));
        thumbsAsked = 1;
        if (n && dl_start(spec)) dlJob = -2;
    }
    if (*dlMsg) txt(dlMsg, x0, 146 * U, 22, C_GOLD);
    if (!ndl) txt("data/catalog.txt lists nothing", x0, 200 * U, 26, C_TEXT);
    float cw = 330 * U, chh = 340 * U, gap = 22 * U, y0 = 190 * U;
    int cols = (int)fmaxf(1, (W - 2 * x0 + gap) / (cw + gap));
    for (int i = 0; i < ndl; i++) {
        DlItem *d = &dli[i];
        Rectangle r = {x0 + (i % cols) * (cw + gap), y0 + (i / cols) * (chh + gap), cw, chh};
        panel(r, 0.7f);
        Rectangle th = {r.x + 14 * U, r.y + 14 * U, r.width - 28 * U, 180 * U};
        const char *tp = TextFormat("downloads/thumbs/%s.png", d->id);
        if (!d->texTried && dlJob != -2 && FileExists(tp)) d->texTried = 1, d->tex = LoadTexture(tp), SetTextureFilter(d->tex, TEXTURE_FILTER_BILINEAR);
        rrect(th, 10 * U, Fade(WHITE, 0.06f));
        if (d->tex.id) {
            float sc = fminf(th.width / d->tex.width, th.height / d->tex.height);
            DrawTextureEx(d->tex, (Vector2){th.x + (th.width - d->tex.width * sc) / 2, th.y + (th.height - d->tex.height * sc) / 2}, 0, sc, WHITE);
        } else ctxt(dlJob == -2 ? "Loading picture..." : "No picture", th.x + th.width / 2, th.y + th.height / 2 - 12 * U, 20, C_MUTED);
        rrect((Rectangle){th.x + 8 * U, th.y + 8 * U, tw(DL_LABEL[d->kind], 16) + 16 * U, 24 * U}, 6 * U, Fade(BLACK, 0.6f)), txt(DL_LABEL[d->kind], th.x + 16 * U, th.y + 11 * U, 16, C_TEXT);
        txt(d->name, r.x + 16 * U, th.y + th.height + 10 * U, 26, C_TEXT);
        txt(d->credit, r.x + 16 * U, th.y + th.height + 42 * U, 16, C_MUTED);
        int have = FileExists(dl_main(d)), inUse = have && !strcmp(usePath[d->kind], dl_main(d)) && (d->kind == 0 ? S.rifleModel == 2 : d->kind == 1 ? S.sniperModel == 1 : S.customMap);
        float by = r.y + r.height - 60 * U, bw = r.width - 32 * U;
        if (dlJob == i) {
            rrect((Rectangle){r.x + 16 * U, by + 8 * U, bw, 34 * U}, 17 * U, Fade(WHITE, 0.1f));
            rrect((Rectangle){r.x + 16 * U, by + 8 * U, fmaxf(34 * U, bw * dlDone / fmaxf(dlTotal, 1)), 34 * U}, 17 * U, C_ACCENT);
            ctxt(TextFormat("Downloading %d / %d", dlDone, dlTotal), r.x + r.width / 2, by + 13 * U, 20, WHITE);
        } else if (inUse) ctxt("In use", r.x + r.width / 2, by + 13 * U, 24, C_ACCENT);
        else if (button(130 + i, have ? "Use" : dlBusy ? "Wait..." : "Download", r.x + 16 * U, by, bw, have) && !dlBusy) {
            if (have) dl_use(d);
            else {
                static char spec[16384];
                spec[0] = 0;
                for (const char *t = d->files; *t;) { // "file=url ..." becomes "downloads/<id>/file=url ..."
                    size_t n = strcspn(t, " ");
                    if (n && strlen(spec) + n + 80 < sizeof spec) strcat(spec, TextFormat("%sdownloads/%s/%.*s", spec[0] ? " " : "", d->id, (int)n, t));
                    t += n, t += strspn(t, " ");
                }
                if (dl_start(spec)) dlJob = i, *dlMsg = 0;
            }
        }
    }
}

// ---------- home: TV-app style. Live 3D scene behind, hero for the selected mode, playlist row of cards ----------
static Color amb = {0, 120, 255, 255}; // ambient glow, eases to the selected mode's color
static int menu_tab(int m) { return FNM(m) ? 2 : MAPMODE(m); } // home tabs: aim drills, combat on the maps, Fortnite
static int lastOf[3] = {0, SITE, CREATIVE}; // the mode each tab opens with
static float modeT = -9;
static void select_mode(int m) {
    lastOf[menu_tab(m)] = m;
    if (m == S.mode) return;
    S.mode = m, modeT = (float)GetTime(), layout(modeT - 1), memset(bots, 0, sizeof bots); // 12 bots of a deathmatch are too many for the ten players of 5v5
    ui(sTick);
}
#define DEMO_EYE ((Vector3){18, 4.5f, 20})
#define DEMO_PITCH -12
static void demo_build(void) {
    static const Piece P[] = { // a two-story box with a ramp up to it
        {P_RAMP, 0, 0, -1, -3, 0}, {P_WALL, 0, 1, 0, -2, 0, 0x10}, {P_WALL, 0, 1, 0, -3, 0}, {P_WALL, 0, 0, 1, -3, 0}, {P_FLOOR, 0, 0, 0, -3, 1}, {P_WALL, 1, 1, 1, -2, 0, 0x12},
        {P_WALL, 1, 1, 1, -3, 0}, {P_WALL, 1, 0, 2, -3, 0}, {P_FLOOR, 0, 0, 1, -3, 1}, {P_WALL, 2, 1, 1, -2, 1, 0x10}, {P_WALL, 2, 0, 2, -3, 1}, {P_WALL, 2, 1, 1, -3, 1}, {P_CONE, 2, 0, 1, -3, 2}};
    npc = 0, demoB = 1;
    for (int i = 0; i < (int)(sizeof P / sizeof *P); i++) pcs[npc] = P[i], pcs[npc++].t = -999;
}
static Body demo_body(void) { return (Body){{-0.6f, 0, -9.5f}, {0}, {-0.6f, EYE, -9.5f}, 25, 4, 0, 0, 0, 0, S.knife, {70, 78, 64, 255}, {40, 150, 255, 255}}; }
static RenderTexture modeRT[NM];
static void render_mode_art(int m, int camLoc, int pw, int ph) { // the soldiers on a combat card, drawn once per size
    if (modeRT[m].texture.width == pw && modeRT[m].texture.height == ph) return;
    if (modeRT[m].id) UnloadRenderTexture(modeRT[m]);
    modeRT[m] = LoadRenderTexture(pw, ph), SetTextureFilter(modeRT[m].texture, TEXTURE_FILTER_BILINEAR);
    static const struct { int m; float x, z, yaw, duck; int wep, run; } A[] = {
        {SITE, 0, 0, 158, 0, 0, 0}, {ARENA, -0.55f, 0.3f, 128, 0, 1, 0}, {ARENA, 0.7f, -1.6f, 215, 0, 1, 0}, {DM, 0, 0.4f, 170, 0, 0, 1}, {DM, -0.95f, -2, 150, 0, 0, 1}, {DM, 1, -2.6f, 200, 0, 0, 1},
        {BOMB, 0, 0.2f, 150, 1, 0, 0}, {PEEK, 0.35f, 0, 176, 0, 0, 0}, {SOUND, 0, 0, 35, 0, 2, 1}, {PREFIRE, 0, 0, 178, 0, 3, 0}, {LINEUP, 0.2f, 0.1f, 205, 0, 1, 0}, {RANGE, 0, 0.3f, 180, 0, 2, 0}, {RANGE, -1.1f, -2, 172, 0, 2, 0}, {RANGE, 1.2f, -3.2f, 188, 0, 2, 0}, {MATCH, -0.75f, 0.3f, 165, 0, 0, 1}, {MATCH, 0.1f, -0.9f, 180, 0, 0, 1}, {MATCH, 0.95f, 0.2f, 195, 0, 1, 1},
        {TAC, 0, 0.9f, 180, 0, 0, 1}, {TAC, -0.8f, 0, 172, 0, 0, 1}, {TAC, 0.8f, 0, 188, 0, 3, 1}, {TAC, -1.6f, -1, 165, 0, 1, 1}, {TAC, 1.6f, -1, 195, 0, 0, 1}};
    float zero = 0, f4[4] = {0};
    SetShaderValue(sh, siteLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, shOnLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, headLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, flashLoc, f4, SHADER_UNIFORM_VEC4);
    Camera3D c = {{0, 1.9f, 5.2f}, {0, 1.45f, 0}, {0, 1, 0}, 36, CAMERA_PERSPECTIVE};
    SetShaderValue(sh, camLoc, &c.position, SHADER_UNIFORM_VEC3);
    BeginTextureMode(modeRT[m]), ClearBackground(BLANK), BeginMode3D(c);
    for (int i = 0; i < (int)(sizeof A / sizeof *A); i++) {
        if (A[i].m != m) continue;
        Vector3 p = {A[i].x, 0, A[i].z};
        Body b = {p, Vector3Scale(forward_dir(A[i].yaw, 0), A[i].run * 4.0f), {p.x, EYE * (1 - 0.28f * A[i].duck), p.z}, A[i].yaw, 0, A[i].duck, 2 + i, A[i].wep, 0, 2, {92, 98, 112, 255}, MODES[m].b};
        fitI = i, draw_body(&b, 0.3f * i, 2), fitI = 0;
    }
    if (m == LINEUP) for (int i = 0; i < 14; i++) ball((Vector3){-0.1f - 0.13f * i, 1.75f + 0.17f * i - 0.0135f * i * i, 0.7f}, i == 13 ? 0.13f : 0.035f, i == 13 ? MODES[m].b : WHITE); // the path of a throw
    if (m == PEEK) box((Vector3){-1.35f, 1.5f, 0.6f}, (Vector3){2.2f, 3.6f, 0.5f}, (Color){70, 78, 96, 255}); // steps out from behind a wall
    EndMode3D(), EndTextureMode();
}
static Body match_body(int i, float now, Vector3 eye) { // faces you once it sees you, else where it walks or where you were last
    Bot *b = &bots[i];
    Vector3 h = bot_head(b, now), h1 = bot_head(b, now + 0.05f), t = b->seen ? eye : tm.t > 0 ? tm.at : eye, d = {t.x - h.x, 0, t.z - h.z};
    int go = b->walk && b->moving;
    float yw = go && !b->seen ? 180 - b->face * RAD2DEG : atan2f(d.x, -d.z) * RAD2DEG;
    Vector3 v = go ? Vector3Scale((Vector3){sinf(b->face), 0, cosf(b->face)}, b->plan == 3 || bombT ? 4.4f : 2.4f) : Vector3Scale(Vector3Subtract(h1, h), 20);
    return (Body){{h.x, b->p.y, h.z}, v, h, yw, b->seen ? atan2f(eye.y - h.y, hypotf(d.x, d.z)) * RAD2DEG : 0, 0, go ? b->ph : now * 2 + b->phase, !tb[i].rifle, 0, -1, WHITE, WHITE};
}
static int pill(int id, const char *label, float x, float y, int primary, int play) { // rounded pill button, returns click
    float w = tw(label, 30) + (play ? 92 : 64) * U;
    Rectangle r = {x, y, w, 64 * U};
    int over = hover_track(id, r);
    float h = hov[id];
    Color bg = FNITE ? (Color){255, 214, 10, 255} : C_MAIN;
    rrect(r, r.height / 2, primary ? ColorBrightness(bg, 0.15f * h) : Fade(WHITE, 0.12f + 0.1f * h));
    Color tc = primary && FNITE ? (Color){10, 10, 14, 255} : C_TEXT;
    float tx = r.x + 32 * U;
    if (play) DrawTriangle((Vector2){tx, r.y + 20 * U}, (Vector2){tx, r.y + 44 * U}, (Vector2){tx + 20 * U, r.y + 32 * U}, tc), tx += 34 * U;
    txt(label, tx, r.y + 15 * U, 30, tc);
    return over && LPRESS ? ui(sTick), 1 : 0;
}
static void piece_icon(int t, float x, float y, float k, float a), edit_icon(float x, float y, float k); // below
static void card(int i, Rectangle r, float f, int on) { // f = hover 0..1, on: the mode Play starts
    const Mode *M = &MODES[i];
    r.y -= 6 * U * f;
    rrect(r, 16 * U, ColorLerp(ColorLerp((Color){22, 25, 34, 255}, M->a, 0.42f), M->a, 0.55f * f));
    BeginScissorMode((int)r.x, (int)r.y, (int)r.width, (int)r.height);
    Vector2 o = {r.x + r.width * 0.68f, r.y + r.height * (MAPMODE(i) ? 0.45f : 0.36f)};
    DrawCircleGradient((int)o.x, (int)o.y, fminf(r.height, r.width) * 0.8f, Fade(M->b, 0.45f + 0.35f * f), Fade(M->b, 0)); // light behind the art
    for (int k = 0; k < M->n; k++) { // the mode's targets as art
        static const float SLOT[6][2] = {{0.5f, 0.26f}, {0.73f, 0.18f}, {0.63f, 0.5f}, {0.86f, 0.44f}, {0.41f, 0.54f}, {0.92f, 0.14f}};
        int sl = (k + i) % 6;
        Vector2 p = M->n == 1 ? o : (Vector2){r.x + r.width * SLOT[sl][0], r.y + r.height * SLOT[sl][1]};
        float rad = M->r * 56 * U;
        if (i == 4 || i == 7) for (int j = 1; j < 14; j++) DrawCircleV((Vector2){p.x - j * 9 * U, p.y + sinf(j * 0.45f) * 10 * U}, rad * (1 - j / 16.0f) * 0.5f, Fade(WHITE, 0.25f * (1 - j / 14.0f)));
        if (i == 5) DrawRing(p, rad * 1.5f, rad * 1.5f + 3 * U, 0, 360, 48, Fade(WHITE, 0.5f));
        DrawCircleV(p, rad * 1.35f, Fade(WHITE, 0.16f));
        DrawCircleV(p, rad, Fade(WHITE, 0.92f));
    }
    if (i == SPRAY) { int n; const Vector2 *q = spray_path(&n); for (int j = 0; j < n; j++) DrawCircleV((Vector2){o.x + q[j].x * 5.5f * U, o.y + (5.8f - q[j].y) * 5.5f * U}, 4 * U, Fade(WHITE, 0.95f - 0.02f * j)); }
    if (FNM(i)) { // Fortnite: blueprints for art
        float k = fminf(r.height * 0.2f, r.width * 0.13f);
        o.x = r.x + r.width * (i == CREATIVE || i == CLIMB ? 0.6f : 0.68f);
        if (i == CREATIVE) piece_icon(P_WALL, o.x - 1.15f * k, o.y, k, 1), piece_icon(P_CONE, o.x + 1.15f * k, o.y, k, 1);
        else if (i == COURSE) for (int j = 2; j >= 0; j--) edit_icon(o.x + (0.5f - j) * 1.3f * k, o.y - j * 0.16f * k, (1.5f - 0.3f * j) * k);
        else if (i == BOXF) piece_icon(P_WALL, o.x, o.y + 0.45f * k, k, 1), piece_icon(P_CONE, o.x, o.y - 0.85f * k, k, 1);
        else if (i == EDSH) DrawCircleV((Vector2){o.x, o.y + 0.28f * k}, 0.62f * k, Fade(C_RED, 0.95f)), DrawCircleV((Vector2){o.x, o.y + 0.28f * k}, 0.26f * k, WHITE), edit_icon(o.x, o.y, 1.7f * k);
        else for (int j = 0; j < 3; j++) piece_icon(P_RAMP, o.x + (j - 1) * 1.1f * k, o.y + (1 - j) * 0.75f * k, 0.75f * k, 1);
    }
    if (modeRT[i].id) {
        Texture t = modeRT[i].texture;
        float w = r.height * t.width / t.height * (1 + 0.04f * f), h = r.height * (1 + 0.04f * f);
        DrawTexturePro(t, (Rectangle){0, 0, (float)t.width, (float)-t.height}, (Rectangle){r.x + (r.width - w) / 2, r.y + (r.height - h) / 2, w, h}, (Vector2){0, 0}, 0, WHITE);
    }
    DrawRectangleGradientV((int)r.x, (int)(r.y + r.height * 0.45f), (int)r.width + 1, (int)(r.height * 0.55f) + 1, Fade((Color){8, 9, 14, 255}, 0), Fade((Color){8, 9, 14, 255}, 0.82f));
    EndScissorMode();
    float sz = fminf(30, 30 * (r.width - 36 * U) / tw(M->name, 30)); // long names shrink to the card
    txt(M->name, r.x + 18 * U, r.y + r.height - 66 * U, sz, WHITE);
    txt(M->tag, r.x + 19 * U, r.y + r.height - 32 * U, 17, Fade(WHITE, 0.6f));
    const char *b = S.best[i] ? TextFormat("%d", S.best[i]) : "", *rk = S.best[i] ? rank_name(i, S.best[i]) : "";
    txt(b, r.x + r.width - 18 * U - tw(b, 20), r.y + r.height - 34 * U, 20, WHITE);
    txt(rk, r.x + 18 * U, r.y + 14 * U, 18, C_GOLD);
    if (on) rline(r, 16 * U, 3 * U, C_ACCENT);
    else if (f > 0.01f) rline(r, 16 * U, 2 * U, Fade(WHITE, 0.5f * f));
}
// ---------- inventory: one loadout slot per category, cards with a rarity stripe, turning 3D preview ----------
typedef struct { const char *name, *src; int rar; } Item;
static const Color RARITY[6] = {{176, 195, 217, 255}, {75, 105, 255, 255}, {136, 71, 255, 255}, {211, 44, 230, 255}, {235, 75, 75, 255}, {228, 174, 57, 255}};
static const char *RAR_NAMES[6] = {"Common", "Rare", "Epic", "Exotic", "Covert", "Special"};
static const char *CATS[7] = {"Rifle", "Pistol", "Knife", "Sniper", "Gloves", "Finish", "Primary"};
static const Item INV_RIFLE[3] = {{"M4 Carbine", "Red dot, rail handguard", 4}, {"AK-47", "Wood and blued steel", 4}, {"Custom Rifle", "From Downloads, or gun.glb next to the exe", 3}};
static const Item INV_RIFLE_V[5] = {{"Hush", "Silenced: faster, less kick, 30 rounds", 4}, {"Vandal", "One-tap at any range, 25 rounds", 4}, {"Custom Rifle", "From Downloads, or gun.glb next to the exe", 3}, {"Stag", "Single shots, two to the body, 12 rounds", 3}, {"Wasp", "Submachine gun: light, silenced, 30 rounds", 2}};
static const Item INV_PISTOL[2] = {{"9mm Silenced", "Quiet shot, almost no flash", 4}, {"9mm Pistol", "Polymer frame, steel slide", 3}};
static const Item INV_PISTOL_V[3] = {{"Moth", "Silenced: quiet shot, almost no flash", 4}, {"9mm Pistol", "Polymer frame, steel slide", 3}, {"Anvil", "Heavy: one to the head up to 30 m, 6 rounds", 4}};
static const Item INV_KNIFE[5] = {{"Karambit", "Claw blade, spins on its ring", 5}, {"Butterfly", "Channel handles, real flips", 5}, {"M9 Bayonet", "Saw back, F tosses it", 5}, {"Dagger", "Double edge, brass guard", 5}, {"Kukri", "Heavy forward-curved chopper", 5}};
static const Item INV_SNIPER[2] = {{"AWP", "Bolt action with scope and bipod", 5}, {"Custom Sniper", "From Downloads, or sniper.glb next to the exe", 3}};
static const Item INV_SNIPER_V[3] = {{"Heron", "Bolt action, square hooded scope", 5}, {"Custom Sniper", "From Downloads, or sniper.glb next to the exe", 3}, {"Kestrel", "Light and quick, one zoom, 5 rounds", 3}};
static const Item INV_GLOVES[3] = {{"Gloves", "Dark tactical gloves", 2}, {"Bare Hands", "Bare hands, jacket sleeve", 1}, {"Tan Gloves", "Desert gloves", 2}};
static const Item INV_FINISH[5] = {{"Factory", "The guns and knives as they come", 0}, {"Ivory", "Cream running into gold", 1}, {"Fade", "Pink running into blue, on metal too", 5}, {"Crimson", "Deep red anodized", 2}, {"Graphite", "Grey-blue, no wood. Default of the Valorant style", 1}};
static const Item INV_PRIMARY[3] = {{"Rifle", "Slot 1: full auto, learn the spray", 4}, {"Sniper", "Slot 1: one shot, bolt action", 5}, {"None", "No viewmodel, crosshair only", 0}};
static const Item *INV[7] = {INV_RIFLE, INV_PISTOL, INV_KNIFE, INV_SNIPER, INV_GLOVES, INV_FINISH, INV_PRIMARY};
static const int INV_N[2][7] = {{3, 2, 5, 2, 3, 5, 3}, {5, 3, 5, 3, 3, 5, 3}}, LOADOUT[7] = {6, 0, 3, 1, 2, 4, 5}; // loadout order, like CS2: what you carry, then the looks
static RenderTexture prevRT, thumbRT[7];
static int shotVar; // the shotgun has one model
static int *inv_var(int c) { return c == 0 ? &S.rifleModel : c == 1 ? &S.pistolModel : c == 2 ? &S.knife : c == 3 ? &S.sniperModel : c == 4 ? &S.hands : c == 5 ? &S.gunSkin : c == 6 ? &S.gun : &shotVar; }
static const char *inv_missing(int c, int i) { // custom slot without its file: say what to do
    if (c == 0 && i == 2 && !customName) return customError ? customError : "Not found: put gun.glb next to the exe";
    if (c == 3 && i == 1 && !snName) return snError ? snError : "Not found: put sniper.glb next to the exe";
    return NULL;
}
static void render_preview(RenderTexture *rt, int cat, int item, int camLoc, float now, int pw, int ph, float zoom) { // draws one item of a slot into rt
    if (rt->texture.width != pw || rt->texture.height != ph) {
        if (rt->id) UnloadRenderTexture(*rt);
        *rt = LoadRenderTexture(pw, ph), SetTextureFilter(rt->texture, TEXTURE_FILTER_BILINEAR);
    }
    if (cat == 6) { // primary: show that gun with its model, or nothing
        if (item == 2) { BeginTextureMode(*rt), ClearBackground(BLANK), EndTextureMode(); return; }
        cat = item ? 3 : 0, item = *inv_var(cat);
    }
    Settings keep = S;
    int kw = wep;
    float ky = yaw, kp = pitch, ki = inspT, kd = drawT, ksw = swingT, kk = kick, km = moveFrac, kj = jumpH, kt = vmTilt, kl = landT, kb = boltT;
    Vector2 ks = sway;
    int kg[5];
    memcpy(kg, gk, sizeof gk), *inv_var(cat) = item;
    if (VAL && !cat && item != 2) S.recoilPat = (int[]){1, 0, 0, 2, 3}[item];
    gk[0] = S.recoilPat, gk[1] = S.pistolModel == 2, gk[3] = S.sniperModel == 2;
    wep = cat == 7 ? 4 : cat < 4 ? cat : 0;
    yaw = pitch = kick = moveFrac = jumpH = vmTilt = boltT = 0, inspT = drawT = swingT = landT = -9, sway = (Vector2){0, 0};
    preview = cat != 4, vmSpin = iconPass ? -90 : 90 + 35 * sinf(now * 0.7f); // gloves: first-person view so the hands show
    float zero = 0, f4[4] = {0};
    SetShaderValue(sh, siteLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, headLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, flashLoc, f4, SHADER_UNIFORM_VEC4);
    float half = cat == 3 || cat == 7 ? 0.5f : cat == 0 || cat == 5 ? 0.45f : cat == 2 ? 0.13f : 0.2f, d = fmaxf(half / (tanf(18 * DEG2RAD) * pw / ph), half * 1.6f) / zoom; // HUD icons: guns to scale, custom models by guess
    int custom = (cat == 0 && item == 2 && customName) || (cat == 3 && item == 1 && snName);
    if (!iconPass && preview && !custom) { BoundingBox b = wp_box(); d = 0.36f * fmaxf((b.max.z - b.min.z) * ph / pw, b.max.y - b.min.y) / tanf(18 * DEG2RAD) + 0.05f; } // the whole weapon fits the panel, with a fifth to spare
    Camera3D c = preview ? (Camera3D){{0, 0.02f, d}, {0, 0, 0}, {0, 1, 0}, 36, CAMERA_PERSPECTIVE}
                         : (Camera3D){{0, 0, 0}, {0.1f, -0.14f, -0.5f}, {0, 1, 0}, 37, CAMERA_PERSPECTIVE};
    SetShaderValue(sh, camLoc, &c.position, SHADER_UNIFORM_VEC3);
    BeginTextureMode(*rt);
    ClearBackground(BLANK);
    BeginMode3D(c);
    draw_gun((Vector3){0, 0, 0}, now, 0);
    EndMode3D();
    EndTextureMode();
    memcpy(gk, kg, sizeof gk), S = keep, wep = kw, yaw = ky, pitch = kp, inspT = ki, drawT = kd, swingT = ksw, kick = kk, moveFrac = km, jumpH = kj, vmTilt = kt, landT = kl, boltT = kb, sway = ks, preview = 0;
}
static int item_of(int g) { // the loadout item of a gun number
    int w = g & 7, k = g >> 3;
    return !VAL || w == 2 || w == 4 ? *inv_var(w == 4 ? 7 : w) : w == 0 ? S.rifleModel == 2 && customName && k < 2 ? 2 : (int[]){1, 0, 3, 4}[k] : k ? 2 : w == 1 ? S.pistolModel & 1 : S.sniperModel == 1;
}
static Vector2 invPv = {400, 600}, invTh = {300, 200}; // preview panel / loadout thumbnail size, from the last frame's layout
static void inv_leave(void) { save_settings(), fix_prim(), go(invReturn); }
static void loadout_screen(int W, int H) { // CS2-style overview: a card per slot with the equipped item turning in it; click to change
    float x0 = W * 0.05f, y0 = 150 * U, gap = 22 * U, cw = (W - 2 * x0 - 3 * gap) / 4, ch = (H - y0 - 60 * U - gap) / 2;
    txt("Loadout", x0, 40 * U, 64, C_TEXT);
    txt("Click a slot to change it. ESC to go back.", x0, 112 * U, 22, C_MUTED);
    if (button(96, "Back", W - x0 - 180 * U, 48 * U, 180 * U, 0) || IsKeyPressed(KEY_ESCAPE)) { inv_leave(); return; }
    invTh = (Vector2){cw, ch - 96 * U};
    for (int i = 0; i < 7; i++) {
        int c = LOADOUT[i], over = hover_track(89 + i, (Rectangle){x0 + (i % 4) * (cw + gap), y0 + (i / 4) * (ch + gap), cw, ch});
        float h = hov[89 + i];
        const Item *it = &INV[c][*inv_var(c)];
        Rectangle r = {x0 + (i % 4) * (cw + gap), y0 + (i / 4) * (ch + gap) - 4 * U * h, cw, ch};
        rrect(r, 14 * U, ColorLerp((Color){30, 32, 40, 235}, (Color){44, 47, 58, 245}, h));
        DrawRectangleGradientV((int)r.x, (int)(r.y + r.height * 0.4f), (int)r.width, (int)(r.height * 0.6f - 8 * U), Fade(RARITY[it->rar], 0), Fade(RARITY[it->rar], 0.22f + 0.1f * h));
        rrect((Rectangle){r.x, r.y + r.height - 8 * U, r.width, 8 * U}, 4 * U, RARITY[it->rar]);
        if (h > 0.01f) rline(r, 14 * U, 2.5f * U, Fade(C_ACCENT, h));
        txt(TextToUpper(CATS[c]), r.x + 18 * U, r.y + 14 * U, 18, C_MUTED);
        if (thumbRT[i].id) {
            float sc = fminf(r.width / thumbRT[i].texture.width, (r.height - 96 * U) / thumbRT[i].texture.height);
            DrawTexturePro(thumbRT[i].texture, (Rectangle){0, 0, (float)thumbRT[i].texture.width, (float)-thumbRT[i].texture.height}, (Rectangle){r.x + (r.width - thumbRT[i].texture.width * sc) / 2, r.y + 40 * U, thumbRT[i].texture.width * sc, thumbRT[i].texture.height * sc}, (Vector2){0, 0}, 0, WHITE);
        }
        txt(it->name, r.x + 18 * U, r.y + r.height - 52 * U, 26, RARITY[it->rar]);
        if (over && LPRESS) invCat = c, invHover = -1, ui(sTick);
    }
    Rectangle r = {x0 + 3 * (cw + gap), y0 + ch + gap, cw, ch}; // 8th cell: what the slots mean
    rline(r, 14 * U, 1.5f * U, Fade(WHITE, 0.12f));
    txt("1  Primary", r.x + 18 * U, r.y + 20 * U, 22, C_TEXT), txt("2  Pistol", r.x + 18 * U, r.y + 52 * U, 22, C_TEXT), txt("3  Knife", r.x + 18 * U, r.y + 84 * U, 22, C_TEXT);
    txt("Bomb Plant: buy the primary", r.x + 18 * U, r.y + 126 * U, 18, C_MUTED);
    txt("Finish paints guns and knives", r.x + 18 * U, r.y + 150 * U, 18, C_MUTED);
}
static void inventory_screen(int W, int H) {
    INV[0] = VAL ? INV_RIFLE_V : INV_RIFLE, INV[1] = VAL ? INV_PISTOL_V : INV_PISTOL, INV[3] = VAL ? INV_SNIPER_V : INV_SNIPER;
    if (invCat < 0) { loadout_screen(W, H); return; }
    float x0 = W * 0.05f, y0 = 150 * U, now = (float)GetTime();
    txt(CATS[invCat], x0, 40 * U, 64, C_TEXT);
    txt("Click an item to equip it. ESC: back to the loadout.", x0, 112 * U, 22, C_MUTED);
    if (button(96, "< Loadout", W - x0 - 180 * U, 48 * U, 180 * U, 0) || IsKeyPressed(KEY_ESCAPE)) { invCat = -1, save_settings(); return; }
    for (int j = 0; j < 7; j++) { // slots, with the equipped item under each name
        int i = LOADOUT[j];
        Rectangle r = {x0, y0 + j * 84 * U, 250 * U, 74 * U};
        int over = hover_track(81 + j, r);
        rrect(r, 14 * U, i == invCat ? Fade(WHITE, 0.16f) : Fade(WHITE, 0.05f + 0.06f * hov[81 + j]));
        if (i == invCat) rrect((Rectangle){r.x, r.y + 14 * U, 5 * U, r.height - 28 * U}, 3 * U, C_ACCENT);
        txt(CATS[i], r.x + 22 * U, r.y + 10 * U, 28, C_TEXT);
        const Item *eq = &INV[i][*inv_var(i)];
        txt(eq->name, r.x + 22 * U, r.y + 42 * U, 20, RARITY[eq->rar]);
        if (over && LPRESS && i != invCat) invCat = i, ui(sTick);
    }
    float gx = x0 + 290 * U, cw = 250 * U, chh = 170 * U, gap = 20 * U;
    int hv = -1;
    for (int i = 0; i < INV_N[S.style][invCat]; i++) { // item cards, 2 per row
        const Item *it = &INV[invCat][i];
        Rectangle r = {gx + (i % 2) * (cw + gap), y0 + (i / 2) * (chh + gap), cw, chh};
        int over = hover_track(73 + i, r), eq = *inv_var(invCat) == i;
        float h = hov[73 + i];
        Rectangle rr = {r.x, r.y - 4 * U * h, r.width, r.height}; // lifts on hover
        rrect(rr, 14 * U, ColorLerp((Color){30, 32, 40, 235}, (Color){44, 47, 58, 245}, h));
        DrawRectangleGradientV((int)rr.x, (int)(rr.y + rr.height * 0.45f), (int)rr.width, (int)(rr.height * 0.55f - 8 * U), Fade(RARITY[it->rar], 0), Fade(RARITY[it->rar], 0.28f));
        rrect((Rectangle){rr.x, rr.y + rr.height - 8 * U, rr.width, 8 * U}, 4 * U, RARITY[it->rar]); // rarity stripe
        if (eq) rline(rr, 14 * U, 2.5f * U, C_ACCENT);
        txt(it->name, rr.x + 18 * U, rr.y + 16 * U, 28, C_TEXT);
        txt(RAR_NAMES[it->rar], rr.x + 18 * U, rr.y + 50 * U, 18, RARITY[it->rar]);
        const char *miss = inv_missing(invCat, i);
        txt(miss ? "File not found" : it->src, rr.x + 18 * U, rr.y + rr.height - 44 * U, 16, miss ? C_RED : C_MUTED);
        if (eq) {
            Rectangle b = {rr.x + rr.width - 112 * U, rr.y + 14 * U, 96 * U, 26 * U};
            rrect(b, 13 * U, C_ACCENT), ctxt("EQUIPPED", b.x + b.width / 2, b.y + 4 * U, 16, WHITE);
        }
        if (over) hv = i;
        if (over && LPRESS && !eq) *inv_var(invCat) = i, S.recoilPat = VAL && !invCat && i != 2 ? (int[]){1, 0, 0, 2, 3}[i] : S.recoilPat, ui(sTick), load_custom_gun(), save_settings();
    }
    invHover = hv;
    // preview of the hovered (else equipped) item
    int sel = hv >= 0 ? hv : *inv_var(invCat);
    const Item *it = &INV[invCat][sel];
    Rectangle pv = {gx + 2 * (cw + gap) + 10 * U, y0, W - x0 - (gx + 2 * (cw + gap) + 10 * U), H - y0 - 90 * U};
    rrect(pv, 18 * U, Fade((Color){20, 22, 28, 255}, 0.8f));
    invPv = (Vector2){pv.width, pv.height - 120 * U};
    DrawCircleGradient((int)(pv.x + pv.width / 2), (int)(pv.y + pv.height * 0.45f), pv.width * 0.5f, Fade(RARITY[it->rar], 0.22f), Fade(RARITY[it->rar], 0));
    if (prevRT.id) {
        float s = fminf(pv.width / prevRT.texture.width, (pv.height - 120 * U) / prevRT.texture.height);
        Rectangle d = {pv.x + (pv.width - prevRT.texture.width * s) / 2, pv.y + 10 * U, prevRT.texture.width * s, prevRT.texture.height * s};
        DrawTexturePro(prevRT.texture, (Rectangle){0, 0, (float)prevRT.texture.width, (float)-prevRT.texture.height}, d, (Vector2){0, 0}, 0, WHITE);
    }
    txt(it->name, pv.x + 30 * U, pv.y + pv.height - 110 * U, 44, C_TEXT);
    rrect((Rectangle){pv.x + 30 * U, pv.y + pv.height - 56 * U, 60 * U, 6 * U}, 3 * U, RARITY[it->rar]);
    const char *miss = inv_missing(invCat, sel);
    txt(miss ? miss : TextFormat("%s   /   %s", RAR_NAMES[it->rar], it->src), pv.x + 104 * U, pv.y + pv.height - 66 * U, 20, miss ? C_RED : C_MUTED);
    (void)now;
}
static void map_chips(float x, float y) { // pick the map right on the home screen (same setting as Settings > Training > Map)
    txt("MAP", x, y + 10 * U, 18, C_MUTED);
    x += 60 * U;
    for (int k = 0; MAP_ORDER[VAL][k] >= 0; k++) {
        int i = MAP_ORDER[VAL][k];
        if (S.mode == TAC && i < VMAPS) continue; // big ones only
        Rectangle r = {x, y, tw(MAP_NAMES[i], 22) + 26 * U, 40 * U};
        int over = hover_track(HMAP + i, r), on = S.siteMap == i;
        rrect(r, r.height / 2, on ? Fade(WHITE, 0.9f) : Fade(WHITE, 0.08f + 0.1f * hov[HMAP + i]));
        ctxt(MAP_NAMES[i], r.x + r.width / 2, r.y + 8 * U, 22, on ? (Color){10, 10, 14, 255} : C_TEXT);
        if (over && LPRESS && !on) S.siteMap = i, ui(sTick), save_settings();
        x += r.width + 6 * U;
    }
}
static Vector2 modeCard = {240, 430}; // size of a card, from the last frame
static void edit_icon(float x, float y, float k) { // a wall in edit view: nine tiles, a door taken out
    for (int t = 0; t < 9; t++) {
        Rectangle q = {x + (t % 3 - 1.5f) * k * 0.62f, y + (t / 3 - 1.5f) * k * 0.56f, k * 0.56f, k * 0.5f};
        if (t == 4 || t == 7) DrawRectangleLinesEx(q, 2 * U, Fade(WHITE, 0.5f)); else DrawRectangleRec(q, (Color){96, 170, 255, 235});
    }
}
static void build_card(int i, Rectangle r, float f) { // Fortnite tab: a piece and its key. i 4: editing
    static const char *N[5] = {"Wall", "Floor", "Ramp", "Cone", "Edit"};
    r.y -= 4 * U * f;
    rrect(r, 14 * U, ColorLerp((Color){20, 34, 66, 245}, (Color){34, 62, 124, 250}, f));
    float k = r.height * 0.3f, y = r.y + r.height / 2;
    if (i < 4) piece_icon(i, r.x + 24 * U + k, y, k, 1); else edit_icon(r.x + 24 * U + k, y, k);
    txt(N[i], r.x + 44 * U + 2 * k, y - 18 * U, 32, WHITE);
    const char *kn = key_name(S.bind[B_WALL + i]);
    float kw = fmaxf(40 * U, tw(kn, 24) + 20 * U);
    Rectangle kb = {r.x + r.width - 20 * U - kw, y - 20 * U, kw, 40 * U};
    rrect(kb, 8 * U, Fade(WHITE, 0.94f)), ctxt(kn, kb.x + kw / 2, kb.y + 8 * U, 24, (Color){16, 24, 44, 255});
    if (f > 0.01f) rline(r, 14 * U, 2 * U, Fade(WHITE, 0.5f * f)), txt("Change key", r.x + 44 * U + 2 * k, y + 16 * U, 17, Fade(C_GOLD, f));
}
static int menu_screen(int W, int H) { // returns 1 to quit
    static int hovM = -1, seen = -1; // the card under the mouse: the title shows it, Play and the room behind keep the chosen one
    static float seenT;
    static int ipEdit; // typing the 1v1 address
    int cat = menu_tab(S.mode), sel = hovM >= 0 && menu_tab(hovM) == cat ? hovM : S.mode, quit = 0, any = 0;
    const Mode *M = &MODES[sel];
    float dt = GetFrameTime(), x0 = fmaxf(48 * U, W * 0.045f), now = (float)GetTime();
    if (sel != seen) seen = sel, seenT = now;
    for (int i = 0; i < MODES[S.mode].n; i++) any |= alive[i];
    if (!any) layout(now - 1);
    amb = ColorLerp(amb, M->a, Clamp(dt * 4, 0, 1));
    if (cat < 2) DrawCircleGradient((int)(W * 0.7f), (int)(H * 0.42f), H * 0.75f, Fade(amb, 0.22f), Fade(amb, 0));
    DrawRectangleGradientH(0, 0, (int)(W * 0.6f), H, Fade(C_BG, cat == 2 ? 0.88f : 0.95f), Fade(C_BG, 0));
    DrawRectangleGradientV(0, (int)(H * 0.42f), W, (int)(H * 0.58f) + 1, Fade(C_BG, 0), C_BG);
    DrawRectangleGradientV(0, 0, W, (int)(150 * U), Fade(C_BG, 0.75f), Fade(C_BG, 0));
    if (cat < 2) DrawRectangle(0, 0, W, H, Fade(C_BG, 0.5f * THEME->clear.g / 255)); // bright arenas: dim the room so the text stays readable
    // top bar: logo, what to play, everything else
    txt("AIM", x0, 36 * U, 40, C_TEXT), txt("MASTER", x0 + tw("AIM", 40) + 4 * U, 36 * U, 40, C_ACCENT);
    static const char *TABS[3] = {"Aim Drills", "Combat", "Fortnite"}, *NAV[4] = {"Loadout", "Downloads", "Settings", "Quit"};
    float x = x0 + tw("AIMMASTER", 40) + 44 * U, bw = 12 * U;
    for (int i = 0; i < 3; i++) bw += tw(TABS[i], 26) + 48 * U;
    rrect((Rectangle){x, 30 * U, bw, 58 * U}, 29 * U, Fade((Color){40, 44, 56, 255}, 0.75f));
    x += 6 * U;
    for (int i = 0; i < 3; i++) {
        Rectangle r = {x, 36 * U, tw(TABS[i], 26) + 48 * U, 46 * U};
        int over = hover_track(HTABS + i, r);
        rrect(r, 23 * U, i == cat ? WHITE : Fade(WHITE, 0.14f * hov[HTABS + i]));
        ctxt(TABS[i], r.x + r.width / 2, r.y + 9 * U, 26, i == cat ? (Color){10, 10, 14, 255} : C_TEXT);
        if (over && LPRESS && i != cat) select_mode(lastOf[i]);
        x += r.width;
    }
    x = W - x0 + 18 * U;
    for (int i = 3; i >= 0; i--) {
        static const int NID[4] = {63, 128, 45, 46}; // hover slots
        Rectangle r = {x - tw(NAV[i], 24) - 36 * U, 36 * U, tw(NAV[i], 24) + 36 * U, 46 * U};
        int over = hover_track(NID[i], r);
        rrect(r, 23 * U, Fade(WHITE, 0.14f * hov[NID[i]]));
        ctxt(NAV[i], r.x + r.width / 2, r.y + 10 * U, 24, Fade(C_TEXT, 0.75f + 0.25f * hov[NID[i]]));
        if (over && LPRESS) { ui(sTick); if (i == 0) invReturn = MENU, invCat = -1, go(INVENTORY); else if (i == 1) go(DOWNLOADS); else if (i == 2) open_settings(MENU); else quit = 1; }
        x = r.x;
    }
    float mw = fminf(440 * U, W * 0.36f), rx = W - x0 - mw;
    media_player(rx, 112 * U, mw);
    if (cat < 2) { // the two games the guns, HUD and movement can follow
        const char *g[2] = {"CS2", "VALORANT"};
        float gx = x0 + 5 * U;
        rrect((Rectangle){x0, 116 * U, tw(g[0], 22) + tw(g[1], 22) + 78 * U, 48 * U}, 24 * U, Fade((Color){40, 44, 56, 255}, 0.7f));
        for (int i = 0; i < 2; i++) {
            Rectangle r = {gx, 121 * U, tw(g[i], 22) + 34 * U, 38 * U};
            int over = hover_track(157 + i, r);
            rrect(r, 19 * U, S.style == i ? C_ACCENT : Fade(WHITE, 0.14f * hov[157 + i]));
            ctxt(g[i], r.x + r.width / 2, r.y + 8 * U, 22, S.style == i && VAL ? (Color){10, 10, 14, 255} : C_TEXT);
            if (over && LPRESS && S.style != i) ui(sTick), set_style(i);
            gx += r.width;
        }
        txt("look, HUD, movement and guns", gx + 20 * U, 131 * U, 19, C_MUTED);
    } else rrect((Rectangle){x0, 121 * U, tw("THIRD PERSON BUILDING", 20) + 28 * U, 36 * U}, 8 * U, Fade(C_ACCENT, 0.9f)), txt("THIRD PERSON BUILDING", x0 + 14 * U, 129 * U, 20, WHITE);
    // the mode: name, facts, start
    float y = 174 * U, k = Clamp((now - seenT) / 0.3f, 0, 1), a = 1 - (1 - k) * (1 - k) * (1 - k), hx = x0 + (1 - a) * 26 * U, mx = hx; // slides in when it changes
    txt(M->name, hx - 4 * U, y, 112, Fade(C_TEXT, a));
    const char *meta[3] = {UNTIMED(sel) ? "NO LIMIT" : sel == MATCH || sel == TAC ? "FIRST TO 13" : TextFormat("%.0f SEC", RLENM(sel)), M->tag, sel == CREATIVE ? "SAME KEYS, GRID AND EDITS AS IN FORTNITE" : sel == LINEUP ? "YOUR THROWS ARE KEPT IN lineups.csv" : sel == DAILY ? TextFormat("TODAY BEST %d", S.dailyDay == today() ? S.dailyBest : 0) : S.best[sel] ? TextFormat("BEST %d   %s", S.best[sel], rank_name(sel, S.best[sel])) : "NOT PLAYED YET"};
    for (int i = 0; i < 3; i++) {
        if (i == 0) {
            Rectangle c = {mx, y + 128 * U, tw(meta[0], 22) + 20 * U, 32 * U};
            rline(c, 6 * U, 1.5f, Fade(C_TEXT, 0.6f * a));
            txt(meta[0], c.x + 10 * U, c.y + 5 * U, 22, Fade(C_TEXT, a));
            mx += c.width + 16 * U;
        } else {
            DrawCircleV((Vector2){mx, y + 144 * U}, 3 * U, Fade(C_MUTED, a));
            txt(meta[i], mx + 14 * U, y + 132 * U, 24, Fade(i == 2 ? C_GOLD : C_TEXT, a));
            mx += tw(meta[i], 24) + 34 * U;
        }
    }
    txt(M->desc, hx, y + 176 * U, 26, Fade(C_TEXT, 0.75f * a));
    float by = y + 226 * U;
    if (sel == ARENA) { // Host, or type the host's address and Join
        float jx = x0 + tw("Host", 30) + 110 * U;
        Rectangle f = {jx, by, 330 * U, 64 * U};
        if (pill(0, "Host", x0, by, 1, 1)) arena_start(NULL);
        if (clicked(f)) ipEdit = 1, typeId = 95, ui(sTick);
        else if (LPRESS && ipEdit) ipEdit = 0, typeId = -1;
        if (ipEdit) {
            int c, n = (int)strlen(joinIp);
            while ((c = GetCharPressed()))
                if (c > 32 && c < 127 && n < 60) joinIp[n++] = (char)c, joinIp[n] = 0;
            if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && n) joinIp[n - 1] = 0;
        }
        rrect(f, 32 * U, Fade(WHITE, ipEdit ? 0.18f : 0.1f));
        if (ipEdit) rline(f, 32 * U, 2, C_ACCENT);
        txt(*joinIp || ipEdit ? TextFormat("%s%s", joinIp, ipEdit && (int)(GetTime() * 2) % 2 ? "|" : "") : "Host address", f.x + 26 * U, f.y + 15 * U, 30, *joinIp || ipEdit ? C_TEXT : C_MUTED);
        if (pill(1, "Join", f.x + f.width + 16 * U, by, 0, 0) || (ipEdit && IsKeyPressed(KEY_ENTER))) ipEdit = 0, typeId = -1, arena_start(joinIp);
        if (now - msgT < 4) txt(msg, x0, by + 118 * U, 20, C_RED);
        else txt(TextFormat("Hosting uses UDP port %d. UPnP opens it on your router and closes it when you leave.", NET_PORT), x0, by + 118 * U, 19, C_MUTED);
    } else {
        if (ipEdit && S.mode != ARENA) ipEdit = 0, typeId = -1;
        if (pill(0, "Play", x0, by, 1, 1) || (typeId < 0 && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)))) select_mode(sel), start_round();
        float sx = x0 + tw("Play", 30) + 110 * U;
        const char *second = cat == 2 ? "Keys and settings" : "Warm-up";
        if (pill(150, second, sx, by, 0, 0)) { if (cat == 2) tab = T_FN, open_settings(MENU); else warm_go(0); }
        if (!UNTIMED(sel)) { // recent scores of this mode, newest right
            int top = 1;
            for (int i = 0; i < 8; i++) top = S.recent[sel][i] > top ? S.recent[sel][i] : top;
            float bx = sx + tw(second, 30) + 100 * U;
            txt(cat < 2 && hov[150] > 0.05f ? "Six drills, 30 s each, a level for every skill" : "RECENT", bx, by, 18, C_MUTED);
            for (int i = 0; i < 8; i++) {
                int sc = S.recent[sel][7 - i];
                float bh = fmaxf(3 * U, 38 * U * sc / top * a);
                rrect((Rectangle){bx + i * 14 * U, by + 64 * U - bh, 9 * U, bh}, 4 * U, i == 7 && sc ? M->b : Fade(WHITE, sc ? 0.3f : 0.08f));
            }
        }
    }
    if (cat == 1) map_chips(x0, by + 76 * U);
    Rectangle p = {rx, 232 * U, mw, 226 * U};
    panel(p, 0.8f);
    if (cat < 2) { // skill profile: a bar per skill, click one to train it
        int wk = weakest(skill, NSK);
        txt("SKILL PROFILE", p.x + 20 * U, p.y + 12 * U, 18, C_MUTED);
        const char *hint = wk < 0 ? "Play the warm-up to fill it" : "Progress per week  >";
        for (int i = 0; i < NSK; i++) if (wasOver[151 + i]) hint = "Click to train it";
        Rectangle hr = {p.x + p.width - 34 * U - tw(hint, 18), p.y + 6 * U, tw(hint, 18) + 28 * U, 30 * U};
        int go2 = wk >= 0 && hover_track(163, hr);
        rrect(hr, 15 * U, Fade(WHITE, wk >= 0 ? 0.14f * hov[163] : 0));
        txt(hint, hr.x + 14 * U, p.y + 12 * U, 18, wk >= 0 ? C_TEXT : C_MUTED);
        if (go2 && LPRESS) ui(sTick), load_hist(), go(PROGRESS);
        for (int i = 0; i < NSK; i++) {
            Rectangle r = {p.x + 8 * U, p.y + (40 + i * 30) * U, p.width - 16 * U, 28 * U};
            int over = hover_track(151 + i, r);
            float bx = p.x + 134 * U, bw = p.x + p.width - 74 * U - bx;
            rrect(r, 8 * U, Fade(WHITE, 0.08f * hov[151 + i]));
            txt(SK_NAMES[i], p.x + 20 * U, r.y + 3 * U, 22, i == wk ? C_RED : C_TEXT);
            rrect((Rectangle){bx, r.y + 10 * U, bw, 8 * U}, 4 * U, Fade(WHITE, 0.1f));
            if (skill[i] > 0) rrect((Rectangle){bx, r.y + 10 * U, fmaxf(8 * U, bw * skill[i] / 100), 8 * U}, 4 * U, i == wk ? C_RED : C_ACCENT);
            const char *v = skill[i] > 0 ? TextFormat("%.0f", skill[i]) : "-";
            txt(v, p.x + p.width - 20 * U - tw(v, 22), r.y + 3 * U, 22, C_TEXT);
            if (over && LPRESS) select_mode(SK_DRILL[i]), start_round();
        }
    } else { // what the build settings are now, click to change them
        int over = hover_track(151, p);
        if (hov[151] > 0.01f) rline(p, 18 * U, 2 * U, Fade(C_ACCENT, hov[151]));
        txt("YOUR SETUP", p.x + 20 * U, p.y + 12 * U, 18, C_MUTED), txt("Click to change", p.x + p.width - 20 * U - tw("Click to change", 18), p.y + 12 * U, 18, C_MUTED);
        const char *l[6] = {"Mouse sensitivity", "While building", "While editing", "Confirm edit", "Field of view", "Turn 360"};
        for (int i = 0; i < 6; i++) {
            const char *v = i == 0 ? TextFormat("%.1f %%", S.sens * FN_SENS) : i < 3 ? TextFormat("%.0f %%", 100 * (i == 1 ? S.sensB : S.sensE)) : i == 3 ? S.editRelease ? "On release" : key_name(S.bind[B_EDIT]) : i == 4 ? "80, as in Fortnite" : TextFormat("%.1f cm", cm360(S.sens, S.dpi));
            txt(l[i], p.x + 20 * U, p.y + (43 + i * 30) * U, 22, C_TEXT), txt(v, p.x + p.width - 20 * U - tw(v, 22), p.y + (43 + i * 30) * U, 22, (Color){176, 166, 255, 255});
        }
        if (over && LPRESS) tab = T_FN, ui(sTick), open_settings(MENU);
    }
    // the cards: a click plays (1v1: opens host / join)
    int list[NM], nl = 0, at = 0, cols, rows, was = hovM;
    for (int i = 0; i < NM; i++) if (menu_tab(i) == cat) at = i == S.mode ? nl : at, list[nl++] = i;
    cols = nl > 12 ? 7 : nl > 10 ? 6 : nl > 7 ? 5 : nl, rows = (nl + cols - 1) / cols;
    float gap = 16 * U, ry = 562 * U, kh = cat == 2 ? 104 * U : 0, cw = (W - 2 * x0 - (cols - 1) * gap) / cols, ch = (H - 66 * U - ry - (rows - 1) * gap - (kh ? kh + gap : 0)) / rows;
    for (int j = 0; kh && j < 5; j++) { // the build keys, under the Fortnite modes
        Rectangle r = {x0 + j * ((W - 2 * x0 - 4 * gap) / 5 + gap), ry + ch + gap, (W - 2 * x0 - 4 * gap) / 5, kh};
        int over = hover_track(HCARDS + 8 + j, r);
        build_card(j, r, hov[HCARDS + 8 + j]);
        if (over && LPRESS) tab = T_FN, ui(sTick), open_settings(MENU);
    }
    modeCard = (Vector2){cw, ch}, hovM = -1;
    for (int j = 0; j < nl; j++) {
        Rectangle r = {x0 + j % cols * (cw + gap), ry + j / cols * (ch + gap), cw, ch};
        int id = HCARDS + j, over = hover_track(id, r);
        card(list[j], r, hov[id], list[j] == S.mode);
        if (over && state == MENU) {
            hovM = list[j];
            if (LPRESS) { select_mode(list[j]); if (list[j] != ARENA) start_round(); }
        }
    }
    float whl = GetMouseWheelMove();
    int free = typeId < 0 && state == MENU; // not while typing the 1v1 address, nor in the frame a click started a round
    int step = !free ? 0 : IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || whl < 0 ? 1 : IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || whl > 0 ? -1 : rows > 1 && (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_S)) ? cols : 0;
    if (step) select_mode(list[(at + nl + step) % nl]);
    if (step || (was >= 0 && !Vector2Length(GetMouseDelta()) && seen == S.mode)) hovM = was == hovM && !step ? hovM : -1; // the keyboard takes the title back from a resting mouse
    if (free && IsKeyPressed(KEY_TAB)) select_mode(lastOf[(cat + 1) % 3]);
    int rounds = 0;
    for (int i = 0; i < NM; i++) rounds += S.plays[i];
    txt("ENTER  play     ARROWS  pick a mode     TAB  next tab     F11  fullscreen", x0, H - 42 * U, 19, Fade(C_MUTED, 0.8f));
    static const char *GN[3] = {"VAL", "CS2", "FORTNITE"};
    const char *st = TextFormat("%s sens %.3g   %.1f cm/360   FOV %.0f      %d rounds, %.0f min trained      %s", GN[S.sensCs], S.sens * SENS_K[S.sensCs], cm360(S.sens, S.dpi), S.fov, rounds, S.trained / 60, VERSION);
    txt(st, W - x0 - tw(st, 19), H - 42 * U, 19, Fade(C_MUTED, 0.8f));
    return quit;
}

// Creative tests: every edit shape with bullets and on foot, drags, blueprints, 90s, random building and breaking
#define CK(...) ((__VA_ARGS__) ? 1 : (printf("creative test failed, line %d: %s\n", __LINE__, #__VA_ARGS__), ok = 0))
static void tstep(int n, float vx, float vz) { for (int i = 0; i < n; i++) vel.x = vx, vel.z = vz, move_player(1 / 128.0f); }
static int thits(Vector3 a, Vector3 d, float l) { return map_hit((Ray){a, d}) < l; }
static int tclear(void) { // nothing solid cuts through the body
    Part q[NPART];
    Vector2 o;
    for (int k = 0; k < npc; k++) for (int i = pc_parts(&pcs[k], q) - 1; i >= 0; i--) if (part_out(&q[i], pos.x, pos.z, pos.y + PC_STEP, pc_top(), 0, &o) < PR - 0.02f) return 0;
    return !pc_blocked(pos.x, pos.z);
}
static int creative_test(void) {
    int ok = 1, e, d, n = 0;
    float r3 = 0.3f;
    S.mode = CREATIVE, npc = 0, editI = buildP = -1, buildRot = preDir = 0, memset(preEdit, 0, sizeof preEdit), memset(gone, 0, sizeof gone), duck = 0, stamina = 0, jumpBuf = -9, thirdP = 0;
#define PUT(...) (npc = 1, pcs[0] = (Piece){__VA_ARGS__})
#define STAND(x, y, z) (pos = (Vector3){x, y, z}, vel = (Vector3){0}, hurdleT = 0, airborne = wasAir = 0)
    // walls: 18 shapes, 28 with their mirrors
    for (int m = 0; m < 512; m++) {
        int mir;
        if (!wall_shape(m, &mir)) continue;
        n++;
        for (int dir = 0; dir < 2; dir++) {
            PUT(P_WALL, 0, dir, 1, 1, 0, m, 0, -99), pcs[0].open = 1;
            Vector3 w = dir ? (Vector3){0, 0, 1} : (Vector3){1, 0, 0};
            Part q[NPART];
            int nq = pc_parts(pcs, q);
            for (int a = 0; a < 20; a++) for (int b = 0; b < 20; b++) { // bullets from both sides: stopped exactly where the wall is drawn
                Vector2 c = {(a + 0.52f) * BW / 20, (b + 0.47f) * BH / 20};
                Vector3 at = Vector3Add(grid_pt(pcs, c.x / BW, c.y / BH), (Vector3){0});
                int in = 0;
                for (int i = 0; i < nq; i++) in |= poly_in(&q[i], c);
                CK(thits(Vector3Add(at, Vector3Scale(w, 2)), Vector3Scale(w, -1), 2.5f) == in), CK(thits(Vector3Subtract(at, Vector3Scale(w, 2)), w, 2.5f) == in);
            }
            for (int t = 0; t < 9; t++) if (m >> t & 1) { // every tile taken out is open round its middle
                int open = 0;
                for (int k = -1; k <= 1; k++) open |= !thits(Vector3Add(grid_pt(pcs, (t % 3 + 0.5f) / 3 + k * 0.05f, (t / 3 + 0.5f) / 3 + k * 0.05f), Vector3Scale(w, 2)), Vector3Scale(w, -1), 2.5f);
                CK(open);
            }
            for (int a = 1; a < 20; a++) { // on foot: both sides agree on where you fit through, and you never end up inside
                int through[2];
                for (int sd = 0; sd < 2; sd++) {
                    float f = sd ? 4.5f : -4.5f;
                    Vector3 at = Vector3Add(grid_pt(pcs, a / 20.0f, 0), Vector3Scale(w, sd ? -2.5f : 2.5f));
                    STAND(at.x, 0, at.z), tstep(140, w.x * f, w.z * f);
                    float x = Vector3DotProduct(Vector3Subtract(pos, grid_pt(pcs, 0.5f, 0)), w);
                    through[sd] = sd ? x > 0 : x < 0;
                    CK(tclear()), CK(pos.y < 0.01f);
                }
                CK(through[0] == through[1]);
                if (!m || m == 0x1C0 || m == 0x1F8 || m == 0x10 || m == 0x28) CK(!through[0]); // full, medium, low, windows: walking doesn't get you past
                if (m == 0x17 && a > 4 && a < 16) CK(through[0]); // arch
            }
            if (wall_shape(m, &mir)->door < 0) continue;
            float x = mir ? 1 - wall_shape(m, &mir)->door - DOORW / 2 : wall_shape(m, &mir)->door + DOORW / 2; // doors: shut they stop you and bullets, open they don't
            for (int o = 0; o < 2; o++) {
                Vector3 at = Vector3Add(grid_pt(pcs, x, 0), Vector3Scale(w, 2.5f));
                pcs[0].open = o, STAND(at.x, 0, at.z), tstep(140, w.x * -4.5f, w.z * -4.5f);
                CK((Vector3DotProduct(Vector3Subtract(pos, grid_pt(pcs, x, 0)), w) < 0) == o), CK(thits(Vector3Add(grid_pt(pcs, x, 0.2f), w), Vector3Scale(w, -1), 1.5f) == !o);
                yaw = dir ? 0 : -90, pitch = 0, STAND(at.x, 0, at.z), CK(door_near((Vector3){at.x, EYE, at.z}) == 0);
            }
        }
    }
    CK(n == 28);
    // low wall and rails: a jump clears them
    PUT(P_WALL, 0, 0, 1, 0, 0, 0x1F8, 0, -99), STAND(BW - 2, 0, BW / 2), vel.y = sqrtf(2 * MB_GRAV * MB_JUMP), tstep(100, 5, 0), CK(pos.x > BW + 1);
    // floors: you stand and bullets stop where there is floor, you fall and they pass where a tile is out
    for (int m = 0; m < 15; m++) {
        Part q[NPART];
        PUT(P_FLOOR, 0, 0, 0, 0, 1, m, 0, -99);
        int nq = pc_parts(pcs, q);
        for (int a = 0; a < 18; a++) for (int b = 0; b < 18; b++) {
            float x = (a + 0.5f) * BW / 18, z = (b + 0.5f) * BW / 18, near = 1e9f;
            int in = 0;
            Vector2 o;
            for (int i = 0; i < nq; i++) if (q[i].kind == 1) in |= poly_in(&q[i], (Vector2){x, z}), near = fminf(near, part_out(&q[i], x, z, -1e6f, 1e6f, 0, &o));
            CK((in == 0 && near < PR) || thits((Vector3){x, BH + 3, z}, (Vector3){0, -1, 0}, 4) == in), CK(!in || thits((Vector3){x, BH - 3, z}, (Vector3){0, 1, 0}, 3));
            int t = (b >= 9) * 2 + (a >= 9);
            if (fabsf(a - 8.5f) > 4 && fabsf(b - 8.5f) > 4 && m != 6 && m != 9) CK(in == !(m >> t & 1));
            if (near > -PR && near < PR) continue; // on the rim
            STAND(x, BH, z), tstep(100, 0, 0), CK(in ? pos.y == BH : pos.y < BH - 2);
        }
        for (int a = 0; a < 16; a++) { // walk at every rail from the middle of each kept tile: never inside anything
            for (int t = 0; t < 4; t++) if (!(m >> t & 1)) STAND((t % 2 + 0.55f) * BW / 2.1f, BH, (t / 2 + 0.55f) * BW / 2.1f), tstep(150, 5 * cosf(a * PI / 8), 5 * sinf(a * PI / 8)), CK(tclear());
        }
    }
    PUT(P_FLOOR, 0, 0, 0, 0, 1, 1, 0, -99), STAND(BW * 0.75f, BH, BW * 0.25f), tstep(90, -4, 0), CK(pos.x > BW / 2 + PR * 0.9f && pos.y == BH); // the rail stops you
    vel.y = sqrtf(2 * MB_GRAV * MB_JUMP), tstep(60, -4, 0), CK(pos.x < BW / 2 - 0.3f); // a jump clears it
    PUT(P_FLOOR, 0, 0, 0, 0, 1, 0, 0, -99), STAND(BW / 2, 0, BW / 2), vel.y = 18;
    float top = 0;
    for (int i = 0; i < 256; i++) tstep(1, 0, 0), top = fmaxf(top, pc_top());
    CK(top <= BH - FT + 0.01f && pos.y == 0); // ceiling
    // stairs: every shape, walked from the bottom to the top along its flights
    PUT(P_RAMP, 0, 0, 0, 0, 0, 0, 0, -99), STAND(-1, 0, BW / 2), tstep(100, 6.5f, 0), CK(pos.x > 3 && fabsf(pos.y - pc_height(pcs, pos.x, pos.z)) < 0.05f && vel.y == 0);
    static const int RING[4] = {0, 1, 3, 2}, RIM[8] = {0, 1, 2, 5, 8, 7, 6, 3}; // 2x2 tiles and 3x3 tiles in a ring
    for (int a = 0; a < 4; a++) for (int s0 = -1; s0 <= 1; s0 += 2) for (int len = 2; len <= 4; len++) for (int fast = 0; fast < 3; fast++) {
        PUT(P_RAMP, 0, 0, 0, 0, 0, 0, 0, -99), edit_open(0);
        for (int i = 0; i <= (len - 1) * 2; i += fast == 1 ? 2 : 1) { // drag over the grid tile by tile; from corner to corner in one frame; or wobbling
            int t = RIM[((a * 2 + s0 * i) % 8 + 8) % 8];
            Vector2 c = {(grid_line(pcs, t % 3) + grid_line(pcs, t % 3 + 1)) / 2, (grid_line(pcs, t / 3) + grid_line(pcs, t / 3 + 1)) / 2};
            if (fast == 2) c.x += 0.04f * (i % 3 - 1), c.y -= 0.04f * (i % 3 - 1);
            edit_drag(c);
        }
        int c[4];
        for (int i = 0; i < 4; i++) c[i] = RING[((a + s0 * i) % 4 + 4) % 4];
        CK(pc_apply_edit()), CK((pcs[0].edit & 3) == len - 1 && editI == -1), CK(pcs[0].dir == tile_dir(c[0], c[1]));
        if (fast) continue;
        Vector3 f = {(float[4]){1, 0, -1, 0}[pcs[0].dir], 0, (float[4]){0, 1, 0, -1}[pcs[0].dir]};
#define TC(t) (Vector3){((t) % 2 + 0.5f) * BW / 2, 0, ((t) / 2 + 0.5f) * BW / 2}
        Vector3 st = Vector3Subtract(TC(c[0]), Vector3Scale(f, BW * 0.4f)), way[5];
        int nw = 0;
        for (int i = 0; i < len; i++) way[nw++] = TC(c[i]);
        Vector3 g = Vector3Subtract(way[len - 1], way[len - 2]);
        way[nw++] = Vector3Add(way[len - 1], Vector3Scale(g, 0.44f));
        STAND(st.x, 0, st.z);
        for (int i = 0, k = 0; i < 1500 && k < nw; i++) {
            Vector3 to = {way[k].x - pos.x, 0, way[k].z - pos.z};
            float l = Vector3Length(to);
            if (l < 0.25f) k++; else tstep(1, to.x / l * 4.5f, to.z / l * 4.5f);
            CK(tclear());
        }
        CK(fabsf(pos.y - BH * 0.94f) < 0.35f), CK(fabsf(pos.y - pc_height(pcs, pos.x, pos.z)) < 0.05f);
        EK ks[NEK];
        pc_edges(pcs, ks), CK(ks[0] == edge_side((pcs[0].dir + 2) % 4, 0, 0, 0)), CK(ks[1] == edge_side(tile_dir(c[len - 2], c[len - 1]), 0, 0, 1)); // it hangs on the edges it starts and ends at
    }
    for (int k = 0; k < 4; k++) for (int slow = 0; slow < 2; slow++) { // from the blank centre to a side: turns the whole ramp; the same from the opposite side through the centre
        Vector2 to = {0.5f + 0.35f * (k == 0) - 0.35f * (k == 2), 0.5f + 0.35f * (k == 1) - 0.35f * (k == 3)}, from = slow ? (Vector2){1 - to.x, 1 - to.y} : (Vector2){0.52f, 0.47f};
        PUT(P_RAMP, 0, 2, 0, 0, 0, 1 | 5 << 2, 0, -99), edit_open(0), edit_drag(from), edit_drag(to), CK(pc_apply_edit() && pcs[0].dir == k && !pcs[0].edit);
    }
    PUT(P_RAMP, 0, 1, 0, 0, 0, 1 | 5 << 2, 0, -99), edit_open(0), edit_drag((Vector2){0.2f, 0.2f}), CK(!pc_apply_edit() && editI == 0 && pcs[0].edit == (1 | 5 << 2)); // one tile is no shape: red, still editing
    editPathN = 0, editPaint = -1, CK(pc_apply_edit() && pcs[0].edit == (1 | 5 << 2)); // nothing picked: nothing changes
    edit_open(0), editMask = 0, CK(pc_apply_edit() && !pcs[0].edit && pcs[0].dir == 1); // reset
    // walls: click, toggle, drag; not a shape: stays open and unchanged
    PUT(P_WALL, 0, 0, 1, 0, 0, 0, 0, -99), edit_open(0), edit_drag((Vector2){0.5f, 0.1f}), edit_drag((Vector2){0.5f, 0.5f}), CK(editMask == 0x12 && pc_apply_edit() && pcs[0].edit == 0x12);
    edit_open(0), edit_drag((Vector2){0.5f, 0.1f}), CK(editMask == 0x10); // the same tile again: back in
    editPaint = -1, edit_drag((Vector2){0.9f, 0.9f}), CK(!pc_apply_edit() && editI == 0 && pcs[0].edit == 0x12), editI = -1;
    PUT(P_FLOOR, 0, 0, 0, 0, 0, 0, 0, -99), edit_open(0), editMask = 15, CK(!edit_shape(&e, &d)), editMask = 9, CK(edit_shape(&e, &d)), editI = -1;
    for (int ty = P_WALL; ty <= P_CONE; ty++) for (int t = 0; t < (ty % 2 ? 4 : 9); t++) { // every tile can be aimed at from a normal spot
        if (ty == P_RAMP && t == 4) continue;
        PUT(ty, 0, 0, 1, 0, 0, 0, 0, -99), edit_open(0);
        Vector3 eye = {BW / 2, EYE, BW / 2};
        CK(pc_edit_tile(eye, Vector3Normalize(Vector3Subtract(grid_pt(pcs, (grid_line(pcs, t % pc_n(pcs)) + grid_line(pcs, t % pc_n(pcs) + 1)) / 2, (grid_line(pcs, t / pc_n(pcs)) + grid_line(pcs, t / pc_n(pcs) + 1)) / 2), eye))) == t), editI = -1;
    }
    // blueprints edited before placing: keep their shape as you see it, whichever way you face
    for (int f0 = 0; f0 < 4; f0++) for (int f1 = 0; f1 < 4; f1++) {
        static const float YAW[4] = {90, 180, -90, 0};
        npc = 0, memset(preEdit, 0, sizeof preEdit), preDir = buildRot = 0, pitch = -10, STAND(BW / 2, 0, BW / 2);
        buildP = P_WALL, yaw = YAW[f0], pcs[NPC] = pc_ghost(), editFace = ghost_turn(P_WALL), edit_open(NPC);
        Vector3 rt = {-forward_dir(yaw, 0).z, 0, forward_dir(yaw, 0).x}, gc = grid_pt(&pcs[NPC], 1, 0.5f), g0 = grid_pt(&pcs[NPC], 0, 0.5f);
        editMask = Vector3DotProduct(Vector3Subtract(gc, g0), rt) > 0 ? 0x08 : 0x20, CK(pc_apply_edit()); // window on your left
        yaw = YAW[f1], CK(pc_place(pc_ghost(), 0));
        Vector3 f = forward_dir(yaw, 0), eye = {pos.x, BH * 0.47f, pos.z};
        rt = (Vector3){-f.z, 0, f.x};
        CK(!thits(Vector3Subtract(eye, Vector3Scale(rt, BW * 0.25f)), f, BW)), CK(thits(Vector3Add(eye, Vector3Scale(rt, BW * 0.25f)), f, BW));
        npc = 0, buildP = P_RAMP, yaw = YAW[f0], pitch = -60, pcs[NPC] = pc_ghost(), editFace = ghost_turn(P_RAMP), edit_open(NPC);
        int a = (int[4]){0, 1, 3, 2}[f0], b = (int[4]){1, 3, 2, 0}[f0], c = (int[4]){3, 2, 0, 1}[f0]; // up on your left, then to the right
        editPath[0] = a % 2 * 2 + a / 2 * 6, editPath[2] = b % 2 * 2 + b / 2 * 6, editPath[1] = (editPath[0] + editPath[2]) / 2, editPath[4] = c % 2 * 2 + c / 2 * 6, editPath[3] = (editPath[2] + editPath[4]) / 2, editPathN = 5, CK(pc_apply_edit());
        yaw = YAW[f1];
        Piece g = pc_ghost();
        CK((g.edit & 3) == 2 && g.dir == f1), CK((g.edit >> 2 & 3) == (int[4]){0, 1, 3, 2}[f1] && (g.edit >> 4 & 3) == (int[4]){1, 3, 2, 0}[f1] && (g.edit >> 6 & 3) == (int[4]){3, 2, 0, 1}[f1]);
    }
    memset(preEdit, 0, sizeof preEdit), preDir = 0;
    // walls: your cell's edge, or the next cell's far edge once you are up against yours; taken: looking down the one below
    npc = 0, buildP = P_WALL, yaw = 90, pitch = -10, STAND(BW * 0.7f, 0, BW / 2);
    Piece g = pc_ghost();
    CK(g.cx == 1 && !g.lv), STAND(BW - PR, 0, BW / 2), g = pc_ghost(), CK(g.cx == 2 && pc_place(g, 0) && !pcs[0].wait);
    PUT(P_FLOOR, 0, 0, 0, 0, 1, 0, 0, -99), pcs[npc++] = (Piece){P_WALL, 0, 0, 1, 0, 1, 0, 0, -99}, STAND(BW / 2, BH, BW / 2), pitch = -10, g = pc_ghost(), CK(g.lv == 1), pitch = -60, g = pc_ghost(), CK(g.lv == 0 && pc_valid(&g));
    PUT(P_WALL, 0, 0, 1, 0, 0, 0, 0, -99), STAND(BW / 2, 0, BW / 2), pitch = -10, tstep(150, 5, 0), g = pc_ghost(), CK(g.cx == 1 && !g.lv); // pressed against your wall: that slot, so holding the button puts a broken wall back
    // floors and ramps under or ahead of you by where the crosshair meets the ground
    npc = 0, STAND(BW * 0.2f, 0, BW / 2), buildP = P_RAMP, pitch = -10, CK(pc_ghost().cx == 0), pos.x = BW * 0.6f, CK(pc_ghost().cx == 1), pitch = -40, CK(pc_ghost().cx == 0), pos.x = BW * 0.6f, pitch = 30, g = pc_ghost(), CK(g.cx == 1 && !g.lv && pc_valid(&g)), PUT(P_RAMP, 0, 3, 0, 0, 0, 0, 0, -99), pos.y = BH, pitch = -20, buildP = P_FLOOR, g = pc_ghost(), CK(!g.cx && g.lv == 1 && pc_place(g, 0)), g = pc_ghost(), CK(g.cx == 1 && g.lv == 1), buildP = P_RAMP, g = pc_ghost(), CK(g.cx == 1 && pc_valid(&g));
    for (int i = 0; i < 3; i++) PUT(P_WALL, 0, 0, 1, 0, 0, i == 1 ? 0x10 : 0, 0, -99), pos.y = i == 2 ? BH * 0.7f : 0, pitch = -4, CK(pc_ghost().cx == (i > 0)); // a wall in the way, a window in it, over it
    npc = 0, pos.y = 0, pitch = -5, buildP = P_CONE, pos.x = BW * 0.05f, pitch = -5, CK(pc_ghost().cx == 1);
    // built into you: open and not growing until you are out of it, then it builds and holds
    npc = 0, STAND(BW, 0, BW / 2), CK(pc_place((Piece){P_WALL, 0, 0, 1, 0, 0}, 0) && pcs[0].wait), pc_tick(5), CK(pcs[0].wait && pcs[0].t == 5 && !thits((Vector3){BW - 2, 3, 2}, (Vector3){1, 0, 0}, 4));
    tstep(60, 5, 0), CK(pos.x > BW + PR), pc_tick(6), CK(!pcs[0].wait && pcs[0].t == 6), tstep(200, -5, 0), CK(pos.x > BW + PR * 0.9f && thits((Vector3){BW - 2, 3, 2}, (Vector3){1, 0, 0}, 4));
    // hurdle: a low wall and a window in one hop, not a full or medium wall, not standing still
    static const struct { int mask, over; } HU[4] = {{0x1F8, 1}, {0x10, 1}, {0, 0}, {0x1C0, 0}};
    for (int i = 0; i < 5; i++) {
        PUT(P_WALL, 0, 0, 1, 0, 0, HU[i % 4].mask, 0, -99), STAND(BW - PR - UC(60), 0, BW / 2), vel.x = i < 4 ? MB_WALK : 0;
        CK(try_hurdle((Vector3){1, 0, 0}, (float)GetTime() - 2) == (i < 4 && HU[i].over)), tstep(1, 0, 0), CK((pos.x > BW + PR) == (i < 4 && HU[i].over) && tclear());
    }
    hurdleT = 0;
    // falls, against the chart: walking off 4, 5, 6 walls 19, 49, 99; jumping off 4 and 5 walls 36 and 77; a deadly one leaves 1
    CK(!fall_damage(3.6f) && (int)fall_damage(4) == 19 && (int)fall_damage(5) == 49 && (int)fall_damage(6) == 99), CK(fabsf(fall_damage(4 + MB_JUMP / BH) - 36) < 1 && fabsf(fall_damage(5 + MB_JUMP / BH) - 77) < 1);
    for (int i = 3; i < 9; i += 2) npc = 0, php = 100, STAND(BW / 2, BH * i, BW / 2), tstep(600, 0, 0), CK(pos.y == 0 && php == (i == 3 ? 100 : i == 5 ? 51 : 1));
    php = 100, splatT = -9, duck = 0;
    // support and collapse; a destroyed piece's slot stays shut for 0.15 s
    npc = 0, pcs[npc++] = (Piece){P_WALL, 0, 0, 1, 0, 0, 0, 0, -99}, pcs[npc++] = (Piece){P_WALL, 0, 0, 1, 0, 1, 0, 0, -99}, pcs[npc++] = (Piece){P_FLOOR, 0, 0, 0, 0, 2, 0, 0, -99}, pcs[npc++] = (Piece){P_FLOOR, 0, 0, -1, 0, 2, 0, 0, -99};
    Piece fl2 = {P_FLOOR, 0, 0, 3, 0, 1}, w0 = pcs[0];
    CK(!pc_supported(&fl2)); // nothing holds it up: red ghost
    pc_damage(0, 1e6f, (Vector3){0}, 5), CK(npc == 3 && pcs[0].die > 0); // the bottom wall goes: the tower above falls, one by one
    STAND(BW / 2, 0, BW / 2), CK(!pc_place(w0, 5.1f)), pc_tick(5.06f), CK(npc == 2), pc_tick(6), CK(npc == 0), CK(pc_place(w0, 6.2f));
    // ramp rush and box
    memset(gone, 0, sizeof gone), PUT(P_RAMP, 0, 0, 0, 0, 0, 0, 0, -99), buildP = P_RAMP, yaw = 90, pitch = 20, STAND(BW * 0.8f, BH * 0.8f, BW / 2);
    g = pc_ghost(), CK(g.cx == 1 && g.lv == 1 && g.dir == 0);
    npc = 0, STAND(BW / 2, 0, BW / 2), pitch = 60;
    for (d = 0; d < 4; d++) yaw = 90.0f * d, buildP = P_WALL, g = pc_ghost(), CK(g.lv == 1 && !pc_valid(&g)); // looking up past 45: one level up, where nothing holds them
    for (d = 0; d < 4; d++) yaw = 90.0f * d, pitch = -40, g = pc_ghost(), CK(g.lv == 0 && (g.cx == 0 || g.cx == 1) && (g.cz == 0 || g.cz == 1) && pc_place(g, 0));
    buildP = P_CONE, pitch = 60, g = pc_ghost(), CK(g.cx == 0 && g.cz == 0 && g.lv == 1 && pc_place(g, 0) && npc == 5);
    // the blueprint is always near you and on your screen
    for (int ty = 0; ty < 4; ty++) for (int a = 0; a < 72; a++) for (int b = -8; b <= 8; b++) for (int c = 0; c < 18; c++) {
        thirdP = c > 8, npc = 0, buildP = ty, yaw = a * 5.0f, pitch = b * 10.0f, STAND((c % 3 * 0.35f + 0.15f) * BW, 0, (c / 3 % 3 * 0.35f + 0.15f) * BW), g = pc_ghost();
        Vector3 v = forward_dir(yaw, pitch), eye = view_ray((Vector3){pos.x, EYE, pos.z}).position;
        float best = -1;
        for (int i = 0; i < 25; i++) best = fmaxf(best, Vector3DotProduct(v, Vector3Normalize(Vector3Subtract(ty >= P_RAMP ? pc_pt(&g, i % 5 / 4.0f, i / 5 / 4.0f) : grid_pt(&g, i % 5 / 4.0f, i / 5 / 4.0f), eye))));
        CK(pc_reach(&g)), CK(best > cosf(50 * DEG2RAD) || pitch < -45 || (ty == P_RAMP && !g.cx && !g.cz)); // straight down: your own floor; a ramp in your own cell rises round you
    }
    // ten 90s in a row, from every side, turning left and right, aim off by up to 15 degrees, looking down 40 or 20; then the same in third person
    for (int w = 0; w < 96; w++) {
        int v = w % 48;
        thirdP = w > 47;
        int sgn = v % 2 ? 1 : -1, ord[3] = {P_FLOOR, P_WALL, P_RAMP}, lv; // floor first: the wall stands on it
        float y0 = v / 2 % 4 * 90.0f, off = (v / 8 % 3 - 1) * 15.0f;
        npc = 0, yaw = y0 + off, pitch = v < 24 ? -40 : -20, STAND(BW / 2, 0, BW / 2);
        for (lv = 0; lv < 10; lv++) {
            for (int j = 0; j < 3; j++) {
                if (!lv && !j) continue; // ground level: no floor needed
                buildP = ord[j], g = pc_ghost(), CK(g.lv == lv && pc_place(g, (float)GetTime()));
                for (int i = 0; i < 6; i++) move_player(1 / 128.0f); // 0.05 s apart
            }
            Vector3 f = forward_dir(y0 + sgn * 90 * lv, 0);
            for (int i = 0; i < 400 && pos.y < (lv + 1) * BH - 0.1f; i++) tstep(1, f.x * 6.5f, f.z * 6.5f); // walk up to the top
            vel.x = vel.z = 0, CK(fabsf(pos.y - (lv + 1) * BH) < r3);
            yaw += sgn * 90, jumpBuf = (float)GetTime() + 1; // +1: a busy computer must not miss the 16 ms window
            for (int i = 0; i < 28; i++) move_player(1 / 128.0f); // up to near the apex
        }
        CK(lv == 10 && npc == 29);
    }
    // third person: turning round in a cell with the button held gives its four walls and nothing else
    for (int c = 0; c < 9; c++) {
        npc = 0, buildP = P_WALL, pitch = -5, STAND((0.35f + c % 3 * 0.15f) * BW, 0, (0.35f + c / 3 * 0.15f) * BW);
        for (yaw = 0; yaw < 360; yaw += 3) pc_place(pc_ghost(), 0);
        CK(npc == 4);
        for (int k = 0; k < npc; k++) CK(!pcs[k].lv && (pcs[k].dir ? pcs[k].cx : pcs[k].cz) == 0 && ((pcs[k].dir ? pcs[k].cz : pcs[k].cx) & ~1) == 0);
    }
    // third person: the next column once the crosshair is well inside it; not through a wall beside you
    npc = 0, buildP = P_FLOOR, pitch = -25, yaw = 135 - 7, STAND(BW * 0.5f, 0, BW * 0.9f), g = pc_ghost(), CK(g.cz == 1);
    PUT(P_WALL, 0, 0, 0, 1, 0, 0, 0, -99), pcs[0].dir = 1, tp_move((Vector3){pos.x, EYE, pos.z}, (Vector3){pos.x, EYE, pos.z}, 1), g = pc_ghost(), CK(g.cz == 0), camS = 1, camD = CAM_BACK;
    // third person: a shot goes where the crosshair is: a bot in front of a wall, the ground, a piece
    npc = 0, STAND(BW / 2, 0, BW / 2), yaw = 90, pitch = 0, memset(bots, 0, sizeof bots), bots[0].hp = 100, bots[0].walk = 1;
    for (int c = 0; c < 3; c++) {
        Vector3 eye = {pos.x, EYE, pos.z}, at;
        float ay = yaw, ap = pitch, best = 1e9f;
        int hd;
        Ray q = view_ray(eye);
        if (c < 2) at = Vector3Add(q.position, Vector3Scale(q.direction, 6)), bots[0].p = (Vector3){at.x, at.y - EYE, at.z}; // the crosshair is on its head
        if (c == 1) pcs[npc++] = (Piece){P_WALL, 0, 0, 2, 0, 0, 0, 0, -99}; // and a wall behind it
        if (c == 2) npc = 0, bots[0].hp = 0, pitch = -20, q = view_ray(eye), at = Vector3Add(q.position, Vector3Scale(q.direction, q.position.y / -q.direction.y));
        aim_angles(eye, 0, &ay, &ap);
        Ray shot = {eye, forward_dir(ay, ap)};
        CK(c < 2 ? bot_ray(shot, 0, &best, &hd) == 0 && hd : Vector3Distance(Vector3Add(eye, Vector3Scale(shot.direction, Vector3Distance(eye, at))), at) < 0.05f);
    }
    // third person: a wall beside you takes only the shoulder, one behind you only the distance
    memset(bots, 0, sizeof bots), pitch = 0, yaw = 90;
    PUT(P_WALL, 0, 0, 0, 1, 0, 0, 0, -99), pcs[0].dir = 1, STAND(BW / 2, 0, BW - PR - WT), camS = 1, camD = CAM_BACK, tp_move((Vector3){pos.x, EYE, pos.z}, (Vector3){pos.x, EYE, pos.z}, 1), CK(camS < 0.6f && camD > CAM_BACK * 0.95f);
    PUT(P_WALL, 0, 0, 0, 0, 0, 0, 0, -99), STAND(BW / 2, 0, BW / 2), camS = 1, camD = CAM_BACK, tp_move((Vector3){pos.x, EYE, pos.z}, (Vector3){pos.x, EYE, pos.z}, 1), CK(camS > 0.99f && camD < BW / 2 && camD > BW / 2 - 1), camD = CAM_BACK;
    npc = 0, thirdP = 0;
    // triple and quad edits: up the ramp in your tile, out through the floor and cone above it and the wall behind them; from all sides, in every lane, running and sprinting
    static const int SIDE[4] = {10, 12, 5, 3}; // the tiles on side dir
#define EDITED(k, m) (edit_open(k), editMask = (m), pc_apply_edit())
#define RUN (STAND(BW / 2 - fw.x * BW * 0.6f + !ax * side, 0, BW / 2 - fw.z * BW * 0.6f + ax * side), duck = 0, tstep((int)(BW * 1.35f / sp * 128), fw.x * sp, fw.z * sp), (pos.x - BW / 2) * fw.x + (pos.z - BW / 2) * fw.z)
    for (int v = 0; v < 4 * 7 * 2 * 4; v++) {
        int dv = v % 4, kind = v / 56, ax = !(dv & 1), back = SIDE[(dv + 2) % 4], out3 = 15 ^ (back & -back); // out3: all but one tile on the side you come from
        float sg = dv < 2 ? 1 : -1, sp = v / 28 % 2 ? MB_SPRINT : MB_WALK, side = kind == 3 ? (v / 4 % 2 ? 0.25f : -0.25f) * BW : (v / 4 % 7 - 3) * 0.11f * BW;
        Vector3 fw = {ax * sg, 0, !ax * sg};
        npc = 0, pcs[npc++] = (Piece){P_RAMP, 0, dv, 0, 0, 0, 0, 0, -99}, pcs[npc++] = (Piece){P_FLOOR, 0, 0, 0, 0, 1, 0, 0, -99}, pcs[npc++] = (Piece){P_CONE, 0, 0, 0, 0, 1, 0, 0, -99}, pcs[npc++] = (Piece){P_WALL, 0, !ax, dv == 0, dv == 1, 1, 0, 0, -99};
        CK(RUN < BW * 0.1f), CK(EDITED(1, kind == 2 ? out3 : SIDE[dv])), CK(RUN < BW * 0.45f); // floor shut; floor open, cone shut
        CK(EDITED(2, kind == 1 ? out3 : SIDE[dv])), CK(RUN < BW / 2), CK(EDITED(3, 0x17)); // the wall still stops you; now an arch
        if (kind == 3) { // the fourth: half a ramp
            float c = side > 0 ? 0.8f : 0.2f;
            edit_open(0);
            for (int i = -1; i <= 1; i++) edit_drag(ax ? (Vector2){0.5f + 0.3f * i * sg, c} : (Vector2){c, 0.5f + 0.3f * i * sg});
            CK(pc_apply_edit() && (pcs[0].edit & 3) == 1 && pcs[0].dir == dv);
        }
        CK(RUN > BW * 0.6f && pos.y > BH - 2.5f);
        // and down again: from the cone's slope onto the floor, through the floor to the ground
        for (int k = 1; k < 3; k++) pcs[k].edit = 0;
        npc = 3, pcs[0].cx = 5, STAND(BW / 2 + fw.x * BW / 4, BH * 1.25f, BW / 2 + fw.z * BW / 4), duck = 0, tstep(10, 0, 0), CK(fabsf(pos.y - BH * 1.25f) < 0.05f), CK(EDITED(2, SIDE[dv])), tstep(100, 0, 0), CK(pos.y == BH), CK(EDITED(1, SIDE[dv])), tstep(120, 0, 0), CK(pos.y == 0 && tclear());
    }
    duck = 0, php = 100;
    // an edited cone is a ramp: as high, as steep, and it holds up what a ramp would
    for (int dv = 0; dv < 4; dv++) {
        Piece c = {P_CONE, 0, 0, 0, 0, 0, SIDE[dv]}, rp = {P_RAMP, 0, dv}, nx = {P_RAMP, 0, dv, (dv == 0) - (dv == 2), (dv == 1) - (dv == 3), 1};
        for (int i = 0; i < 49; i++) CK(fabsf(pc_height(&c, i % 7 / 6.0f * BW, i / 7 / 6.0f * BW) - pc_height(&rp, i % 7 / 6.0f * BW, i / 7 / 6.0f * BW)) < 1e-3f);
        npc = 1, pcs[0] = c, CK(pc_supported(&nx)), pcs[0].edit = 0, CK(!pc_supported(&nx));
    }
    // building never stops: at the limit the oldest piece makes room
    npc = 0, STAND(BW / 2, 0, BW / 2), buildP = P_FLOOR, pitch = -80;
    for (int k = 0; k < NPC; k++) pcs[npc++] = (Piece){P_CONE, 0, 0, 40 + k % 90, 40 + k / 90, 0, 0, 0, -99};
    CK(pc_place(pc_ghost(), 1) && npc == NPC && pcs[npc - 1].type == P_FLOOR && pcs[0].cx == 41), npc = 0;
    // random building, editing, breaking and running about: never inside a piece, nothing left floating
    unsigned rs = 7;
#define RN(k) ((int)((rs = rs * 1103515245u + 12345u) >> 16) % (k))
    npc = 0, STAND(BW / 2, 0, BW / 2);
    for (int it = 0; it < 4000 && ok; it++) {
        float now = 100 + it * 0.1f;
        yaw = (float)RN(360), pitch = (float)(RN(150) - 75), buildP = RN(4), buildRot = RN(4), php = 100;
        if (npc > 60 || RN(6) == 0) { if (npc) pc_damage(RN(npc), 1e6f, pos, now); }
        else pc_place(pc_ghost(), now);
        if (npc && RN(3) == 0) { int k = RN(npc), x, y; edit_open(k), editMask = pcs[k].type == P_WALL ? WSH[RN(18)].mask : RN(15); if (pcs[k].type != P_RAMP && edit_shape(&x, &y)) pc_apply_edit(); editI = -1; }
        pc_tick(now + 50);
        if (RN(2)) jumpBuf = (float)GetTime(); // hop
        Vector3 f = forward_dir(yaw, 0);
        tstep(12, f.x * 6.5f, f.z * 6.5f);
        CK(pos.y >= 0 && isfinite(pos.x + pos.y + pos.z));
        for (int k = 0; k < npc; k++) CK(!pcs[k].die);
        static unsigned char ug[NPC];
        for (int k = 0; k < npc; k++) ug[k] = pcs[k].lv == 0;
        for (int ch = 1; ch;) { // spread from the ground through shared edges
            ch = 0;
            for (int k = 0; k < npc; k++) for (int h = 0; h < npc && !ug[k]; h++) if (ug[h]) { EK x[NEK], y[NEK]; int nx = pc_edges(&pcs[k], x), ny = pc_edges(&pcs[h], y); for (int i = 0; i < nx * ny; i++) if (x[i / ny] == y[i % ny]) ug[k] = 1, ch = 1; }
        }
        for (int k = 0; k < npc; k++) CK(ug[k]);
    }
    npc = 0, buildP = -1, buildRot = 0, buildMat = 0, yaw = pitch = 0, pos = vel = (Vector3){0}, S.mode = 0, sprintSt = 100, php = 100, memset(gone, 0, sizeof gone);
    return ok;
}
static int drill_test(void) { // Edit Course: closed until a wall is edited, walls count in order. 90s Climb: height counts over the start only
    int ok = 1;
    S.mode = COURSE, npc = kills = score = 0, lastKill = 0, ttkSum = 0, editI = buildP = -1;
    course_grow(6, -99), CK(npc == 18);
    STAND(BW / 2, 0, BW * 0.8f), yaw = 0;
    tstep(400, 0, -6), drill_tick(1), CK(pos.z > 0 && kills == 0);
    pc_damage(2, 1e6f, pos, 1), pc_tick(1), CK(npc == 21); // can't be shot open
    pcs[2].edit = 0x12; // a door in the middle: running into it opens it
    tstep(300, 0, -MB_WALK), drill_tick(2), CK(pos.z < 0 && pos.z > -BW && kills == 1 && score > 100);
    drill_tick(3), CK(kills == 1 && npc == 24);
    STAND(BW * 2, 0, -3.5f * BW), drill_tick(3), CK(kills == 1 && npc == 24);
    STAND(BW * 0.5f, 0, -3.5f * BW), drill_tick(3), CK(kills == 1); // walked round
    S.mode = CLIMB, npc = kills = 0, STAND(BW / 2, BH, BW / 2), drill_tick(4), CK(kills == 1);
    pos.y = 2 * BH, airborne = 1, drill_tick(5), CK(kills == 1);
    airborne = 0, pos.x = 3 * BW, drill_tick(5), CK(kills == 1);
    pos.x = -0.9f * BW, drill_tick(5), CK(kills == 2);
    S.mode = npc = kills = score = streak = 0, ttkSum = 0, pos = vel = (Vector3){0};
    return ok;
}
static int box_test(void) { // Box Fight and Edit and Shoot
    int ok = 1;
    float t = (float)GetTime();
    S.mode = BOXF, deaths = kills = 0, box_reset(), CK(nfix == 92 && npc == nfix);
    Piece out = {P_FLOOR, 0, 0, ZONE + 1, 0, 0}, high = {P_RAMP, 0, 0, 0, 0, 2}, in = {P_WALL, 0, 1, ZONE, ZONE + 1, 1};
    CK(!in_zone(&out) && !in_zone(&high) && in_zone(&in)), pc_damage(0, 1e6f, pos, t), CK(npc == nfix);
    pos.x = BW / 2, pos.z = BW * 1.5f; // in the open: it boxes up, opens a wall, and gets you
    for (int i = 0; i < 60 * 90 && !deaths; i++) {
        box_tick(t += 1 / 60.0f, 1 / 60.0f, (Vector3){pos.x, EYE, pos.z}), pc_tick(t);
        if (i == 80) CK(npc >= nfix + 4);
        CK(fabsf(bots[0].p.x - BW / 2) < (ZONE + 0.5f) * BW && fabsf(bots[0].p.z - BW / 2) < (ZONE + 0.5f) * BW);
        for (int k = nfix; k < npc; k++) CK(in_zone(&pcs[k]) && pcs[k].foe);
    }
    CK(deaths == 1), box_tick(t += 2, 0.01f, pos), CK(!deadUntil && php == 100 && npc == nfix);
    hits = shotsFired = 1, bot_hit(&bots[0], 500, 0, pos, pos, t), CK(kills == 1), box_tick(t += 0.1f, 0.01f, pos), box_tick(t += 2, 0.01f, pos), CK(bots[0].hp == 200);
    S.mode = EDSH, box_reset();
    for (int i = 0; i < 300; i++) { // every target shows through some opening, and none through the closed wall
        Vector3 e = {pos.x, EYE, pos.z}, h;
        int see = 0;
        edsh_spawn(t), h = bot_head(&bots[0], t), CK(!clear_line(e, h));
        for (int m = 0; m < 18; m++) for (int k = 0; k < 2; k++) pcs[nfix].edit = k ? wall_mirror(WSH[m].mask) : WSH[m].mask, see |= clear_line(e, h);
        CK(see), pcs[nfix].edit = 0;
    }
    pcs[nfix].edit = 0x1C0, bot_hit(&bots[0], 500, 1, pos, pos, t), box_tick(t, 0.01f, pos), CK(!drillC && bots[0].hp <= 0);
    pcs[nfix].edit = 0, box_tick(t += 0.5f, 0.01f, pos), CK(drillC == 1 && bots[0].hp > 0);
    S.mode = npc = nfix = kills = deaths = score = streak = hits = shotsFired = nfeed = heads = 0, ttkSum = 0, buildP = editI = -1, pos = vel = (Vector3){0}, memset(bots, 0, sizeof bots), memset(gone, 0, sizeof gone), php = 100, clearAt = deadUntil = 0, dmgT = deathT = -9, killFxT = -9;
    return ok;
}
static void still(int w) { wep = w, scope = testKeys = jumpHit = 0, pos = vel = (Vector3){0}, stamina = duck = tag = airborne = moveFrac = 0, landT = jumpBuf = pressT = -9, landAt = mvT - 1, yaw = 0, gun_reset(); }
static void mv_run(float s) { for (int i = 0; i < (int)(s * 512 + 0.5f); i++) move_player(1 / 512.0f), pos.x = pos.z = 0; } // on the spot, or the room ends
static float stop_time(int keys, float to) { // s from a full run to the right until this part of the run speed
    still(0);
    float top = MOVES[MV].maxSpeed * wep_speed(0), t = 0;
    testKeys = 1 << B_RIGHT, mv_run(3), testKeys = keys;
    for (; vel.x > to * top && t < 1; t += 1 / 512.0f) mv_run(1 / 512.0f);
    return t;
}
static int near_to(const char *what, float got, float want, float tol, int show, int line) {
    if (show) printf("%-46s %9.4f   want %9.4f\n", what, got, want);
    if (fabsf(got - want) <= tol) return 1;
    printf("feel, line %d: %s is %.4f, not %.4f\n", line, what, got, want);
    return 0;
}
#define NEAR(what, want, tol) (ok &= near_to(#what, (float)(what), (float)(want), tol, show, __LINE__))
static int feel_test(int show) { // the published numbers of both games, measured on the code you play with. show: ./AimMaster --feel
    int ok = 1, st = S.style, pat = S.recoilPat, md = S.mode, mo = S.movement, L = 1 << B_LEFT, R = 1 << B_RIGHT, W = 1 << B_WALK, C = 1 << B_CROUCH, n;
    float u = 1 / 0.0254f, hi, t;
    S.mode = SPRAY, S.movement = 1, S.style = 0;
    static const float SP[2][4] = {{215, 240, 250, 200}, {5.4f, 5.7375f, 6.75f, 5.13f}};
    for (int v = 0; v < 2; v++) for (int w = 0; w < 4; w++) S.style = v, S.recoilPat = 0, still(w), testKeys = R, mv_run(3), NEAR(vel.x * (v ? 1 : u), SP[v][w], v ? 0.01f : 0.3f);
    for (int v = 0; v < 2; v++) { // jump: how high, how long
        S.style = v, still(0), jumpHit = 1, hi = t = 0;
        do mv_run(1 / 512.0f), hi = fmaxf(hi, pos.y), t += 1 / 512.0f; while (airborne && t < 2);
        NEAR(hi * (v ? 1 : u), v ? 0.91f : 57, v ? 0.01f : 0.4f), NEAR(t, v ? 0.651f : 0.755f, 0.006f);
    }
    S.style = 0;
    still(0), testKeys = R | W, mv_run(3), NEAR(vel.x * u, 111.8f, 0.5f), still(0), testKeys = R | C, mv_run(3), NEAR(vel.x * u, 73.1f, 0.5f);
    NEAR(stop_time(L, 0.34f), BEST_STOP[1], 0.003f), NEAR(stop_time(0, 0.34f), 0.21f, 0.02f);
    still(2), vel.x = 275 / u, pos.y = 0.3f, vel.y = -302 / u; // a flat jump lands above the run speed: a press on the tick is a hop, a late one costs a quarter of it
    while (pos.y > 0.051f || airborne == 0) { if (pos.y > 0.051f) move_player(1 / 512.0f); if (pos.y <= 0.051f) break; }
    jumpHit = 1, mv_run(1 / 256.0f), NEAR(vel.x * u, 275, 3), CK(airborne && vel.y > 0), NEAR(vel.y * u, 302 * (1 - 0.151f), 12);
    still(2), testKeys = R, vel.x = 275 / u, pos.y = 0.02f, vel.y = -302 / u, mv_run(0.02f), jumpHit = 1, mv_run(1 / 128.0f), CK(airborne), NEAR(vel.x * u, 189, 12);
    S.style = 1; // Riot's stopping times
    NEAR(stop_time(L, 0.61f), 0.055f, 0.004f), NEAR(stop_time(L, 0.25f), 0.104f, 0.004f), NEAR(stop_time(L, 0.001f), 0.16f, 0.005f);
    NEAR(stop_time(0, 0.61f), 0.065f, 0.004f), NEAR(stop_time(0, 0.25f), 0.11f, 0.004f), NEAR(stop_time(0, 0.001f), 0.17f, 0.005f), NEAR(stop_time(L, 0.28f), BEST_STOP[2], 0.004f);
    still(0), NEAR(cone(), 0.25f, 0.001f), vel.x = 0.27f * 5.4f, NEAR(cone(), 0.25f, 0.001f), vel.x = 0.5f * 5.4f, NEAR(cone(), 3.25f, 0.001f), vel.x = 5.4f, NEAR(cone(), 6.25f, 0.001f), airborne = 1, NEAR(cone(), 13.25f, 0.001f);
    static const float CLIMB_V[9] = {0, 0.4f, 0.9f, 2.13f, 3.36f, 4.59f, 5.82f, 7.05f, 7.5f}; // UpForge: middle of 124,256 recorded shots, 0 .4 .9 2.1 3.4 4.6 5.9 6.8 7.2
    const Vector2 *q = spray_path(&n);
    for (int i = 0; i < 7; i++) NEAR(q[i].y, CLIMB_V[i], 0.12f);
    for (int i = 0; i < 25; i++) { gun_kick(); for (int j = 0; j < 8; j++) gun_tick(SHOT_GAP / 8, -1); CK(fabsf(rc.x) < 2.2f && rc.y < 8.4f); }
    gun_tick(0.01f, 0.19f), CK(rc.y > 1 && rc.y < 3), gun_tick(0.01f, 0.38f), CK(rc.y == 0 && stab == 0 && !sprayN);
    for (int w = 0; w < 4; w++) wep = w, CK(VLW->back < SHOT_GAP); // the view jolt of the recordings: home before the next bullet, nothing left after one shot
    still(0), val_jolt(0), NEAR(vpun.y, 0.74f, 0.01f), gun_tick(0.01f, 0.044f - SHOT_GAP), NEAR(vpun.y, 0.555f, 0.01f), gun_tick(0.01f, 0), NEAR(vpun.y, 0, 1e-6f), NEAR(rview(0.4f), 0, 1e-6f), NEAR(rview(3), 0.6f, 1e-6f);
    S.style = 0;
    for (int g = 0; g < 2; g++) { // CS2: how far 30 shots climb and wander. Published 11.06 / 7.14 and 9.06 / 6.29
        float x0 = 0, x1 = 0, y1 = 0;
        S.recoilPat = g, still(0), q = spray_path(&n), CK(n == 30);
        for (int i = 0; i < 30; i++) x0 = fminf(x0, q[i].x), x1 = fmaxf(x1, q[i].x), y1 = fmaxf(y1, q[i].y);
        NEAR(y1, g ? 9.06f : 11.06f, 0.9f), NEAR(x1 - x0, g ? 6.29f : 7.14f, 0.9f);
        if (!g) CK(q[4].y > 1.5f && fabsf(q[4].x) < 1 && q[8].x < 0.1f && q[14].x > 2 && q[19].x < 0 && q[29].x > q[19].x); // up, right, left, right
    }
    for (S.style = 0; S.style < 2; S.style++) { // the same spray at 40 and at 640 frames a second
        Vector2 e[2];
        for (int k = 0; k < 2; k++) { still(0); for (int i = 0; i < 9; i++) { gun_kick(), vSideTo = 1; for (int j = 0; j < (k ? 64 : 4); j++) gun_tick(SHOT_GAP / (k ? 64 : 4), -1); } e[k] = rc; }
        NEAR(Vector2Distance(e[0], e[1]), 0, 0.12f);
    }
    for (S.style = 0; S.style < 2; S.style++) S.mode = 0, still(0), gun_tick(0.01f, 1), NEAR(cone(), 0, 1e-6f), gun_kick(), gun_tick(0.01f, 0), CK(cone() > 0), S.mode = SPRAY, still(0), mv_run(0.1f), CK(!airborne); // aim drills: the first shot is exact. Nobody jumps by themselves
    S.style = 0, S.recoilPat = 0, still(0), gun_tick(0.01f, 1), NEAR(tanf(cone() * DEG2RAD), 0.00641f + 0.0006f, 1e-4f), testKeys = C, duck = 1, apn = 0, gun_tick(0.01f, 1), NEAR(tanf(cone() * DEG2RAD), 0.00481f + 0.0006f, 1e-4f);
    still(0), gun_tick(0.01f, 1), vel.x = 0.33f * 215 / u, NEAR(cone(), 0.4f, 0.01f), vel.x = 215 / u, NEAR(tanf((cone() - 0.0344f) * DEG2RAD), 0.00641f + 0.17506f, 1e-3f);
    gun_kick(), NEAR(apn, 0.00641f + 0.0078f, 1e-4f), gun_tick(0.368f, 1), NEAR(apn, 0.00641f + 0.00078f, 1e-4f); // a tenth of it is left after the recovery time
    S.style = st, S.recoilPat = pat, S.mode = md, S.movement = mo, still(0), testKeys = 0;
    return ok;
}
static int range_test(void) { // Skill Test on every map and speed: thirty bots in the open, you hit every other one
    int ok = 1, lv = S.botLevel;
    S.mode = RANGE;
    for (S.siteMap = 0; S.siteMap < NMAPS; S.siteMap++) for (S.botLevel = 0; S.botLevel < 3; S.botLevel += 2) {
        site_reset(), t0 = (float)GetTime() + CD, kills = 0;
        float now = t0, end = t0 + RLEN;
        for (int seen = 0; now < end + 1 && !(rangeN == 30 && !rangeUp && now - t0 > RLEN - 0.01f); now += 1 / 60.0f) {
            range_tick(now);
            Bot *b = &bots[rangeN % 4];
            if (!rangeUp || seen == rangeN) continue;
            seen = rangeN;
            ok &= clear_line((Vector3){pos.x, pos.y + EYE, pos.z}, bot_head(b, now)) && Vector3Distance(b->p, pos) > 2.5f;
            if (seen % 2) b->hp = 0;
        }
        for (int i = 0; i < 30; i++) kills += rangeHit[i];
        if (rangeN != 30 || kills != 15 || now > end) printf("skill test, map %d: %d bots, %d hit\n", S.siteMap, rangeN, kills), ok = 0;
    }
    S.mode = S.siteMap = kills = streak = 0, S.botLevel = lv, memset(bots, 0, sizeof bots);
    if (!ok) printf("skill test\n");
    return ok;
}
static int aim_drill_test(void) { // Spray Control: following the pattern is a perfect spray, doing nothing is not. Counter-Strafe: late, early, without a run
    int ok = 1, st = S.style;
    Vector3 e = {0, EYE, 0};
    S.mode = SPRAY, S.style = 0, pos = vel = (Vector3){0};
    for (int pull = 0; pull < 2; pull++) {
        kills = score = hits = 0, gun_reset(), memset(&spr, 0, sizeof spr);
        for (int i = 0; i < 30; i++) { Vector2 r = rc; gun_kick(), spray_shot(e, (Ray){e, forward_dir(r.x * !pull, r.y * !pull)}, 5 + i * 0.1f); for (int j = 0; j < 16; j++) gun_tick(SHOT_GAP / 16, -1); }
        lastShotT = 8, spray_tick(8.1f), CK(!kills), spray_tick(8.5f), spray_tick(9), CK(kills == 1 && spr.n == 30);
        CK(pull ? hits == 30 && spr.best < 0.05f && score > 500 : hits < 6 && spr.best > 3);
    }
    S.mode = COUNTER, wep = 0, memset(&cst, 0, sizeof cst);
    strafe_shot(1), CK(cst.last == -9 && strafe_pts() == 20);
    vel.x = MOVES[1].maxSpeed, strafe_tick(2), vel.x = 0, strafe_tick(2.1f), strafe_shot(2.14f), CK(fabsf(cst.last - 0.04f) < 1e-3f && strafe_pts() == 200 && cst.good == 1);
    strafe_shot(2.2f), CK(cst.last == -9 && cst.n == 1);
    vel.x = MOVES[1].maxSpeed, strafe_tick(3), strafe_shot(3), CK(strafe_pts() == 20), vel.x = 0, strafe_tick(3.08f), CK(fabsf(cst.last + 0.08f) < 1e-3f && cst.early == 1 && cst.n == 2);
    S.mode = kills = score = hits = streak = bestStreak = 0, S.style = st, gun_reset(), lastShotT = hitT = -9, memset(&spr, 0, sizeof spr), memset(&cst, 0, sizeof cst);
    return ok;
}
static int match_test(void) { // Match on every map: with nobody shooting back the team finds you, comes and wins 13 rounds; money, saving and gear add up
    int ok = 1, lv = S.botLevel, all = 0;
    Vector3 eye;
    S.mode = MATCH, S.botLevel = 1;
    for (S.siteMap = 0; S.siteMap < NMAPS; S.siteMap += 2) {
        float now = 5; // 0 would mean no bomb
        int flashes = 0, pushed = 0, met = 0;
        memset(&mt, 0, sizeof mt), memset(tb, 0, sizeof tb), memset(&tm, 0, sizeof tm), deadUntil = 0, deaths = 0, doors_reset(), siteI = 0;
        for (int i = 0; i < 4; i++) tb[i].money = 800;
        site_reset(), CK(mt.nb == 3 && !tb[0].rifle && tb[0].flash && tb[0].money == 600);
        Rectangle z = site_rc(siteI);
        for (int t = 0; t < 500; t++) { pos = (Vector3){z.x + frand() * z.width, 0, z.y + frand() * z.height}; if (!in_block(pos.x, pos.z, 0.5f)) break; }
        pos.y = MD->v ? floor_h(pos.x, pos.z) : 0, eye = (Vector3){pos.x, pos.y + EYE, pos.z};
        bomb_plant(now, pos);
        for (int i = 0; i < 60 * 39 && !mt.over; i++) { // a retake: all three come, one throws its flash, somebody gets to the bomb
            now += 1 / 60.0f, bots_tick(now, 1 / 60.0f, eye), nades_tick(now, eye), match_tick(now), team_tick(now);
            for (int k = 0; k < mt.nb; k++) CK(isfinite(bots[k].p.x + bots[k].p.y + bots[k].p.z)), pushed |= bots[k].plan == 3, met |= Vector3Distance(bots[k].p, pos) < 3;
            flashes = (int)fmaxf(flashes, 3 - tb[0].flash - tb[1].flash - tb[2].flash);
        }
        all += flashes;
        if (!met) printf("map %d: pushed %d met %d flashes %d\n", S.siteMap, pushed, met, flashes), ok = 0;
        CK(mt.over && mt.them == 1 && tb[0].money == 600 + (VAL ? 3000 : 3500));
        nades_tick(now + 9, eye);
    }
    CK(all > 1), S.siteMap = 0, php = 100, ownArmor = 100, mt.over = 0, site_reset(), CK(tb[0].rifle && tb[0].armor); // 4100 or more: a full buy
    bot_hit(&bots[0], 100, 0, pos, pos, 0), CK(bots[0].hp == 23), bot_hit(&bots[0], 100, 0, pos, pos, 0), CK(bots[0].hp <= 0 && !tb[0].rifle && tb[1].rifle);
    tb[0].money = 1500, bots_buy(), CK(!tb[0].armor && tb[0].money == 1500), mt.you = WINS - 1, bots_buy(), CK(tb[0].armor); // saves, unless this is the last round
    php = 0, deadUntil = 5, match_tick(4), CK(mt.them == 2 && !ownArmor && mt.over >= 5), mt.over = 0, deadUntil = 0, php = 100;
    for (int i = 0; i < NBOT; i++) bots[i].hp = 0;
    match_tick(5), CK(mt.you == WINS && !mt.done), match_tick(6), CK(!mt.done), match_tick(12), CK(mt.done);
    S.botLevel = lv, S.mode = S.siteMap = kills = heads = score = streak = bestStreak = deaths = nfeed = shotsFired = hits = 0, ttkSum = errSum = 0, errN = 0, money = 800, bombT = 0, deadUntil = 0, memset(&mt, 0, sizeof mt), memset(&tm, 0, sizeof tm), memset(bots, 0, sizeof bots), memset(nades, 0, sizeof nades), pos = vel = (Vector3){0}, yaw = pitch = 0, flashT = msgT = hitT = dmgT = deathT = killFxT = -9;
    return ok;
}
static int lineup_test(void) { // Grenade Practice: the path shown is the path flown at any frame rate, a saved throw comes back exactly, broken lines in the file are skipped
    int ok = 1;
    S.mode = LINEUP, S.siteMap = VMAPS, doors_reset(), pos = site_start(&yaw), vel = (Vector3){0}, pitch = 20, yaw += 0.123f;
    for (int ty = 0; ty < 4; ty++) for (int fps = 30; fps < 300; fps += 110) {
        Vector3 eye = {pos.x, pos.y + EYE, pos.z}, end = {0};
        nadeType = ty, luN = 0, lu_path(eye), CK(luN > 20 && luN <= 161), end = luPath[luN - 1];
        memset(nades, 0, sizeof nades), nadeIdx = 0, throw_nade(eye, 0);
        for (int i = 1; i < 5 * fps && nades[0].live; i++) nades_tick(i / (float)fps, eye);
        CK(!nades[0].live && Vector3Distance(nades[0].p, end) < 1e-3f);
    }
    luFile = "lineups.test", nlu = 0;
    for (int i = 0; i < 3; i++) lus[nlu++] = (Lineup){VMAPS + i, i, 1.5f + i, 0, -2, 30, 10, {4, 0, 5}};
    lus_save();
    FILE *f = fopen(data_path(luFile), "a");
    fprintf(f, "Dust,9,1,2,3,4,5,6,7,8\nNowhere,1,1,2,3,4,5,6,7,8\nDust,1,nan,2,3,4,5,6,7,8\nDust,1,1\nDust,1,1,2,3,4,5,6,7,8\n"), fclose(f);
    lus_load(), CK(nlu == 4 && lus[2].map == VMAPS + 2 && lus[2].type == 2 && lus[2].x == 3.5f && lus[3].map == 0);
    lu_go(&lus[1]), CK(pos.x == 2.5f && yaw == 30 && nadeType == 1);
    remove(data_path(luFile)), luFile = "lineups.csv", nlu = luN = 0, luSel = -1, luBackOn = nadeType = nadeIdx = kills = hits = throwCnt = 0, nadeT = msgT = flashT = -9, S.siteMap = S.mode = 0, yaw = pitch = 0, pos = (Vector3){0}, memset(areas, 0, sizeof areas), memset(nades, 0, sizeof nades), boomT = -9;
    return ok;
}
static void buy_item(int i, float now), sell_item(int i);
static int tac_soak(Plr *p, int dmg, int head);
static int selftest(void) {
    Vector3 eye = {0, EYE, 0}, t = grid_pos(2); // top right target
    float y = atan2f(t.x, -t.z) * RAD2DEG, p = atan2f(t.y - EYE, sqrtf(t.x * t.x + t.z * t.z)) * RAD2DEG;
    int hit = GetRayCollisionSphere((Ray){eye, forward_dir(y, p)}, t, RADIUS).hit;
    int miss = GetRayCollisionSphere((Ray){eye, forward_dir(0, 0)}, t, RADIUS).hit;
    int ok = hit && !miss && (int)roundf(360 / (YAW_PER_COUNT * 0.4f)) == 12857 && // sens 0.4: 12857 counts per 360
             fabsf(cm360(0.4f, 800) - 40.8f) < 0.1f && font_ttf_end - font_ttf > 1000 && !memcmp(md_hands, "glTF", 4) && !memcmp(wp_pistol, "glTF", 4) && !memcmp(wp_ak47, "glTF", 4) && !memcmp(wp_m4, "glTF", 4) && !memcmp(wp_vandal, "glTF", 4) && !memcmp(wp_awp, "glTF", 4) && !memcmp(wp_hush, "glTF", 4) && !memcmp(wp_moth, "glTF", 4) && !memcmp(wp_heron, "glTF", 4) && !memcmp(wp_breaker, "glTF", 4) && !memcmp(wp_karambit, "glTF", 4) && !memcmp(wp_butterfly, "glTF", 4) && !memcmp(wp_bayonet, "glTF", 4) && !memcmp(wp_dagger, "glTF", 4) && !memcmp(wp_kukri, "glTF", 4) && !memcmp(md_bot, "glTF", 4) && tx_wall[0] == 0xFF && tx_floor[0] == 0xFF && mt_sandblk[0] == 0xFF && mt_cont[0] == 0xFF && !memcmp(md_barrel, "glTF", 4) && !memcmp(sf_slash1, "OggS", 4) && !memcmp(sf_hit, "OggS", 4) && !memcmp(sf_ak, "OggS", 4) && !memcmp(sf_sniper, "OggS", 4) && !memcmp(sf_step3, "OggS", 4) && !memcmp(sf_step5, "OggS", 4) && !memcmp(sf_akfar, "OggS", 4) && !memcmp(sf_impstone, "OggS", 4) && !memcmp(sf_impwood, "OggS", 4) && !memcmp(sf_impbody, "OggS", 4) && !memcmp(sf_akreload, "OggS", 4) &&
             kill_points(0.2f, 1) > kill_points(0.8f, 1) && kill_points(0.8f, 1) > kill_points(0.8f, 0.5f);
    { // viewmodel: every reload and inspect starts and ends at rest, the support hand comes home, a held magazine carries the hand
        const Key *tr[] = {RL_AK.gun, RL_AK.mag, RL_BOX.gun, RL_BOX.mag, RL_AWP.gun, RL_AWP.mag, RL_PISTOL.gun, RL_PISTOL.mag, INSPECT, PI_INSPECT, RL_PUMP.gun, RL_PUMP.mag};
        for (int i = 0; i < 12; i++) {
            float o[6];
            for (int k = 1; tr[i][k - 1].t < 1; k++) ok &= tr[i][k].t > tr[i][k - 1].t;
            for (int e = 0; e < 2; e++) { track(tr[i], e, o); for (int c = 0; c < 6; c++) ok &= fabsf(o[c]) < 1e-5f; }
        }
        const Reload *rl[WP_KNIFE] = {&RL_PISTOL, &RL_AK, &RL_BOX, &RL_AWP, &RL_BOX, &RL_BOX, &RL_PISTOL, &RL_AWP, &RL_PUMP, &RL_PISTOL, &RL_BOX, &RL_AWP, &RL_BOX}; // by weapon
        for (int m = 0; m < WP_KNIFE; m++) {
            for (const Hold *h = rl[m]->left; h->t1 > 0; h++) ok &= h->t1 > h->t0 && QuaternionLength(GRIPS[m][h->g].q) > 0.99f;
            ok &= Vector3Distance(hand_at(m, rl[m]->left, 1, 1).p, GRIPS[m][L_FORE].p) < 1e-4f;
        }
        for (int m = 0; m < NWP; m++) ok &= QuaternionLength(GRIPS[m][R_GRIP].q) > 0.99f;
        magOff = (Vector3){0.1f, -0.2f, 0.3f};
        ok &= Vector3Distance(hand_grip(WP_AK, L_MAG, 1).p, Vector3Add(GRIPS[WP_AK][L_MAG].p, (Vector3){-0.1f, -0.2f, 0.3f})) < 1e-4f, magOff = (Vector3){0}; // left hands live mirrored
        ok &= fabsf(bolt_cycle(0)) < 1e-5f && fabsf(bolt_cycle(1)) < 1e-5f && fabsf(boltZ) < 1e-5f && fabsf(boltR) < 1e-4f;
        if (!ok) printf("viewmodel\n");
    }
    { // Valorant style: spread in steps, no speed from air strafes, shields, shots to kill
        S.style = 1, S.movement = 1, wep = 0;
        vel = (Vector3){9, 3, 0}, pos = (Vector3){0, 1, 0}, move_player(1 / 128.0f), ok &= hspeed() < 5.41f;
        php = 100, parmor = ARMOR0, player_hurt(40, pos, 0), ok &= php == 86 && parmor == 24, php = 100;
        ok &= mag(0) == 25 && mag(1) == 13;
        int md = S.mode, pt = S.recoilPat, rm = S.rifleModel;
        S.recoilPat = 2, val_rifle(), ok &= S.rifleModel == 3 && wp_of(GID(0), 0) == WP_STAG && mag(0) == 12, S.recoilPat = pt, S.rifleModel = rm;
        S.mode = MATCH, own_none(), money = 3000, bought = 0; // the shop: the second gun of a round pays the first one back, a sale returns the price
        buy_item(2, 0), ok &= ownGun == 24 && wep == 0 && mag(0) == 30 && money == 1400, buy_item(6, 0), ok &= ownGun == 0 && money == 100 && mag(0) == 25;
        buy_item(1, 0), ok &= !ownPist && money == 100, sell_item(6), ok &= ownGun < 0 && wep == 1 && money == 3000;
        buy_item(9, 0), ok &= parmor == 25 && money == 2600, buy_item(10, 0), ok &= parmor == 50 && money == 2000, buy_item(12, 0), buy_item(12, 0), ok &= nadeCnt[1] == 2 && buy_ok(12) == 1, sell_item(12), ok &= nadeCnt[1] == 1 && money == 1800;
        Plr sh = {.armor = 50};
        ok &= tac_soak(&sh, 160, 1) >= 100 && (sh.armor = 50, tac_soak(&sh, 40, 0) + tac_soak(&sh, 40, 0) + tac_soak(&sh, 40, 0) < 100 && sh.armor == 0); // a head shot kills through heavy shields, three to the body do not
        ok &= val_dmg(vg_of(9), 20, 0) == 160 && val_dmg(vg_of(9), 40, 0) == 145 && val_dmg(vg_of(24), 40, 1) == 20;
        own_none(), money = 800, bought = 0, S.mode = md, wep = 0;
        vel = pos = (Vector3){0}, airborne = 0, dmgT = deathT = -9, landT = -9, stamina = 0, S.style = 0, ok &= mag(0) == 30 && ARMOR0 == 100;
    }
    wep = 0, vel = (Vector3){0};
    S.mode = 0, S.gun = 1, ok &= PRIM == 3; // slot 1 = the chosen primary; Bomb Plant: what you bought
    S.mode = 4, ok &= PRIM == 0, S.mode = 0; // hold-fire drills: always the AK
    S.gun = 0, ok &= PRIM == 0;
    wep = 0, lastWep = 2, S.gun = 1, fix_prim(), ok &= wep == 3 && lastWep == 2; // AK in hand, primary switched to the AWP
    wep = 1, lastWep = 3, S.gun = 0, fix_prim(), ok &= wep == 1 && lastWep == 0;
    S.mode = BOMB, own_none(), ok &= PRIM == -1;
    own_gun(3), ok &= PRIM == 3 && MY_GUN == 3, own_gun(9), ok &= gk[1] == 1 && MY_GUN == 3, own_none(), ok &= MY_GUN == 1;
    S.mode = 0;
    { // Downloads catalog: the shipped list parses; paths out of the item folder and unknown kinds are dropped
        static DlItem ci[4];
        const char *bad = "# c|o|m|m|ent\nmap|A|c|t|../x.glb=http://a\ngun|B|c|t|sub/x.glb=http://a\ntank|C|c|t|x.glb=http://a\nsniper|D|c|t|d.gltf=http://a d.bin=http://b\r\n";
        ok &= catalog_parse((const char *)cat_txt, (int)(cat_txt_end - cat_txt), ci, 4) >= 2 && ci[0].kind == 1 && !strcmp(ci[0].id, "bolt_action_rifle_7_62_1k") && ci[1].kind == 2;
        ok &= catalog_parse(bad, (int)strlen(bad), ci, 4) == 1 && !strcmp(ci[0].name, "D") && !strcmp(ci[0].files, "d.gltf=http://a d.bin=http://b");
    }
    { char cu[128]; ok &= cover_url("{\"x\":1,\"cover_medium\":\"https:\\/\\/cdn.x\\/a\\/250.jpg\"}", cu, 128) && !strcmp(cu, "https://cdn.x/a/250.jpg") && !cover_url("{}", cu, 128); } // Deezer reply
    char mt[128], ma[32]; // music card: window titles of players
    ok &= media_parse("Spotify.exe", "Artist - Song", mt, 128, ma, 32) && !strcmp(mt, "Artist - Song") && !strcmp(ma, "Spotify");
    ok &= !media_parse("Spotify.exe", "Spotify Premium", mt, 128, ma, 32);
    ok &= media_parse("chrome.exe", "(3) Lofi Beats - YouTube - Google Chrome", mt, 128, ma, 32) && !strcmp(mt, "Lofi Beats") && !strcmp(ma, "YouTube");
    ok &= media_parse("msedge.exe", "Song - YouTube Music - Microsoft Edge", mt, 128, ma, 32) && !strcmp(ma, "YouTube Music");
    ok &= media_parse("vlc.exe", "song.mp3 - VLC media player", mt, 128, ma, 32) && !strcmp(mt, "song.mp3");
    ok &= !media_parse("firefox.exe", "Inbox - Mozilla Firefox", mt, 128, ma, 32) && !media_parse("notepad.exe", "a - YouTube", mt, 128, ma, 32);
    tag = 0, S.mode = SITE, S.siteMap = 0, pos = (Vector3){0, 0, 1.15f}, vel = (Vector3){3, 0, 3}, move_player(1 / 128.0f); // diagonal into the Dust divider (z 1.5..2.5): stopped at it, still sliding along it
    ok &= fabsf(pos.z - 1.1f) < 0.01f && vel.z == 0 && vel.x > 2.5f;
    wep = 3, ok &= wep_speed(1) < 0.5f && wep_speed(0) > 0.9f, wep = 1, ok &= wep_speed(0) > 1.1f, wep = 0, pos = vel = (Vector3){0};
    ok &= creative_test();
    demo_build(); // home: nothing in the build behind the Fortnite tab floats or doubles; every mode has a card; 1 Valorant = 12.6 % Fortnite
    for (int i = 0; i < npc; i++) { Piece g = pcs[i]; pcs[i] = pcs[--npc]; if (pc_find(&g) >= 0 || !pc_supported(&g)) printf("demo piece %d floats or doubles\n", i), ok = 0; demo_build(); }
    for (int i = 0, n[3] = {0}; i < NM; i++) if (++n[menu_tab(i)] > 14) printf("too many cards on a home tab\n"), ok = 0;
    if (fabsf(SENS_K[2] - 12.6f) > 0.01f || fabsf(SENS_K[1] - 3.18f) > 0.01f) printf("sensitivity factors\n"), ok = 0;
    npc = demoB = 0;
    { // what counts as on screen: ahead, just off the edge but touching it, off the side, behind, right on top of you
        Vector3 o = {0}, f = {0, 0, -1}, r = {1, 0, 0}, u = {0, 1, 0};
        if (!in_view((Vector3){0, 0, -20}, 1, o, f, 1, 0.6f, r, u) || !in_view((Vector3){21, 0, -20}, 1, o, f, 1, 0.6f, r, u) || in_view((Vector3){25, 0, -20}, 1, o, f, 1, 0.6f, r, u) || in_view((Vector3){0, 0, 5}, 1, o, f, 1, 0.6f, r, u) || in_view((Vector3){0, 15, -20}, 1, o, f, 1, 0.6f, r, u) || !in_view((Vector3){0.5f, 0, 0.5f}, 1, o, f, 1, 0.6f, r, u)) printf("in_view\n"), ok = 0;
    }
    { // progress per week: known dates, a new week on Monday, rounds from the wrong year or an unknown mode ignored
        int w = week_of(20260302), m = S.mode; // a Monday
        int c = day_no(1970, 1, 1) == 0 && day_no(2000, 3, 1) == 11017 && day_no(2024, 2, 29) == 19782 && week_of(20260301) == w - 1 && week_of(20260308) == w && week_of(20261231) == week_of(20270101);
        S.mode = 2, hist_clear();
        hist_add("2026-03-08 10:00,Gridshot,1000,90.0,50,300,0,0,60\n", w), hist_add("2026-03-02 10:00,Gridshot,4000,90.0,50,300,0,0,60\n", w), hist_add("2026-03-01 10:00,Gridshot,1000,90.0,50,300,0,0,60\n", w);
        hist_add("2036-03-01 10:00,Gridshot,1000,90.0,50,300,0,0,60\n", w), hist_add("2026-03-01 10:00,Nothing,1000,90.0,50,300,0,0,60\n", w), hist_add("date,mode,score\n", w);
        c &= histAll == 4 && wkAll[0] == 2 && wkAll[1] == 1 && wkSpan == 2 && wkS[0][0].n == 2 && fabsf(wkS[0][0].sum - 1.5f * wkS[0][1].sum * 2) < 0.01f && !wkS[1][0].n;
        if (!c) printf("progress per week\n"), ok = 0;
        S.mode = m, load_hist();
    }
    { // crosshair codes. CS: the example and values in the csgo-sharecode docs. Valorant: a dot, and lines with a custom color
        Settings k = S;
        int c = ch_import("CSvbPubOq37zTGqtsPTP5QTrp5CB4xFXiKRLfzJsm49ZRe\n", 768) && !strncmp(ch_code(), "AM1-FF0000-", 11) && S.chLen == 5 && S.chGap == 0 && S.chThick == 1 && S.chDot && !S.chOutline;
        c &= !ch_import("CSvbPubOq37zTGqtsPTP5QTrp5CB4xFXiKRLfzJsm49ZRf", 768) && !ch_import("CSGO-", 768) && !ch_import("", 768) && !ch_import("0;P", 768);
        c &= ch_import("0;P;c;5;o;1;d;1;z;3;f;0;0b;0;1b;0", 1080) && !strncmp(ch_code(), "AM1-00FFFF-", 11) && S.chLen == 0 && S.chThick == 3 && S.chDot && S.chOutline;
        c &= ch_import("0;s;1;P;c;8;u;FF4646FF;h;0;0l;4;0o;2;0a;1;0f;0;1b;0;A;c;1;0l;9;S;c;4", 1080) && S.chColor == 4 && S.chLen == 4 && S.chGap == 2 && S.chThick == 2 && !S.chDot && !S.chOutline;
        c &= ch_paste(" AM1-12ab00-5-1-2-1-0", 1080) && S.chColor == 6 && ch_col().r == 0x12 && ch_col().g == 0xab && !ch_col().b && !strcmp(ch_code(), "AM1-12AB00-5-1-2-1-0"); // any color survives a round trip, old codes still load
        c &= ch_paste("AM1-3-99-1-2-1-0", 1080) && S.chColor == 3 && S.chLen == 20 && !strcmp(ch_code(), "AM1-3-20-1-2-1-0") && !ch_paste("AM1-", 1080) && !ch_paste(NULL, 1080);
        if (!c) printf("crosshair codes\n"), ok = 0;
        S = k;
    }
    ok &= drill_test(), ok &= box_test(), ok &= feel_test(0), ok &= aim_drill_test(), ok &= range_test(), ok &= lineup_test(), ok &= match_test(), ok &= tac_test();
    int fs0 = S.fullscreen, w0 = S.w, h0 = S.h; // CS2 FOV: 90 across 4:3, 106.26 across 16:9
    S.fullscreen = 2, S.w = 1440, S.h = 1080, ok &= fabsf(cs_fov() - 90) < 0.01f, S.w = 1920, ok &= fabsf(cs_fov() - 106.26f) < 0.01f;
    S.fullscreen = fs0, S.w = w0, S.h = h0, S.mode = 0;
    for (int m = 0; m < NM; m++) ok &= SK_OF[m] < 0 || RANK_REF[m] > 0; // skill profile: every counted mode can be scored
    for (int i = 0; i < NSK; i++) ok &= SK_OF[SK_DRILL[i]] == i;
    ok &= fabsf(level(0, RANK_REF[0] * 60, 60) - 100) < 0.01f && fabsf(level(0, RANK_REF[0] * 15, 60) - 50) < 0.01f && level(0, 1e9f, 60) == 100 && level(ARENA, 500, 60) == 0;
    ok &= weakest((float[]){40, 0, 20}, 3) == 2 && weakest((float[]){0, 0}, 2) == -1; // a skill never played is unknown, not weakest
    S.countdown = 0, S.roundLen = 2, warm = 0, ok &= RLEN == 30 && CD == 3, warm = -1, ok &= RLEN == 120 && CD == 0, S.countdown = 3, S.roundLen = 1;
    for (S.mode = 0; S.mode < NM; S.mode++) { // every mode spawns its targets apart and on the panel
        layout(0);
        for (int i = 0; i < MODES[S.mode].n; i++) {
            ok &= alive[i] && fabsf(tp[i].x) <= 2.0f && fabsf(tp[i].y - EYE) <= 2.0f;
            for (int j = 0; j < i; j++) ok &= Vector3Distance(tp[i], tp[j]) > 2 * MODES[S.mode].r;
        }
    }
    S.mode = SITE;
    for (S.siteMap = 0; S.siteMap < NMAPS; S.siteMap++) { // every map: bots stand clear of the blocks; none can see where that site's round starts
        for (int i = 0; i < NSPOTS; i++)
            if (in_block(BOT_SPOTS[i][0], BOT_SPOTS[i][1], 0.45f)) ok = 0, printf("map %d spot %d in a block\n", S.siteMap, i);
        for (siteI = 0; siteI < NSITE; siteI++) {
            float yw;
            Vector3 st = site_start(&yw), e = {st.x, st.y + EYE, st.z};
            Rectangle z = site_rc(siteI);
            for (int i = SP0; i < SP0 + SPN; i++)
                if (clear_line(Vector3Add(spot_at(i), (Vector3){0, EYE, 0}), e)) ok = 0, printf("map %d spot %d sees start %d\n", S.siteMap, i, siteI);
            if (in_block(st.x, st.z, 0.4f)) ok = 0, printf("map %d start %d in a block\n", S.siteMap, siteI);
            ok &= (MD->v || !in_block(z.x + z.width / 2, z.y + z.height / 2, 0.5f));
            if (!MD->v) continue;
            nav_to(0, st.x, st.z); // a way to every spot, site and duel start
            for (int i = 0; i < NSPOTS; i++) if (navD[0][nav_cell(BOT_SPOTS[i][0], BOT_SPOTS[i][1])] == 65535) ok = 0, printf("map %d spot %d has no way to start %d\n", S.siteMap, i, siteI);
            if (navD[0][nav_cell(SITE_SPAWN.x, SITE_SPAWN.z)] == 65535 || navD[0][nav_cell(MD->spawn2.x, MD->spawn2.z)] == 65535) ok = 0, printf("map %d: duel starts cut off\n", S.siteMap);
            for (int i = SP0; i < SP0 + SPN; i++) { // and you can walk it: up to the heavens without a jump
                Vector3 g = spot_at(i);
                nav_to(1, g.x, g.z), pos = st, vel = (Vector3){0};
                for (int k = 0; k < 64 * 60 && hypotf(g.x - pos.x, g.z - pos.z) > 1; k++) {
                    Vector2 t = nav_next(1, pos.x, pos.z), d = Vector2Normalize((Vector2){t.x - pos.x, t.y - pos.z});
                    vel.x = d.x * 5, vel.z = d.y * 5, move_player(1 / 64.0f);
                }
                if (hypotf(g.x - pos.x, g.z - pos.z) > 1 || fabsf(pos.y - g.y) > 0.5f) ok = 0, printf("map %d: walk to spot %d stuck at %.1f %.1f %.1f\n", S.siteMap, i, pos.x, pos.y, pos.z);
            }
        }
        siteI = 0;
        if (in_block(SITE_SPAWN.x, SITE_SPAWN.z, 0.4f) || in_block(MD->spawn2.x, MD->spawn2.z, 0.4f)) ok = 0, printf("map %d: spawn in a block\n", S.siteMap);
    }
    for (S.siteMap = VMAPS; S.siteMap < NMAPS; S.siteMap++) { // gates take you to the other side once, a shut door stops you, an open one doesn't
        S.mode = SITE, doors_reset(), php = 100, deadUntil = 0;
        const short *g = MD->v->gate;
        for (int i = 0; i < 2 && MD->v->rope[i][2]; i++) { // up the rope, over the edge onto the ledge, and off half way
            Vector2 q = vm_at(MD->v, MD->v->rope[i][0], MD->v->rope[i][1]);
            for (int off = 0; off < 2; off++) {
                pos = (Vector3){q.x, 0, q.y}, vel = (Vector3){0}, ropeOn = airborne = 0;
                int hung = 0;
                for (int k = 0; k < 128 * 3; k++) {
                    if (rope_move(1 / 128.0f, 1, !k, off && pos.y > 2, 0)) hung++;
                    else move_player(1 / 128.0f);
                }
                if (hung < 40 || ropeOn || fabsf(pos.y - floor_h(pos.x, pos.z)) > 0.1f || (off ? pos.y > 1 : pos.y < 4) || in_block(pos.x, pos.z, 0.3f)) ok = 0, printf("map %d: rope %d ends at %.1f %.1f %.1f, hung %d\n", S.siteMap, i, pos.x, pos.y, pos.z, hung);
            }
        }
        for (int i = 0; i < 2 && g[0]; i++) {
            Vector2 p = vm_at(MD->v, g[3 * i], g[3 * i + 1]), q = vm_at(MD->v, g[3 - 3 * i], g[4 - 3 * i]);
            pos = (Vector3){p.x, 0, p.y}, gateIn = 0, gates_doors(1), gates_doors(1);
            if (Vector2Distance((Vector2){pos.x, pos.z}, q) > 0.1f || in_block(pos.x, pos.z, 0.4f)) ok = 0, printf("map %d: gate %d\n", S.siteMap, i);
        }
        for (int i = 0; i < 2 * nvd; i++) {
            Vector3 c = vdoor[i / 2]->c;
            vdOpen[i / 2] = i % 2, vdT[i / 2] = -9, doors_set(1), pos = (Vector3){c.x - 5, 0, c.z + 1}, vel = (Vector3){0};
            for (int k = 0; k < 128 * 2; k++) vel.x = 5, move_player(1 / 128.0f);
            if ((pos.x > c.x) != i % 2) ok = 0, printf("map %d: door %d %s, walked to %.1f\n", S.siteMap, i / 2, i % 2 ? "open" : "shut", pos.x - c.x);
        }
        doors_reset(), memset(bots, 0, sizeof bots);
    }
    S.siteMap = 0;
    areas[0] = (Area){{0, 0, 0}, 0.001f, 3.2f, 0, 2}; // smoke blocks a line through it, not one beside it
    ok &= smoke_blocks((Vector3){-5, 1.4f, 0}, (Vector3){5, 1.4f, 0}) && !smoke_blocks((Vector3){-5, 1.4f, 10}, (Vector3){5, 1.4f, 10});
    memset(areas, 0, sizeof areas);
    drng = 20260101u;
    int d1 = drand9() * 9 + drand9();
    drng = 20260101u;
    ok &= d1 == drand9() * 9 + drand9(); // Daily: same seed, same targets
    int r0 = 0, r1 = 0;
    for (int i = 0; i < 18; i++) r0 = !strcmp(rank_name(0, 100), RANKS[i]) ? i : r0, r1 = !strcmp(rank_name(0, 40000), RANKS[i]) ? i : r1;
    ok &= r0 < r1;
    // custom-map path on the built-in map turned into triangles: grid rays must match the box rays, walk graph must keep crate tops out
    Blk bl[NMAP + 1];
    memcpy(bl, MAP, NMAP * sizeof(Blk)), bl[NMAP] = (Blk){{0, -0.05f, -2}, {31, 0.1f, 41}}; // + floor
    build_grid(box_tris(bl, NMAP + 1), (NMAP + 1) * 12);
    S.mode = SITE, S.customMap = 0;
    for (int i = 0; i < 100000; i++) {
        Ray r = {{(frand() * 2 - 1) * 14, 0.2f + frand() * 5, -21 + frand() * 38}, Vector3Normalize((Vector3){frand() * 2 - 1, frand() * 0.3f, frand() * 2 - 1})}; // level or up: the box test has no floor
        if (in_block(r.position.x, r.position.z, 0.01f)) continue;
        RayCollision g = grid_ray(r, 400);
        float bx = map_hit(r);
        ok &= g.hit ? fabsf(g.distance - bx) < 0.01f : bx > 399;
    }
    build_spots(6);
    int nearSpawn = 0, high = 0;
    for (int i = 0; i < nspots; i++) nearSpawn |= fabsf(spots[i].x - SITE_SPAWN.x) < 1.3f && fabsf(spots[i].z - SITE_SPAWN.z) < 1.3f, high |= spots[i].y > 0.5f;
    ok &= nearSpawn && !high && nspots > 300;
    Blk st[8] = {{{0, -0.05f, 0}, {20, 0.1f, 40}}, {{0, 1.5f, -9}, {4, 3, 6}}}; // floor, platform (top 3 m), six 0.5 m steps
    for (int i = 0; i < 6; i++) st[2 + i] = (Blk){{0, 0.25f * (i + 1), -i - 0.5f}, {4, 0.5f * (i + 1), 1}};
    build_grid(box_tris(st, 8), 8 * 12);
    S.customMap = cmapOk = 1, pos = (Vector3){0, 0, 2}, vel = (Vector3){0};
    for (int i = 0; i < 300; i++) vel.z = -4, move_player(1 / 128.0f); // walk up the stairs onto the platform
    ok &= fabsf(pos.y - 3) < 0.01f && pos.z < -6;
    pos = (Vector3){0, 3, -10};
    for (int i = 0; i < 200; i++) vel.x = 4, move_player(1 / 128.0f); // walking off the platform's edge drops you to the floor
    ok &= pos.y < 0.01f;
    pos = (Vector3){0, 0, -15};
    for (int i = 0; i < 200; i++) vel.z = 4, move_player(1 / 128.0f); // the platform's 3 m back wall stops you 0.45 m short
    ok &= pos.y < 0.01f && fabsf(pos.z + 12.45f) < 0.05f;
    cmapOk = S.customMap = 0, S.mode = BOMB;
    for (int m = 0; m < 15 * NMAPS; m++) { // after a plant (site center and 4 inner corners) on every map, all 3 rotators walk from spawn to the bomb within 30 s
        S.siteMap = m % NMAPS, memset(bots, 0, sizeof bots), bombT = 0;
        if (m / NMAPS / 5 >= NSITE) continue;
        int c = m / NMAPS % 5;
        Rectangle z = site_rc(m / NMAPS / 5);
        Vector2 at = {z.x + z.width * (c == 0 ? 0.5f : c % 2 ? 5 / 6.0f : 1 / 6.0f), z.y + z.height * (c == 0 ? 0.5f : c < 3 ? 5 / 6.0f : 1 / 6.0f)};
        if (MD->v && in_block(at.x, at.y, 0.4f)) continue; // cover stands there
        bomb_plant(1, (Vector3){at.x, 0, at.y});
        int got = 0;
        for (int i = 0; i < 1800 && got != 7; i++) {
            bots_tick(1 + i / 60.0f, 1 / 60.0f, (Vector3){0, -100, 0});
            for (int k = 0; k < 3; k++) if (bots[NBOT - 1 - k].defuse > 0) got |= 1 << k, bots[NBOT - 1 - k].defuse = 0;
        }
        if (got != 7) printf("bomb test %d: rotators at bomb mask %d/7\n", m, got);
        ok &= got == 7;
    }
    int q0 = S.quality, st0 = S.style;
    S.mode = SITE, S.quality = 4;
    for (S.style = 0; S.style < 2; S.style++) for (S.siteMap = 0; S.siteMap < NMAPS; S.siteMap++) { // Realistic: windows on every map, each one in the open and none beside a wall it should be on
        for (int i = 0; i < NG; i++) vgs[i].n = 0;
        if (PAINT) { // the painted style: a letter for every site, no broken face, roof tiles look up
            int sg = 0, wrong = 0;
            for (int i = 0; i < NT; i++) vt[i].n = 0;
            dress();
            for (int i = 0; i < NMAP; i++) for (int k = 4; k < 8; k++) sg += dtTaken[i] >> k & 1;
            for (int k = 0; k < NT; k++) for (int i = 0; i < vt[k].n; i += 6) { const float *v = &vt[k].v[i]; wrong += !(fabsf(v[3] * v[3] + v[4] * v[4] + v[5] * v[5] - 1) < 0.01f && v[1] > -0.1f && v[1] < 40) || (k == T_ROOF && v[4] < 0.3f); }
            if (wrong || sg != (MD->v ? NSITE : 0) || NMAP > NA(dtTaken) || !vt[T_LEAF1].n || !vt[T_ROOF].n) printf("painted map %d: %d letters, %d bad corners\n", S.siteMap, sg, wrong), ok = 0;
        }
        for (int i = 0; i < NMAP; i++) if (MAP[i].k == MB_CRATE && MAP[i].s.y >= 4) dt_wall(&MAP[i], i);
        int gl = 0, bad = !open_at((Vector3){SITE_SPAWN.x, SITE_SPAWN.y + 1, SITE_SPAWN.z}) || open_at(MAP[0].c);
        for (int g = G_GLASS; g <= G_LIT; g++) for (int i = 0; i < vgs[g].n; i++) gl++, bad += !open_at(vgs[g].b[i].c);
        if (bad || gl < (S.style ? 1 : 10)) printf("windows map %d: %d, %d bad\n", S.siteMap, gl, bad), ok = 0;
    }
    S.siteMap = 0, S.mode = 0, S.quality = q0, S.style = st0, bombT = 0;
    ok &= !memcmp(md_soldier, "glTF", 4) && NA(SKIES) == NA(SKY_WET) && fabsf(Vector3Length((Vector3){SKIES[5].dir[0], SKIES[5].dir[1], SKIES[5].dir[2]}) - 1) < 1e-3f;
    printf(ok ? "selftest ok\n" : "selftest FAIL\n");
    return !ok;
}

static int tac_soak(Plr *p, int dmg, int head) { // what gets through the shield. Kevlar: 78 %, the helmet none of a head shot. Valorant: it takes two thirds until it is gone
    if (!VAL) return p->armor && !head ? (int)(dmg * 0.775f) : dmg;
    int a = (int)fminf(p->armor, roundf(dmg * 0.66f));
    return p->armor -= a, dmg - a;
}
static void bot_hit(Bot *b, int dmg, int kind, Vector3 at, Vector3 eye, float now) { // kind: 0 body, 1 head, 2 knife
    if (S.mode == TAC && VAL && now < tac.live) return; // not through the barriers
    hitT = now;
    play_hit(hits);
    if (S.quality >= 2) burst(at, kind == 1 ? WHITE : VAL ? (Color){120, 240, 220, 255} : (Color){255, 90, 90, 255}, kind ? 14 : 6, 4);
    b->hitT = now;
    if (kind == 1) head_fx(at);
    if (S.mode == MATCH && kind != 1 && tb[b - bots].armor) dmg = (int)(dmg * 0.775f);
    Plr *q = &pl[(b - bots) % 10];
    int had = b->hp + q->armor;
    if (S.mode == TAC) q->hurt |= 1 << ME, q->look = eye, q->lookT = now + 1.5f, dmg = tac_soak(q, dmg, kind == 1);
    b->hp -= dmg;
    if (S.mode == TAC) tac_mark(ME, (int)(b - bots), had - (b->hp > 0 ? b->hp : 0) - q->armor, kind);
    if (b->hp > 0) return;
    if (S.mode == MATCH) tb[b - bots].rifle = tb[b - bots].armor = tb[b - bots].flash = 0;
    b->p = Vector3Subtract(bot_head(b, now), (Vector3){0, EYE, 0}), b->deadT = now; // freeze where it died, then fall
    float ttk = b->seen ? now - b->seen : 0.3f; // time from first contact
    kill_fx(kind, now);
    if (BUYS) money = (int)fminf(VAL ? 9000 : 16000, money + (VAL ? 200 : 300));
    int left = 0;
    for (int i = S.mode == TAC ? 4 : 0; i < (S.mode == TAC ? 9 : 3); i++) left += bots[i].hp > 0;
    if (S.killCam && !left && (S.mode == MATCH || S.mode == TAC) && !bombT && kind != 2 && killGun < 0 && Vector3Distance(eye, at) > 5) bcam.a = Vector3Lerp(eye, at, 0.6f / Vector3Distance(eye, at)), bcam.b = at, bcam.t = 1e-3f, bcamHead = kind == 1;
    kills++, heads += kind == 1, streak++, bestStreak = streak > bestStreak ? streak : bestStreak, ttkSum += ttk;
    lastPts = kill_points(ttk, shotsFired ? (float)hits / shotsFired : 1) + 50 * kind, score += lastPts; // knife kill +100
    pops[popIdx++ % 8] = (Pop){bot_head(b, now), now, 0.3f};
    float e = b->seen ? b->err : ang_to(eye, at);
    errSum += e, errN++;
    if (S.mode == TAC) { tac_dead((int)(b - bots), ME, killGun >= 0 ? killGun : kind == 2 ? 2 : GID(wep), kind == 1, now); return; }
    memmove(feed + 1, feed, 3 * sizeof(Feed)), feed[0] = (Feed){now, e, kind, GID(wep)}, nfeed += nfeed < 4;
}

// ---------- 1v1 arena ----------
int net_open(int port, const char *join);
void net_send(const void *b, int n);
int net_recv(void *b, int n);
void net_forget(int host);
void net_close(void);
const char *net_lan_ip(void);
void upnp_start(int port);
int upnp_stop(void);
const char *upnp_msg(void);
typedef struct { char magic[4]; float x, y, z, yaw, pitch, duck; int hp, dealt, deaths; unsigned char wep, shot, nade, nadeType; float nx, ny, nz, vx, vy, vz; } NetPkt; // sent 60 times a second each way; nade: throw counter, n/v: that throw
static Sound rBot[2][6], sImp[3][3]; // bot rifle shots: near, far. Six voices so a firefight doesn't cut itself off. sImp: bullet on stone, wood, body
static int rBotN, impN;
static void play_at(Sound s, Vector3 p) { // quieter with distance, panned to the side it comes from
    Vector3 d = Vector3Subtract(p, pos), f = forward_dir(yaw, 0);
    float l = Vector3Length(d) + 0.01f;
    SetSoundVolume(s, 1 / (1 + l * 0.12f)), SetSoundPan(s, 0.5f - 0.4f * (d.z * f.x - d.x * f.z) / l); // pan > 0.5 = left
    SetSoundPitch(s, 0.95f + frand() * 0.1f), PlaySound(s);
}
static void build_sound(Vector3 p) { play_at(sImp[1][impN++ % 3], p); } // wood knock
static void build_tick(void) { PlaySound(sTick); }
static void bot_shot(Vector3 p) { play_at(rBot[Vector3Distance(p, pos) > 12][rBotN++ % 6], p); }
// ---------- grenades: thrown with gravity, bounce off the map. HE hurts in 5 m, flash blinds who looks, smoke blocks sight 15 s, molotov burns 7 s ----------
static const float NADE_FUSE[4] = {1.6f, 1.6f, 1.4f, 3.0f};
static int area_on(const Area *a, float now) { return a->t > 0 && now - a->t < (a->type == 2 ? 15 : 7); }
static int smoke_blocks(Vector3 a, Vector3 b) { // the segment a-b passes through a smoke cloud
    float now = (float)GetTime();
    for (int i = 0; i < NNADE; i++) {
        Area *s = &areas[i];
        if (s->type != 2 || !area_on(s, now)) continue;
        Vector3 c = Vector3Add(s->p, (Vector3){0, 1.4f, 0}), ab = Vector3Subtract(b, a);
        float k = Clamp(Vector3DotProduct(Vector3Subtract(c, a), ab) / fmaxf(Vector3DotProduct(ab, ab), 1e-6f), 0, 1);
        if (Vector3Distance(c, Vector3Add(a, Vector3Scale(ab, k))) < s->r * Clamp((now - s->t) / 1.0f, 0.2f, 1)) return 1;
    }
    return 0;
}
static int bot_sees(Vector3 a, Vector3 b) { return clear_line(a, b) && !smoke_blocks(a, b); }
static int player_hurt(int dmg, Vector3 from, float now) { // returns 1 on death. Kevlar takes ~22% while it lasts
    if (php <= 0 || deadUntil || S.mode == LINEUP || S.mode == RANGE) return 0;
    if (FNITE) { int a = (int)fminf(parmor, (float)dmg); parmor -= a, dmg -= a; } // Fortnite: the shield goes first
    else if (VAL) { int a = (int)fminf(parmor, roundf(dmg * 0.66f)); parmor -= a, dmg -= a; } // Valorant shields soak up two thirds until they are gone
    else if (parmor > 0) parmor = fmaxf(0, parmor - dmg * 0.5f), dmg = (int)(dmg * 0.775f);
    dmgFrom = from, dmgT = now, tag = 1;
    if ((php -= dmg) > 0) { deathT = now - 0.3f; return 0; } // hurt: half-strength red flash
    php = 0, deaths++, streak = 0, deathT = msgT = now, msg = S.mode == SITE ? "Killed. Pre-aim the angle at head height" : "Killed", deadUntil = now + (FNITE ? 1.6f : 2.2f + KILLCAM), killerP = from, scope = 0;
    return 1;
}
static int pump_fire(Vector3 eye, float ay, float ap, float now, Vector3 *end) { // ten pellets in a fixed pattern, one in the middle, three round it, six outside: aim decides, not luck. Valorant: fifteen, 1 + 5 + 9. 1 if it hit someone
    float sum[NBOT] = {0};
    int hd[NBOT] = {0}, v = VAL && !FNITE, any = 0;
    Vector3 at[NBOT];
    for (int i = 0; i < (v ? 15 : 10); i++) {
        float r = !i ? 0 : v ? i < 6 ? 1.4f : 2.7f : i < 4 ? 1.1f : 2.3f, a = i * (v ? i < 6 ? 1.257f : 0.698f : i < 4 ? 2.094f : 1.047f);
        Ray ray = {eye, forward_dir(ay + r * cosf(a), ap + r * sinf(a))};
        RayCollision m = map_ray(ray);
        float best = m.hit ? m.distance : 1e9f;
        int head = 0, k = pcHit, bi = bot_ray(ray, now, &best, &head);
        Vector3 e = Vector3Add(eye, Vector3Scale(ray.direction, fminf(best, 60)));
        if (!i) *end = e;
        if (bi >= 0) sum[bi] += v ? val_dmg(8, best, head ? 0 : e.y < bots[bi].p.y + EYE * 0.42f ? 2 : 1) * (S.mode == TAC ? 1 : 2 / 3.0f) : (head ? 16.5f : 9.5f) * Clamp(1.25f - best / 28, 0.1f, 1), hd[bi] += head, at[bi] = e; // full damage to 7 m
        else if (k >= 0) pc_damage(k, 6, e, now);
        else if (m.hit && S.quality >= 2) decals[decalIdx++ % 64] = (Decal){e, m.normal, now, 0};
    }
    for (int i = 0; i < NBOT; i++) if (sum[i] > 0) hits += !any, any = 1, bot_hit(&bots[i], (int)sum[i], hd[i] >= 5, at[i], eye, now);
    return any;
}
// ---------- Fortnite: Box Fight and Edit and Shoot ----------
static Piece cell_wall(int cx, int cz, int d) { return (Piece){P_WALL, 0, d & 1, cx + (d == 0), cz + (d == 1), .foe = 1}; } // the wall on side d of a cell: 0 +x, 1 +z, 2 -x, 3 -z
static void fix(int type, int dir, int cx, int cz, int lv) { pcs[npc++] = (Piece){type, 2, dir, cx, cz, lv, .t = -99}, nfix = npc; }
static void edsh_spawn(float now) { // a target somewhere behind the wall, always where some opening shows it
    float d = 0.7f + 2.2f * frand();
    bots[0] = (Bot){{BW / 2 + (frand() * 2 - 1) * 0.55f * (0.5f + d) * BW, 0, -d * BW}, 100, 0, 0, frand() * 6};
    bots[0].seen = now, bots[0].err = 0, oppYaw = 180, oppPitch = oppDuck = 0, oppWep = 0;
}
static void box_reset(void) { // a round: the zone as it was, both in their corners again
    float now = (float)GetTime();
    npc = nfix = 0, buildP = editI = -1, memset(gone, 0, sizeof gone);
    vel = (Vector3){0}, yaw = pitch = 0, php = 100, parmor = ARMOR0, deadUntil = clearAt = 0, airborne = 0, reloadT = boltT = 0;
    for (int i = 0; i < 5; i++) ammo[i] = mag(i);
    if (S.mode == EDSH) {
        for (int i = -2; i <= 2; i++) if (i) fix(P_WALL, 1, i, 0, 0);
        fix(P_WALL, 0, 0, 0, 0), fix(P_WALL, 0, 1, 0, 0), fix(P_WALL, 1, 0, 1, 0);
        pcs[npc++] = (Piece){P_WALL, 0, 1, 0, 0, 0, .t = -99};
        pos = (Vector3){BW / 2, 0, BW / 2}, drillC = 0, closeSum = 0, edsh_spawn(now);
        return;
    }
    for (int l = 0; l < 3; l++) for (int i = -ZONE; i <= ZONE; i++) fix(P_WALL, 0, -ZONE, i, l), fix(P_WALL, 0, ZONE + 1, i, l), fix(P_WALL, 1, i, -ZONE, l), fix(P_WALL, 1, i, ZONE + 1, l);
    static const int CV[4][4] = {{P_WALL, 1, -2, 0}, {P_WALL, 0, 1, -1}, {P_CONE, 0, 2, -1}, {P_WALL, 1, -1, -1}}; // cover, and the same turned half round the middle
    for (int i = 0; i < 4; i++) {
        int w = CV[i][0] == P_WALL;
        fix(CV[i][0], CV[i][1], CV[i][2], CV[i][3], 0), fix(CV[i][0], CV[i][1], (w && !CV[i][1]) - CV[i][2], (w && CV[i][1]) - CV[i][3], 0);
    }
    int c = GetRandomValue(-ZONE + 1, ZONE - 1);
    pos = (Vector3){(c + 0.5f) * BW, 0, (ZONE + 0.5f) * BW};
    memset(&foe, 0, sizeof foe), foe.cx = -c, foe.cz = -ZONE, foe.t = now + 1.5f;
    bots[0] = (Bot){{(foe.cx + 0.5f) * BW, 0, (foe.cz + 0.5f) * BW}, 200}, oppVel = (Vector3){0}, oppSpd = oppDuck = oppPitch = 0, oppYaw = 180, oppWep = 0;
}
static int foe_put(Piece g, float now) { // its version of pc_place: the slot free, held up, not just destroyed. Slower to replace on the easy level
    for (int i = 0; i < 8; i++) if (gone[i].t && now - gone[i].t < (S.botLevel == 2 ? 0.3f : S.botLevel ? 0.6f : 1.2f) && gone[i].p.type == g.type && gone[i].p.cx == g.cx && gone[i].p.cz == g.cz && gone[i].p.lv == g.lv && gone[i].p.dir == g.dir) return 0;
    if (npc >= NPC || !in_zone(&g) || pc_find(&g) >= 0 || !pc_supported(&g)) return 0;
    g.t = now, pcs[npc++] = g, pc_new_push(&pcs[npc - 1]), build_sound(grid_pt(&g, 0.5f, 0.5f));
    return 1;
}
static int foe_box(int cx, int cz, float now) { // four walls and a roof round a cell, one piece at a time. 1 while it still placed one
    for (int i = 0; i < 5; i++) if (foe_put(i < 4 ? cell_wall(cx, cz, i) : (Piece){P_CONE, 0, 0, cx, cz, 1, .foe = 1}, now)) return foe.place = now + 0.12f, 1;
    return 0;
}
static int foe_edit(int d, Vector3 h, Vector3 to, float now) { // opens its wall on side d, with a shape that shows you if one does. 0: not its wall
    static const int E[6] = {0x010, 0x009, 0x024, 0x1C0, 0x036, 0x01B};
    Piece g = cell_wall(foe.cx, foe.cz, d);
    int k = pc_find(&g), o = GetRandomValue(0, 5);
    if (k < nfix || !pcs[k].foe) return 0;
    for (int i = 0; i < 6; i++) if (pcs[k].edit = E[(o + i) % 6], pcs[k].open = 0, clear_line(h, to)) break;
    build_sound(grid_pt(&g, 0.5f, 0.5f)), (void)now;
    return 1;
}
static void foe_shut(void) { // its box closed again
    for (int d = 0; d < 4; d++) { Piece g = cell_wall(foe.cx, foe.cz, d); int k = pc_find(&g); if (k >= nfix && pcs[k].foe) pcs[k].edit = pcs[k].open = 0; }
}
static void foe_shoot(Vector3 h, float now) { // real bullets: they hit you, or the wall between
    int pump = !foe.pumped && Vector3Distance(h, pos) < 9;
    float sp = (S.botLevel == 2 ? 1.5f : S.botLevel ? 2.4f : 3.6f) + 1.5f * fminf(moveFrac, 1);
    Vector3 to = Vector3Subtract((Vector3){pos.x, pos.y + 1.15f * (1 - 0.28f * duck), pos.z}, h);
    float y = atan2f(to.x, -to.z) * RAD2DEG + (frand() * 2 - 1) * sp, p = atan2f(to.y, hypotf(to.x, to.z)) * RAD2DEG + (frand() * 2 - 1) * sp * 0.6f;
    int dm = 0;
    for (int i = 0; i < (pump ? 7 : 1); i++) {
        Ray r = {h, forward_dir(y + (i ? 2 * cosf(i * 1.047f) : 0), p + (i ? 2 * sinf(i * 1.047f) : 0))};
        RayCollision m = map_ray(r), b = GetRayCollisionBox(r, (BoundingBox){{pos.x - 0.35f, pos.y, pos.z - 0.35f}, {pos.x + 0.35f, pos.y + (EYE + 0.15f) * (1 - 0.28f * duck), pos.z + 0.35f}});
        int hit = b.hit && (!m.hit || b.distance < m.distance), k = pcHit;
        tracers[tracerIdx++ % 8] = (Tracer){Vector3Add(h, Vector3Scale(r.direction, 0.5f)), Vector3Add(h, Vector3Scale(r.direction, hit ? b.distance : m.hit ? m.distance : 40)), now};
        if (hit) dm += pump ? 13 : 19;
        else if (k >= 0) pc_damage(k, pump ? 8 : 26, m.point, now);
    }
    oppWep = pump ? 4 : 0, foe.pumped = 1, foe.shot = now + (pump ? 0.7f : 0.15f), bots[0].shotT = now;
    if (pump) play_at(rShot[2], h); else bot_shot(h);
    if (dm) player_hurt(dm, h, now);
}
static int foe_way(int px, int pz) { // the side its next step toward you goes through, round cover and your walls. -1: none
    enum { N = 2 * ZONE + 1 };
    int far[N][N], shut[N][N][4], best = 99, way = -1;
    for (int x = 0; x < N; x++) for (int z = 0; z < N; z++) {
        far[x][z] = abs(x - ZONE - px) + abs(z - ZONE - pz) == 1 ? 1 : 99;
        for (int s = 0; s < 4; s++) { Piece g = cell_wall(x - ZONE, z - ZONE, s); int k = pc_find(&g); shut[x][z][s] = k >= 0 && (k < nfix || !pcs[k].foe); }
    }
    for (int i = 0; i < npc; i++) if (pcs[i].type >= P_RAMP && !pcs[i].lv && abs(pcs[i].cx) <= ZONE && abs(pcs[i].cz) <= ZONE) for (int s = 0, x = pcs[i].cx + ZONE, z = pcs[i].cz + ZONE; s < 4; s++) far[x][z] = 999, shut[x][z][s] = 1; // no room to stand
    for (int it = 0; it < N * N; it++) for (int x = 0; x < N; x++) for (int z = 0; z < N; z++) for (int s = 0; s < 4; s++) {
        int nx = x + (s == 0) - (s == 2), nz = z + (s == 1) - (s == 3);
        if (shut[x][z][s] || nx < 0 || nz < 0 || nx >= N || nz >= N || (nx == px + ZONE && nz == pz + ZONE)) continue;
        far[x][z] = far[nx][nz] + 1 < far[x][z] ? far[nx][nz] + 1 : far[x][z];
        if (x == foe.cx + ZONE && z == foe.cz + ZONE && far[nx][nz] < best) best = far[nx][nz], way = s;
    }
    return way;
}
static void box_tick(float now, float dt, Vector3 eye) {
    Bot *b = &bots[0];
    Vector3 h = bot_head(b, now), was = b->p;
    if (S.mode == EDSH) {
        Piece *w = &pcs[nfix]; // your wall
        pos.z = fmaxf(pos.z, PR + WT); // you stay in the box, whatever you open
        if (b->hp > 0) b->p.x += dt * 1.1f * sinf(now * 1.3f + b->phase), oppYaw = atan2f(eye.x - h.x, h.z - eye.z) * RAD2DEG;
        else if (!w->edit && editI < 0) { // hit and closed: the time from one to the other is worth as much as the hit
            float t = now - b->deadT, all = now - b->seen;
            drillBest = drillC ? fminf(drillBest, all) : all, drillC++, closeSum += t;
            score += lastPts = 50 + (int)(150 * fmaxf(0, 1 - t / 1.5f)), hitT = now, build_sound(grid_pt(w, 0.5f, 0.5f)), edsh_spawn(now);
        }
        oppVel = Vector3Scale(Vector3Subtract(b->p, was), 1 / fmaxf(dt, 1e-4f)), oppSpd = fabsf(oppVel.x), oppPh += dt * oppSpd * 1.5f;
        return;
    }
    if (deadUntil) { if (now >= deadUntil) box_reset(); return; }
    if (b->hp <= 0) { if (!clearAt) clearAt = now + 1.4f; else if (now >= clearAt) box_reset(); return; }
    static const float WAIT[3] = {2.2f, 1.4f, 0.8f}, REACT[3] = {0.7f, 0.45f, 0.27f};
    int L = S.botLevel, px = (int)floorf(pos.x / BW), pz = (int)floorf(pos.z / BW), dx = px - foe.cx, dz = pz - foe.cz, d = abs(dx) > abs(dz) ? dx > 0 ? 0 : 2 : dz > 0 ? 1 : 3;
    int sees = clear_line(h, eye) || clear_line(h, (Vector3){pos.x, pos.y + 0.6f, pos.z});
    if (sees) foe.blind = 0;
    if (!sees) b->seen = 0; else if (!b->seen) b->seen = now, b->err = ang_to(eye, h);
    float ty = atan2f(eye.x - h.x, h.z - eye.z) * RAD2DEG, tp2 = atan2f(eye.y - h.y, hypotf(eye.x - h.x, eye.z - h.z)) * RAD2DEG;
    oppYaw += remainderf(ty - oppYaw, 360) * Clamp(dt * 10, 0, 1), oppPitch += (tp2 - oppPitch) * Clamp(dt * 10, 0, 1);
    int busy = now < foe.place || (foe.st == 2 && foe_box(foe.nx, foe.nz, now)) || (foe.st != 1 && foe_box(foe.cx, foe.cz, now));
    if (foe.st == 0 && now >= foe.t && !busy) {
        int d2 = abs(dx) > abs(dz) ? dz > 0 ? 1 : 3 : dx > 0 ? 0 : 2, s = abs(dx) + abs(dz) > 1 && frand() < (foe.blind ? 0.7f : 0.25f) ? foe_way(px, pz) : -1; // d2: the other side that faces you
        if (s >= 0) foe.st = 2, foe.nx = foe.cx + (s == 0) - (s == 2), foe.nz = foe.cz + (s == 1) - (s == 3), foe.side = s, foe.t = now + 4; // the next box first, then through the wall between
        else { // the side you are on, sometimes the other one
            foe.blind += foe.blind < 9, foe.st = 1, foe.side = dx && dz && frand() < 0.4f ? d2 : d, foe.pumped = 0, foe.react = now + REACT[L], foe.t = foe.react + 0.5f + 0.5f * frand();
            foe_edit(foe.side, h, eye, now); // not its wall: shoots it down instead
        }
    } else if (foe.st == 1 && now >= foe.t) foe_shut(), foe.st = 0, foe.t = now + WAIT[L] * (0.6f + 0.8f * frand());
    else if (foe.st == 2 && !busy) {
        Vector3 to = {(foe.nx + 0.5f) * BW, 0, (foe.nz + 0.5f) * BW}, m = Vector3Subtract(to, b->p);
        Piece g = cell_wall(foe.cx, foe.cz, foe.side);
        int k = pc_find(&g);
        float l = Vector3Length(m), s = fminf(l, dt * 5.5f);
        if (now >= foe.t || (k >= 0 && !pcs[k].foe)) foe.st = 0, b->p = (Vector3){(foe.cx + 0.5f) * BW, 0, (foe.cz + 0.5f) * BW}; // you took the wall
        else if (k >= 0 && !pcs[k].edit) pcs[k].edit = 0x017, build_sound(grid_pt(&g, 0.5f, 0.5f)); // an arch
        else if (l > 0.02f) b->p = Vector3Add(b->p, Vector3Scale(m, s / l));
        else foe_shut(), foe.cx = foe.nx, foe.cz = foe.nz, foe.st = 0, foe.t = now + WAIT[L] * 0.5f;
    }
    oppVel = Vector3Lerp(oppVel, Vector3Scale(Vector3Subtract(b->p, was), 1 / fmaxf(dt, 1e-4f)), Clamp(dt * 12, 0, 1)), oppSpd = Vector3Length(oppVel), oppPh += dt * oppSpd * 1.5f;
    if (oppSpd > 2.5f && (oppStepT += dt * oppSpd / 2.2f) > 1) oppStepT = 0, play_at(rStep, b->p);
    if (now >= foe.shot && now >= b->blindT && (sees ? now - b->seen > REACT[L] : foe.st == 1 && now >= foe.react)) foe_shoot(bot_head(b, now), now);
}
static Vector3 free_spot(Vector3 from, int far) { // random bot spot out of sight of `from` (far: 8 m+ away); falls back to any spot
    for (int t = 0; t < 40; t++) {
        Vector3 p = spot_rnd();
        if ((t > 30 || !clear_line(Vector3Add(p, (Vector3){0, EYE, 0}), from)) && (!far || Vector3Distance(p, from) > 8)) return p;
    }
    return spot_at(SP0);
}
static void dm_respawn(void) { // deathmatch: only you come back, somewhere no living bot can see
    Vector3 p = site_start(&yaw);
    for (int t = 0; t < 30; t++) {
        Vector3 s = spot_rnd(), q = {s.x, s.y + EYE, s.z};
        int ok = 1;
        for (int i = 0; i < NBOT; i++) ok &= bots[i].hp <= 0 || !clear_line(Vector3Add(bots[i].p, (Vector3){0, EYE, 0}), q);
        if (ok) { p = s; break; }
    }
    pos = p, vel = (Vector3){0, 0, 0}, php = 100, parmor = ARMOR0, protT = (float)GetTime() + 2;
}
static Nade nade_new(Vector3 eye, float now) {
    Vector3 f = forward_dir(yaw, pitch);
    return (Nade){Vector3Add(eye, Vector3Scale(f, 0.5f)), Vector3Add(Vector3Scale(f, 15), (Vector3){vel.x, vel.y + 2, vel.z}), now, nadeType, 1, 0};
}
static int nade_step(Nade *n) { // 1/128 s of flight, 1 when it goes off. Fixed steps: the same throw lands in the same place at any frame rate
    float h = 1 / 128.0f, l;
    n->v.y -= 20 * h, n->age += h, l = Vector3Length(n->v) * h;
    RayCollision rc = l > 0 ? map_ray_to((Ray){n->p, Vector3Normalize(n->v)}, l + 0.05f) : (RayCollision){0};
    if (rc.hit && rc.distance < l + 0.05f) { // bounce, losing most of the speed
        if (n->type == 3 && rc.normal.y > 0.7f) return n->p = rc.point, 1; // molotov bursts on the ground
        n->p = Vector3Add(rc.point, Vector3Scale(rc.normal, 0.05f));
        n->v = Vector3Scale(Vector3Subtract(n->v, Vector3Scale(rc.normal, 2 * Vector3DotProduct(n->v, rc.normal))), 0.45f);
    } else n->p = Vector3Add(n->p, Vector3Scale(n->v, h));
    if (n->p.y < 0.05f) n->p.y = 0.05f, n->v.y = fabsf(n->v.y) * 0.4f, n->v.x *= 0.8f, n->v.z *= 0.8f;
    return n->age > NADE_FUSE[n->type] || (n->type == 2 && n->age > 0.6f && Vector3Length(n->v) < 0.5f);
}
// ---------- Grenade Practice ----------
static const Color NC[4] = {{70, 90, 60, 255}, {200, 200, 210, 255}, {150, 150, 150, 255}, {160, 90, 40, 255}}; // HE, flash, smoke, molotov
static void lus_save(void) { // beside the old file, then swapped in, like the settings
    char tmp[600];
    snprintf(tmp, sizeof tmp, "%s.tmp", data_path(luFile));
    FILE *f = fopen(tmp, "w");
    if (!f) { msg = "Could not save the lineup", msgT = (float)GetTime(); return; }
    fprintf(f, "map,grenade,x,y,z,yaw,pitch,hit_x,hit_y,hit_z\n");
    for (int i = 0; i < nlu; i++) fprintf(f, "%s,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n", MAP_NAMES[lus[i].map], lus[i].type, lus[i].x, lus[i].y, lus[i].z, lus[i].yaw, lus[i].pitch, lus[i].hit.x, lus[i].hit.y, lus[i].hit.z);
    if (!(fclose(f) == 0 && file_swap(tmp, data_path(luFile)))) msg = "Could not save the lineup", msgT = (float)GetTime();
}
static void lus_load(void) {
    char l[256], m[32];
    Lineup u;
    FILE *f = fopen(data_path(luFile), "r");
    for (nlu = 0, luSel = -1; f && fgets(l, sizeof l, f) && nlu < 256;) {
        if (sscanf(l, "%31[^,],%d,%f,%f,%f,%f,%f,%f,%f,%f", m, &u.type, &u.x, &u.y, &u.z, &u.yaw, &u.pitch, &u.hit.x, &u.hit.y, &u.hit.z) != 10 || u.type < 0 || u.type > 3 || !(fabsf(u.x) < 500 && fabsf(u.y) < 100 && fabsf(u.z) < 500 && fabsf(u.yaw) < 1e6f && fabsf(u.pitch) <= 89 && isfinite(u.hit.x + u.hit.y + u.hit.z))) continue; // a file people edit and share
        for (u.map = 0; u.map < NMAPS && strcmp(m, MAP_NAMES[u.map]); u.map++) {}
        if (u.map < NMAPS) lus[nlu++] = u;
    }
    if (f) fclose(f);
}
static void lu_go(const Lineup *u) { pos = (Vector3){u->x, u->y, u->z}, vel = (Vector3){0}, yaw = u->yaw, pitch = u->pitch, nadeType = u->type, stepLag = 0, airborne = 0, skipDelta = 1, memset(nades, 0, sizeof nades), memset(areas, 0, sizeof areas), flashT = -9; }
static void lu_path(Vector3 eye) { // where the grenade in your hand would go. Worked out again only when you move
    static Nade was;
    static int map = -1;
    Nade n = nade_new(eye, 0);
    if (map == S.siteMap && !memcmp(&n, &was, sizeof n) && luN) return;
    was = n, map = S.siteMap, luN = 0;
    for (int i = 0; i < 640; i++) { if (i % 4 == 0) luPath[luN++] = n.p; if (nade_step(&n)) break; }
    luPath[luN++] = n.p;
}
static void lu_landed(const Nade *n, float now) { // told apart from a saved throw of this kind near where you stood
    static char s[64];
    int k = -1;
    for (int i = 0; i < nlu; i++) if (lus[i].map == S.siteMap && lus[i].type == n->type && hypotf(lus[i].x - luBack.x, lus[i].z - luBack.z) < 2 && (k < 0 || Vector3Distance(n->p, lus[i].hit) < Vector3Distance(n->p, lus[k].hit))) k = i;
    if (k >= 0) snprintf(s, sizeof s, "%.1f m from the saved spot", Vector3Distance(n->p, lus[k].hit)), hits += Vector3Distance(n->p, lus[k].hit) < 1;
    else snprintf(s, sizeof s, "Landed %.0f m away", hypotf(n->p.x - luBack.x, n->p.z - luBack.z));
    msg = s, msgT = now;
}
static void lu_tick(Vector3 eye, float now) {
    if (BPRESS(B_INSPECT)) luPathOn = !luPathOn, inspT = -9;
    if (BPRESS(B_BUY) && luBackOn) lu_go(&luBack), PlaySound(sTick);
    if (BPRESS(B_LAST)) for (int i = 1; i <= nlu; i++) if (lus[(luSel + i) % nlu].map == S.siteMap) { luSel = (luSel + i) % nlu, lu_go(&lus[luSel]), PlaySound(sTick); break; }
    if (BPRESS(B_USE) && now - doorNear > 0.1f) {
        lu_path(eye);
        if (duck > 0.05f || airborne || hspeed() > 0.2f) msg = "Stand still to save", msgT = now;
        else if (nlu == 256) msg = "256 lineups saved, delete one first", msgT = now;
        else lus[luSel = nlu++] = (Lineup){S.siteMap, nadeType, pos.x, pos.y, pos.z, yaw, pitch, luPath[luN - 1]}, msg = "Lineup saved", msgT = now, lus_save(), PlaySound(sTick);
    }
    if (IsKeyPressed(KEY_DELETE) && luSel >= 0 && luSel < nlu && lus[luSel].map == S.siteMap && hypotf(lus[luSel].x - pos.x, lus[luSel].z - pos.z) < 1) memmove(lus + luSel, lus + luSel + 1, (--nlu - luSel) * sizeof *lus), luSel = -1, msg = "Lineup deleted", msgT = now, lus_save(), PlaySound(sTick);
}
static void throw_nade(Vector3 eye, float now) {
    Nade n = nade_new(eye, now);
    throwP = n.p, throwV = n.v, throwCnt++, n.by = ME, nades[nadeIdx++ % NNADE] = n;
    luBack = (Lineup){S.siteMap, nadeType, pos.x, pos.y - jumpH, pos.z, yaw, pitch}, luBackOn = 1, kills += S.mode == LINEUP;
    nadeT = now, PlaySound(sWhoosh);
}
static void nade_you(int dmg, int by, int gun, Vector3 at, float now) { // your own grenades and theirs hurt you, those of your team do not
    if (S.mode != TAC) player_hurt(dmg, at, now);
    else if (by == ME || TEAM(by)) tac_hurt(ME, dmg, 0, by, gun, at, now);
}
static void nade_go(Nade *n, Vector3 eye, float now) { // detonate
    n->live = 0;
    if (S.mode == LINEUP) lu_landed(n, now);
    if (n->type == 0) { // HE: up to 98 damage, falls off to 0 at 5 m, walls block it
        PlaySound(sBoom), burst(n->p, (Color){255, 170, 70, 255}, 40, 9), boomT = now, boomP = n->p;
        for (int k = 0; k < 6; k++) puff(n->p, (Vector3){frand() - 0.5f, frand(), frand() - 0.5f}, (Color){70, 64, 58, 255}, 1.6f);
        for (int i = 0; i < NBOT && !n->remote; i++) {
            Bot *b = &bots[i];
            Vector3 c = Vector3Add(b->p, (Vector3){0, 1.2f, 0});
            float d = Vector3Distance(c, n->p);
            if (b->hp <= 0 || d > 5 || MATES(i, n->by) || !clear_line(n->p, c)) continue;
            if (S.mode == ARENA) arena_hit((int)(98 * (1 - d / 5)), 0, c, now);
            else if (S.mode == TAC && n->by != ME) tac_hurt(i, (int)(98 * (1 - d / 5)), 0, n->by, 5, c, now);
            else killGun = 5, bot_hit(b, (int)(98 * (1 - d / 5)), 0, c, eye, now), killGun = -1;
        }
        float d = Vector3Distance(eye, n->p);
        if (BOTS && d < 5 && clear_line(n->p, eye)) nade_you((int)(98 * (1 - d / 5)), n->by, 5, n->p, now);
    } else if (n->type == 1) { // flash: full white if you face it, weaker from the side
        PlaySound(sPop), burst(n->p, WHITE, 16, 6);
        if (clear_line(n->p, eye) && (n->by == ME || !MATES(ME, n->by))) {
            float dot = Vector3DotProduct(forward_dir(yaw, pitch), Vector3Normalize(Vector3Subtract(n->p, eye)));
            flashA = Clamp(0.35f + 0.65f * (dot + 0.2f) / 1.2f, 0.25f, 1) * Clamp(1.6f - Vector3Distance(eye, n->p) / 25, 0.3f, 1), flashT = now;
        }
        for (int i = 0; i < NBOT && !n->remote; i++)
            if (bots[i].hp > 0 && clear_line(n->p, bot_head(&bots[i], now)) && !MATES(i, n->by) && (S.mode != TAC || Vector3DotProduct(forward_dir(pl[i].yaw, 0), Vector3Subtract(n->p, pl[i].eye)) > -1)) bots[i].blindT = now + (S.mode == TAC ? 1.7f : 3), bots[i].seen = 0;
    } else areas[areaIdx++ % NNADE] = (Area){{n->p.x, top_at(n->p.x, n->p.z, n->p.y + 0.1f, 0), n->p.z}, now, n->type == 2 ? 3.2f : 2.5f, now, n->type, n->remote, n->by}, PlaySound(sWhoosh2);
}
static void nades_tick(float now, Vector3 eye) {
    for (int i = 0; i < NNADE; i++) {
        Nade *n = &nades[i];
        while (n->live && n->age < now - n->t) if (nade_step(n)) nade_go(n, eye, now);
    }
    for (int i = 0; i < NNADE; i++) { // fire burns whoever stands in it, 8 damage every 0.25 s
        Area *a = &areas[i];
        if (a->type != 3 || a->remote || !area_on(a, now) || now - a->tick < 0.25f) continue;
        a->tick = now;
        for (int j = 0; j < NBOT; j++)
            if (bots[j].hp > 0 && !MATES(j, a->by) && fabsf(bots[j].p.y - a->p.y) < 2 && Vector2Distance((Vector2){bots[j].p.x, bots[j].p.z}, (Vector2){a->p.x, a->p.z}) < a->r) killGun = 6, S.mode == ARENA ? arena_hit(8, 0, bots[j].p, now) : S.mode == TAC && a->by != ME ? tac_hurt(j, 8, 0, a->by, 6, Vector3Add(bots[j].p, (Vector3){0, 1, 0}), now) : bot_hit(&bots[j], 8, 0, Vector3Add(bots[j].p, (Vector3){0, 1, 0}), eye, now);
        if (BOTS && jumpH < 0.3f && fabsf(pos.y - a->p.y) < 2 && Vector2Distance((Vector2){pos.x, pos.z}, (Vector2){a->p.x, a->p.z}) < a->r) nade_you(8, a->by, 6, a->p, now);
        killGun = -1;
    }
}
static void door_turn_v(int i, float now) { if (now - vdT[i] > 1.4f) vdOpen[i] = !vdOpen[i], vdT[i] = now, play_at(sShing, vdoor[i]->c), play_at(sThump, vdoor[i]->c); }
static void gates_doors(float now) { // walk into a gate: out of the other one. Doors: Use, and bots open what is in their way
    if (vdMap != S.siteMap) doors_find();
    int nd = -1;
    for (int i = 0; i < nvd; i++) {
        if (S.mode != ARENA && Vector2Distance((Vector2){pos.x, pos.z}, (Vector2){vdoor[i]->c.x, vdoor[i]->c.z}) < DOOR_R + 1.4f) nd = i;
        for (int j = 0; j < NBOT; j++) if (bots[j].hp > 0 && bots[j].moving && !vdOpen[i] && Vector2Distance((Vector2){bots[j].p.x, bots[j].p.z}, (Vector2){vdoor[i]->c.x, vdoor[i]->c.z}) < DOOR_R + (S.mode == TAC ? 6 : 1.5f)) door_turn_v(i, now); // 5v5: they run, the wing takes 1.4 s
    }
    doorNear = nd >= 0 && now - vdT[nd] > 1.4f ? now : doorNear;
    if (nd >= 0 && BPRESS(B_USE) && !deadUntil) door_turn_v(nd, now);
    doors_set(now);
    const short *g = MD->v ? MD->v->gate : 0;
    if (!g || !g[0] || CUSTOM || (S.mode == TAC && now < tac.live)) return;
    int in = 0;
    for (int i = 0; i < 2; i++) {
        Vector2 p = vm_at(MD->v, g[3 * i], g[3 * i + 1]), q = vm_at(MD->v, g[3 - 3 * i], g[4 - 3 * i]);
        if (Vector2Distance((Vector2){pos.x, pos.z}, p) > 1.3f || deadUntil) continue;
        in = 1;
        if (gateIn) break; // just came out here
        float turn = g[5 - 3 * i] - yaw, c = cosf(turn * DEG2RAD), s = sinf(turn * DEG2RAD);
        play_at(sWhoosh2, (Vector3){p.x, 1, p.y}), pos = (Vector3){q.x, floor_h(q.x, q.y), q.y}, yaw += turn, vel = (Vector3){vel.x * c - vel.z * s, vel.y, vel.x * s + vel.z * c}, stepLag = 0, gateT = now;
        SetSoundPan(sWhoosh2, 0.5f), SetSoundVolume(sWhoosh2, 1), PlaySound(sWhoosh2);
        break;
    }
    gateIn = in;
}
static void bomb_plant(float now, Vector3 at) {
    bombT = now, plantP = 0, bombP = (Vector3){at.x, at.y + 0.05f, at.z}, msg = VAL ? "Bomb planted. Hold the site for 45 s" : "Bomb planted. Hold the site for 40 s", msgT = now;
    if (S.mode == MATCH) { tm.at = bombP, tm.t = now, tm.st = 0, tm.go = now + 2; return; } // the ones still alive come for it
    for (int k = 0; k < 3; k++) { // three rotate in from spawn through the doors
        int j = NBOT - 1 - k, dr = k % 2;
        if (MD->v) { // from somewhere out of sight, 12 to 26 s of walking away
            nav_to(j, at.x, at.z);
            Vector3 p = spot_at(0), eye = {at.x, at.y + EYE, at.z};
            for (int t = 0, best = 1 << 30; t < 200 && best; t++) { // no such spot on this side of the map: the nearest to it
                Vector3 q = spot_at(GetRandomValue(0, NSPOTS - 1));
                int d = navD[j][nav_cell(q.x, q.z)], c = (d > 36 && d < 78 ? 0 : abs(d - 57)) + 500 * clear_line(Vector3Add(q, (Vector3){0, EYE, 0}), eye);
                if (c < best) best = c, p = q;
            }
            bots[j] = (Bot){p, 100, 0, bot_rt(), frand() * 6, .walk = 1, .nwp = 1, .wp = {{at.x, at.z}}};
            continue;
        }
        float lx = MD->lane[dr]; // spawn-side lane clear of crates and walls
        bots[j] = (Bot){{lx + (k == 2 ? 0.8f : 0), 0, 15.5f - k * 0.8f}, 100, 0, bot_rt(), frand() * 6};
        bots[j].walk = 1, bots[j].nwp = 4, bots[j].iwp = 0;
        bots[j].wp[0] = (Vector2){lx, 6}, bots[j].wp[1] = (Vector2){MD->door[dr].x, MD->door[dr].y - 2}, bots[j].wp[3] = (Vector2){bombP.x + (dr ? 1 : -1), bombP.z};
        bots[j].wp[2] = MD->via[dr]; // round the site cover on an open lane
    }
}
// The team in a Match. st 0: everyone holds an angle. Seen, heard or a mate shot: 1 the two nearest (all of them once the bomb is down) walk up and stop just out of your sight,
// 2 one works out a flash that opens over you, 3 it is thrown, 4 they run in together. A death on the way: the rest go at once, while you are still busy with it
static int tm_shows(int i) { // its next step would put it in view of where you were
    Bot *b = &bots[i];
    Vector2 g = nav_next(i, b->p.x, b->p.z), d = Vector2Normalize((Vector2){g.x - b->p.x, g.y - b->p.z});
    return clear_line((Vector3){b->p.x + 1.2f * d.x, b->p.y + EYE, b->p.z + 1.2f * d.y}, (Vector3){tm.at.x, tm.at.y + EYE, tm.at.z});
}
static void tm_send(int i, int plan, Vector3 to) { Bot *b = &bots[i]; b->plan = plan, b->walk = b->nwp = 1, b->iwp = 0, b->wp[0] = (Vector2){to.x, to.z}, nav_to(i, to.x, to.z); }
static void team_tick(float now) {
    int up = 0, busy = 0, in = 0, seen = 0, quiet = VAL && QUIET;
    float near = 1e9f;
    for (int i = 0; i < mt.nb; i++) if (bots[i].hp > 0) up++, seen |= bots[i].seen > 0, busy += bots[i].plan == 1, in += bots[i].plan > 0, near = fminf(near, Vector3Distance(bots[i].p, pos));
    int died = up < tm.up, shot = shotCnt != tm.shots;
    tm.up = up, tm.shots = shotCnt;
    if (seen || died || (shot && near < (quiet ? 18 : 40)) || (moveFrac > 0.6f && !airborne && near < 14)) tm.at = pos, tm.t = now;
    if (mt.over || !up) return;
    if (died && tm.st && tm.st < 3 && in) tm.st = 3, tm.go = now;
    if (tm.st == 0 && now >= tm.go && (bombT || now - tm.t < 1)) {
        for (int n = bombT ? up : 2; n > 0; n--) {
            int k = -1;
            for (int i = 0; i < mt.nb; i++) if (bots[i].hp > 0 && !bots[i].plan && (k < 0 || Vector3Distance(bots[i].p, tm.at) < Vector3Distance(bots[k].p, tm.at))) k = i;
            if (k < 0) break;
            tm_send(k, 1, bombT ? bombP : tm.at);
            if (bombT && navD[k][nav_cell(bots[k].p.x, bots[k].p.z)] * NVC / 4.4f + DEFUSE_T + 0.5f > BLAST - (now - bombT)) bots[k].walk = 0, bots[k].plan = -1; // too late to defuse: it stays away and keeps its rifle
        }
        tm.st = 1, tm.go = now + (bombT ? 12 : 7);
    } else if (tm.st == 1) {
        for (int i = 0; i < mt.nb; i++) if (bots[i].hp > 0 && bots[i].plan == 1 && (bots[i].seen || bots[i].iwp >= bots[i].nwp || tm_shows(i))) bots[i].plan = 2, bots[i].walk = 0, busy--;
        if (busy > 0 && now < tm.go) return;
        tm.st = 2, tm.k = 0, tm.best = 9, tm.who = -1;
        for (int i = 0; i < mt.nb; i++) if (bots[i].hp > 0 && bots[i].plan > 0 && !bots[i].seen && tb[i].flash) tm.who = i;
    } else if (tm.st == 2) { // one throw a frame, twelve to pick from
        if (tm.who < 0 || bots[tm.who].hp <= 0) { tm.st = 3, tm.go = now; return; }
        Vector3 h = Vector3Add(bots[tm.who].p, (Vector3){0, EYE, 0}), t = {tm.at.x, tm.at.y + EYE, tm.at.z};
        float y = atan2f(t.x - h.x, h.z - t.z) * RAD2DEG + (tm.k % 3 - 1) * 16, p = 10 + tm.k / 3 * 15;
        for (int go = tm.k >= 12, a = 1; a; a = 0) {
            Vector3 f = go ? forward_dir(tm.by, tm.bp) : forward_dir(y, p);
            Nade n = {Vector3Add(h, Vector3Scale(f, 0.5f)), Vector3Add(Vector3Scale(f, 15), (Vector3){0, 2, 0}), now, 1, 1, 1}; // remote: its own side looks away
            if (go) { if (tm.best < 9) nades[nadeIdx++ % NNADE] = n, tb[tm.who].flash = 0, play_at(sWhoosh, h); tm.st = 3, tm.go = now + (tm.best < 9 ? NADE_FUSE[1] + 0.05f : 0); break; }
            while (!nade_step(&n)) {}
            float d = Vector3Distance(n.p, t);
            if (d < tm.best && clear_line(n.p, t)) tm.best = d, tm.by = y, tm.bp = p;
        }
        tm.k++;
    } else if (tm.st == 3 && now >= tm.go) {
        for (int i = 0; i < mt.nb; i++) if (bots[i].hp > 0 && bots[i].plan > 0) tm_send(i, 3, bombT && now - tm.t > 3 ? bombP : tm.at);
        tm.st = 4, tm.go = now + 1;
    } else if (tm.st == 4 && now >= tm.go) { // keep after you while they know where you are; then hold where they stand, or go for the bomb
        int lost = now - tm.t > 5;
        for (int i = 0; i < mt.nb; i++) {
            if (bots[i].hp <= 0 || bots[i].plan < 1) continue;
            if (!lost) tm_send(i, 3, tm.at);
            else if (bombT) { if (bots[i].iwp >= bots[i].nwp && hypotf(bots[i].p.x - bombP.x, bots[i].p.z - bombP.z) > 1.4f) tm_send(i, 3, bombP); }
            else bots[i].plan = bots[i].walk = 0;
        }
        tm.go = now + 1;
        if (!in || (lost && !bombT)) tm.st = 0, tm.go = now + 2;
    }
}
static void bot_goal(Bot *b) { // roamers: a new spot to walk to
    Vector3 s = spot_rnd();
    if (MD->v) { // big map: rather the nearer of two, and count the way there
        Vector3 t = spot_rnd();
        if (Vector3Distance(t, pos) < Vector3Distance(s, pos)) s = t;
        nav_to((int)(b - bots), s.x, s.z);
    }
    b->wp[0] = (Vector2){s.x, s.z}, b->nwp = 1, b->iwp = 0;
}
#define NAV (MD->v || ROUNDS) // bots find their way on the grid; elsewhere they walk straight at their goal
static int bar_stop(Vector3 *p, int def);
static void bots_tick(float now, float dt, Vector3 eye) { // walking, deathmatch respawns, the bomb
    if (S.mode == TAC && now < tac.live && !tac.bars) return;
    for (int i = 0; i < NBOT; i++) {
        Bot *b = &bots[i];
        b->moving = 0;
        if (S.mode == DM && b->hp <= 0 && b->deadT && now - b->deadT > 3) { // respawn out of your sight
            Vector3 p = free_spot(eye, 1);
            *b = (Bot){p, 100, 0, bot_rt(), frand() * 6}, b->walk = 1;
        }
        if (b->hp <= 0 || !b->walk || (S.mode == TAC ? pl[i].stand : b->seen)) continue; // a bot that sees you stops and fights
        if (b->iwp >= b->nwp) { if (BUYS) continue; bot_goal(b); }
        Vector2 g = b->wp[b->iwp], d = {g.x - b->p.x, g.y - b->p.z};
        float l = sqrtf(d.x * d.x + d.y * d.y);
        if (l < 0.3f || (NAV && l < 0.8f)) { b->iwp++; continue; }
        if (NAV && l > 1.5f * NVC) g = nav_next(i, b->p.x, b->p.z), d = (Vector2){g.x - b->p.x, g.y - b->p.z}, l = fmaxf(Vector2Length(d), 0.01f);
        float sp = S.mode == TAC ? b->plan ? 2.4f : 4.9f : b->plan == 3 || (S.mode == MATCH && bombT) ? 4.4f : 2.4f, st = fminf(l, sp * dt); // a push or a retake runs, and you hear it
        b->face = atan2f(d.x, d.y);
        float nx = b->p.x + d.x / l * st, nz = b->p.z + d.y / l * st;
        if (S.mode == TAC && tac_fire((Vector3){nx, b->p.y, nz}, now) > 0 && tac_fire(b->p, now) <= 0) continue; // waits for the fire to burn out
        Vector3 to = {nx, b->p.y, nz};
        if (S.mode == TAC && now < tac.live && bar_stop(&to, TEAM(i) != tac.atk)) { b->p.x = to.x, b->p.z = to.z; continue; } // waits at the barrier
        if (NAV) b->p.x = nx, b->p.z = nz; // the grid already keeps clear of the walls
        else {
        if (!in_block(nx, b->p.z, 0.35f)) b->p.x = nx; // slide along blocks
        if (!in_block(b->p.x, nz, 0.35f)) b->p.z = nz;
        if (in_block(nx, b->p.z, 0.35f) && in_block(b->p.x, nz, 0.35f)) { if (!BUYS) bot_goal(b); else b->p.x += (frand() - 0.5f) * 0.1f; } // stuck
        }
        if (MD->v) b->p.y = Lerp(b->p.y, floor_h(b->p.x, b->p.z), Clamp(dt * 14, 0, 1)); // steps and ramps
        b->moving = 1;
        if (b->ph += dt * sp * 1.5f, (b->stepT += dt * sp / 2.2f) > 1) b->stepT = 0, play_at(rStep, b->p); // footsteps: loud and panned in Sound Hunt
    }
    if (!BUYS || S.mode == TAC || mt.over) return;
    int inSite = 0;
    for (int i = 0; i < NSITE; i++) inSite |= CheckCollisionPointRec((Vector2){pos.x, pos.z}, site_rc(i));
    if (!bombT) { // plant: hold Use for 3.2 s on the site, standing still
        plantP = inSite && BDOWN(B_USE) && !deadUntil && hspeed() < 0.5f ? plantP + dt / PLANT_T : 0;
        if (plantP >= 1) bomb_plant(now, pos);
        return;
    }
    for (int i = 0; i < NBOT; i++) { // a bot on the bomb defuses it unless it dies
        Bot *b = &bots[i];
        if (b->hp > 0 && Vector2Distance((Vector2){b->p.x, b->p.z}, (Vector2){bombP.x, bombP.z}) < (S.mode == MATCH ? 2.4f : 1.5f)) b->defuse += dt;
        if (b->defuse >= DEFUSE_T) { round_over(0, S.mode == MATCH ? "Bomb defused" : "Bomb defused  +$1900", now); return; }
    }
    if (now - bombT >= BLAST) { // held: the bomb goes off
        lastPts = 1000, score += 1000;
        burst(Vector3Add(bombP, (Vector3){0, 1, 0}), (Color){255, 160, 60, 255}, 40, 9);
        round_over(1, S.mode == MATCH ? "The bomb went off" : "Bomb exploded  +1000  +$3500", now);
    }
}
#include "tac.h"
static void arena_spawn(void) { pos = netHost ? SITE_SPAWN : MD->spawn2, pos.y = MD->v ? floor_h(pos.x, pos.z) : 0, vel = (Vector3){0, 0, 0}, yaw = netHost ? 0 : 180, pitch = 0, php = 100; }
static void arena_reset(void) { memset(bots, 0, sizeof bots), memset(nades, 0, sizeof nades), memset(areas, 0, sizeof areas), arena_spawn(), deadUntil = 0; } // opponent stays hidden until a packet arrives
static void arena_hit(int dmg, int head, Vector3 at, float now) { // the shooter decides hits; the victim applies them from `dealt`
    if (bots[0].hp <= 0) return;
    dealt += dmg, lastHead = head, hitT = now, bots[0].hitT = now;
    play_hit(hits);
    if (S.quality >= 2) burst(at, head == 1 ? WHITE : (Color){255, 90, 90, 255}, head ? 14 : 6, 4);
    if (head == 1) head_fx(at);
}
static void arena_start(const char *join) {
    netHost = !join;
    int e = net_open(NET_PORT, join);
    if (e) { msg = e == -2 ? "Could not find that address" : "Port 27015 is busy. Is another AimMaster hosting?", msgT = (float)GetTime(); return; }
    netOn = 1, netLink = 0, dealt = shotCnt = 0, oppShot = -1;
    if (netHost) upnp_start(NET_PORT);
    S.mode = ARENA, start_round();
}
static void net_shutdown(void) { // leave: close the socket, remove the router mapping
    if (!netOn) return;
    netOn = netLink = 0;
    net_close();
    if (netHost) upnp_stop();
}
static void net_tick(float now, float dt) {
    NetPkt p;
    Bot *b = &bots[0];
    while (net_recv(&p, sizeof p) == sizeof p) {
        if (memcmp(p.magic, "AM39", 4) || !isfinite(p.nx + p.ny + p.nz + p.vx + p.vy + p.vz) || !isfinite(p.x + p.y + p.z + p.yaw + p.pitch + p.duck) || fabsf(p.x) > 500 || fabsf(p.y) > 500 || fabsf(p.z) > 500) continue; // untrusted input
        p.hp = p.hp < 0 ? 0 : p.hp > 100 ? 100 : p.hp;
        if (!netLink) {
            netLink = 1, oppThrow = p.nade, lastDealt = p.dealt, oppDeaths = p.deaths, oppShot = p.shot, b->p = (Vector3){p.x, p.y, p.z}, msg = "Opponent connected", msgT = now;
            if (!netHost) arena_spawn();
        }
        netSeen = now, oppPos = (Vector3){p.x, p.y, p.z}, oppYaw = p.yaw, oppPitch = Clamp(p.pitch, -89, 89), oppDuck = Clamp(p.duck, 0, 1), oppWep = p.wep & 3;
        if (p.dealt < lastDealt) lastDealt = p.dealt; // opponent restarted the game
        if (p.dealt > lastDealt) {
            int d = p.dealt - lastDealt > 400 ? 400 : p.dealt - lastDealt;
            lastDealt = p.dealt;
            if (php > 0 && !deadUntil) {
                php -= d, deathT = now - 0.3f, tag = 1;
                if (php <= 0) php = 0, deaths++, streak = 0, deadUntil = now + 2.5f + KILLCAM, deathT = msgT = now, msg = "Killed. Respawning...", killerP = bot_head(b, now), scope = 0;
            }
        }
        if (p.deaths > oppDeaths && p.deaths - oppDeaths < 100) {
            kill_fx(lastHead, now), kills += p.deaths - oppDeaths, heads += lastHead == 1, streak++, bestStreak = streak > bestStreak ? streak : bestStreak, score = kills;
            memmove(feed + 1, feed, 3 * sizeof(Feed)), feed[0] = (Feed){now, 0, lastHead, GID(wep)}, nfeed += nfeed < 4;
        }
        oppDeaths = p.deaths;
        if (p.nade != oppThrow) { // opponent threw a grenade: simulate it here for its flash, smoke and fire (they deal its damage)
            Vector3 np = {Clamp(p.nx, -500, 500), Clamp(p.ny, -50, 100), Clamp(p.nz, -500, 500)}, nv = {p.vx, p.vy, p.vz};
            if (Vector3Length(nv) > 40) nv = Vector3Scale(Vector3Normalize(nv), 40);
            oppThrow = p.nade, nades[nadeIdx++ % NNADE] = (Nade){np, nv, now, p.nadeType & 3, 1, 1};
            play_at(sWhoosh, np);
        }
        if (p.shot != oppShot) { // opponent fired: sound, muzzle tracer along their view
            Vector3 h = bot_head(b, now), f = forward_dir(oppYaw, oppPitch);
            oppShot = p.shot, b->shotT = now;
            if (oppWep == 0) bot_shot(h);
            else play_at(rShot[oppWep == 3 ? 2 : 1], h);
            tracers[tracerIdx++ % 8] = (Tracer){Vector3Add(h, Vector3Scale(f, 0.6f)), Vector3Add(h, Vector3Scale(f, fminf(map_hit((Ray){h, f}), 60))), now};
        }
        if (p.hp <= 0 && b->hp > 0) b->deadT = now;
        if (p.hp > 0) b->deadT = 0;
        b->hp = p.hp;
    }
    if (netLink) {
        Vector3 np = Vector3Distance(b->p, oppPos) > 3 ? oppPos : Vector3Lerp(b->p, oppPos, Clamp(dt * 15, 0, 1)); // smooth, snap on respawn
        oppSpd = Lerp(oppSpd, Vector2Distance((Vector2){np.x, np.z}, (Vector2){b->p.x, b->p.z}) / fmaxf(dt, 1e-4f), Clamp(dt * 10, 0, 1));
        oppVel = Vector3Lerp(oppVel, Vector3Scale(Vector3Subtract(np, b->p), 1 / fmaxf(dt, 1e-4f)), Clamp(dt * 10, 0, 1));
        if (b->p.y < 0.05f) oppPh += dt * oppSpd * 1.5f; // their step phase, on the ground
        if (b->hp > 0) b->p = np;
        if (b->hp > 0 && oppSpd > 2.5f && (oppStepT += dt * oppSpd / 2.2f) > 1) oppStepT = 0, play_at(rStep, b->p); // you hear them run
        if (now - netSeen > 3) netLink = 0, b->hp = 0, b->deadT = 0, msg = "Opponent left", msgT = now, net_forget(netHost);
    }
    if (deadUntil && now >= deadUntil) deadUntil = 0, arena_spawn();
    if (now >= netSendT) {
        netSendT = now + 1 / 60.0f;
        NetPkt o = {{'A', 'M', '3', '9'}, pos.x, pos.y, pos.z, yaw, pitch, duck, php, dealt, deaths, (unsigned char)wep, (unsigned char)shotCnt, (unsigned char)throwCnt, (unsigned char)nadeType, throwP.x, throwP.y, throwP.z, throwV.x, throwV.y, throwV.z};
        net_send(&o, sizeof o);
    }
}

static void sell_item(int i) { // Valorant: what you bought this round goes back for its price
    const Ware *w = &SHOP[i];
    if (!VAL || i >= NSHOP || !(bought >> i & 1) || !w->price) return;
    if (w->gun >= 0 && (w->gun & 7) == 1) { if (w->gun != 1 + 8 * ownPist) return; own_gun(1); }
    else if (w->gun >= 0) { if (w->gun != ownGun) return; ownGun = -1; if (wep == (w->gun & 7)) wep = lastWep = 1; }
    else if (w->armor) { if (ownArmor != w->armor) return; parmor = ownArmor = 0; }
    else if (!nadeCnt[w->nade - 1]--) { nadeCnt[w->nade - 1] = 0; return; }
    money += w->price, bought &= ~(w->nade && nadeCnt[w->nade - 1] ? 0 : 1u << i), PlaySound(sTick);
}
#define BOLT_SND (wep == 3 ? gkind(3) ? 0.45f : 1.05f : 0.75f)
static void buy_item(int i, float now) {
    if (i >= NSHOP || buy_ok(i)) { PlaySound(sTink); return; }
    const Ware *w = &SHOP[i];
    int k = swaps(i);
    if (k >= 0) sell_item(k);
    money -= w->price, bought |= 1u << i, PlaySound(sTick);
    if (w->gun >= 0) own_gun(w->gun), lastWep = wep, wep = w->gun & 7, ammo[wep] = mag(wep), drawT = now, reloadT = scope = 0, gun_reset();
    if (w->armor) parmor = ownArmor = w->armor;
    if (w->nade) nadeCnt[w->nade - 1]++, nadeType = w->nade - 1;
}
static RenderTexture buyRT[15]; // the guns of the buy menu, drawn before the frame
static void buy_icon(int i, Vector2 c, float s) { // flat 2D icons for gear and grenades
    Color m = {200, 204, 210, 255}, d = {70, 74, 80, 255};
    if (i == 2) { // vest + helmet
        DrawRectangleRounded((Rectangle){c.x - 34 * s, c.y - 20 * s, 68 * s, 50 * s}, 0.3f, 8, m);
        DrawTriangle((Vector2){c.x - 34 * s, c.y + 26 * s}, (Vector2){c.x, c.y + 50 * s}, (Vector2){c.x + 34 * s, c.y + 26 * s}, m);
        DrawCircleSector((Vector2){c.x, c.y - 26 * s}, 24 * s, 180, 360, 24, d);
        DrawRectangle((int)(c.x - 30 * s), (int)(c.y - 28 * s), (int)(60 * s), (int)(5 * s), d);
        return;
    }
    if (i == 6) { // molotov: bottle and flame
        DrawRectangleRounded((Rectangle){c.x - 16 * s, c.y - 10 * s, 32 * s, 58 * s}, 0.4f, 8, (Color){120, 160, 90, 255});
        DrawRectangle((int)(c.x - 6 * s), (int)(c.y - 32 * s), (int)(12 * s), (int)(24 * s), (Color){120, 160, 90, 255});
        DrawTriangle((Vector2){c.x - 10 * s, c.y - 32 * s}, (Vector2){c.x + 10 * s, c.y - 32 * s}, (Vector2){c.x + 2 * s, c.y - 62 * s}, (Color){255, 140, 40, 255});
        return;
    }
    Color b = i == 3 ? (Color){92, 110, 70, 255} : i == 4 ? m : (Color){110, 124, 140, 255}; // HE olive, flash light, smoke blue-gray
    if (i == 3) DrawCircleV((Vector2){c.x, c.y + 10 * s}, 30 * s, b);
    else DrawRectangleRounded((Rectangle){c.x - 22 * s, c.y - 24 * s, 44 * s, 70 * s}, 0.35f, 8, b), DrawRectangle((int)(c.x - 22 * s), (int)(c.y + 2 * s), (int)(44 * s), (int)(8 * s), d);
    DrawRectangle((int)(c.x - 9 * s), (int)(c.y - 36 * s), (int)(18 * s), (int)(14 * s), d);                                 // fuse cap
    DrawRectangleRounded((Rectangle){c.x + 6 * s, c.y - 36 * s, 8 * s, 46 * s}, 1, 6, d);                                     // spoon
    DrawRing((Vector2){c.x - 14 * s, c.y - 34 * s}, 5 * s, 8 * s, 0, 360, 16, m);                                             // pin ring
}
static const Color V_NAVY = {15, 25, 35, 255}, V_CREAM = {236, 232, 225, 255}, CS_HUD = {236, 224, 190, 255};
static void shield_icon(float x, float y, float r, Color c) { DrawRectangleRec((Rectangle){x - r, y - r, 2 * r, r}, c), DrawTriangle((Vector2){x - r, y}, (Vector2){x, y + r * 1.2f}, (Vector2){x + r, y}, c); }
static void nade_glyph(int i, Vector2 c, float s, Color k) { // flat, one colour: frag, flash, smoke, fire
    if (i == 0) DrawCircleV((Vector2){c.x, c.y + 4 * s}, 15 * s, k), DrawRectangleRec((Rectangle){c.x - 5 * s, c.y - 19 * s, 10 * s, 9 * s}, k), DrawLineEx((Vector2){c.x + 4 * s, c.y - 17 * s}, (Vector2){c.x + 17 * s, c.y - 6 * s}, 4 * s, k);
    if (i == 1) for (int j = 0; j < 8; j++) { float a = j * PI / 4; DrawPoly(c, 4, 8 * s, 0, k), DrawLineEx((Vector2){c.x + cosf(a) * 12 * s, c.y + sinf(a) * 12 * s}, (Vector2){c.x + cosf(a) * (j & 1 ? 17 : 21) * s, c.y + sinf(a) * (j & 1 ? 17 : 21) * s}, 3.5f * s, k); }
    if (i == 2) DrawRing((Vector2){c.x - 9 * s, c.y + 5 * s}, 7 * s, 11 * s, 0, 360, 24, k), DrawRing((Vector2){c.x + 10 * s, c.y + 6 * s}, 6 * s, 10 * s, 0, 360, 24, k), DrawRing((Vector2){c.x + s, c.y - 7 * s}, 8 * s, 12 * s, 0, 360, 24, k);
    if (i == 3) DrawCircleV((Vector2){c.x, c.y + 6 * s}, 12 * s, k), DrawTriangle((Vector2){c.x + 3 * s, c.y - 20 * s}, (Vector2){c.x - 12 * s, c.y + 4 * s}, (Vector2){c.x + 12 * s, c.y + 4 * s}, k);
}
// CS2 / Valorant-style buy screen: money and buy time on top, a column per category, a card per item. Click or a number key buys, in the Valorant style a right click sells
static void buy_menu(int W, int H, float now) {
    static const char *COL[2][6] = {{"PRIMARY", "GEAR", "GRENADES"}, {"SIDEARMS", "SMG / SHOTGUN", "RIFLES", "SNIPERS", "SHIELDS", "UTILITY"}};
    const Color C_MONEY = {120, 220, 120, 255};
    int v = VAL, nc = v ? 6 : 3, i = 0;
    DrawRectangle(0, 0, W, H, Fade(v ? V_NAVY : C_BG, 0.86f));
    float x0 = W * (v ? 0.05f : 0.08f), y0 = 70 * U, gap = (v ? 12 : 18) * U, cw = (W - 2 * x0 - (nc - 1) * gap) / nc, top = y0 + 130 * U, ht = H - top - 110 * U, left = fmaxf(0, BUY_T - (now - roundT));
    txt("BUY", x0, y0, 64, C_TEXT);
    txt(TextFormat("Buy time  %.0f s", left), x0 + 150 * U, y0 + 26 * U, 24, C_MUTED);
    if (S.mode == TAC && VAL) txt(TextFormat("Next round at least  %d cr", (int)fminf(9000, money + 1900 + 500 * fminf(tac.lost[0], 2))), x0 + 340 * U, y0 + 26 * U, 24, C_MUTED); // what a loss pays
    rrect((Rectangle){x0, y0 + 80 * U, W - 2 * x0, 4 * U}, 2 * U, Fade(WHITE, 0.08f));
    rrect((Rectangle){x0, y0 + 80 * U, (W - 2 * x0) * left / BUY_T, 4 * U}, 2 * U, left < 5 ? C_RED : C_ACCENT);
    const char *mt = TextFormat(CASH, money);
    txt(mt, W - x0 - tw(mt, 64), y0, 64, C_MONEY);
    for (int c = 0; c < nc; c++) {
        int n = 0;
        while (i + n < NSHOP && SHOP[i + n].col == c) n++;
        float cx = x0 + c * (cw + gap), rh = v ? (ht - 3 * gap) / 4 : n < 2 ? (ht - gap) / 2 : (ht - (n - 1) * gap) / n;
        txt(COL[v][c], cx, top - 34 * U, 22, C_MUTED);
        for (int k = 0; k < n; k++, i++) {
            const Ware *w = &SHOP[i];
            Rectangle r = {cx, top + k * (rh + gap), cw, rh};
            int st = buy_ok(i), over = hover_track(101 + i, r), lim = w->nade == 2 ? 2 : 1, have = w->nade ? nadeCnt[w->nade - 1] : st == 1, sell = v && bought >> i & 1 && have && w->price;
            float h = hov[101 + i], a = st == 2 ? 0.45f : 1, pad = (v ? 10 : 16) * U, nz = v ? 21 : 26, by = r.y + r.height - (v ? 32 : 40) * U;
            Color bg = Fade(st == 1 ? ColorLerp(C_GLASS, C_ACCENT, 0.25f) : ColorBrightness(C_GLASS, 0.12f * h), 0.95f), ed = st == 1 ? C_ACCENT : Fade(WHITE, 0.08f + 0.3f * h);
            if (v) DrawRectangleRec(r, bg), DrawRectangleLinesEx(r, (1 + h) * U, ed); else rrect(r, 12 * U, bg), rline(r, 12 * U, (1 + h) * U, ed); // Valorant: sharp corners
            if (!v) rrect((Rectangle){r.x + 12 * U, r.y + 12 * U, 30 * U, 30 * U}, 6 * U, Fade(WHITE, 0.12f)); // number key badge
            if (!v || i < 9) ctxt(TextFormat("%d", i + 1), r.x + (v ? 18 : 27) * U, r.y + (v ? 8 : 15) * U, v ? 18 : 22, v ? C_MUTED : C_TEXT);
            Rectangle art = {r.x + 12 * U, r.y + (v ? 24 : 46) * U, r.width - 24 * U, r.height - (v ? 60 : 92) * U};
            if (v) DrawRectangleGradientV((int)r.x + 2, (int)r.y + 2, (int)r.width - 4, (int)(r.height * 0.7f), Fade((Color){120, 150, 160, 255}, 0.38f), Fade((Color){120, 150, 160, 255}, 0)); // the guns are dark
            if (w->gun >= 0 && buyRT[i].id) {
                float sc = fminf(art.width / buyRT[i].texture.width, art.height / buyRT[i].texture.height);
                DrawTexturePro(buyRT[i].texture, (Rectangle){0, 0, (float)buyRT[i].texture.width, (float)-buyRT[i].texture.height}, (Rectangle){art.x + (art.width - buyRT[i].texture.width * sc) / 2, art.y + (art.height - buyRT[i].texture.height * sc) / 2, buyRT[i].texture.width * sc, buyRT[i].texture.height * sc}, (Vector2){0, 0}, 0, Fade(WHITE, a));
            } else if (w->nade && v) nade_glyph(w->nade - 1, (Vector2){art.x + art.width / 2, art.y + art.height / 2}, 1.9f * U, Fade(V_CREAM, a));
            else if (w->armor && v) shield_icon(art.x + art.width / 2, art.y + art.height / 2, (w->armor > 25 ? 32 : 22) * U, Fade(V_CREAM, a));
            else if (w->gun < 0) buy_icon(w->nade ? 2 + w->nade : 2, (Vector2){art.x + art.width / 2, art.y + art.height / 2}, fminf(1.6f, art.height / (95 * U)) * U);
            txt(buy_name(i), r.x + pad, by, nz, Fade(C_TEXT, a));
            const char *pc = st == 1 ? (lim > 1 ? TextFormat("%d / %d", have, lim) : sell && over ? "SELL" : "OWNED") : w->price ? TextFormat(v ? "%d" : CASH, w->price) : "FREE";
            txt(pc, r.x + r.width - pad - tw(pc, nz), by, nz, st == 1 ? C_ACCENT : st == 2 ? C_RED : C_MONEY);
            if (w->nade && have && st != 1) txt(TextFormat("%d / %d", have, lim), r.x + r.width - pad - tw(TextFormat("%d / %d", have, lim), 20), r.y + (v ? 8 : 16) * U, 20, C_ACCENT);
            if (over && LPRESS) buy_item(i, now);
            if (over && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) sell_item(i);
        }
    }
    ctxt(TextFormat(v ? "Click or 1 - 9 to buy      Right click: sell      %s / ESC close" : "Click or 1 - 7 to buy      %s / ESC close", key_name(S.bind[B_BUY])), W / 2.0f, H - 70 * U, 22, C_MUTED);
}

// ---------- in-game HUD, one layout per game style ----------
static RenderTexture iconT[25]; // white side silhouettes, by gun number
static Shader clipSh; // draws only inside a circle: the round radar
static int clipLoc;
static void hbox(Rectangle r, float a) { // HUD backing: Valorant sharp navy, CS2 soft black
    if (VAL) DrawRectangleRec(r, Fade(V_NAVY, a)), DrawRectangleRec((Rectangle){r.x, r.y, 3 * U, r.height}, Fade(V_CREAM, a));
    else rrect(r, 6 * U, Fade(BLACK, a));
}
static float gun_icon(int g, float x, float y, float h, Color c) { // silhouette with its right edge at x, returns the width
    int w = g & 7;
    float f = w == 1 || w == 2 ? 0.5f : 1, tw4 = (float)iconT[g].texture.width; // pistol and knife fill half the picture
    DrawTexturePro(iconT[g].texture, (Rectangle){tw4 * (1 - f) / 2, 0, tw4 * f, -(float)iconT[g].texture.height}, (Rectangle){x - h * 4 * f, y, h * 4 * f, h}, (Vector2){0, 0}, 0, c);
    return h * 4 * f;
}
static void head_icon(float x, float y, Color c) { // head shot: a head with the bullet going through
    DrawCircleV((Vector2){x, y - 2 * U}, 7 * U, c), DrawRectangleRec((Rectangle){x - 4 * U, y + 3 * U, 8 * U, 7 * U}, c);
    DrawLineEx((Vector2){x - 14 * U, y - 2 * U}, (Vector2){x + 14 * U, y - 2 * U}, 2.5f * U, C_RED);
}
static void strip(float cx, float y, float w, float h, Color c) { // band of colour that fades out to both sides
    Color z = Fade(c, 0);
    DrawRectangleGradientH((int)(cx - w / 2), (int)y, (int)(w / 4), (int)h, z, c), DrawRectangleRec((Rectangle){(float)(int)(cx - w / 2) + (int)(w / 4), (float)(int)y, w / 2, (float)(int)h}, c), DrawRectangleGradientH((int)(cx - w / 2) + (int)(w / 4) + (int)(w / 2), (int)y, (int)(w / 4), (int)h, c, z);
}
static Color tac_col(int t) { return t ? C_RED : VAL ? C_ACCENT : (Color){90, 160, 245, 255}; }
static void tac_hud(int W, int H, float now, Camera3D cam) { // 5v5: what to do, the bomb, your mates' names, who you watch
    const char *use = key_name(S.bind[B_USE]);
    int c = tac.carry;
    float cx = W / 2.0f;
    char s[96];
    if (now < tac.live) snprintf(s, sizeof s, "Round %d      Buy time", mt.you + mt.them + 1);
    else if (bombT) snprintf(s, sizeof s, tac.atk ? "Hold %s at the bomb to defuse it" : "Keep them off the bomb", use);
    else if (tac.atk) snprintf(s, sizeof s, "Keep them from planting the bomb");
    else if (c == ME) snprintf(s, sizeof s, "You have the bomb, the team goes to %c. Hold %s on a site to plant", 'A' + side[0].site, use);
    else if (c < 0) snprintf(s, sizeof s, "The bomb is on the ground. Walk over it");
    else snprintf(s, sizeof s, "%s has the bomb and goes to %c", tac_name(c), 'A' + side[0].site);
    if (VAL && !(mt.you + mt.them) && now - roundT < 5) *s = 0; // the line-up is up
    else if (VAL && now < tac.live) strip(cx, 118 * U, 520 * U, 62 * U, Fade(V_NAVY, 0.5f)), ctxt("BUY PHASE", cx, 116 * U, 44, V_CREAM), snprintf(s, sizeof s, tac.live - now > 3 ? "%s  BUY      ENTER  READY" : "GET READY", key_name(S.bind[B_BUY])), strip(cx, 184 * U, 380 * U, 28 * U, Fade(V_CREAM, 0.9f)), ctxt(s, cx, 187 * U, 20, V_NAVY);
    else if (VAL && bombT && now - bombT < 3 && !mt.over) strip(cx, 118 * U, 560 * U, 42 * U, Fade(C_RED, 0.55f)), ctxt("BOMB PLANTED", cx, 121 * U, 32, V_CREAM);
    else if (!mt.over) ctxt(s, cx, (bombT && !VAL ? 146 : 112) * U, 22, C_TEXT);
    if (bombT && !mt.over && !VAL) ctxt(TextFormat("BOMB  %.1f", fmaxf(0, BLAST - (now - bombT))), cx, 108 * U, 30, C_RED);
    if (tac.who >= 0 && !TEAM(tac.who) && tac.prog > 0) { // you or a mate at the bomb
        Rectangle b = {cx - 150 * U, H * 0.7f, 300 * U, 10 * U};
        rrect(b, 5 * U, Fade(BLACK, 0.6f)), rrect((Rectangle){b.x, b.y, b.width * tac.prog, b.height}, 5 * U, bombT ? C_ACCENT : C_GOLD);
        ctxt(TextFormat("%s  %s", tac.who == ME ? "YOU" : TextToUpper(tac_name(tac.who)), bombT ? "DEFUSING" : "PLANTING"), cx, b.y + 16 * U, 20, C_TEXT);
    }
    if (tac.pick >= 0 && tac.who != ME) ctxt(TextFormat("%s   pick up the %s", use, VAL ? gun_name(drops[tac.pick].gun) : drops[tac.pick].gun == 3 ? "sniper rifle" : drops[tac.pick].gun ? "pistol" : "rifle"), cx, H * 0.62f, 24, C_TEXT);
    if (SPEC) ctxt(TextFormat("WATCHING  %s", TextToUpper(tac_name(tac.spec))), cx, H - 176 * U, 28, tac_col(0)), ctxt("Click: next", cx, H - 142 * U, 18, C_MUTED);
    for (int i = 0; i <= 4; i++) { // through walls, so you know where they are. The last one: the bomb on the ground, when your team wants it
        int bomb = i == 4;
        if (bomb ? tac.atk || c >= 0 || bombT || mt.over : bots[i].hp <= 0 || tac.spec == i) continue;
        Vector3 p = bomb ? Vector3Add(bombP, (Vector3){0, 0.5f, 0}) : Vector3Add(pl[i].eye, (Vector3){0, 0.42f, 0});
        float d = Vector3Distance(p, cam.position);
        if (Vector3DotProduct(Vector3Subtract(p, cam.position), Vector3Subtract(cam.target, cam.position)) <= 0) continue;
        Vector2 q = GetWorldToScreenEx(p, cam, W, H);
        Color col = bomb || c == i ? C_GOLD : tac_col(0);
        DrawPoly(q, 4, (bomb ? 9 : 5) * U, 0, Fade(col, 0.9f));
        if (bomb) ctxt("BOMB", q.x, q.y - 32 * U, 18, col); else if (d < 30) ctxt(tac_name(i), q.x, q.y - 26 * U, 17, Fade(col, 0.9f));
    }
}
static void hud_said(int H, float now), hud_ping(int W, int H, float now, Camera3D cam), hud_report(int W, int H); // tacui.h
static void tac_board(int W, int H) { // the ten players while you hold the scoreboard key
    Rectangle b = {W / 2 - 430 * U, H * 0.14f, 860 * U, 590 * U};
    static const char *HD[7] = {"", "K", "D", "A", "MONEY", "", ""};
    float X[7] = {b.x + 34 * U, b.x + 270 * U, b.x + 340 * U, b.x + 410 * U, b.x + 490 * U, b.x + 640 * U, 0};
    panel(b, 0.92f), ctxt(TextFormat("%d : %d", mt.you, mt.them), W / 2.0f, b.y + 12 * U, 44, C_TEXT);
    for (int t = 0; t < 2; t++) {
        float y = b.y + (70 + 262 * t) * U;
        Color col = tac_col(t);
        txt(TextFormat("%s   %s", t ? "ENEMIES" : "YOUR TEAM", t == tac.atk ? "attack" : "defend"), X[0], y, 18, col);
        for (int k = 1; k < 4 + !t; k++) txt(HD[k], X[k], y, 18, C_MUTED);
        for (int k = 0; k < 5; k++) {
            int i = t ? 4 + k : k ? k - 1 : ME, g = i != ME ? pl[i].gun : MY_GUN;
            float ry = y + (26 + 44 * k) * U, f = pl[i].up ? 1 : 0.4f;
            rrect((Rectangle){b.x + 20 * U, ry, b.width - 40 * U, 40 * U}, 8 * U, Fade(col, i == ME ? 0.34f : 0.14f));
            txt(tac_name(i), X[0], ry + 7 * U, 25, Fade(C_TEXT, f));
            int v[3] = {pl[i].k, pl[i].d, pl[i].a};
            for (int q = 0; q < 3; q++) txt(TextFormat("%d", v[q]), X[1 + q], ry + 7 * U, 25, Fade(C_TEXT, f));
            if (t) continue; // what the others carry and own is theirs to know
            txt(TextFormat(CASH, i == ME ? money : pl[i].money), X[4], ry + 7 * U, 25, Fade((Color){130, 220, 120, 255}, f));
            if (pl[i].up) gun_icon(g, b.x + b.width - 90 * U, ry + 6 * U, 28 * U, WHITE);
            if (pl[i].up && (i == ME ? parmor > 0 : pl[i].armor)) shield_icon(b.x + b.width - 66 * U, ry + 18 * U, 9 * U, C_MUTED);
            if (tac.carry == i) rrect((Rectangle){b.x + b.width - 48 * U, ry + 12 * U, 22 * U, 15 * U}, 3 * U, C_GOLD);
        }
    }
}
static void plate(float x0, float x1, float y0, float y1, Color c) { // Valorant: a flat bar with a point at both ends
    float m = (y0 + y1) / 2, d = (y1 - y0) * 0.55f;
    DrawRectangleRec((Rectangle){x0 + d, y0, x1 - x0 - 2 * d, y1 - y0}, c);
    DrawTriangle((Vector2){x0 + d, y0}, (Vector2){x0, m}, (Vector2){x0 + d, y1}, c), DrawTriangle((Vector2){x1 - d, y1}, (Vector2){x1, m}, (Vector2){x1 - d, y0}, c);
}
#include "tacui.h"
static void hud_feed(int W, float now) {
    for (int i = 0; i < nfeed; i++) {
        float a = Clamp(5 - (now - feed[i].t), 0, 1), h = 34 * U, y = VHUD ? (96 + 38 * i) * U : (24 + 40 * i) * U;
        if (a <= 0) continue;
        int tm5 = S.mode == TAC, by = feed[i].by, who = feed[i].who, own = tm5 && by == who, ta = tm5 && TEAM(by), tb5 = !tm5 || TEAM(who); // own: its own grenade, or the bomb
        const char *us = !tm5 ? "You" : own ? "" : tac_name(by), *them = tm5 ? tac_name(who) : S.mode == ARENA ? "Enemy" : "Bot", *deg = S.mode == ARENA || tm5 ? "" : TextFormat("%.1f deg", feed[i].err); // deg: how far off you aimed when it came into view
        int g = feed[i].head == 2 ? 2 : feed[i].gun, hs = feed[i].head == 1;
        Color teal = {70, 160, 140, 255}, red = {200, 70, 78, 255}, blue = {150, 195, 245, 255}, sand = {232, 200, 110, 255};
        float ih = 26 * U, iw = ih * 4 * ((g & 7) > 4 ? 0.3f : (g & 7) == 1 || g == 2 ? 0.5f : 1), mid = iw + (hs ? 40 : 0) * U + 24 * U, fc = VHUD && tm5 ? 34 * U : 0, l = tw(us, 22) + 28 * U + (own ? 0 : fc), r = tw(them, 22) + tw(deg, 18) + (*deg ? 40 : 28) * U + fc, x = W - 24 * U - l - mid - r;
        int mine = !tm5 || by == ME || who == ME;
        if (VHUD) { // the killer's side points into the other one, yellow edge: you are in it
            float e = x + l + mid + r, q = x + l + mid + 2 * U;
            if (mine) quad((Vector2){x - 2 * U, y - 2 * U}, (Vector2){e + 2 * U, y - 2 * U}, (Vector2){e + 2 * U, y + h + 2 * U}, (Vector2){x - 2 * U, y + h + 2 * U}, Fade((Color){232, 226, 96, 255}, a));
            DrawRectangleRec((Rectangle){x, y, e - x, h}, Fade(tb5 ? red : teal, (mine ? 1 : 0.85f) * a));
            DrawRectangleRec((Rectangle){x, y, q - 10 * U - x, h}, Fade(ta ? red : teal, a)), DrawTriangle((Vector2){q - 10 * U, y}, (Vector2){q - 10 * U, y + h}, (Vector2){q, y + h / 2}, Fade(ta ? red : teal, a));
            for (int s2 = -1; s2 <= 1; s2 += 2) DrawLineEx((Vector2){q - 10 * U, y + h / 2 + s2 * h / 2}, (Vector2){q, y + h / 2}, 2 * U, Fade(V_CREAM, 0.8f * a));
        } else rrect((Rectangle){x, y, l + mid + r, h}, 5 * U, Fade(BLACK, 0.7f * a)), rline((Rectangle){x, y, l + mid + r, h}, 5 * U, 2 * U, Fade((Color){215, 40, 40, 255}, mine ? a : 0)); // red frame: your own kill, or you
        if (fc > 0 && !own) face(by, x, y, h, a, 1);
        if (fc > 0) face(who, x + l + mid + r - h, y, h, a, 1);
        txt(us, x + 14 * U + (own ? 0 : fc), y + 5 * U, 22, Fade(VHUD ? V_CREAM : ta ? sand : blue, a));
        if (g == 7) rrect((Rectangle){x + l + 14 * U, y + 9 * U, 26 * U, 16 * U}, 3 * U, Fade(C_GOLD, a)); // the bomb
        else if ((g & 7) > 4 && VHUD) nade_glyph(g == 5 ? 0 : 3, (Vector2){x + l + 28 * U, y + h / 2}, 0.65f * U, Fade(WHITE, a));
        else if ((g & 7) > 4) buy_icon(g == 5 ? 3 : 6, (Vector2){x + l + 28 * U, y + h / 2}, 0.42f * U);
        else gun_icon(g, x + l + 12 * U + iw, y + 4 * U, ih, Fade(WHITE, a));
        if (hs) head_icon(x + l + iw + 34 * U, y + h / 2, Fade(WHITE, a));
        txt(them, x + l + mid + 14 * U, y + 5 * U, 22, Fade(VHUD ? V_CREAM : tb5 ? sand : blue, a));
        if (*deg) txt(deg, x + l + mid + 26 * U + tw(them, 22), y + 8 * U, 18, Fade(WHITE, 0.7f * a));
    }
}
static void spd_tick(float now) { // 64 times a second
    static float next;
    if (now < next && next - now < 0.1f) return;
    next = now + 1 / 64.0f, spd.n++;
    float f = MV ? hspeed() / (MOVES[MV].maxSpeed * wep_speed(SCOPED || ADS)) : 0;
    spd.v[spd.n & 255] = f, spd.on[spd.n & 255] = airborne ? 4 : 0;
    if (f > 0.95f) spd.top = now, spd.stop = 0;
    else if (f < STILL && spd.top && !spd.stop) spd.stop = now - spd.top, spd.top = 0;
}
static void hud_speed(int W, int H) { // the last 4 seconds: your speed, where shots are exact, and the shots
    Rectangle b = {W / 2.0f - 420 * U, H - 200 * U, 520 * U, 120 * U}; // left of the gun
    float s = STILL, y0 = b.y + b.height - 6 * U, k = 66 * U;
    if (!MV) return;
    rrect(b, 8 * U, Fade(BLACK, 0.5f)), DrawRectangleRec((Rectangle){b.x, y0 - s * k, b.width, s * k}, Fade((Color){60, 200, 110, 255}, 0.18f));
    for (int i = 1; i < 256; i++) { // oldest on the left
        int j = (spd.n + 1 + i) & 255, p = (j + 255) & 255;
        float x = b.x + b.width * i / 255;
        Color c = spd.on[j] & 4 ? C_GOLD : spd.v[j] < s ? (Color){60, 220, 120, 255} : WHITE;
        DrawLineEx((Vector2){x - b.width / 255, y0 - fminf(spd.v[p], 1.25f) * k}, (Vector2){x, y0 - fminf(spd.v[j], 1.25f) * k}, 2 * U, c);
        if (spd.on[j] & 3) DrawCircleV((Vector2){x, y0 - fminf(spd.v[j], 1.25f) * k}, 5 * U, spd.on[j] & 2 ? C_RED : (Color){60, 220, 120, 255});
    }
    txt(VAL ? TextFormat("%.2f m/s", hspeed()) : TextFormat("%.0f u/s", hspeed() / 0.0254f), b.x + 12 * U, b.y + 6 * U, 20, C_TEXT);
    if (spd.stop) { const char *t = TextFormat("stopped in %.0f ms, best possible %.0f", spd.stop * 1000, BEST_STOP[MV] * 1000); txt(t, b.x + b.width - tw(t, 20) - 12 * U, b.y + 6 * U, 20, spd.stop < BEST_STOP[MV] + 0.03f ? (Color){60, 220, 120, 255} : C_MUTED); }
}
static void hud_drill(int W, int H, float now) { // Spray Control: how the last magazine went. Counter-Strafe: when you shot, against the moment you had stopped
    float cx = W / 2.0f, y = H * 0.7f;
    ctxt(VAL ? "Valorant     F6: feel it in CS2" : "CS2     F6: feel it in Valorant", cx, H * 0.11f, 20, C_MUTED);
    if (S.mode == SPRAY) {
        int on = 0;
        for (int i = 0; i < spr.n; i++) on += spr.err[i] < SPOT;
        ctxt(!spr.n ? S.recoilXh ? "Hold fire and keep the crosshair on the spot" : "Hold fire and follow the gold ring with your crosshair" : TextFormat("%d / %d on the spot     %.2f deg off     best %.2f", on, spr.n, spr.sum / spr.n, spr.best), cx, y, 26, C_TEXT);
        if (ammo[0] < mag(0) && !reloadT) ctxt(TextFormat("%d", ammo[0]), cx, y + 36 * U, 22, C_MUTED);
        else if (reloadT) ctxt("Reloading", cx, y + 36 * U, 22, C_MUTED);
        Rectangle b = {40 * U, H / 2 - 250 * U, 340 * U, 400 * U}; // the same up close
        float k = 24 * U, m = -WALL_Z * DEG2RAD;
        Vector2 c = {b.x + b.width / 2, b.y + b.height - 100 * U};
        panel(b, 0.7f), txt("LAST SPRAY", b.x + 20 * U, b.y + 14 * U, 17, C_MUTED);
        DrawCircleV(c, SPOT * k, Fade(TG_COLORS[S.targetColor], 0.3f)), DrawRing(c, 2 * SPOT * k, 2 * SPOT * k + 1.5f * U, 0, 360, 48, Fade(WHITE, 0.4f));
        int np;
        const Vector2 *q = spray_path(&np);
        for (int i = 0; i < np; i++) DrawRing((Vector2){c.x + q[i].x * k, c.y - q[i].y * k}, 4 * U, 5.5f * U, 0, 360, 20, Fade(WHITE, 0.45f));
        BeginScissorMode((int)b.x, (int)b.y, (int)b.width, (int)b.height);
        for (int i = 0; i < spr.n; i++) DrawCircleV((Vector2){c.x + spr.p[i].x / m * k, c.y - (spr.p[i].y - EYE) / m * k}, 6 * U, ColorLerp((Color){60, 220, 120, 255}, C_RED, Clamp(spr.err[i] / SPOT - 0.6f, 0, 1)));
        EndScissorMode();
        return;
    }
    float k = 600 * U; // pixels a second
    Rectangle b = {cx - 0.3f * k, y, 0.6f * k, 14 * U};
    rrect(b, 7 * U, Fade(BLACK, 0.55f)), DrawRectangleRec((Rectangle){cx, y, 0.1f * k, b.height}, (Color){60, 200, 110, 255});
    DrawRectangleRec((Rectangle){cx - 1.5f * U, y - 6 * U, 3 * U, b.height + 12 * U}, WHITE);
    for (int i = 0; i < 8 && i < cst.n; i++) DrawCircleV((Vector2){cx + Clamp(cst.log[(cst.n - 1 - i) % 8], -0.3f, 0.3f) * k, y + b.height / 2}, (i ? 5 : 9) * U, Fade(i ? C_MUTED : C_GOLD, 1 - 0.1f * i));
    txt("TOO EARLY", b.x, y + 22 * U, 16, C_MUTED), txt("LATE", b.x + b.width - tw("LATE", 16), y + 22 * U, 16, C_MUTED), ctxt("STOPPED", cx, y - 30 * U, 16, C_MUTED);
    int ms = (int)roundf(fabsf(cst.last) * 1000);
    ctxt(!shotsFired ? "Run left or right, press the other way to stop, shoot" : cst.last <= -9 ? "Run first" : cst.pend ? "Too early" : TextFormat(cst.last < 0 ? "%d ms too early" : "%d ms after the stop", ms), cx, y + 42 * U, 28, cst.last < 0 ? C_RED : cst.last < 0.1f ? (Color){60, 220, 120, 255} : C_TEXT);
}
static void hud_top(int W, const char *ll, const char *lv, const char *mid, const char *rl, const char *rv, float u, int hurry) { // score, clock (u: share of the time left, below 0 = untimed), score
    float x = W / 2.0f, y = 14 * U, h = 54 * U;
    if (VHUD) { // thin line that dips under the clock, plates with points, a bar per team
        float y0 = 30 * U, y1 = 70 * U;
        for (int d = -1; d <= 1; d += 2) {
            const Vector2 L[5] = {{x + d * 620 * U, 17 * U}, {x + d * 172 * U, 17 * U}, {x + d * 124 * U, 30 * U}, {x + d * 52 * U, 86 * U}, {x, 100 * U}};
            DrawSplineLinear(L, 5, 2 * U, Fade(WHITE, 0.55f));
            float a = x + d * 122 * U, b = x + d * 232 * U, e = x + d * 500 * U;
            plate(fminf(a, b), fmaxf(a, b), y0, y1, Fade((Color){150, 160, 168, 255}, 0.4f)), plate(fminf(b, e), fmaxf(b, e), y0, y1, Fade(d < 0 ? (Color){52, 158, 130, 255} : (Color){214, 74, 84, 255}, 0.75f));
            ctxt(d < 0 ? lv : rv, x + d * 178 * U, 31 * U, 38, WHITE);
            txt(d < 0 ? ll : rl, d < 0 ? b - 26 * U - tw(ll, 17) : b + 26 * U, 41 * U, 17, WHITE);
        }
        if (ROUNDS && bombT) { // planted: no clock any more, a warning sign that blinks with the beeps
            float p = 0.75f + 0.25f * sinf((float)GetTime() * 9), r = 46 * U, cy = 44 * U;
            Color c = Fade((Color){235, 32, 44, 255}, p);
            DrawTriangle((Vector2){x - r, cy - 26 * U}, (Vector2){x, cy + 44 * U}, (Vector2){x + r, cy - 26 * U}, c);
            DrawRectangleRec((Rectangle){x - 13 * U, cy - 14 * U, 26 * U, 20 * U}, V_CREAM), DrawRectangleRec((Rectangle){x - 7 * U, cy - 9 * U, 14 * U, 6 * U}, c), DrawLineEx((Vector2){x + 8 * U, cy - 14 * U}, (Vector2){x + 14 * U, cy - 22 * U}, 3 * U, V_CREAM);
            return;
        }
        plate(x - 92 * U, x + 92 * U, y0, y1, Fade((Color){150, 160, 168, 255}, 0.45f)), ctxt(mid, x, 28 * U, 44, hurry ? C_RED : WHITE);
        if (u >= 0) DrawRectangleRec((Rectangle){x - 70 * U * u, y1 + 3 * U, 140 * U * u, 3 * U}, hurry ? C_RED : Fade(WHITE, 0.8f));
        return;
    } // CS2: three flat boxes: blue side, clock, gold side
    rrect((Rectangle){x - 74 * U, y, 148 * U, h}, 5 * U, Fade(BLACK, 0.6f));
    rrect((Rectangle){x - 186 * U, y, 108 * U, h}, 5 * U, Fade((Color){40, 72, 112, 255}, 0.75f)), rrect((Rectangle){x + 78 * U, y, 108 * U, h}, 5 * U, Fade((Color){122, 94, 34, 255}, 0.75f));
    ctxt(mid, x, y + 6 * U, 40, hurry ? C_RED : WHITE);
    float cx = 132 * U, ty = y + 3 * U, bw = 148 * U;
    ctxt(ll, x - cx, ty, 15, Fade(WHITE, 0.65f)), ctxt(lv, x - cx, ty + 14 * U, 34, WHITE);
    ctxt(rl, x + cx, ty, 15, Fade(WHITE, 0.65f)), ctxt(rv, x + cx, ty + 14 * U, 34, WHITE);
    if (u >= 0) DrawRectangleRec((Rectangle){x - bw / 2, y + h - 3 * U, bw, 3 * U}, Fade(WHITE, 0.12f)), DrawRectangleRec((Rectangle){x - bw / 2, y + h - 3 * U, bw * u, 3 * U}, hurry ? C_RED : CS_HUD);
}
static void hud_weapons(int W, int H, float now) { // what you carry, bottom right: silhouettes, bright for a moment after a switch
    int pw = PRIM, v = VHUD, n = 0, row[3];
    float wa = 0.5f + 0.5f * Clamp(2 - (now - drawT), 0, 1), x = W - (v ? 82 : 58) * U, rh = (v ? 84 : 54) * U, y = H - (v ? 170 : FNITE ? 232 : ONMAP ? 158 : 40) * U;
    for (int k = 0; k < 3; k++) { int i = v ? 2 - k : k; if (i || pw >= 0) row[n++] = i; } // Bomb Plant: no primary bought. Valorant: the knife on top
    if (v) DrawRectangleRec((Rectangle){W - 53 * U, y - n * rh, 1.5f * U, n * rh}, Fade(WHITE, 0.35f));
    for (int j = 0; j < n; j++) {
        int i = row[j], w = i == 1 ? SLOT2 : i ? i : pw, on = i ? wep == w : wep == 0 || wep == 3;
        float ry = y - (n - j) * rh, a = on ? 1 : 0.55f * wa, ih = (on ? 52 : 40) * U;
        const char *nm = i == 2 ? TextToUpper(KNIFE_NAMES[S.knife]) : w == 3 && S.sniperModel == 1 && snName && !gkind(3) ? "CUSTOM SNIPER" : w == 0 && S.rifleModel == 2 && customName && gkind(0) < 2 ? "CUSTOM" : gun_name(GID(w));
        float iw = gun_icon(GID(w), x + U, ry + (rh - ih) / 2 + U, ih, Fade(BLACK, 0.5f * a)); // drop shadow: readable on any wall
        gun_icon(GID(w), x, ry + (rh - ih) / 2, ih, Fade(on ? v ? V_CREAM : CS_HUD : WHITE, a));
        if (v) { // a mark on the line, the name under the one in your hands
            DrawPoly((Vector2){W - 52 * U, ry + rh / 2}, 4, (on ? 7 : 5) * U, 0, Fade(WHITE, on ? 1 : 0.6f * wa)), ctxt(TextFormat("%d", i + 1), W - 30 * U, ry + rh / 2 - 9 * U, 18, Fade(WHITE, on ? 0.95f : 0.6f * wa));
            if (on) txt(nm, x - tw(nm, 17), ry + rh / 2 + 22 * U, 17, Fade(WHITE, 0.9f));
            continue;
        }
        ctxt(TextFormat("%d", i + 1), W - 34 * U, ry + 15 * U, 20, Fade(WHITE, on ? 0.95f : 0.6f * wa));
        if (on) DrawRectangleRec((Rectangle){W - 18 * U, ry + 6 * U, 4 * U, rh - 12 * U}, CS_HUD);
        if (on && now - drawT < 2) txt(nm, x - iw - 12 * U - tw(nm, 22), ry + 14 * U, 22, Fade(WHITE, wa));
    }
}
static void hud_vitals(int W, int H, float now) { // health, armor, ammo, grenades, money
    int v = VHUD, gun = S.gun != 2 && AMMO && wep != 2 && !BUILDING; // Creative keeps the corner layout: ammo sits on top of its build bar
    float low = php <= 34, y = H - 92 * U;
    Color tc = v ? V_CREAM : CS_HUD, hc = low ? C_RED : tc, lc = gun && ammo[wep] * 4 <= mag(wep) ? C_RED : tc;
    const char *hp = TextFormat("%d", php), *ar = TextFormat("%d", (int)parmor);
    float ru = reloadT ? 1 - (reloadT - now) / RELOAD(wep) : -1;
    if (v) { // Valorant: health, abilities, ammo along the bottom, on one thin line that steps up in the middle
        float c = W / 2.0f, yb = H - 16 * U;
        Color ac = {62, 224, 172, 255}, ln = Fade(WHITE, 0.55f);
        for (int d = -1; d <= 1; d += 2) {
            const Vector2 L[4] = {{c + d * 460 * U, yb}, {c + d * 298 * U, yb}, {c + d * 254 * U, H - 77 * U}, {c + d * 226 * U, H - 77 * U}};
            for (int k = 0; k < 2; k++) DrawRectangleGradientH((int)(c + d * 345 * U) - (int)(150 * U) * !k, (int)(H - 90 * U), (int)(150 * U), (int)(90 * U), Fade(V_NAVY, k ? 0.45f : 0), Fade(V_NAVY, k ? 0 : 0.45f)); // readable on snow
            DrawSplineLinear(L, 4, 1.5f * U, ln);
        }
        ctxt(hp, c - 345 * U, H - 84 * U, 62, hc), DrawRectangleRec((Rectangle){c - 460 * U, yb - U, 162 * U * fminf(php, 100) / 100, 3 * U}, hc);
        if (BOTS) DrawPolyLinesEx((Vector2){c - 424 * U, H - 53 * U}, 6, 24 * U, 30, 2 * U, Fade(parmor > 0 ? ac : C_MUTED, 0.9f)), ctxt(ar, c - 424 * U, H - 65 * U, 24, parmor > 0 ? WHITE : C_MUTED);
        for (int i = 0; i < 4; i++) { // grenades where the abilities are
            float x = c + (i - 1.5f) * 113 * U, y0 = H - 42 * U;
            int on = nadeType == i, has = !BUYS || nadeCnt[i];
            if (i) DrawRectangleRec((Rectangle){x - 68 * U, H - 78 * U, 23 * U, 1.5f * U}, ln);
            nade_glyph(i, (Vector2){x + 1.5f * U, H - 75.5f * U}, (on ? 1.15f : 0.95f) * U, Fade(BLACK, 0.4f)), nade_glyph(i, (Vector2){x, H - 77 * U}, (on ? 1.15f : 0.95f) * U, !has ? (Color){98, 104, 112, 255} : on ? WHITE : (Color){176, 182, 188, 255});
            quad((Vector2){x - 50 * U, y0}, (Vector2){x + 50 * U, y0}, (Vector2){x + 38 * U, y0 + 10 * U}, (Vector2){x - 38 * U, y0 + 10 * U}, has ? Fade(ac, on ? 1 : 0.6f) : Fade(WHITE, 0.25f)); // charge
            if (on || i == (nadeType + 1) % 4) ctxt(key_name(S.bind[on ? B_NADE : B_NEXTNADE]), x, y0 + 15 * U, 19, Fade(WHITE, on ? 1 : 0.7f));
        }
        if (gun) {
            const char *am = TextFormat("%d", ammo[wep]);
            float x = c + 322 * U + tw(am, 62) + 12 * U;
            txt(am, c + 322 * U, H - 84 * U, 62, ru >= 0 ? Fade(tc, 0.4f) : lc), txt(TextFormat("%d", mag(wep)), x + 32 * U, H - 66 * U, 28, Fade(tc, 0.8f));
            for (int i = 0; i < 3; i++) DrawRectangleRounded((Rectangle){x + i * 9 * U, H - 60 * U, 5 * U, 17 * U}, 0.8f, 4, Fade(tc, 0.7f));
            DrawRectangleRec((Rectangle){c + 298 * U, yb - U, 162 * U * (ru >= 0 ? ru : (float)ammo[wep] / mag(wep)), 3 * U}, ru >= 0 ? C_GOLD : lc);
        }
    } else { // CS2: health and armor bottom left, ammo bottom right, on dark fades
        DrawRectangleGradientH(0, (int)y, (int)(520 * U), (int)(64 * U), Fade(BLACK, 0.65f), Fade(BLACK, 0));
        DrawRectangleRec((Rectangle){28 * U, y + 28 * U, 24 * U, 8 * U}, hc), DrawRectangleRec((Rectangle){36 * U, y + 20 * U, 8 * U, 24 * U}, hc);
        txt(hp, 64 * U, y + 4 * U, 48, hc);
        float bx = 64 * U + fmaxf(tw("100", 48), tw(hp, 48)) + 14 * U;
        DrawRectangleRec((Rectangle){bx, y + 27 * U, 90 * U, 10 * U}, Fade(WHITE, 0.18f)), DrawRectangleRec((Rectangle){bx, y + 27 * U, 90 * U * fminf(php, 100) / 100, 10 * U}, hc);
        if (BOTS || S.mode == BOXF) {
            float sx = bx + 124 * U;
            shield_icon(sx, y + 32 * U, 12 * U, Fade(tc, parmor > 0 ? 1 : 0.4f)), txt(ar, sx + 24 * U, y + 4 * U, 48, Fade(tc, parmor > 0 ? 1 : 0.4f));
            DrawRectangleRec((Rectangle){sx + 24 * U + tw("100", 48) + 14 * U, y + 27 * U, 60 * U, 10 * U}, Fade(WHITE, 0.18f)), DrawRectangleRec((Rectangle){sx + 24 * U + tw("100", 48) + 14 * U, y + 27 * U, 60 * U * parmor / 100, 10 * U}, tc);
        }
        if (gun) {
            const char *am = TextFormat("%d", ammo[wep]), *of = TextFormat("/ %d", mag(wep));
            float ox = W - 32 * U - tw(of, 30), n = mag(wep), bw = fminf(7, 160 / n) * U;
            if (FNITE) y -= 122 * U;
            DrawRectangleGradientH((int)(W - 420 * U), (int)y, (int)(420 * U), (int)(64 * U), Fade(BLACK, 0), Fade(BLACK, 0.65f));
            txt(of, ox, y + 20 * U, 30, Fade(tc, 0.65f)), txt(am, ox - 12 * U - tw(am, 52), y + U, 52, ru >= 0 ? Fade(tc, 0.4f) : lc);
            for (int i = 0; i < mag(wep); i++) DrawRectangleRec((Rectangle){ox - 100 * U - (n - i) * bw, y + 22 * U, fmaxf(1, bw - 2 * U), 20 * U}, ru >= 0 ? Fade(C_GOLD, i < ru * n ? 0.9f : 0.2f) : i < ammo[wep] ? lc : Fade(WHITE, 0.15f)); // a bar per round
        }
        if (ONMAP && !FNITE) for (int i = 0; i < 4; i++) { // grenades under the weapons
            int on = nadeType == i, has = !BUYS || nadeCnt[i];
            float gx = W - 40 * U - (3 - i) * 46 * U, gy = H - 128 * U;
            if (on) DrawRectangleRec((Rectangle){gx - 20 * U, gy + 24 * U, 40 * U, 3 * U}, tc), txt(key_name(S.bind[B_NADE]), gx - 5 * U, gy - 44 * U + 4 * U, 18, Fade(tc, 0.8f));
            buy_icon(3 + i, (Vector2){gx, gy}, 0.42f * U);
            if (!has || !on) DrawRectangleRec((Rectangle){gx - 20 * U, gy - 20 * U, 40 * U, 42 * U}, Fade(BLACK, has ? 0.25f : 0.6f));
        }
    }
    if (gun && ru < 0 && ammo[wep] * 4 <= mag(wep)) ctxt(TextFormat("%s RELOAD", key_name(S.bind[B_RELOAD])), W / 2.0f, H * 0.6f, 22, C_RED);
    if (BUYS) {
        const char *mt = TextFormat(CASH, money), *bh = TextFormat("%s  BUY  %.0fs", key_name(S.bind[B_BUY]), 20 - (now - roundT));
        float mx = v ? W - 18 * U - tw(mt, 32) : 28 * U, my = H - (v ? 50 : 138) * U;
        if (!v) DrawRectangleGradientH(0, (int)(my - 2 * U), (int)(360 * U), (int)(42 * U), Fade(BLACK, 0.65f), Fade(BLACK, 0));
        txt(mt, mx, my, 32, v ? C_ACCENT : (Color){130, 220, 120, 255});
        if (!buyOpen && now - roundT < BUY_T && !bombT) txt(bh, v ? mx - 20 * U - tw(bh, 20) : mx + tw(mt, 32) + 20 * U, my + 9 * U, 20, WHITE);
    }
}
static void piece_icon(int t, float x, float y, float k, float a) { // blueprint drawing of a piece, 2k wide, centred on (x, y)
    Color f = Fade((Color){120, 195, 255, 255}, 0.55f * a), g = Fade((Color){60, 130, 215, 255}, 0.7f * a), l = Fade(WHITE, 0.95f * a);
#define P(X, Y) ((Vector2){x + (X) * k, y + (Y) * k})
#define L(A, B) DrawLineEx(A, B, 2.2f * U, l)
    if (t == P_WALL) { quad(P(-0.9f, -0.75f), P(0.9f, -0.75f), P(0.9f, 0.75f), P(-0.9f, 0.75f), f); L(P(-0.9f, -0.75f), P(0.9f, -0.75f)), L(P(0.9f, -0.75f), P(0.9f, 0.75f)), L(P(0.9f, 0.75f), P(-0.9f, 0.75f)), L(P(-0.9f, 0.75f), P(-0.9f, -0.75f)), L(P(-0.9f, -0.25f), P(0.9f, -0.25f)), L(P(-0.9f, 0.25f), P(0.9f, 0.25f)); }
    else if (t == P_FLOOR) { quad(P(0, -0.5f), P(1, 0), P(0, 0.5f), P(-1, 0), f); L(P(0, -0.5f), P(1, 0)), L(P(1, 0), P(0, 0.5f)), L(P(0, 0.5f), P(-1, 0)), L(P(-1, 0), P(0, -0.5f)), L(P(-0.5f, -0.25f), P(0.5f, 0.25f)), L(P(0.5f, -0.25f), P(-0.5f, 0.25f)); }
    else if (t == P_RAMP) { DrawTriangle(P(0.95f, -0.45f), P(-0.45f, 0.8f), P(0.95f, 0.8f), g), quad(P(0.35f, -0.8f), P(0.95f, -0.45f), P(-0.45f, 0.8f), P(-1, 0.45f), f); L(P(0.35f, -0.8f), P(0.95f, -0.45f)), L(P(0.95f, -0.45f), P(-0.45f, 0.8f)), L(P(-0.45f, 0.8f), P(-1, 0.45f)), L(P(-1, 0.45f), P(0.35f, -0.8f)), L(P(0.95f, -0.45f), P(0.95f, 0.8f)), L(P(0.95f, 0.8f), P(-0.45f, 0.8f)); }
    else { DrawTriangle(P(0, -0.8f), P(-1, 0.35f), P(0.1f, 0.8f), f), DrawTriangle(P(0, -0.8f), P(0.1f, 0.8f), P(1, 0.3f), g); L(P(0, -0.8f), P(-1, 0.35f)), L(P(-1, 0.35f), P(0.1f, 0.8f)), L(P(0.1f, 0.8f), P(1, 0.3f)), L(P(1, 0.3f), P(0, -0.8f)), L(P(0, -0.8f), P(0.1f, 0.8f)); }
#undef P
#undef L
}
static void hud_build(int W, int H, float now, const Vector3 *eye) { // Creative: piece bar bottom right, clear of your body, materials on top of it while building, health of the piece you aim at (eye NULL: not alive)
    float bw = 104 * U, bh = 108 * U, bx = W - 28 * U - 4 * bw - 24 * U, by = H - 132 * U;
    for (int i = 0; i < 4 && !NOBUILD; i++) {
        int on = buildP == i && editI < 0;
        Rectangle r = {bx + i * (bw + 8 * U), by - (on ? 8 * U : 0), bw, bh};
        rrect(r, 8 * U, on ? (Color){22, 70, 130, 220} : Fade(BLACK, 0.5f));
        if (on) rline(r, 8 * U, 3 * U, (Color){140, 205, 255, 255});
        piece_icon(i, r.x + bw / 2, r.y + 44 * U, 28 * U, on ? 1 : 0.65f);
        ctxt(key_name(S.bind[B_WALL + i]), r.x + bw / 2, r.y + bh - 30 * U, 22, on ? WHITE : Fade(WHITE, 0.75f));
    }
    int off = S.mode == CLIMB && fmaxf(fabsf(pos.x - BW / 2), fabsf(pos.z - BW / 2)) > 1.5f * BW;
    const char *hint = off ? "Only height between the gold posts counts" : editI >= 0 ? (pcs[editI].type == P_RAMP ? "Drag through the middle to turn it, round the edge for half, L or U stairs" : editI == NPC ? "Editing the blueprint: the next ones come out like this" : pcs[editI].type == P_CONE ? "Picked tiles become raised corners" : "Click or drag over tiles")
                     : S.mode == COURSE ? TextFormat("%s   edit the wall, make any opening and run through", key_name(S.bind[B_EDIT]))
                     : S.mode == EDSH ? TextFormat(bots[0].hp > 0 ? "%s   open the wall and hit the target" : "Hit. Now close the wall: %s, then right click", key_name(S.bind[B_EDIT]))
                     : S.mode == BOXF && buildP < 0 ? TextFormat("Box up, edit out, shoot. Its walls are red: break one and build your own there")
                     : buildP >= 0 ? TextFormat("%s   Right click material   %s turn   %s edit", PIECE_NAMES[buildP], key_name(S.bind[B_RELOAD]), key_name(S.bind[B_EDIT]))
                     : TextFormat("Build keys pick a piece   %s edit   %s camera", key_name(S.bind[B_EDIT]), key_name(S.bind[B_THIRD]));
    float hw = tw(hint, 20) + 28 * U;
    rrect((Rectangle){W / 2.0f - hw / 2, 82 * U, hw, 30 * U}, 6 * U, Fade(BLACK, 0.45f)), ctxt(hint, W / 2.0f, 86 * U, 20, editI >= 0 || off || (S.mode == EDSH && bots[0].hp <= 0) ? C_GOLD : WHITE);
    int dn = eye && editI < 0 ? door_near(*eye) : -1;
    if (editI >= 0 || dn >= 0) { // key prompts beside the crosshair
        const char *k[2] = {dn >= 0 ? key_name(S.bind[B_INSPECT]) : S.editRelease ? "LET GO" : key_name(S.bind[B_EDIT]), "RIGHT CLICK"}, *w[2] = {dn < 0 ? "CONFIRM" : pcs[dn].open & 1 ? "CLOSE" : "OPEN", "RESET"};
        for (int i = 0; i < 1 + (dn < 0); i++) {
            Rectangle r = {W / 2.0f + 70 * U, H / 2.0f + (i * 38 - 16) * U, tw(k[i], 20) + 18 * U, 30 * U};
            rrect(r, 5 * U, Fade(WHITE, 0.92f)), ctxt(k[i], r.x + r.width / 2, r.y + 5 * U, 20, (Color){20, 30, 45, 255});
            rrect((Rectangle){r.x + r.width + 4 * U, r.y, tw(w[i], 22) + 14 * U, 30 * U}, 5 * U, Fade(BLACK, 0.55f)), txt(w[i], r.x + r.width + 11 * U, r.y + 4 * U, 22, WHITE);
        }
    }
    if (sprintSt < 100) DrawRectangleRec((Rectangle){28 * U, H - 108 * U, 220 * U, 5 * U}, Fade(WHITE, 0.18f)), DrawRectangleRec((Rectangle){28 * U, H - 108 * U, 220 * U * sprintSt / 100, 5 * U}, C_GOLD); // sprint stamina
    if (BUILDING && !NOBUILD) for (int i = 0; i < 3; i++) { // materials
        Rectangle r = {W - 28 * U - (3 - i) * 112 * U + 8 * U, by - 100 * U, 104 * U, 84 * U};
        int on = buildMat == i;
        Texture t = matCube[PC_MT[i]].materials[0].maps[MATERIAL_MAP_ALBEDO].texture;
        rrect(r, 8 * U, on ? (Color){22, 70, 130, 220} : Fade(BLACK, 0.5f));
        DrawTexturePro(t, (Rectangle){0, 0, t.width / 2.0f, t.height / 4.0f}, (Rectangle){r.x + 10 * U, r.y + 10 * U, r.width - 20 * U, 42 * U}, (Vector2){0, 0}, 0, i == 2 ? (Color){190, 205, 225, 255} : WHITE);
        if (on) rline(r, 8 * U, 3 * U, (Color){140, 205, 255, 255});
        ctxt(MAT_NAMES[i], r.x + r.width / 2, r.y + 57 * U, 18, Fade(WHITE, on ? 1 : 0.7f));
    }
    if (!eye || !npc || editI >= 0 || NOBUILD) return;
    RayCollision pr = pc_ray(view_ray(*eye), 60);
    if (!pr.hit) return;
    const Piece *p = &pcs[pcHit];
    float hp = fmaxf(1, pc_hp(p, now)), k = hp / PC_HP1[p->type != P_WALL][p->mat], g = pc_max(p, now) / PC_HP1[p->type != P_WALL][p->mat]; // the bar is the finished piece; grey: still to grow
    Rectangle b = {W / 2.0f - 80 * U, H / 2.0f + 44 * U, 160 * U, 8 * U};
    DrawRectangleRec((Rectangle){b.x - 2 * U, b.y - 2 * U, b.width + 4 * U, b.height + 4 * U}, Fade(BLACK, 0.55f));
    DrawRectangleRec((Rectangle){b.x, b.y, b.width * g, b.height}, Fade(WHITE, 0.25f)), DrawRectangleRec((Rectangle){b.x, b.y, b.width * k, b.height}, hp < pc_max(p, now) * 0.35f ? C_RED : (Color){120, 220, 130, 255});
    ctxt(TextFormat("%.0f / %.0f", hp, pc_max(p, now)), W / 2.0f, b.y + 12 * U, 18, Fade(WHITE, 0.85f));
}
static void hud_kill(int W, int H, float now) {
    float kt = now - killFxT;
    if (kt < 0 || kt >= (VHUD ? 2.6f : 2)) return;
    float in = Clamp(kt / 0.16f, 0, 1), al = Clamp((2 - kt) / 0.4f, 0, 1) * in;
    if (!VHUD) { // CS2: a small card per kill in the chain
        for (int i = 0; i < killN; i++) {
            int last = i == killN - 1;
            Rectangle r = {W / 2.0f + (i - killN / 2.0f) * 44 * U + 2 * U, H - 176 * U + (last ? 18 * U * (1 - in) : 0), 40 * U, 54 * U};
            float x = r.x + r.width / 2, y = r.y + 23 * U, a = last ? al : Clamp((2 - kt) / 0.4f, 0, 1);
            rrect(r, 5 * U, Fade(last && killHead == 1 ? (Color){196, 150, 40, 255} : (Color){150, 34, 34, 255}, 0.85f * a)), rline(r, 5 * U, 1.5f * U, Fade(CS_HUD, 0.7f * a));
            DrawCircleV((Vector2){x, y}, 11 * U, Fade(CS_HUD, a)), DrawRectangleRec((Rectangle){x - 6 * U, y + 7 * U, 12 * U, 9 * U}, Fade(CS_HUD, a)); // skull
            for (int e = -1; e <= 1; e += 2) DrawCircleV((Vector2){x + e * 4.5f * U, y + U}, 3 * U, Fade(BLACK, 0.8f * a));
        }
        return;
    }
    // Valorant, timed on recordings: the crest shoots up and drops in, the rim fades in, a white flash runs round the ring, a mark per kill in the chain snaps on
    float a = Clamp((2.6f - kt) / 0.6f, 0, 1), pop = Lerp(0.5f, 1, sstep(0, 0.05f, kt)), rim = sstep(0.05f, 0.13f, kt) * a, fl = 1 - Clamp(fabsf(kt - 0.16f) / 0.05f, 0, 1), mk = sstep(0.16f, 0.2f, kt), sp = Clamp((kt - 0.3f) / 0.3f, 0, 1);
    Vector2 c = {W / 2.0f, H * 0.8f}, e = {c.x, c.y - 24 * U * (sstep(0, 0.05f, kt) - sstep(0.05f, 0.12f, kt))};
    Color ec = killHead == 1 ? C_GOLD : (Color){255, 70, 85, 255};
    DrawCircleV(c, 74 * U, Fade(BLACK, 0.28f * rim));
    DrawPolyLinesEx(c, 6, 88 * U, 0, 2 * U, Fade(V_CREAM, 0.7f * rim));
    for (int i = 0; i < 4; i++) { float t = PI / 4 + i * PI / 2, x = cosf(t), y = sinf(t); DrawLineEx((Vector2){c.x + x * 60 * U, c.y + y * 60 * U}, (Vector2){c.x + x * 76 * U, c.y + y * 76 * U}, 2 * U, Fade(V_CREAM, 0.7f * rim)); }
    if (kt < 0.25f) DrawRing(c, (56 - 5 * fl) * U, (58 + 5 * fl) * U, 0, 360, 64, Fade(WHITE, rim * (0.4f + 0.6f * fl)));
    else DrawRing(c, 56 * U, 57.5f * U, 0, 360, 64, Fade(V_CREAM, 0.3f * a)), DrawRing(c, 55 * U, 59 * U, -90, -90 + 360 * sstep(0.25f, 0.6f, kt), 64, Fade(WHITE, 0.95f * a));
    for (int i = 0; i < 6 && sp > 0 && sp < 1; i++) { float t = i * PI / 3 + 0.4f, x = cosf(t), y = sinf(t), r0 = (62 + 70 * sp) * U; DrawLineEx((Vector2){c.x + x * r0, c.y + y * r0}, (Vector2){c.x + x * (r0 + 26 * U * (1 - sp)), c.y + y * (r0 + 26 * U * (1 - sp))}, 4 * U * (1 - sp), Fade(ec, 1 - sp)); }
#define P(X, Y) ((Vector2){e.x + (X) * pop * U, e.y + (Y) * pop * U})
    quad(P(4, -44), P(40, -14), P(24, 20), P(4, 2), Fade((Color){150, 156, 166, 255}, a)), quad(P(-40, -14), P(-4, -44), P(-4, 2), P(-24, 20), Fade(V_CREAM, a)); // two blades and a core
    quad(P(0, 8), P(15, 24), P(0, 46), P(-15, 24), Fade(ec, a));
#undef P
    for (int i = 0; i < killN && mk > 0; i++) { // round the top of the rim
        float t = (-90 + (i - (killN - 1) / 2.0f) * (killN == 2 ? 180 : 40)) * DEG2RAD;
        DrawPoly((Vector2){c.x + cosf(t) * 82 * U, c.y + sinf(t) * 82 * U}, 4, (10 + 10 * (1 - mk)) * U, 0, Fade(ec, a * mk));
    }
    if (killHead) { // tag
        const char *w = killHead == 1 ? "HEADSHOT" : "KNIFE KILL";
        float tl = tw(w, 18) + 24 * U;
        DrawRectangleRec((Rectangle){c.x - tl / 2, c.y + 72 * U, tl, 24 * U}, Fade(ec, 0.9f * rim)), ctxt(w, c.x, c.y + 75 * U, 18, Fade(V_NAVY, rim));
    }
}

int main(int argc, char **argv) {
    for (int i = VMAPS; i < NMAPS; i++) vm_build(&MAPS[i]);
    if (argc > 1 && !strcmp(argv[1], "--selftest")) { if (argc > 2) SetRandomSeed(atoi(argv[2])); return selftest(); } // --selftest 7: other dice. A few bot checks need normal luck and can fail then
    if (argc > 1 && !strcmp(argv[1], "--feel")) return !feel_test(1);
    ChangeDirectory(GetApplicationDirectory()); // music/, downloads/ and your models are next to the exe, even from a shortcut
    data_init(), load_settings(), load_hist();
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(S.w ? S.w : 1280, S.h ? S.h : 720, "AimMaster");
    if (!S.w) S.w = GetMonitorWidth(GetCurrentMonitor()), S.h = GetMonitorHeight(GetCurrentMonitor());
    apply_window();
    apply_vsync();
    SetTargetFPS(S.fps);
    SetExitKey(0);
    if (glfwRawMouseMotionSupported()) glfwSetInputMode(glfwGetCurrentContext(), 0x00033005, 1); // GLFW_RAW_MOUSE_MOTION: no OS accel
    InitAudioDevice();
    SetMasterVolume(S.volume / 100);
    load_custom_sounds();
    if (DirectoryExists("music")) songs = LoadDirectoryFilesEx("music", ".mp3;.ogg;.wav;.flac;.qoa", false);
    Sound gunBase[3] = {ogg_sound(sf_ak, sf_ak_end, 0.35f, 0, 7), ogg_sound(sf_pistol, sf_pistol_end, 0.25f, 4, 7), make_sound(0.2f, 5)};
    for (int g = 0; g < 3; g++)
        for (int i = 0; i < 4; i++) gunS[g][i] = IsSoundValid(gunBase[g]) ? LoadSoundAlias(gunBase[g]) : gunBase[g]; // alias crashes without an audio device
    hitS[0] = make_sound(0.25f, 1), hitS[1] = make_sound(0.4f, 6), sKill = make_sound(0.3f, 14), sDink = make_sound(0.35f, 11), sBoom = make_sound(1.4f, 12), sPop = make_sound(0.5f, 13), hitS[2] = make_sound(0.06f, 7);
    sThump = make_sound(0.2f, 15), sTink = make_sound(0.15f, 16), sTick = make_sound(0.05f, 2), sHover = make_sound(0.03f, 3), sWhoosh = ogg_sound(sf_slash1, sf_slash1_end, 0.22f, 9, -14), sShing = ogg_sound(sf_draw, sf_draw_end, 0.35f, 10, -12);
    sWhoosh2 = ogg_sound(sf_slash2, sf_slash2_end, 0.22f, 9, -14), sStab = ogg_sound(sf_stab, sf_stab_end, 0.22f, 9, -8), sKnHit = ogg_sound(sf_hit, sf_hit_end, 0.35f, 10, -6);
    const unsigned char *st[6][2] = {{sf_step0, sf_step0_end}, {sf_step1, sf_step1_end}, {sf_step2, sf_step2_end}, {sf_step3, sf_step3_end}, {sf_step4, sf_step4_end}, {sf_step5, sf_step5_end}};
    for (int i = 0; i < 6; i++) sStep[i] = ogg_sound(st[i][0], st[i][1], 0.12f, 8, -14);
    sSnipe = ogg_sound(sf_sniper, sf_sniper_end, 0.35f, 0, 10), sBolt = ogg_sound(sf_bolt, sf_bolt_end, 0.1f, 2, -16);
    static const float CUT[2][4] = {{0, 0.3f, 1.08f, 1.5f}, {0, 0.3f, 0.92f, 1.3f}}; // reload recordings, cut into magazine out, magazine in, bolt: each plays when the hand does it
    for (int a = 0; a < 2; a++)
        for (int k = 0; k < 3; k++) {
            Wave w = LoadWaveFromMemory(".ogg", a ? sf_akreload : sf_reload, (int)(a ? sf_akreload_end - sf_akreload : sf_reload_end - sf_reload));
            int n = (int)w.frameCount, i = (int)((k == 1 ? a ? 0.72f : 0.62f : CUT[a][k]) * w.sampleRate), j = (int)(CUT[a][k + 1] * w.sampleRate);
            if (i < n) WaveCrop(&w, i, j < n ? j : n);
            sRl[a][k] = w.frameCount ? wave_sound(w, a ? -6 : -10, 0) : make_sound(0.1f, 2);
        }
    if (IsSoundValid(sSnipe)) rShot[0] = LoadSoundAlias(gunBase[0]), rShot[1] = LoadSoundAlias(gunBase[1]), rShot[2] = LoadSoundAlias(sSnipe), rStep = LoadSoundAlias(sStep[0]); // own copies: volume and pan are per sound
    Wave fw = LoadWaveFromMemory(".ogg", sf_akfar, (int)(sf_akfar_end - sf_akfar));
    Sound farAk = fw.frameCount && IsSoundValid(sSnipe) ? wave_sound(fw, 4, 0) : (Sound){0}; // distant gunfire: recorded from far away, echo and all
    Sound ib[3] = {ogg_sound(sf_impstone, sf_impstone_end, 0.1f, 16, -12), ogg_sound(sf_impwood, sf_impwood_end, 0.1f, 16, -10), ogg_sound(sf_impbody, sf_impbody_end, 0.1f, 15, -4)};
    for (int k = 0; k < 3; k++)
        for (int i = 0; i < 3; i++) sImp[k][i] = IsSoundValid(ib[k]) ? LoadSoundAlias(ib[k]) : ib[k];
    for (int i = 0; i < 6 && IsSoundValid(sSnipe); i++) rBot[0][i] = LoadSoundAlias(gunBase[0]), rBot[1][i] = IsSoundValid(farAk) ? LoadSoundAlias(farAk) : LoadSoundAlias(gunBase[0]);

    F = LoadFontFromMemory(".ttf", font_ttf, (int)(font_ttf_end - font_ttf), 128, NULL, 0);
    GenTextureMipmaps(&F.texture);
    SetTextureFilter(F.texture, TEXTURE_FILTER_TRILINEAR);

    sh = LoadShaderFromMemory(VS, FS);
    clipSh = LoadShaderFromMemory(NULL, "#version 330\nin vec2 fragTexCoord; in vec4 fragColor; uniform sampler2D texture0; uniform vec3 clip; out vec4 o; void main(){ o=texture(texture0,fragTexCoord)*fragColor; o.a*=clamp(clip.z-distance(gl_FragCoord.xy,clip.xy),0.0,1.0); }");
    clipLoc = GetShaderLocation(clipSh, "clip");
    int camLoc = GetShaderLocation(sh, "camPos");
    olLoc = GetShaderLocation(sh, "ol"), olColLoc = GetShaderLocation(sh, "olCol"), valLoc = GetShaderLocation(sh, "val");
    emLoc = GetShaderLocation(sh, "emissive"), albLoc = GetShaderLocation(sh, "alb"), growLoc = GetShaderLocation(sh, "grow"), skyLoc = GetShaderLocation(sh, "sky"), sunLoc = GetShaderLocation(sh, "sunCol");
    int lvpLoc = GetShaderLocation(sh, "lightVP"), smLoc = GetShaderLocation(sh, "shadowMap");
    shOnLoc = GetShaderLocation(sh, "shOn");
    camoLoc = GetShaderLocation(sh, "camo"), realLoc = GetShaderLocation(sh, "real"), pntLoc = GetShaderLocation(sh, "pnt"), sunDLoc = GetShaderLocation(sh, "sunD"), sunELoc = GetShaderLocation(sh, "sunE"), shcLoc = GetShaderLocation(sh, "shc"), wetLoc = GetShaderLocation(sh, "wet"), skyTLoc = GetShaderLocation(sh, "skyT"), noiseLoc = GetShaderLocation(sh, "noiseT"), expoLoc = GetShaderLocation(sh, "expo");
    RenderTexture2D smRT = {0};
    make_sprites();
    int fxLoc = GetShaderLocation(sh, "fx"), timeLoc = GetShaderLocation(sh, "time"), nbLoc = GetShaderLocation(sh, "nb"), bcLoc = GetShaderLocation(sh, "bc"), bsLoc = GetShaderLocation(sh, "bs"), tg3Loc = GetShaderLocation(sh, "tg3"), tgcLoc = GetShaderLocation(sh, "tgCol"), neonLoc = GetShaderLocation(sh, "neonCol");
    hdrLoc = GetShaderLocation(sh, "hdr");
    wpnLoc = GetShaderLocation(sh, "wpn"), paintLoc = GetShaderLocation(sh, "paint"), paint2Loc = GetShaderLocation(sh, "paint2"), roughLoc = GetShaderLocation(sh, "rough"), nrmLoc = GetShaderLocation(sh, "nrm"), gridLoc = GetShaderLocation(sh, "grid"), surfLoc = GetShaderLocation(sh, "surf"), lineLoc = GetShaderLocation(sh, "lineCol"), fogLoc = GetShaderLocation(sh, "fogCol"), siteLoc = GetShaderLocation(sh, "site"), headLoc = GetShaderLocation(sh, "headLine"), flashLoc = GetShaderLocation(sh, "flash");
    active_load(), load_custom_gun();
    load_weapons();
    load_custom_map();
    layout(0);
    cube = LoadModelFromMesh(GenMeshCube(1, 1, 1));
    const unsigned char *mb[NMT] = {mt_sandblk, mt_sand, mt_wood, mt_concrete, mt_asphalt, mt_brick, mt_pave, mt_plaster, mt_cont}, *me[NMT] = {mt_sandblk_end, mt_sand_end, mt_wood_end, mt_concrete_end, mt_asphalt_end, mt_brick_end, mt_pave_end, mt_plaster_end, mt_cont_end};
    for (int i = 0; i < NMT; i++) { // map materials
        Image im = LoadImageFromMemory(".jpg", mb[i], (int)(me[i] - mb[i]));
        Texture2D tx = LoadTextureFromImage(im);
        UnloadImage(im), GenTextureMipmaps(&tx), SetTextureFilter(tx, TEXTURE_FILTER_TRILINEAR), SetTextureWrap(tx, TEXTURE_WRAP_REPEAT);
        matCube[i] = LoadModelFromMesh(GenMeshCube(1, 1, 1)), matCube[i].materials[0].shader = sh, matCube[i].materials[0].maps[MATERIAL_MAP_ALBEDO].texture = tx;
    }
    embedP = md_barrel, embedN = (int)(md_barrel_end - md_barrel);
    SetLoadFileDataCallback(embed_file), barrelM = LoadModel("barrel.glb"), SetLoadFileDataCallback(NULL);
    for (int m = 0; m < barrelM.materialCount; m++) barrelM.materials[m].shader = sh;
    { BoundingBox bb = GetModelBoundingBox(barrelM); barrelS = barrelM.meshCount && bb.max.y > bb.min.y ? 0.93f / (bb.max.y - bb.min.y) : 1, barrelY = -bb.min.y * barrelS; }
    for (int i = 0; i < 2; i++) { // detail textures for room surfaces: texture1 = wall, texture2 = floor
        Image im = LoadImageFromMemory(".jpg", i ? tx_floor : tx_wall, (int)((i ? tx_floor_end - tx_floor : tx_wall_end - tx_wall)));
        Texture2D tx = LoadTextureFromImage(im);
        UnloadImage(im), GenTextureMipmaps(&tx), SetTextureFilter(tx, TEXTURE_FILTER_TRILINEAR), SetTextureWrap(tx, TEXTURE_WRAP_REPEAT);
        cube.materials[0].maps[i ? MATERIAL_MAP_NORMAL : MATERIAL_MAP_METALNESS].texture = tx;
    }
    sphere = LoadModelFromMesh(GenMeshSphere(1, 32, 32));
    sphereLo = LoadModelFromMesh(GenMeshSphere(1, 14, 14));
    smokeBall = LoadModelFromMesh(GenMeshSphere(1, 90, 90)), smokeBall.materials[0].shader = sh; // seen from up close: finer than the target sphere
    cyl = LoadModelFromMesh(GenMeshCylinder(1, 1, 20));
    cube.materials[0].shader = sphere.materials[0].shader = sphereLo.materials[0].shader = cyl.materials[0].shader = sh;

    int quit = 0;
    RenderTexture rt = {0};
    atexit(net_shutdown);
    for (int i = 1; i < argc; i++) // --host / --join <ip>: straight into the 1v1 arena
        if (!strcmp(argv[i], "--host")) arena_start(NULL);
        else if (!strcmp(argv[i], "--join") && i + 1 < argc) snprintf(joinIp, sizeof joinIp, "%s", argv[++i]), arena_start(joinIp);
    while (!WindowShouldClose() && !quit) {
        uiEat = 0;
        if (typeId < 0) update_music();
        float raw = fminf(GetFrameTime(), 0.1f);
        slowK = 1;
        if (bcam.t && state == PLAY) {
            bcam.t += raw, slowK = bcam.t < BCAM_FLY ? 0.04f : Lerp(0.15f, 1, (bcam.t - BCAM_FLY) / (BCAM_END - BCAM_FLY));
            if (bcam.t >= BCAM_END || (bcam.t > 0.5f && (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || BPRESS(B_JUMP)))) bcam.t = 0, clickHold = 1, slowK = 1;
        }
        slowLost += raw * (1 - slowK);
        float now = (float)GetTime(), dt = raw * slowK; // a hitch (loading, dragging the window) must not fling the springs or the player
        if (netOn && state == MENU) net_shutdown(); // left the arena
        if (state == MENU) warm = -1;
        if (netOn) net_tick(now, dt);
        int SW = GetScreenWidth(), SH = GetScreenHeight(), stretch = S.fullscreen == 2 && (SW != S.w || SH != S.h);
        int W = stretch ? S.w : SW, H = stretch ? S.h : SH;
        if (stretch && (rt.texture.width != W || rt.texture.height != H)) {
            if (rt.id) UnloadRenderTexture(rt);
            rt = LoadRenderTexture(W, H);
            SetTextureFilter(rt.texture, TEXTURE_FILTER_BILINEAR);
        }
        SetMouseScale(stretch ? (float)W / SW : 1, stretch ? (float)H / SH : 1); // UI clicks map into the render; aim uses raw delta
        U = fminf(H / 1080.0f, W / 1440.0f); // fits 4:3 and 5:4 as well as wide screens
        int inGame = state == PLAY || state == COUNTDOWN || state == PAUSE || (state == SETTINGS && settingsReturn == PAUSE);
        Vector3 eye = inGame ? (Vector3){pos.x, eye_y(), pos.z} : (Vector3){0, EYE, 0};
        float menuYaw = 0;
        if (!inGame && ONMAP && MD->v) eye = Vector3Add(site_start(&menuYaw), (Vector3){0, EYE, 0}); // the menu looks into the layout
        if (!inGame && FNITE) { eye = DEMO_EYE; if (!demoB) demo_build(); }
        Vector2 md = {0, 0};

        // ---------- update ----------
        if (IsKeyPressed(KEY_F11)) S.fullscreen = S.fullscreen ? 0 : 2, prevFs = S.fullscreen, apply_window(), save_settings();
        if (state == PLAY || state == COUNTDOWN) {
            md = GetMouseDelta();
            Vector2 rm;
            if (raw_mouse_take(&rm.x, &rm.y)) md = rm; // Windows: counts read from WM_INPUT ourselves
            if (skipDelta) skipDelta = 0, md = (Vector2){0, 0}; // first delta after grabbing the cursor is a jump
            float deg = YAW_PER_COUNT * S.sens * (SCOPED && !VAL && !FNITE ? scope == 1 ? 4 / 9.0f : 1 / 9.0f : SCOPED || ADS ? tanf(scope_fov() * DEG2RAD / 2) / tanf(FOV * DEG2RAD / 2) : !FNITE ? 1 : editI >= 0 ? S.sensE : buildP >= 0 ? S.sensB : 1); // scoped: CS2 by the zoom angle over 90 (zoom_sensitivity_ratio 1), else the same distance on screen per count
            yaw += md.x * deg;
            pitch = Clamp(pitch - md.y * deg, -89, 89);
            if (buyOpen) md = (Vector2){0, 0};
            if ((IsKeyPressed(KEY_ESCAPE) && !buyOpen) || !IsWindowFocused()) pausedFrom = state, pausedAt = now, buyOpen = 0, EnableCursor(), go(PAUSE);
            else if (BPRESS(B_RESTART) && !(AMMO && S.bind[B_RESTART] == S.bind[B_RELOAD])) start_round(); // same key: reloads on maps (CS2), restarts elsewhere
            else if (MV && !deadUntil && !(S.mode == TAC && now < tac.live && !tac.bars)) {
                jumpHit |= BPRESS(B_JUMP) || BPRESS(B_JUMP2);
                int n = (int)ceilf(dt * 512); // steps of 2 ms or less: same accel, friction and jump at any frame rate
                for (int i = 0; i < n; i++) move_player(dt / n);
                eye = (Vector3){pos.x, eye_y(), pos.z};
            }
            if (BPRESS(B_INSPECT) && !cr_key(B_INSPECT) && !reloadT && S.mode != LINEUP) inspT = now; // inspect
            if (BPRESS(B_THIRD) && ONMAP) thirdP = !thirdP;
            float wh = GetMouseWheelMove();
            int wb = 0; // a wheel direction bound to an action (jump) no longer switches weapons
            for (int i = 0; i < NB; i++) wb |= S.bind[i] == (wh > 0 ? 500 : 501);
            if (wb) wh = 0;
            if (buyOpen && IsKeyPressed(KEY_ESCAPE)) buyOpen = 0; // ESC closes the buy menu first, like CS2
            else if (S.mode == TAC && VAL && IsKeyPressed(KEY_ENTER) && now < tac.live) tac_ready(now);
            else if (S.mode == TAC && VAL && BPRESS(B_PING) && !deadUntil) tac_ping(eye, now);
            else if (BUYS && BPRESS(B_BUY)) buyOpen = !buyOpen && now - roundT < BUY_T && !bombT, PlaySound(sTick);
            if (buyOpen && (now - roundT >= BUY_T || bombT)) buyOpen = 0;
            if (buyOpen) for (int i = 0; i < 9; i++) if (IsKeyPressed(KEY_ONE + i)) buy_item(i, now); // number keys buy while the menu is open (clicks: buy_menu)
            if (state == PLAY && buyOpen == IsCursorHidden()) buyOpen ? EnableCursor() : grab_mouse(), skipDelta = 1; // mouse is free while buying
            int sl = wep == SLOT2 ? 1 : wep == 2 ? 2 : 0, ns = (sl + (wh < 0 ? 1 : 2)) % 3; // wheel: slot 1 primary, 2 pistol, 3 knife
            if (wh && ns == 0 && PRIM < 0) ns = (ns + (wh < 0 ? 1 : 2)) % 3; // no primary bought: skip its slot
            if (lastWep == 0 || lastWep == 3) lastWep = PRIM >= 0 ? PRIM : SLOT2;
            int nw = buyOpen ? wep : BPRESS(B_RIFLE) ? PRIM : BPRESS(B_PISTOL) ? SLOT2 : BPRESS(B_KNIFE) ? 2 : BPRESS(B_LAST) && !cr_key(B_LAST) && S.mode != LINEUP ? lastWep : wh ? (ns == 1 ? SLOT2 : ns ? ns : PRIM) : wep; // CS slots
            if (nw < 0) nw = wep;
            if (FNITE && (BPRESS(B_RIFLE) || BPRESS(B_PISTOL) || BPRESS(B_KNIFE) || (BPRESS(B_LAST) && !cr_key(B_LAST)) || wh)) buildP = editI = -1; // weapon keys put the piece away
            if (ONMAP && !FNITE && !deadUntil && BPRESS(B_NADE) && !cr_key(B_NADE) && now - nadeT > 0.8f && !(S.mode == TAC && now < tac.live) && (!BUYS || nadeCnt[nadeType] > 0)) nadeCnt[nadeType] -= BUYS, throw_nade(eye, now);
            if (BPRESS(B_NEXTNADE)) nadeType = (nadeType + 1) % 4, PlaySound(sTick);
            if (nw != wep) lastWep = wep, wep = nw, gun_reset(), drawT = now, inspT = swingT = -9, scope = 0, reloadT = 0, PlaySound(wep == 2 ? sShing : hitS[2]);
        } else if (state == PAUSE && IsKeyPressed(KEY_ESCAPE)) resume();
        sway = Vector2Lerp(sway, (Vector2){Clamp(-md.x * 0.00025f, -0.025f, 0.025f), Clamp(md.y * 0.00025f, -0.02f, 0.02f)}, Clamp(dt * 8, 0, 1));
        if (state == COUNTDOWN && now - t0 >= CD) tac_shift(now - roundT), state = PLAY, t0 = lastKill = roundT = now, aimYaw = yaw, aimPitch = pitch;
        if (state == PLAY) {
            const Mode *M = &MODES[S.mode];
            if (S.mode == 4) { // tracking: wander, change direction now and then, bounce off the panel edges
                if (now > turnT) {
                    float a = frand() * 2 * PI, sp = 1.2f + frand() * 1.8f;
                    trackV = (Vector3){cosf(a) * sp, sinf(a) * sp, 0}, turnT = now + 0.5f + frand() * 0.9f;
                }
                tp[0] = Vector3Add(tp[0], Vector3Scale(trackV, dt));
                if (fabsf(tp[0].x) > 2.0f) trackV.x = -trackV.x, tp[0].x = Clamp(tp[0].x, -2.0f, 2.0f);
                if (fabsf(tp[0].y - EYE) > 2.0f) trackV.y = -trackV.y, tp[0].y = Clamp(tp[0].y, EYE - 2.0f, EYE + 2.0f);
            }
            if (S.mode == 7) { // strafe track: ADAD bursts, short stops, side switches
                if (now > turnT) trackV = (Vector3){frand() < 0.15f ? 0 : (frand() < 0.5f ? -1 : 1) * (1.6f + frand() * 1.6f), 0, 0}, turnT = now + 0.18f + frand() * 0.5f;
                tp[0].x += trackV.x * dt;
                if (fabsf(tp[0].x) > 2.0f) trackV.x = -trackV.x, tp[0].x = Clamp(tp[0].x, -2.0f, 2.0f);
                tp[0].y = EYE + 0.6f * sinf((now - t0) * 0.7f);
            }
            for (int i = 0; S.mode == SWITCHM && i < M->n; i++) {
                if (now > laneT[i]) laneV[i] = (frand() < 0.5f ? -1 : 1) * (0.8f + frand() * 1.4f), laneT[i] = now + 0.5f + frand() * 0.9f;
                tp[i].x += laneV[i] * dt;
                if (fabsf(tp[i].x) > 2.0f) laneV[i] = -laneV[i], tp[i].x = Clamp(tp[i].x, -2.0f, 2.0f);
            }
            if (S.mode == SPRAY) spray_tick(now);
            if (S.mode == COUNTER) strafe_tick(now);
            spd_tick(now);
            if ((S.mode == SPRAY || S.mode == COUNTER) && IsKeyPressed(KEY_F6)) set_style(!S.style), start_round(); // feel the difference
            if (S.mode == 10) // timed grid: an expired target is a miss
                for (int i = 0; i < M->n; i++)
                    if (alive[i] && now - spawnT[i] > timed_life()) shotsFired++, streak = 0, spawn(i, now);
            if (S.mode == 5) { // reflex: appear after a random delay, vanish after 0.9 s (counts as a miss)
                if (!alive[0] && now >= nextT) spawn(0, now);
                else if (alive[0] && now - spawnT[0] > 0.9f) alive[0] = 0, shotsFired++, streak = 0, nextT = now + 0.4f + frand() * 0.8f;
            }
            if (BOTS) { // bots shoot you once they have seen you for their reaction time
                int left = deadUntil ? -1 : 0; // dead: death cam, then respawn
                if (S.mode == TAC) tac_tick(now, dt, &eye), left = -1;
                else if (S.mode == RANGE) range_tick(now), left = -1; // they do not shoot
                else if (S.mode == MATCH) match_tick(now), team_tick(now);
                else if (deadUntil && now >= deadUntil) deadUntil = 0, S.mode == DM ? dm_respawn() : (S.mode == BOMB ? bomb_round(0) : (void)0, site_reset());
                bots_tick(now, dt, eye);
                nades_tick(now, eye);
                if (S.mode == LINEUP && !deadUntil) lu_tick(eye, now);
                for (int i = 0; i < NBOT && left >= 0; i++) {
                    Bot *b = &bots[i];
                    if (b->hp <= 0) continue;
                    left++;
                    Vector3 h = bot_head(b, now);
                    if (!bot_sees(h, eye)) { b->seen = 0; continue; }
                    if (!b->seen) b->seen = now, b->err = ang_to(eye, h);
                    if (now - b->seen < bot_react(b, h, eye) || now - b->shotT < (S.mode == DM ? 0.55f : 0.4f) || now < b->blindT || (S.mode == DM && now < protT)) continue;
                    int hit = frand() < 0.3f + 0.15f * S.botLevel - 0.15f * fminf(moveFrac, 1) - (BOT_RIFLE(i) ? 0 : 0.05f + 0.004f * Vector3Distance(h, eye)); // bots miss, more so while you move, and with a pistol from afar
                    b->shotT = now, bot_shot(h);
                    tracers[tracerIdx++ % 8] = (Tracer){h, Vector3Add(eye, hit ? (Vector3){0, -0.3f, 0} : (Vector3){frand() - 0.5f, frand() * 0.6f - 0.4f, frand() - 0.5f}), now};
                    if (!hit) continue;
                    if (player_hurt(BOT_RIFLE(i) ? 34 : 20, h, now)) { left = -1; break; }
                }
                if (!left && !clearAt && S.mode == PREFIRE) { // every angle cleared: time left is the bonus, round over
                    float tl = fmaxf(0, RLEN - (now - t0));
                    lastPts = (int)(tl * 50), score += lastPts, t0 = now - RLEN;
                } else if (!left && !clearAt && S.mode != DM && !BUYS && S.mode != LINEUP) score += 500, msgT = now, msg = "Site cleared  +500", clearAt = now + 1.2f; // let the last bot fall first
                if (clearAt && now >= clearAt && !deadUntil) site_reset(); // killed by your own grenade: the respawn does it
            }
            if (S.mode == ARENA) nades_tick(now, eye);
            if (ONMAP && !FNITE && !CUSTOM) gates_doors(now);
            if (ONMAP && !deadUntil && (!recN || now - recT[(recN - 1) % 128] > 1 / 30.0f)) recB[recN % 128] = self_body(eye), recT[recN % 128] = now, recN++; // killcam recording
            if (S.mode == BOXF || S.mode == EDSH) box_tick(now, dt, eye);
            if (FNITE && !deadUntil) creative_tick(eye, now), drill_tick(now);
            int building = BUILDING;
            if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) clickHold = 0;
            int kn = wep == 2 && !building && !deadUntil && !buyOpen && !clickHold && now - drawT > 0.3f ? IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ? 1 : IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) ? 2 : 0 : 0;
            if (kn && now - swingT > (swingHeavy ? 0.9f : 0.4f)) { // knife: left slash 55, right stab 200, reach 2.2 m
                swingT = now, swingHeavy = kn == 2, swingSide = -swingSide, inspT = -9;
                PlaySound(kn == 2 ? sStab : swingSide > 0 ? sWhoosh : sWhoosh2);
                Bot *hb = 0;
                float hd = 2.2f;
                for (int i = 0; ONMAP && i < NBOT; i++) {
                    Vector3 c = Vector3Subtract(bot_head(&bots[i], now), (Vector3){0, 0.6f, 0});
                    float d = Vector3Distance(eye, c);
                    if (bots[i].hp > 0 && !MATES(ME, i) && d < hd && ang_to(eye, c) < 35 && clear_line(eye, c)) hb = &bots[i], hd = d; // no stabs through walls
                }
                if (hb && S.mode == ARENA) PlaySound(sKnHit), arena_hit(kn == 2 ? 200 : 55, 2, Vector3Subtract(bot_head(hb, now), (Vector3){0, 0.6f, 0}), now);
                else if (hb) PlaySound(sKnHit), bot_hit(hb, kn == 2 ? 200 : 55, 2, Vector3Subtract(bot_head(hb, now), (Vector3){0, 0.6f, 0}), eye, now);
                else if (npc) { RayCollision pr = pc_ray((Ray){eye, forward_dir(yaw, pitch)}, 2.6f); if (pr.hit) build_sound(pr.point), pc_damage(pcHit, kn == 2 ? 100 : 50, pr.point, now); } // knife breaks pieces
            }
            if (wep == 3 && !building && now - drawT > DEPLOY && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) scope = (scope + 1) % (gkind(3) ? 2 : 3), PlaySound(sTick); // zoom 1, zoom 2 (not the Kestrel), off
            if (wep == 0) scope = VAL && !FNITE && !building && !deadUntil && !buyOpen && !reloadT && now - drawT > DEPLOY && IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && (S.rifleModel != 2 || gkind(0) > 1); // held: Valorant rifles aim down the sights
            ammo[wep] = (int)fminf(ammo[wep], mag(wep)); // another game style or rifle picked while paused: a smaller magazine
            if (AMMO && wep != 2 && (!ammo[wep] || (BPRESS(B_RELOAD) && !building && ammo[wep] < mag(wep) && (!scope || wep == 0))) && !reloadT && (wep < 3 || now >= boltT)) reloadT = now + RELOAD(wep), inspT = -9;
            if (reloadT) for (int k = 0; k < 3; k++) { // each sound on the frame its movement lands
                float at = reloadT - RELOAD(wep) * (1 - reload_of(wep)->ev[k]);
                if (now >= at && now - dt < at) PlaySound(k == 2 && wep > 2 ? sBolt : sRl[!wep][k]);
                if (wep == 4 && !k) for (int j = 1; j < 5; j++) if (now >= at + .15f * j * RELOAD(4) && now - dt < at + .15f * j * RELOAD(4)) PlaySound(sRl[0][1]); // a click per shell
            }
            if (act_u(now) >= .755f && act_u(now - dt) < .755f && !reloadT) PlaySound(sRl[1][2]);
            if (wep > 2 && boltT - now < BOLT_SND && boltT - now > BOLT_SND - dt) PlaySound(sBolt); // bolt pulled 0.45 s after the shot, pump 0.25 s
            if (reloadT && now >= reloadT) ammo[wep] = mag(wep), reloadT = 0;
            int autoF = HOLDFIRE || (wep == 0 && !(VAL && gkind(0) == 2)); // rifles are full-auto, the Stag is not
            gun_tick(dt, now - lastShotT - SHOT_GAP);
            int fire = wep != 2 && !building && !deadUntil && !buyOpen && !clickHold && now - drawT > DEPLOY && (wep < 3 || now >= boltT) && !(AMMO && (!ammo[wep] || reloadT)) && (autoF ? IsMouseButtonDown(MOUSE_BUTTON_LEFT) && now >= fireT : IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && (!REALGUN || now - lastShotT >= SHOT_GAP)); // the time it takes to raise the gun after a switch; pistols no faster than the real ones
            if (fire) {
                inspT = -9;
                if (autoF) fireT = fmaxf(fireT, now - dt) + (wep == 1 ? 0.1f : SHOT_GAP); // AK 600 rpm, M4 666 rpm, Vandal 9.75 and Phantom 11 a second
                shotsFired++;
                kick = 1, kickSide = frand() * 2 - 1;
                if (VAL && !FNITE) val_jolt(0);
                else if (!REALGUN) punchV.y += wep > 2 ? 80 : wep == 1 ? 30 : 18, punchV.x += (frand() * 2 - 1) * (wep > 2 ? 16 : 8); // deg/s kicks; small, as bullets still go where the crosshair was. CS2 guns have their view punch in gun_kick
                if (!VSTILL) vmKV += wep > 2 ? 14 : wep == 1 ? 11 : 9;
                play_gun(shotsFired);
                bloom = wep == 1 && !REALGUN ? HOLDFIRE ? 1.1f : fminf(4, bloom * expf(-(now - lastShotT) * 4) + 1.1f) : 0; // pistol spam spreads out
                Vector2 miss = miss_by(cone() + fmaxf(bloom - 1.1f, 0)), rk = rc; // drills: the first pistol shot is exact
                if (shot_moving()) shotsMoving++, movT = now, movPct = airborne ? 0 : (int)(100 * hspeed() / (MOVES[MV].maxSpeed * wep_speed(SCOPED || ADS)));
                if (REALGUN || (FNITE && wep == 0)) gun_kick(); // map modes always; Recoil off: aim drills shoot straight
                if (wep > 2) boltT = now + (wep == 3 ? BOLT : VAL && !FNITE ? SHOT_GAP : 1.0f);
                if (AMMO) ammo[wep]--;
                shotCnt++;
                lastShotT = now;
                if (S.mode == COUNTER) strafe_shot(now);
                spd.on[spd.n & 255] |= shot_moving() ? 2 : 1;
                float ay = yaw, ap = pitch;
                aim_angles(eye, now, &ay, &ap);
                Ray ray = {eye, forward_dir(ay + rk.x + miss.x, ap + rk.y + miss.y)};
                Vector3 f = forward_dir(yaw, pitch), rt = Vector3Normalize(Vector3CrossProduct(f, (Vector3){0, 1, 0}));
                Vector3 muzzle = Vector3Add(Vector3Add(eye, Vector3Scale(f, 0.55f)), Vector3Add(Vector3Scale(rt, 0.12f), (Vector3){0, -0.1f, 0}));
                for (int k = 0; k < 2; k++) { // smoke puff at the muzzle, then a casing (shortcut: AWP casing skipped, it would come out on the bolt pull)
                    if (k && wep > 2) break;
                    Shell *sh2 = &shells[shellIdx++ % 24];
                    *sh2 = k ? (Shell){Vector3Add(Vector3Add(eye, Vector3Scale(f, 0.6f)), Vector3Add(Vector3Scale(rt, 0.22f), (Vector3){0, -0.2f, 0})), Vector3Add(vel, Vector3Add(Vector3Scale(rt, 2.2f + frand()), (Vector3){(frand() - 0.5f) * 0.6f, 2 + frand(), (frand() - 0.5f) * 0.6f})), Vector3Normalize((Vector3){frand() - 0.5f, frand() - 0.5f, frand() - 0.5f}), now, 900 + frand() * 900, 0, 0}
                             : (Shell){Vector3Add(muzzle, Vector3Add(Vector3Scale(f, 0.3f), Vector3Scale(rt, 0.06f))), Vector3Add(Vector3Scale(f, 0.8f), (Vector3){0, 0.35f, 0}), {0, 1, 0}, now, 0, 1, 0};
                }
                Vector3 end = Vector3Add(eye, Vector3Scale(ray.direction, 40));
                if (ray.direction.z < 0) end = Vector3Add(eye, Vector3Scale(ray.direction, (WALL_Z - eye.z) / ray.direction.z));
                int hitAny = 0;
                if (wep == 4) hitAny = pump_fire(eye, ay, ap, now, &end);
                else if (ONMAP) { // nearest of wall, bot head, bot body
                    RayCollision mh = map_ray(ray);
                    float best = mh.hit ? mh.distance : 1e9f, pen = 1e9f; // pen: bullet went through a crate here (wallbang)
                    if (mh.hit && mapBlk >= 0 && THIN(&MAP[mapBlk])) { // crates are thin wood: shoot through, half damage after
                        RayCollision ex = blk_ray((Ray){Vector3Add(ray.position, Vector3Scale(ray.direction, mh.distance + 4)), Vector3Negate(ray.direction)}, &MAP[mapBlk]);
                        float exitD = mh.distance + 4 - ex.distance;
                        if (ex.hit && exitD - mh.distance < 3) {
                            if (S.quality >= 2) decals[decalIdx++ % 64] = (Decal){mh.point, mh.normal, now, 0};
                            RayCollision m2 = map_ray((Ray){Vector3Add(ray.position, Vector3Scale(ray.direction, exitD + 0.02f)), ray.direction});
                            pen = mh.distance, best = m2.hit ? exitD + 0.02f + m2.distance : 1e9f, mh = m2, mh.distance = best;
                        }
                    }
                    int head = 0, bi = bot_ray(ray, now, &best, &head);
                    end = Vector3Add(eye, Vector3Scale(ray.direction, fminf(best, 200)));
                    if (bi >= 0) {
                        hitAny = 1, hits++;
                        int dmg = (head ? wep == 1 ? 90 : 150 : wep == 3 ? 150 : 34) / (best > pen ? 2 : 1); // CS2 helmets: a pistol head shot leaves 10 hp; wallbangs do half
                        if (VAL) { // 5v5 has real shields; elsewhere against 150 (100 health + 50 shield), scaled to the bots' 100 hp and rounded up
                            int raw = val_dmg(GUN_I, best, head ? 0 : end.y < bots[bi].p.y + EYE * 0.42f ? 2 : 1);
                            dmg = (S.mode == TAC ? raw : (raw * 2 + 2) / 3) / (best > pen ? 2 : 1);
                        }
                        if (FNITE) dmg = wep == 3 ? head ? 260 : 116 : head ? 50 : 33;
                        if (S.mode == ARENA) arena_hit(dmg, head, end, now);
                        else bot_hit(&bots[bi], dmg, head, end, eye, now); // head = one tap, body = 3 hits, sniper one-shots
                        RayCollision bl = map_ray((Ray){end, ray.direction}); // blood on the surface behind
                        if (!VAL && S.quality >= 2 && bl.hit && bl.distance < 2.5f) decals[decalIdx++ % 64] = (Decal){bl.point, bl.normal, now, 1};
                        if (best > pen) msg = "WALLBANG", msgT = now;
                        if (!head) play_at(sImp[2][impN++ % 3], end); // thud into the body (heads get the helmet dink)
                    } else if (best < 200) play_at(sImp[(mapBlk >= 0 && THIN(&MAP[mapBlk])) || pcHit >= 0][impN++ % 3], end); // bullet on wall or crate
                    if (bi < 0 && pcHit >= 0 && best < 200) pc_damage(pcHit, wep == 3 ? 150 : wep == 1 ? 25 : 30, end, now); // built pieces take damage
                    if (bi < 0 && S.quality >= 2 && best < 200) { // bullet hole on any surface, sparks and a puff of plaster dust
                        decals[decalIdx++ % 64] = (Decal){end, mh.normal, now, 0};
                        if (S.quality >= 3) burst(end, (Color){255, 200, 120, 255}, 5, 3);
                        puff(Vector3Add(end, Vector3Scale(mh.normal, 0.05f)), mh.normal, (Color){196, 180, 152, 255}, 0.35f);
                    }
                }
                float r = trad();
                for (int i = 0; i < M->n && !hitAny; i++) {
                    Vector3 p = tp[i];
                    RayCollision rc = GetRayCollisionSphere(ray, p, r);
                    if (!alive[i]) continue;
                    if (!rc.hit) { // headshot only: the body stops the bullet
                        RayCollision rb = GetRayCollisionBox(ray, (BoundingBox){{p.x - 0.25f, p.y - 1.2f, p.z - 0.15f}, {p.x + 0.25f, p.y - r, p.z + 0.15f}});
                        if (S.mode == 8 && rb.hit) end = rb.point;
                        continue;
                    }
                    end = rc.point;
                    if (S.mode == SWITCHM && --thp[i] > 0) { // chipped, not down yet
                        hitAny = 1, hits++, score += lastPts = 20, hitT = now;
                        if (S.hitSound != 3) PlaySound(hitS[2]);
                        if (S.quality >= 2) burst(end, TG_COLORS[S.targetColor], 3, 4);
                        continue;
                    }
                    hitAny = 1, hits++, kills++, streak++, bestStreak = streak > bestStreak ? streak : bestStreak;
                    float ttk = S.mode == 5 ? now - spawnT[i] : now - lastKill; // reflex scores reaction time
                    lastKill = now, ttkSum += ttk, aimYaw = yaw, aimPitch = pitch;
                    lastPts = TRACKING ? 100 : S.mode == COUNTER ? strafe_pts() : kill_points(ttk, (float)hits / shotsFired);
                    score += lastPts, hitT = now;
                    play_hit(hits);
                    if (!TRACKING) pops[popIdx++ % 8] = (Pop){p, now, r};
                    if (S.quality >= 2) burst(p, TG_COLORS[S.targetColor], TRACKING ? 3 : S.quality >= 3 ? 16 : 8, 5);
                    if (S.mode == 5) alive[i] = 0, nextT = now + 0.4f + frand() * 0.8f;
                    else if (!TRACKING) spawn(i, now);
                }
                if (S.mode == SPRAY && wep == 0) hitAny = spray_shot(eye, ray, now);
                if (!hitAny) streak = 0;
                int bi = -1;
                float by = 0, bp = 0, bd = 1e9f;
                for (int i = 0; !hitAny && !ONMAP && !HOLDFIRE && i < M->n; i++) { // miss analysis: error to the nearest target
                    if (!alive[i]) continue;
                    Vector3 d = Vector3Subtract(tp[i], eye);
                    float ty = atan2f(d.x, -d.z) * RAD2DEG, tpi = atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)) * RAD2DEG;
                    float ey = remainderf(yaw - ty, 360), ep = pitch - tpi;
                    if (fabsf(ey) + fabsf(ep) < bd) bd = fabsf(ey) + fabsf(ep), bi = i, by = ey, bp = ep;
                }
                if (bi >= 0) {
                    Vector3 d = Vector3Subtract(tp[bi], eye);
                    float my = remainderf(atan2f(d.x, -d.z) * RAD2DEG - aimYaw, 360), mp = atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)) * RAD2DEG - aimPitch;
                    missN++, missR += by > 0, missLo += bp < 0, overN += by * my + bp * mp > 0; // past the target along the flick = overflick
                }
                if (S.quality >= 2) tracers[tracerIdx++ % 8] = (Tracer){muzzle, end, now};
                if (!hitAny && !ONMAP && S.mode != SPRAY && ray.direction.z < 0 && S.quality >= 2) { // bullet hole + sparks on the wall
                    Vector3 p = Vector3Add(eye, Vector3Scale(ray.direction, (WALL_Z - eye.z) / ray.direction.z));
                    decals[decalIdx++ % 64] = (Decal){p, {0, 0, 1}, now, 0};
                    if (S.quality >= 3) burst(p, (Color){255, 200, 120, 255}, 5, 2.5f);
                }
            }
            if ((now - t0 >= RLEN && !UNTIMED(S.mode)) || mt.done) {
                float len = ROUNDS ? now - t0 : RLEN;
                mt.done = 0;
                newBest = warm < 0 && score > S.best[S.mode]; // warm-up rounds are short: no records
                if (newBest) S.best[S.mode] = score;
                if (warm < 0) memmove(S.recent[S.mode] + 1, S.recent[S.mode], 7 * sizeof(int)), S.recent[S.mode][0] = score;
                S.plays[S.mode]++, S.trained += len;
                save_settings();
                if (newBest) play_hit(0);
                if (S.mode == DAILY) { // today's best; a new day starts from 0
                    if (S.dailyDay != today()) S.dailyDay = today(), S.dailyBest = 0;
                    S.dailyBest = score > S.dailyBest ? score : S.dailyBest, save_settings();
                }
                FILE *hf = fopen(data_path("history.csv"), "a"); // one line per round, for spreadsheets
                if (hf) {
                    time_t tt = time(0);
                    char ds[24];
                    strftime(ds, sizeof ds, "%Y-%m-%d %H:%M", localtime(&tt));
                    if (ftell(hf) == 0) fprintf(hf, "date,mode,score,accuracy,kills,avg_ttk_ms,deaths,headshot_pct,round_s\n");
                    fprintf(hf, "%s,%s,%d,%.1f,%d,%.0f,%d,%.0f,%.0f\n", ds, MODES[S.mode].name, score, shotsFired ? 100.0f * hits / shotsFired : 0, kills, kills ? ttkSum / kills * 1000 : 0, deaths, kills ? 100.0f * heads / kills : 0, len);
                    fclose(hf);
                }
                load_hist();
                if (warm >= 0) warmLv[warm] = level(S.mode, (float)score, RLEN), warm++;
                if (warm >= 0 && warm < NWARM) warm_go(warm);
                else resultT = now, EnableCursor(), go(RESULTS);
            }
        }
        if (state != PAUSE) {
            kick = fmaxf(0, kick - dt * 9);
            for (int it = 0; it < 4; it++) { // springs, substepped: stiff enough to snap, damped just under critical so they settle with a small overshoot
                float h = dt / 4;
                punchV = Vector2Add(punchV, Vector2Scale(Vector2Add(Vector2Scale(punch, -260), Vector2Scale(punchV, -26)), h)), punch = Vector2Add(punch, Vector2Scale(punchV, h));
                vmKV += (-420 * vmK - 32 * vmKV) * h, vmK += vmKV * h;
            }
            for (int i = 0; i < 24; i++) {
                Shell *c = &shells[i];
                if (now - c->t > 1.5f) continue;
                if (c->smoke) { c->p = Vector3Add(c->p, Vector3Scale(c->v, dt)), c->v = Vector3Scale(c->v, expf(-dt * 3)), c->v.y += 0.6f * dt; continue; }
                c->v.y -= 12 * dt, c->p = Vector3Add(c->p, Vector3Scale(c->v, dt));
                if (c->p.y < 0.02f && c->v.y < 0) { // bounce on the floor, tink on the first two hits
                    c->p.y = 0.02f, c->v = (Vector3){c->v.x * 0.45f, -c->v.y * 0.35f, c->v.z * 0.45f}, c->spin *= 0.5f;
                    if (c->tink++ < 2 && S.gunSound != 2) SetSoundPitch(sTink, 0.9f + frand() * 0.25f), play_at(sTink, c->p);
                }
            }
            for (int i = 0; i < 192; i++)
                if (parts[i].life > 0) {
                    if (parts[i].dust > 0) parts[i].v = Vector3Scale(parts[i].v, expf(-dt * 3)); // air stops dust, sparks fall and bounce
                    else if (parts[i].v.y -= 12 * dt, parts[i].p.y < 0.02f && parts[i].v.y < 0) parts[i].v.y *= -0.4f;
                    parts[i].p = Vector3Add(parts[i].p, Vector3Scale(parts[i].v, dt));
                    parts[i].life -= dt;
                }
        }
        dispScore = Lerp(dispScore, (float)score, Clamp(dt * 12, 0, 1));

        if (state == INVENTORY && invCat < 0) for (int i = 0; i < 7; i++) render_preview(&thumbRT[i], LOADOUT[i], *inv_var(LOADOUT[i]), camLoc, now, (int)fminf(invTh.x * 1.5f, 1024), (int)fminf(invTh.y * 1.5f, 1024), 1.35f); // 1.5x: smoother edges once scaled down
        else if (state == INVENTORY) render_preview(&prevRT, invCat, invHover >= 0 ? invHover : *inv_var(invCat), camLoc, now, (int)fminf(invPv.x * 2, 2048), (int)fminf(invPv.y * 2, 2048), 1);
        for (int i = 0; state == MENU && menu_tab(S.mode) == 1 && i < NM; i++) if (menu_tab(i) == 1) render_mode_art(i, camLoc, (int)(modeCard.x * 1.5f), (int)(modeCard.y * 1.5f));
        static int iconKey;
        int ik = 1 + S.rifleModel + 8 * S.pistolModel + 32 * S.knife + 256 * S.sniperModel + 1024 * S.style;
        if (ik != iconKey && (state == PLAY || state == COUNTDOWN)) { // the loadout changed: redraw the HUD's weapon silhouettes
            Vector2 wh = {-1, 0}, no = {0, 0};
            SetShaderValue(sh, olLoc, &wh, SHADER_UNIFORM_VEC2);
            iconKey = ik, iconPass = 1;
            for (int j = 0; j < (VAL ? 10 : 5); j++) { int k = (int[]){0, 1, 2, 3, 4, 8, 16, 24, 9, 11}[j], w = k & 7; render_preview(&iconT[k], w == 4 ? 7 : w, item_of(k), camLoc, now, 1024, 256, w == 1 || w == 2 ? 1.15f : 1.65f), GenTextureMipmaps(&iconT[k].texture), SetTextureFilter(iconT[k].texture, TEXTURE_FILTER_TRILINEAR); }
            iconPass = 0, SetShaderValue(sh, olLoc, &no, SHADER_UNIFORM_VEC2);
        }
        static int shopKey, faceKey;
        if (S.mode == TAC && VAL && state != MENU && faceKey != 1 + S.quality) faces_render(camLoc), faceKey = 1 + S.quality;
        if (state == PLAY && buyOpen && (!VAL || shopKey != ik + 65536 * S.gunSkin)) { // buy menu cards: the AK and the AWP turning. Valorant: all of them from the side, drawn once
            float zero = 0;
            SetShaderValue(sh, shOnLoc, &zero, SHADER_UNIFORM_FLOAT);
            if (!VAL) for (int k = 0; k < 2; k++) render_preview(&buyRT[k], 6, k, camLoc, now, 768, 360, 1.3f);
            else for (int k = iconPass = 1, g; k < 10; k++, iconPass = k < 10) g = SHOP[k - 1].gun, render_preview(&buyRT[k - 1], (g & 7) == 4 ? 7 : g & 7, item_of(g), camLoc, now, 640, 320, (g & 7) == 1 ? 1.45f : (g & 7) == 3 ? 1.3f : 1.45f);
            shopKey = VAL ? ik + 65536 * S.gunSkin : 0;
        }
        // ---------- 3D ----------
        int inMenu = state == MENU || (state == SETTINGS && settingsReturn == MENU);
        int showGun = state == PLAY || state == COUNTDOWN || state == PAUSE || (state == SETTINGS && settingsReturn == PAUSE);
        Camera3D cam = {eye, Vector3Add(eye, forward_dir(yaw + rc.x * RVIEW + punch.x + vpun.x, pitch + rc.y * RVIEW + punch.y + vpun.y)), {0, 1, 0}, 0, CAMERA_PERSPECTIVE}; // the view follows the spray, plus the shot jolt
        if (inMenu) cam.target = Vector3Add(eye, forward_dir(menuYaw + sinf(now * 0.12f) * (FNITE ? 2 : 6) - 16, FNITE ? DEMO_PITCH : sinf(now * 0.2f) * 3 + 2));
        float dead = deadUntil && ONMAP && !inMenu && !SPEC ? 1 - powf(1 - Clamp((now - deathT) / 0.7f, 0, 1), 2) : 0;
        float kc = dead > 0 ? now - deathT - 1.6f : -1; // killcam: 1.6 s after the death, replay your last 3 s from the killer's head
        int kcam = kc >= 0 && kc < KILLCAM && recN, kr = 0;
        if (kcam) {
            float tt = deathT - KILLCAM + kc, bd = 1e9f;
            for (int i = 0; i < 128 && i < recN; i++) if (fabsf(recT[i] - tt) < bd) bd = fabsf(recT[i] - tt), kr = i;
        }
        if (dead > 0) { // death cam: drop to the floor, roll over and turn to face the killer
            cam.position.y = Lerp(eye.y, pos.y + 0.35f, dead);
            Vector3 dir = Vector3Normalize(Vector3Lerp(Vector3Normalize(Vector3Subtract(cam.target, eye)), Vector3Normalize(Vector3Subtract(killerP, cam.position)), dead));
            cam.target = Vector3Add(cam.position, dir), cam.up = Vector3RotateByAxisAngle((Vector3){0, 1, 0}, dir, 0.45f * dead);
        }
        int tpv = TP && !inMenu && !kcam && showGun;
        if (tpv) { // over the right shoulder, looking where you aim
            tp_move(eye, (Vector3){eye.x, eye.y + stepLag, eye.z}, dt); // from where your head really is: the eased eyes can still be inside a ramp just built under you
            Vector3 vd = Vector3Subtract(cam.target, cam.position); // view direction with the recoil jolt
            cam.position = Vector3Subtract(view_ray(eye).position, Vector3Scale(forward_dir(yaw, pitch), camD)), cam.target = Vector3Add(cam.position, vd);
        }
        if (kcam) cam.position = killerP, cam.target = Vector3Add(recB[kr].p, (Vector3){0, EYE * 0.7f * (1 - 0.28f * recB[kr].duck), 0}), cam.up = (Vector3){0, 1, 0};
        if (bcam.t && showGun) { // behind the bullet, then beside the one it hit
            Vector3 d = Vector3Normalize(Vector3Subtract(bcam.b, bcam.a)), r = Vector3Normalize(Vector3CrossProduct(d, (Vector3){0, 1, 0})), q = bcam_at();
            float L = Vector3Distance(bcam.a, bcam.b), s = Vector3Distance(bcam.a, q), e = sstep(BCAM_FLY - 0.15f, BCAM_END, bcam.t);
            s = Lerp(fmaxf(s - 1.1f, 0), L - fminf(2.4f, L * 0.6f), e);
            Vector3 l = Vector3Add(bcam.a, Vector3Scale(d, s)); // on the bullet's line, which is clear; the step to the side stops at a wall
            cam.position = Vector3Add(l, Vector3Add(Vector3Scale(r, Clamp(map_hit((Ray){l, r}) - 0.12f, 0, 0.28f + 0.2f * e)), (Vector3){0, 0.1f + 0.15f * e, 0}));
            cam.target = Vector3Add(q, Vector3Scale(d, 0.4f * (1 - e))), cam.target.y -= 0.7f * e, cam.up = (Vector3){0, 1, 0};
        }
        adsK = Lerp(adsK, ADS && showGun, Clamp(dt * 18, 0, 1));
        zoomFov = bcam.t && showGun ? 62 : (SCOPED || ADS) && showGun ? Lerp(zoomFov ? zoomFov : FOV, scope_fov(), Clamp(dt * 25, 0, 1)) : tpv ? FOV : S.fov; // quick ease into the zoom
        cam.fovy = 2 * atanf(tanf(zoomFov * DEG2RAD / 2) / ((float)W / H)) * RAD2DEG; // fixed horizontal FOV like Valorant
        SetShaderValue(sh, camLoc, &eye, SHADER_UNIFORM_VEC3);
        float qf = (float)S.quality;
        SetShaderValue(sh, fxLoc, &qf, SHADER_UNIFORM_FLOAT), set_rough(0.6f), set_nrm(0);
        float vf = VAL && !REAL;
        SetShaderValue(sh, valLoc, &vf, SHADER_UNIFORM_FLOAT);
        Vector3 fp = Vector3Add(eye, forward_dir(yaw, pitch));
        float fl4[4] = {fp.x, fp.y, fp.z, showGun && wep != 2 ? fmaxf(0, kick - 0.5f) * 5 : 0};
        SetShaderValue(sh, flashLoc, fl4, SHADER_UNIFORM_VEC4);
        const Theme *T = THEME;
        Vector3 lc = {T->line.r / 255.0f, T->line.g / 255.0f, T->line.b / 255.0f}, fc = {T->clear.r / 255.0f, T->clear.g / 255.0f, T->clear.b / 255.0f};
        float gr = T->line.a / 255.0f;
        SetShaderValue(sh, lineLoc, &lc, SHADER_UNIFORM_VEC3), SetShaderValue(sh, fogLoc, &fc, SHADER_UNIFORM_VEC3), SetShaderValue(sh, gridLoc, &gr, SHADER_UNIFORM_FLOAT);
        float siteF = FNITE ? 2 : ONMAP; // 2: thinner haze, builds stay vivid from afar
        SetShaderValue(sh, siteLoc, &siteF, SHADER_UNIFORM_FLOAT);
        camF = Vector3Normalize(Vector3Subtract(cam.target, cam.position)), camR = Vector3Normalize(Vector3CrossProduct(camF, cam.up)), camU = Vector3CrossProduct(camR, camF);
        if (S.quality >= 3) { // what the shader needs for occlusion (map boxes) and floor reflections (targets, neon)
            Vector3 ac[24], as[24], nc = {T->neon.r / 255.0f, T->neon.g / 255.0f, T->neon.b / 255.0f}, tc = {TG_COLORS[S.targetColor].r / 255.0f, TG_COLORS[S.targetColor].g / 255.0f, TG_COLORS[S.targetColor].b / 255.0f};
            Vector4 tr[6] = {0};
            int n = ONMAP && !(CUSTOM && !inMenu) ? (int)fminf(NMAP, 24) : 0;
            if (n && MD->v) { // too many boxes for the shader: the nearest ones
                float bd[24];
                n = 0;
                for (int i = 0; i < NMAP; i++) {
                    const Blk *b = &MAP[i];
                    if (b->yaw || b->k == MB_ROOF || (b->k == MB_FLOOR && b->s.y <= 0.75f)) continue;
                    float d = Vector3Length((Vector3){fmaxf(fabsf(eye.x - b->c.x) - b->s.x / 2, 0), fmaxf(fabsf(pos.y - b->c.y) - b->s.y / 2, 0), fmaxf(fabsf(eye.z - b->c.z) - b->s.z / 2, 0)});
                    int k = n < 24 ? n++ : 23;
                    if (k == 23 && n == 24 && i > 23 && d >= bd[23]) continue;
                    for (; k > 0 && bd[k - 1] > d; k--) bd[k] = bd[k - 1], ac[k] = ac[k - 1], as[k] = as[k - 1];
                    bd[k] = d, ac[k] = b->c, as[k] = Vector3Scale(b->s, 0.5f);
                }
            } else
            for (int i = 0; i < n; i++) ac[i] = MAP[i].c, as[i] = Vector3Scale(MAP[i].s, 0.5f);
            for (int i = 0; i < MODES[S.mode].n; i++) if (alive[i]) tr[i] = (Vector4){tp[i].x, tp[i].y, tp[i].z, trad()};
            SetShaderValue(sh, nbLoc, &n, SHADER_UNIFORM_INT), SetShaderValue(sh, tgcLoc, &tc, SHADER_UNIFORM_VEC3), SetShaderValue(sh, neonLoc, &nc, SHADER_UNIFORM_VEC3), SetShaderValueV(sh, tg3Loc, tr, SHADER_UNIFORM_VEC4, 6);
            if (n) SetShaderValueV(sh, bcLoc, ac, SHADER_UNIFORM_VEC3, n), SetShaderValueV(sh, bsLoc, as, SHADER_UNIFORM_VEC3, n);
        }
        SetShaderValue(sh, timeLoc, &now, SHADER_UNIFORM_FLOAT);
        real_frame(REAL && ONMAP && state != INVENTORY);
        float headF = S.headLine && ONMAP && !inMenu;
        SetShaderValue(sh, headLoc, &headF, SHADER_UNIFORM_FLOAT);

        mapLive = CUSTOM && !inMenu;
        sm_size(&smRT, REAL ? 4096 : 2048);
        float shOn = smRT.id && ONMAP && !CUSTOM && S.quality >= 2 && state != INVENTORY; // inventory previews sit at the map origin: keep them unshadowed
        rlActiveTextureSlot(10), rlEnableTexture(0), rlActiveTextureSlot(0); // the map must not be bound while it is drawn into
        if (shOn) { // sun's view of the map: walls, crates, props, bots (as capsules) into the depth map
            Vector3 L = sun_dir(), c0 = {0, 0, -2};
            if (FNITE || MD->v) c0 = (Vector3){floorf(eye.x / 8) * 8 + 4, floorf((eye.y - EYE * 0.5f) / 8) * 8, floorf(eye.z / 8) * 8 + 4}; // endless ground, big maps: the shadow map goes with you, in steps so edges don't swim
            Camera3D lc = {Vector3Add(c0, Vector3Scale(L, 60)), c0, {0, 1, 0}, MD->v && !FNITE ? 72 : 52, CAMERA_ORTHOGRAPHIC};
            float zero = 0;
            SetShaderValue(sh, shOnLoc, &zero, SHADER_UNIFORM_FLOAT);
            BeginTextureMode(smRT);
            rlClearScreenBuffers();
            BeginMode3D(lc);
            Matrix lvp = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
            shadowPass = 1, draw_map(T), shadowPass = 0;
            for (int i = 0; !inMenu && i < NBOT; i++)
                if (bots[i].hp > 0 && FOE && i == 0) { Body ob = {bots[0].p, oppVel, bot_head(&bots[0], now), oppYaw, oppPitch, oppDuck, oppPh, oppWep, bots[0].p.y > 0.05f, -1, WHITE, WHITE}; draw_body(&ob, now, 0); } // 1v1 opponent: real shape
                else if (bots[i].hp > 0 && (S.mode == MATCH || S.mode == TAC)) { Body ob = S.mode == TAC ? tac_body(i, now) : match_body(i, now, eye); draw_body(&ob, now, 0); }
                else if (bots[i].hp > 0) { Vector3 h = bot_head(&bots[i], now); caps((Vector3){h.x, h.y - EYE + 0.35f, h.z}, (Vector3){h.x, h.y - 0.25f, h.z}, 0.32f, WHITE); }
            if (kcam) draw_body(&recB[kr], recT[kr], 0);
            if (!inMenu && !deadUntil && showGun) { Body me = self_body(eye); draw_body(&me, now, 0); } // your own shadow
            if (inMenu && FNITE) { Body b = demo_body(); draw_body(&b, now, 0); }
            EndMode3D();
            EndTextureMode();
            SetShaderValueMatrix(sh, lvpLoc, lvp);
            rlEnableShader(sh.id);
            int slot = 10;
            rlActiveTextureSlot(10), rlEnableTexture(smRT.depth.id), rlSetUniform(smLoc, &slot, SHADER_UNIFORM_INT, 1), rlActiveTextureSlot(0);
        }
        SetShaderValue(sh, shOnLoc, &shOn, SHADER_UNIFORM_FLOAT);
        int post = S.quality >= 2 && post_size(W, H);
        BeginDrawing();
        if (post) { float one = 1; SetShaderValue(sh, hdrLoc, &one, SHADER_UNIFORM_FLOAT), BeginTextureMode(msRT); }
        else if (stretch) BeginTextureMode(rt);
        ClearBackground(T->clear), fitI = S.mode == TAC ? 4 : 0; // 4: you, as on your portrait
        BeginMode3D(cam);
        draw_room();
        if (inMenu && FNITE) { Body b = demo_body(); draw_body(&b, now, 2); }
        if (kcam) draw_body(&recB[kr], recT[kr], 2); // you, as the killer saw you
        if (ONMAP && !inMenu && !deadUntil && showGun && !kcam) { Body me = self_body(eye); draw_body(&me, now, bcam.t || (thirdP && camD > 1.6f) ? 2 : 1); } // camera pushed into your back by a wall: only the legs, not the inside of your head
        if (FNITE && !inMenu && !deadUntil && showGun) { // piece in hand as a see-through ghost; an edit shows its tiles (red = removed)
            if (editI >= 0) {
                Ray vr = view_ray(eye);
                int e, d;
                draw_grid(&pcs[editI], editMask, pc_edit_tile(vr.position, vr.direction), !edit_shape(&e, &d) && (pcs[editI].type != P_RAMP || editPaint < 0), editPath, editPathN);
            } else if (buildP >= 0) {
                Piece g = pc_ghost();
                int own = g.cx == (int)floorf(pos.x / BW) && g.cz == (int)floorf(pos.z / BW);
                if (pc_find(&g) < 0 && (!own || pc_valid(&g))) draw_piece(&g, pc_valid(&g) ? (Color){70, 165, 255, 95} : (Color){255, 70, 70, 80}, 1, 1); // blueprint; red: nothing holds it up. A taken slot, or a red one round you, shows nothing
            }
        }
        for (int i = 0; i < 64; i++) { // holes stay 20 s on the maps, 3 s on the target wall
            Decal *d = &decals[i];
            float a = Clamp((ONMAP ? 20 : 3) - (now - d->t), 0, 1), ax = fabsf(d->n.x), ay = fabsf(d->n.y), az = fabsf(d->n.z);
            Vector3 sz = {ax > ay && ax > az ? 0.01f : 0.07f, ay >= ax && ay > az ? 0.01f : 0.07f, az >= ax && az >= ay ? 0.01f : 0.07f}; // flat on the dominant axis
            if (d->t > 0 && a > 0 && !inMenu && d->blood) box(Vector3Add(d->p, Vector3Scale(d->n, 0.006f)), Vector3Scale(sz, 4), Fade((Color){110, 10, 14, 255}, 0.85f * a)); // blood splat
            else if (d->t > 0 && a > 0 && !inMenu) box(Vector3Add(d->p, Vector3Scale(d->n, 0.008f)), sz, Fade((Color){4, 5, 8, 255}, a)), box(Vector3Add(d->p, Vector3Scale(d->n, 0.004f)), Vector3Scale(sz, 1.6f), Fade((Color){40, 34, 28, 255}, 0.35f * a)); // hole + scorch ring
        }
        set_em(0.35f);
        if (S.mode == SPRAY && !inMenu) { // the spot, the way your crosshair has to go for it, your bullets
            Vector3 c = {0, EYE, WALL_Z + 0.01f};
            float m = (WALL_Z - eye.z) * -DEG2RAD, v; // degrees to metres on the wall; the part of the kick the view does not show
            int np;
            const Vector2 *sp = spray_path(&np);
            ring3d(c, 0, SPOT * m, Fade(TG_COLORS[S.targetColor], 0.55f)), ring3d(c, 2 * SPOT * m, 2 * SPOT * m + 0.012f, Fade(WHITE, 0.5f));
            for (int k = 0; k < np; k++) { // the bullets if you do nothing, and the mirrored way. CS2: the whole magazine is always the same, Valorant: only the first shots
                Vector2 q = sp[k];
                v = 1 - rview(q.y);
                ring3d((Vector3){q.x * m, c.y + q.y * m, c.z}, 0.022f, 0.03f, Fade(WHITE, 0.45f)), ring3d((Vector3){-q.x * v * m, c.y - q.y * v * m, c.z}, 0, 0.018f, Fade(C_GOLD, 0.6f));
            }
            for (int k = 0; k < spr.n; k++) { Vector3 p = spr.p[k]; p.z = c.z + 0.01f + 0.0005f * k, ring3d(p, 0, 0.034f, ColorLerp((Color){60, 220, 120, 255}, C_RED, Clamp(spr.err[k] / SPOT - 0.6f, 0, 1))); }
            v = 1 - RVIEW;
            if (!S.recoilXh) ring3d((Vector3){-rc.x * v * m, c.y - rc.y * v * m, c.z + 0.03f}, 0.05f, 0.075f, C_GOLD); // the crosshair belongs here for the next bullet
        }
        for (int i = 0; i < MODES[S.mode].n; i++) {
            if (!alive[i]) continue;
            float k = Clamp((now - spawnT[i]) / 0.09f, 0, 1), sc = inMenu ? 0.85f + 0.15f * sinf(now * 2 + i) : 0.4f + 0.6f * (1 - (1 - k) * (1 - k));
            if (S.quality) { // soft contact shadow on the board, offset away from the light
                set_em(0);
                for (int j = 0; j < 3; j++) cylz(tp[i].x + 0.07f, tp[i].y - 0.1f, WALL_Z + 0.001f * j, 0.002f, trad() * sc * (1.25f - 0.15f * j), Fade(BLACK, 0.12f));
                set_em(0.35f);
            }
            Color tc = TG_COLORS[S.targetColor];
            if (TRACKING) tc = ColorLerp(tc, WHITE, Clamp(1 - (now - hitT) / 0.12f, 0, 1)); // tracking: flash while hit
            if (S.mode == SWITCHM && thp[i] < 5) tc = ColorLerp(C_RED, C_GOLD, (thp[i] - 1) / 3.0f); // yellow, then redder with every hit
            if (S.mode == 10 && !inMenu) tc = ColorLerp(tc, C_RED, Clamp((now - spawnT[i]) / timed_life(), 0, 1)); // timed grid: red as it expires
            if (S.mode == 8) set_em(0), caps((Vector3){tp[i].x, tp[i].y - 1.05f, tp[i].z}, (Vector3){tp[i].x, tp[i].y - 0.5f, tp[i].z}, 0.22f, (Color){70, 74, 86, 255}), set_em(0.35f); // body: a miss
            ball(tp[i], trad() * sc, tc);
            float rr = trad() * sc, ks = (now - spawnT[i]) / 0.3f;
            if (S.quality >= 2) ring3d(tp[i], rr * 0.98f, rr * (1.3f + 0.05f * sinf(now * 4 + i)), Fade(tc, 0.16f)); // halo
            if (S.quality >= 2 && ks >= 0 && ks < 1 && !inMenu) ring3d(tp[i], rr * (1 + ks), rr * (1 + ks) + 0.025f, Fade(tc, 0.6f * (1 - ks))); // spawn ripple
        }
        for (int i = 0; i < 8; i++) {
            float k = (now - pops[i].t) / 0.18f;
            if (ONMAP) break; // bots: sparks only, a bubble would hide the next one
            if (pops[i].t > 0 && k < 1 && !inMenu && S.quality) ball(pops[i].p, pops[i].r * (1 + 0.7f * k), Fade(TG_COLORS[S.targetColor], 0.5f * (1 - k)));
            float kw = (now - pops[i].t) / 0.32f, rw = pops[i].r * (1 + 1.8f * kw);
            if (pops[i].t > 0 && kw < 1 && !inMenu && S.quality >= 2) ring3d(pops[i].p, rw, rw + 0.05f * (1 - kw), Fade(WHITE, 0.75f * (1 - kw))); // shockwave
        }
        for (int i = 0; ONMAP && !inMenu && i < NBOT; i++) { // bots, drawn in their own frame: +z faces you
            Bot *b = &bots[i];
            float dk = b->hp > 0 ? 0 : Clamp((now - b->deadT) / 0.45f, 0, 1), sink = b->hp > 0 ? 0 : fmaxf(0, now - b->deadT - (botAN ? 1.8f : 0.9f)); // mannequin plays its fall first
            if (b->hp <= 0 && (!b->deadT || sink > 0.6f)) continue;
            Vector3 h = bot_head(b, now);
            if (!in_view((Vector3){h.x, h.y - 0.8f, h.z}, 2, cam.position, camF, tanf(cam.fovy * DEG2RAD / 2) * W / H, tanf(cam.fovy * DEG2RAD / 2), camR, camU)) continue; // each one is 40 draw calls
            if ((SPEC && tac.spec == i) || (kcam && Vector2Distance((Vector2){h.x, h.z}, (Vector2){killerP.x, killerP.z}) < 1.2f)) continue; // killcam looks out of the killer's head
            float aim = FOE ? b->hp > 0 : b->hp > 0 && b->seen ? Clamp((now - b->seen) / bot_react(b, h, eye), 0, 1) : 0;
            float ph = now * 1.7f + b->phase, mv = b->hp > 0 && (FOE ? oppSpd > 0.8f : b->walk ? b->moving : fabsf(1.6f * sinf(ph)) < 1) ? 1 : 0; // moving between the strafe pauses
            float step = sinf(now * 12 + b->phase) * mv, br = sinf(now * 2.2f + b->phase) * 0.015f, fl = b->hitT ? 1 - Clamp((now - b->hitT) / 0.25f, 0, 1) : 0;
            Color body = ColorLerp((Color){58, 62, 74, 255}, (Color){150, 40, 50, 255}, aim), dark = {40, 42, 50, 255}, tc = TG_COLORS[S.targetColor];
            fitI = i + 5 * !(S.mode == TAC && !TEAM(i));
            rlPushMatrix();
            rlTranslatef(h.x, b->p.y - sink * 3.5f, h.z);                // sinks into the floor once down
            rlRotatef(FOE ? 180 - oppYaw : S.mode == TAC ? 180 - pl[i].yaw : atan2f(eye.x - h.x, eye.z - h.z) * RAD2DEG, 0, 1, 0); // opponent faces where they look
            if (ROUNDS && b->hp > 0 && botAN && botM.meshCount) { // the bot team: players like you, with what they could buy
                rlPopMatrix();
                int own = S.mode == TAC && !TEAM(i);
                Body ob = S.mode == TAC ? tac_body(i, now) : match_body(i, now, eye);
                ob.suit = ColorLerp(own ? (Color){44, 92, 132, 255} : (Color){150, 46, 52, 255}, WHITE, fl * 0.6f), ob.joint = own ? (Color){90, 220, 200, 255} : ColorLerp(tc, RED, S.mode == TAC && pl[i].tgt != ME ? 0 : aim);
                if (S.mode == TAC && tac.carry == i) rlPushMatrix(), rlTranslatef(b->p.x, b->p.y + 1.22f * EYE / 1.6f, b->p.z), rlRotatef(-pl[i].yaw, 0, 1, 0), box((Vector3){0, 0, 0.26f}, (Vector3){0.3f, 0.4f, 0.14f}, (Color){72, 68, 52, 255}), set_em(1), ball((Vector3){0.08f, 0.1f, 0.34f}, 0.03f, C_GOLD), set_em(0), rlPopMatrix(); // the bomb on its back
                if (EDGE && !own) outline(1, W, H), draw_body(&ob, now, 2), outline(0, W, H);
                draw_body(&ob, now, 2);
                continue;
            }
            if (FOE && i == 0 && b->hp > 0 && botAN && botM.meshCount) { // 1v1 opponent: same body as yours, their crouch, jump, legs and weapon
                rlPopMatrix();
                Body ob = {b->p, oppVel, h, oppYaw, oppPitch, oppDuck, oppPh, oppWep, b->p.y > 0.05f, -1, ColorLerp((Color){150, 46, 52, 255}, WHITE, fl * 0.6f), tc};
                if (EDGE) outline(1, W, H), draw_body(&ob, now, 2), outline(0, W, H);
                draw_body(&ob, now, 2);
                continue;
            }
            if (botAN && botM.meshCount) { // animated mannequin: idles, walks the way it strafes, aims, shoots, flinches, falls
                int shoot = now - b->shotT < 0.25f;
                ModelAnimation *an = b->hp <= 0 ? bot_anim("Death") : fl > 0 ? bot_anim("Hit_Chest") : shoot ? bot_anim("Shoot") : aim > 0 && !(FOE && mv) ? bot_anim("Aim") : mv ? bot_anim("Walk") : bot_anim("Idle");
                float at = b->hp <= 0 ? now - b->deadT : fl > 0 ? now - b->hitT : shoot ? now - b->shotT : now + b->phase;
                int fr = (int)(fmaxf(at, 0) * 60), loop = b->hp > 0 && fl <= 0 && !shoot; // raylib samples glTF clips at 60 fps
                fr = loop ? fr % an->frameCount : fr < an->frameCount ? fr : an->frameCount - 1;
                if (b->walk && mv && aim <= 0 && b->iwp < b->nwp) rlRotatef((b->face - atan2f(eye.x - h.x, eye.z - h.z)) * RAD2DEG, 0, 1, 0); // roamers face the way they walk
                else if (mv && aim <= 0 && b->hp > 0) rlRotatef(bot_strafe(b, now + 0.05f) > bot_strafe(b, now) ? -90 : 90, 0, 1, 0); // strafe offset grows toward local -x
                float sc = EYE / 1.7f; // mannequin eyes at 1.7 m
                for (int j = 0; j < botM.boneCount; j++) botPose[j] = an->framePoses[fr][j];
                int rifle = b->hp > 0 && bArm[0][2] >= 0 && bArm[1][2] >= 0;
                Matrix rm = MatrixIdentity();
                if (rifle) { // AKM in the right shoulder: aims at you, low ready otherwise; arms follow by IK
                    Vector3 shR = botPose[bArm[0][0]].translation, shL = botPose[bArm[1][0]].translation, out = Vector3Normalize(Vector3Subtract(shR, shL));
                    Vector3 pk = Vector3Add(Vector3Lerp(shR, shL, 0.2f), (Vector3){0, -0.05f, 0.06f});
                    Vector3 tg = FOE ? (Vector3){0, (h.y - b->p.y + 10 * tanf(oppPitch * DEG2RAD)) / sc, 10 / sc} : (Vector3){0, (eye.y - (b->p.y - sink * 3.5f)) / sc, Vector2Distance((Vector2){eye.x, eye.z}, (Vector2){h.x, h.z}) / sc};
                    Vector3 fa = Vector3Normalize(Vector3Subtract(tg, pk)), fl = Vector3Normalize((Vector3){0, -0.75f, 1});
                    Vector3 f = Vector3Normalize(Vector3Lerp(fl, fa, Clamp(aim * 3, 0, 1)));
                    Vector3 z = Vector3Negate(f), y = Vector3Normalize(Vector3Subtract((Vector3){0, 1, 0}, Vector3Scale(f, f.y))), x = Vector3CrossProduct(y, z);
                    Vector3 o = Vector3Subtract(pk, Vector3Add(Vector3Scale(y, -0.03f), Vector3Scale(z, 0.5f))); // butt (0, -0.03, 0.5) on the shoulder
                    rm = (Matrix){x.x, y.x, z.x, o.x, x.y, y.y, z.y, o.y, x.z, y.z, z.z, o.z, 0, 0, 0, 1};
                    bot_ik(0, Vector3Transform(RIK_R, rm), Vector3Add(Vector3Add(pk, Vector3Scale(out, 0.6f)), (Vector3){0, -1, 0}));
                    bot_ik(1, Vector3Transform(RIK_L, rm), Vector3Add(Vector3Subtract(pk, Vector3Scale(out, 0.4f)), (Vector3){0, -1, 0}));
                }
                bot_bones();
                rlScalef(sc, sc, sc);
                for (int edge = EDGE && b->hp > 0; edge >= 0; edge--) {
                if (edge) outline(1, W, H);
                if (SOLDIER) draw_soldier(body, fl * 0.35f, 0);
                else set_bones(1);
                for (int m = 0; !SOLDIER && m < botM.meshCount; m++) { // material 2 = gloves: glow in the target color, red as it aims at you
                    Material mt = botM.materials[botM.meshMaterial[m]];
                    int jn = botM.meshMaterial[m] == 2;
                    mt.maps[MATERIAL_MAP_ALBEDO].color = jn ? (b->hp <= 0 ? dark : aim > 0 ? ColorLerp(tc, RED, aim) : tc) : ColorLerp(botM.meshMaterial[m] == 1 ? body : mt.maps[MATERIAL_MAP_ALBEDO].color, WHITE, fl * 0.35f);
                    set_em(jn && b->hp > 0 ? 0.8f : 0);
                    DrawMesh(botM.meshes[m], mt, botM.transform);
                }
                set_bones(0);
                if (!SOLDIER) draw_gear(ColorLerp((Color){62, 66, 58, 255}, (Color){96, 44, 44, 255}, aim), fl * 0.35f);
                if (rifle) rlPushMatrix(), rlMultMatrixf(MatrixToFloat(rm)), draw_wp(RIFLE, GUN_PARTS(RIFLE), 0), rlPopMatrix(); // dead bots drop it
                if (edge) outline(0, W, H);
                }
                rlPopMatrix();
                continue;
            }
            rlRotatef(-85 * dk * dk, 1, 0, 0);                            // death: topples backwards
            set_em(0);
            for (int sd = -1; sd <= 1; sd += 2) // legs side-step in turn while strafing
                caps((Vector3){sd * 0.17f, 1.0f, 0}, (Vector3){sd * (0.17f + step * 0.1f), 0.15f + fmaxf(0, sd * step) * 0.12f, 0}, 0.17f, dark);
            rlPushMatrix();
            rlTranslatef(0, br, -0.08f * fl);                              // breathing; torso flinches on a hit (head stays on its hitbox)
            caps((Vector3){0, 1.15f, 0}, (Vector3){0, 1.85f, 0}, 0.34f, body);
            caps((Vector3){-0.42f, 2.0f, 0}, (Vector3){0.42f, 2.0f, 0}, 0.16f, body);
            rlTranslatef(0, 1.95f, 0);
            rlRotatef(35 * (1 - aim) + 20 * dk, 1, 0, 0);                  // low ready, gun comes up as it aims at you
            Color metal = {96, 100, 112, 255};
            caps((Vector3){0.42f, 0.05f, 0}, (Vector3){0.26f, -0.2f, 0.24f}, 0.09f, body);  // right arm to the grip
            caps((Vector3){-0.42f, 0.05f, 0}, (Vector3){0.2f, -0.12f, 0.56f}, 0.09f, body); // left arm to the handguard
            box((Vector3){0.26f, -0.06f, 0.32f}, (Vector3){0.09f, 0.12f, 0.86f}, metal);     // rifle, stock in the shoulder
            box((Vector3){0.26f, -0.2f, 0.4f}, (Vector3){0.06f, 0.18f, 0.08f}, dark);        // magazine
            caps((Vector3){0.26f, -0.04f, 0.75f}, (Vector3){0.26f, -0.04f, 0.95f}, 0.02f, dark); // barrel
            set_em(1);
            box((Vector3){0.306f, -0.05f, 0.32f}, (Vector3){0.004f, 0.02f, 0.6f}, tc);
            set_em(0);
            rlPopMatrix();
            caps((Vector3){0, 2.1f, 0}, (Vector3){0, 2.3f, 0}, 0.1f, dark); // neck
            ball((Vector3){0, EYE, 0}, 0.27f, (Color){70, 74, 86, 255});   // helmet
            set_em(0.9f);
            ball((Vector3){0, EYE + 0.02f, 0.14f}, 0.17f, b->hp <= 0 ? dark : aim > 0 ? ColorLerp(tc, RED, aim) : tc); // visor = head hitbox cue
            set_em(0);
            rlPopMatrix();
        }
        if (S.mode == LINEUP && !inMenu) { // saved throws of this map: a ring where to stand, one where it lands; the path of the one in your hand, faint through walls
            static const float AR[4] = {0.6f, 0.6f, 3.2f, 2.5f};
            if (luPathOn) lu_path(eye); else luN = 0;
            for (int pass = 0; pass < 2; pass++) {
                rlDrawRenderBatchActive(), pass ? rlEnableDepthTest() : rlDisableDepthTest();
                float a = pass ? 1 : 0.3f;
                for (int i = 1; i < luN; i++) if (i > 3) DrawCylinderEx(luPath[i - 1], luPath[i], 0.012f, 0.012f, 4, Fade(C_GOLD, 0.8f * a));
                if (luN) DrawCircle3D(Vector3Add(luPath[luN - 1], (Vector3){0, 0.04f, 0}), AR[nadeType], (Vector3){1, 0, 0}, 90, Fade(C_GOLD, a)), DrawSphereEx(luPath[luN - 1], 0.09f, 6, 8, Fade(C_GOLD, a));
                for (int i = 0; i < nlu; i++) {
                    if (lus[i].map != S.siteMap) continue;
                    DrawCylinderEx((Vector3){lus[i].x, lus[i].y + 0.02f, lus[i].z}, (Vector3){lus[i].x, lus[i].y + 0.05f, lus[i].z}, 0.35f, 0.35f, 20, Fade(NC[lus[i].type], 0.6f * a));
                    if (i == luSel) DrawCircle3D(Vector3Add(lus[i].hit, (Vector3){0, 0.05f, 0}), 1, (Vector3){1, 0, 0}, 90, Fade(C_ACCENT, a)), DrawSphereEx(lus[i].hit, 0.07f, 6, 8, Fade(C_ACCENT, a));
                }
            }
            rlDrawRenderBatchActive();
        }
        for (int i = 0; i < NNADE && !inMenu; i++) { // grenades in flight, smoke clouds, fire
            if (nades[i].live) ball(Vector3Subtract(nades[i].p, Vector3Scale(nades[i].v, nades[i].age - now + nades[i].t)), 0.07f, NC[nades[i].type]); // between two steps
            Area *a = &areas[i];
            if (!area_on(a, now)) continue;
            float age = now - a->t, life = a->type == 2 ? 15 : 7, g = Clamp(age / 0.8f, 0.2f, 1) * Clamp((life - age) / 1.5f, 0, 1);
            int np = a->type == 2 ? 60 : 30;
            sprites(1, a->type == 3);
            for (int k = 0; k < np; k++) { // fixed puffs per cloud, gently drifting; sizes and heights vary so it reads as one cloud
                float an = k * 2.39996f, fr = fmodf(k * 0.618f, 1), rr = a->r * 0.85f * sqrtf((k + 0.5f) / np), hy = a->type == 2 ? 0.5f + fmodf(k * 0.37f, 1) * 2.4f : 0.15f;
                Vector3 p = {a->p.x + cosf(an + age * 0.05f) * rr, hy + sinf(age * 0.7f + k) * 0.08f, a->p.z + sinf(an + age * 0.05f) * rr};
                if (a->type == 2 && VAL) continue;
                if (a->type == 2) glow(p, (1.15f + 0.9f * fr) * g, ColorBrightness(ColorLerp((Color){200, 200, 200, 255}, T->clear, 0.25f), -0.4f * fmodf(k * 0.77f, 1) - 0.2f * (1 - hy / 2.9f))); // uneven shades, darker near the ground: reads as volume
                else { // tongues of flame: each rises, thins out and starts over
                    float u = fmodf(now * (1.3f + fr) + fr * 5, 1), w = (0.42f - 0.3f * u) * g;
                    Vector3 q = {p.x, 0.15f + u * (0.9f + 0.6f * fr) * g, p.z};
                    sprite(glowT, q, Vector3Scale(camR, w), (Vector3){0, w * 1.9f, 0}, Fade(ColorLerp((Color){255, 210, 100, 255}, (Color){255, 70, 15, 255}, u), 0.9f * (1 - u)));
                    glow((Vector3){p.x, 0.08f, p.z}, 0.5f * g, Fade((Color){255, 110, 30, 255}, 0.25f));
                }
            }
            sprites(0, a->type == 3);
            if (a->type == 2 && VAL) set_em(0.8f), DrawModel(smokeBall, a->p, a->r * g, (Color){88, 104, 146, 255}), set_em(0); // Valorant style: one solid ball (dark when you stand in it, see the HUD)
        }
        if (S.mode == TAC && !inMenu) bars_draw(now, eye);
        for (int i = 0; i < 2 && ONMAP && !FNITE && !CUSTOM && MD->v && MD->v->rope[i][2]; i++) { // ropes
            const short *r = MD->v->rope[i];
            Vector2 q = vm_at(MD->v, r[0], r[1]), l = Vector2Normalize(Vector2Subtract(vm_at(MD->v, r[0], r[1] + r[3]), q));
            float t = r[2] / 100.0f + 0.9f;
            caps((Vector3){q.x, 0.02f, q.y}, (Vector3){q.x, t, q.y}, 0.03f, (Color){52, 56, 66, 255});
            caps((Vector3){q.x, t, q.y}, (Vector3){q.x + l.x * 1.6f, t, q.y + l.y * 1.6f}, 0.045f, (Color){90, 96, 108, 255}), caps((Vector3){q.x + l.x * 1.6f, t, q.y + l.y * 1.6f}, (Vector3){q.x + l.x * 1.6f, r[2] / 100.0f - 0.4f, q.y + l.y * 1.6f}, 0.045f, (Color){90, 96, 108, 255});
            set_em(0.9f);
            for (float y = 0.4f; y < t; y += 0.8f) DrawModelEx(cyl, (Vector3){q.x, y, q.y}, (Vector3){0, 1, 0}, 0, (Vector3){0.042f, 0.09f, 0.042f}, MD->v->trim);
            set_em(0);
        }
        for (int i = 0; i < 2 && ONMAP && !FNITE && !CUSTOM && MD->v && MD->v->gate[0]; i++) { // gates: a lit disc, sparks winding up from it
            Vector2 q = vm_at(MD->v, MD->v->gate[3 * i], MD->v->gate[3 * i + 1]);
            Color gc = MD->v->trim;
            float hot = Clamp(1 - (now - gateT) / 0.5f, 0, 1);
            DrawModelEx(cyl, (Vector3){q.x, 0, q.y}, (Vector3){0, 1, 0}, 0, (Vector3){1.5f, 0.1f, 1.5f}, (Color){44, 50, 60, 255});
            set_em(1), DrawModelEx(cyl, (Vector3){q.x, 0.02f, q.y}, (Vector3){0, 1, 0}, 0, (Vector3){1.3f, 0.1f, 1.3f}, gc), set_em(0);
            sprites(1, 1);
            for (int k = 0; k < 40; k++) {
                float u = fmodf(k * 0.618f + now * 0.35f, 1), an = k * 1.7f + u * 5;
                glow((Vector3){q.x + cosf(an) * 1.15f, u * 3.2f, q.y + sinf(an) * 1.15f}, 0.16f + 0.3f * hot, Fade(gc, (0.8f + hot) * (1 - u) * 0.5f));
            }
            glow((Vector3){q.x, 1.4f, q.y}, 2.2f, Fade(gc, 0.14f + 0.5f * hot));
            sprites(0, 1);
        }
        for (int k = 0; S.mode == TAC && !inMenu && k < 12; k++) if (drops[k].t) { // weapons on the ground
            int mi = wp_of(drops[k].gun, 0);
            rlPushMatrix(), rlTranslatef(drops[k].p.x, drops[k].p.y + 0.05f, drops[k].p.z), rlRotatef(k * 77, 0, 1, 0), rlRotatef(90, 0, 0, 1), draw_wp(mi, GUN_PARTS(mi), 0), rlPopMatrix();
        }
        if (BUYS && (bombT || (S.mode == TAC && tac.carry < 0 && now - boomT > 6)) && !inMenu) { // the bomb, planted: a light that blinks faster near the end
            box(Vector3Add(bombP, (Vector3){0, 0.08f, 0}), (Vector3){0.42f, 0.16f, 0.3f}, (Color){60, 58, 50, 255});
            float bl = BLAST - (now - bombT), rate = bl < 10 ? 6 : 1.5f;
            if (bombT && fmodf(now * rate, 1) < 0.3f) set_em(1), ball(Vector3Add(bombP, (Vector3){0.12f, 0.18f, 0}), 0.035f, RED), set_em(0);
        }
        set_em(0);
        for (int add = 0; add < 2; add++) { // dust and smoke first, then everything that gives light
            sprites(1, add);
            for (int i = 0; i < 192; i++) {
                Particle *q = &parts[i];
                if (q->life <= 0 || (q->dust <= 0) != add) continue;
                if (add) streak3(Vector3Subtract(q->p, Vector3Scale(q->v, 0.022f)), Vector3Add(q->p, Vector3Scale(q->v, 0.006f)), 0.025f, Fade(q->c, Clamp(q->life / 0.3f, 0, 1)));
                else glow(q->p, q->dust * (1.2f - q->life), Fade(q->c, 0.55f * Clamp(q->life / 0.5f, 0, 1)));
            }
            for (int i = 0; !inMenu && S.quality >= 1 && i < 24; i++) // smoke wisp off the muzzle
                if (!add && shells[i].smoke && shells[i].t > 0 && now - shells[i].t < 0.6f) { float a = now - shells[i].t; glow(shells[i].p, 0.05f + 0.35f * a, Fade((Color){200, 200, 196, 255}, 0.16f * (1 - a / 0.6f))); }
            if (add && bcam.t && bcam.t < BCAM_FLY && !inMenu) streak3(bcam.a, bcam_at(), 0.03f, (Color){255, 226, 180, 120}); // the air behind the bullet
            for (int i = 0; add && i < 8 && !inMenu && !bcam.t; i++) { // bullet tracers: a short streak running down the line
                float k = (now - tracers[i].t) / 0.08f;
                if (tracers[i].t <= 0 || k >= 1) continue;
                Vector3 a = Vector3Lerp(tracers[i].a, tracers[i].b, Clamp(k * 1.3f - 0.3f, 0, 1)), b = Vector3Lerp(tracers[i].a, tracers[i].b, Clamp(k * 1.3f + 0.15f, 0, 1));
                streak3(a, b, 0.03f, VAL ? (Color){90, 235, 215, 200} : (Color){255, 190, 100, 200}), streak3(a, b, 0.012f, VAL ? (Color){230, 255, 250, 255} : (Color){255, 240, 200, 255});
            }
            float bk = (now - boomT) / 0.35f;
            if (add && bk >= 0 && bk < 1 && !inMenu) glow(boomP, 1 + 3.5f * sqrtf(bk), Fade((Color){255, 150, 60, 255}, 1 - bk)), glow(boomP, 1.6f * sqrtf(bk) + 0.4f, Fade((Color){255, 235, 190, 255}, (1 - bk) * (1 - bk)));
            for (int i = 0; add && i < 8 && !inMenu; i++) { // light left where a target died
                float k = (now - pops[i].t) / 0.16f;
                if (pops[i].t > 0 && k < 1 && S.quality >= 2 && !ONMAP) glow(pops[i].p, pops[i].r * (2.2f + 1.5f * k), Fade(TG_COLORS[S.targetColor], 0.7f * (1 - k) * (1 - k)));
            }
            sprites(0, add);
        }
        if (bcam.t && bcam.t < BCAM_FLY && !inMenu) { // twice its real size, or you would hardly see it
            Vector3 q = bcam_at(), d = Vector3Normalize(Vector3Subtract(bcam.b, bcam.a));
            for (int i = 0; i < 4; i++) caps(Vector3Subtract(q, Vector3Scale(d, 0.045f - 0.012f * i)), Vector3Add(q, Vector3Scale(d, 0.009f * i)), 0.0075f - 0.0018f * i, (Color){150, 84, 40, 255}); // pointed at the front
        }
        for (int i = 0; !inMenu && S.quality >= 1 && i < 24; i++) {
            Shell *c = &shells[i];
            float a = now - c->t;
            if (c->t <= 0 || a > 1.5f) continue;
            if (c->smoke) continue;
            Vector3 d = Vector3Scale(Vector3RotateByAxisAngle(c->ax.x > 0.9f || c->ax.x < -0.9f ? (Vector3){0, 1, 0} : (Vector3){1, 0, 0}, c->ax, c->spin * a * DEG2RAD), 0.017f);
            if (c->p.y <= 0.021f) d.y = 0; // lying on the floor
            caps(Vector3Subtract(c->p, d), Vector3Add(c->p, d), 0.0045f, (Color){214, 168, 72, 255});
        }
        EndMode3D();
        if (showGun && !bcam.t && S.gun != 2 && !SCOPED && !dead && !(thirdP && ONMAP) && !BUILDING) { // own narrower FOV like CS2 viewmodel_fov, so the 103 world FOV doesn't stretch the gun
            Camera3D vm = cam;
            vm.fovy = 2 * atanf(tanf(VM_FOV * DEG2RAD / 2) / ((float)W / H)) * RAD2DEG;
            BeginMode3D(vm);
            if (VAL) { float no = 0; SetShaderValue(sh, shOnLoc, &no, SHADER_UNIFORM_FLOAT); } // the gun in your hands stays clear in the shade
            draw_gun(eye, now, kick > (VSTILL ? 0.4f : 0.6f)); // four frames at 60, as in recordings of Valorant
            EndMode3D();
        }
        if (post) {
            float zero = 0;
            SetShaderValue(sh, hdrLoc, &zero, SHADER_UNIFORM_FLOAT);
            EndTextureMode(), post_bloom();
            if (stretch) BeginTextureMode(rt);
            post_draw(W, H, BOTS && showGun && !dead ? Clamp(0.55f * (1 - (now - dmgT) / 0.5f), php < 40 ? 0.35f + 0.1f * sinf(now * 5) : 0, 1) : 0);
        }

        // ---------- HUD ----------
        if (showGun && bcam.t) { // letterbox, what it was and how far
            float a = Clamp(bcam.t * 5, 0, 1) * Clamp((BCAM_END - bcam.t) * 5, 0, 1), h = 110 * U * a;
            DrawRectangle(0, 0, W, (int)h, BLACK), DrawRectangle(0, H - (int)h, W, (int)h + 1, BLACK);
            if (bcam.t > BCAM_FLY) ctxt("ROUND WON", W / 2.0f, 34 * U, 44, Fade(C_GOLD, a));
            ctxt(TextFormat("%s     %.0f m     %s", gun_name(GID(wep)), Vector3Distance(bcam.a, bcam.b), bcamHead ? "headshot" : "body shot"), W / 2.0f, H - 74 * U, 28, Fade(C_TEXT, a));
        } else if (showGun) {
            int cx = W / 2, cy = H / 2;
            for (int i = 0; VAL && i < NNADE; i++) { // inside a Valorant smoke: nearly blind
                float in = areas[i].type == 2 && area_on(&areas[i], now) ? Clamp((areas[i].r - Vector3Distance(eye, areas[i].p)) / 0.3f, 0, 1) * Clamp((areas[i].t + 15 - now) / 1.5f, 0, 1) : 0;
                if (in > 0) DrawRectangle(0, 0, W, H, Fade((Color){34, 40, 58, 255}, 0.94f * in));
            }
            if (SCOPED && state == PLAY) { // scope: black outside the lens, fine cross with thick outer posts
                float R = H * 0.47f, t = fmaxf(1, 1.5f * U);
                DrawRing((Vector2){(float)cx, (float)cy}, R, (float)(W + H), 0, 360, 128, BLACK);
                DrawRing((Vector2){(float)cx, (float)cy}, R * 0.92f, R, 0, 360, 128, Fade(BLACK, 0.5f));
                DrawRectangleRec((Rectangle){0, cy - t / 2, (float)W, t}, BLACK), DrawRectangleRec((Rectangle){cx - t / 2, 0, t, (float)H}, BLACK);
                if (VAL) DrawRing((Vector2){(float)cx, (float)cy}, R * 0.985f, R, 0, 360, 128, Fade(C_ACCENT, 0.5f)), DrawCircleV((Vector2){(float)cx, (float)cy}, 3 * U, C_RED); // fine lines and a red dot
                else DrawRectangleRec((Rectangle){cx - R, cy - 2.5f * t, R * 0.55f, 5 * t}, BLACK), DrawRectangleRec((Rectangle){cx + R * 0.45f, cy - 2.5f * t, R * 0.55f, 5 * t}, BLACK), DrawRectangleRec((Rectangle){cx - 2.5f * t, cy + R * 0.45f, 5 * t, R * 0.55f}, BLACK);
            } else if (!dead) { // recoil crosshair: sits where the spray lands (the view already shows a part of it)
                static float open; // the gap grows to the circle the next bullet can land in
                float fo = (W / 2.0f) / tanf(zoomFov * DEG2RAD / 2), ox = S.recoilXh ? tanf(rc.x * (1 - RVIEW) * DEG2RAD) * fo : 0, oy = S.recoilXh ? -tanf(rc.y * (1 - RVIEW) * DEG2RAD) * fo : 0;
                open = Lerp(open, S.chDyn && !FNITE ? tanf(cone() * DEG2RAD) * fo : 0, Clamp(dt * 30, 0, 1));
                crosshair(cx + ox, cy + oy, 1, open);
            }
            float ha = 1 - (now - hitT) / 0.18f;
            if (ha > 0 && state == PLAY && S.hitMarker) // hit marker
                for (int sx = -1; sx <= 1; sx += 2)
                    for (int sy = -1; sy <= 1; sy += 2)
                        DrawLineEx((Vector2){cx + sx * 9 * U, cy + sy * 9 * U}, (Vector2){cx + sx * 17 * U, cy + sy * 17 * U}, 2.5f * U, Fade(now - killFxT < 0.2f ? (Color){255, 70, 85, 255} : WHITE, ha)); // red on a kill
            if (S.shotHint && now - movT < 0.5f && state == PLAY) ctxt(movPct ? TextFormat("MOVING  %d%%", movPct) : "IN THE AIR", cx, cy + 46 * U, 20, Fade(C_RED, 1 - (now - movT) / 0.5f)); // why that one missed
            float pa = 1 - (now - hitT) / 0.6f;
            if (pa > 0 && state == PLAY && S.pointsPopup) txt(S.mode == SITE && nfeed ? TextFormat("+%d  %.1f deg", lastPts, feed[0].err) : TextFormat("+%d", lastPts), cx + 28 * U, cy - 50 * U - (1 - pa) * 30 * U, 30, Fade(C_ACCENT, pa));
            if (ONMAP) {
                float da = 1 - (now - deathT) / 0.6f, ma = Clamp(2.5f - (now - msgT), 0, 1);
                if (da > 0) DrawRectangle(0, 0, W, H, Fade((Color){200, 20, 30, 255}, (post ? 0.18f : 0.4f) * da));
                if (kcam) { // killcam banner
                    DrawRectangle(0, 0, W, (int)(70 * U), Fade(BLACK, 0.6f)), DrawRectangle(0, H - (int)(70 * U), W, (int)(70 * U), Fade(BLACK, 0.6f));
                    ctxt("KILLCAM", W / 2.0f, 118 * U, 34, C_RED);
                    ctxt(S.mode == TAC ? "Click: watch your team" : TextFormat("Respawn in %.1f", fmaxf(0, deadUntil - now)), W / 2.0f, H - 52 * U, 24, C_TEXT);
                } else if (dead > 0) { // washed-out grey, killer marked, respawn timer
                    DrawRectangle(0, 0, W, H, Fade((Color){60, 60, 64, 255}, 0.45f * dead));
                    Vector2 kp = GetWorldToScreenEx(Vector3Add(killerP, (Vector3){0, 0.45f, 0}), cam, W, H);
                    if (kp.x > 0 && kp.x < W && kp.y > 0 && kp.y < H) DrawPoly(kp, 4, 12 * U, 0, Fade(C_RED, dead)), ctxt(S.mode == ARENA ? "ENEMY" : S.mode == TAC ? tac_name(tac.by) : "BOT", kp.x, kp.y - 44 * U, 22, Fade(C_RED, dead));
                    ctxt(S.mode == ARENA ? "KILLED BY ENEMY" : S.mode != TAC ? "KILLED BY BOT" : tac.gun == 7 ? "KILLED BY THE BOMB" : tac.by == ME ? "KILLED BY YOUR OWN GRENADE" : TextFormat("KILLED BY %s", TextToUpper(tac_name(tac.by))), W / 2.0f, H * 0.62f, 40, Fade(WHITE, dead));
                    if (BOTS && S.mode != TAC) ctxt(TextFormat("Respawn in %.1f", fmaxf(0, deadUntil - now)), W / 2.0f, H * 0.62f + 50 * U, 24, Fade(C_TEXT, dead));
                }
                if (ma > 0) ctxt(msg, W / 2.0f, H * 0.3f, 34, Fade(WHITE, ma));
                if (!deadUntil && (ropeOn || rope_near() >= 0)) ctxt(ropeOn ? TextFormat("%s   let go", key_name(S.bind[B_JUMP])) : TextFormat("%s   climb", key_name(S.bind[B_USE])), W / 2.0f, H * 0.62f, 26, C_TEXT);
                if (now - doorNear < 0.1f) ctxt(TextFormat("%s   turn the door", key_name(S.bind[B_USE])), W / 2.0f, H * 0.62f, 26, C_TEXT);
                int left = 0;
                for (int i = 0; i < NBOT; i++) left += bots[i].hp > 0;
                hud_kill(W, H, now);
                if ((S.mode == SITE || S.mode == PEEK || S.mode == SOUND || S.mode == PREFIRE) && !kcam) { // alive count under the top strip
                    const char *bl = TextFormat("%d LEFT", left);
                    float bx = W / 2.0f - (tw(bl, 22) + 22 * U) / 2;
                    DrawPoly((Vector2){bx + 7 * U, (VAL ? 122 : 96) * U}, 4, 7 * U, 0, left ? C_RED : C_MUTED), txt(bl, bx + 22 * U, (VAL ? 110 : 84) * U, 22, C_TEXT);
                }
                else if (S.mode == RANGE) { // one mark per bot: teal hit, red missed
                    float bw = 18 * U, bx = W / 2.0f - 15 * bw, by = (VAL ? 122 : 96) * U;
                    for (int i = 0; i < 30; i++) DrawRectangleRec((Rectangle){bx + i * bw, by, bw - 4 * U, 8 * U}, rangeHit[i] ? C_ACCENT : i < rangeN - rangeUp ? C_RED : Fade(WHITE, i < rangeN ? 0.9f : 0.25f));
                    ctxt(TextFormat("%d / 30", kills), W / 2.0f, by + 14 * U, 22, C_TEXT);
                }
                else if (S.mode == TAC) {
                    tac_hud(W, H, now, cam);
                    if (VAL) hud_ping(W, H, now, cam), hud_said(H, now);
                    if (VAL && deadUntil && !kcam && now - deathT > 1) hud_report(W, H);
                }
                else if (BUYS) { // plant prompt and progress, then the bomb timer and any defuse
                    float df = 0;
                    for (int i = 0; i < NBOT; i++) df = fmaxf(df, bots[i].hp > 0 ? bots[i].defuse / 5 : 0);
                    if (!bombT) ctxt(TextFormat("Go to the site (red square) and hold %s to plant", key_name(S.bind[B_USE])), W / 2.0f, 112 * U, 22, C_TEXT);
                    else ctxt(TextFormat("BOMB  %.1f", fmaxf(0, BLAST - (now - bombT))), W / 2.0f, 108 * U, 30, C_RED);
                    float pr = bombT ? df : plantP;
                    if (pr > 0) rrect((Rectangle){W / 2 - 150 * U, 156 * U, 300 * U * pr, 8 * U}, 4 * U, bombT ? C_ACCENT : C_GOLD), ctxt(bombT ? "BOT DEFUSING" : "PLANTING", W / 2.0f, 170 * U, 20, C_TEXT);
                } else if (S.mode == ARENA) { // arena: link state; host sees what to give the friend
                    const char *um = upnp_msg();
                    if (!netLink) ctxt(netHost ? TextFormat("Waiting for opponent.  LAN: %s:%d", net_lan_ip(), NET_PORT) : TextFormat("Connecting to %s ...", joinIp), W / 2.0f, 112 * U, 22, C_TEXT);
                    if (netHost && *um) ctxt(um, W / 2.0f, 140 * U, 20, C_MUTED);
                    if (deadUntil) ctxt(TextFormat("Respawn in %.1f", deadUntil - now), W / 2.0f, H * 0.36f, 26, C_TEXT);
                }
                hud_vitals(W, H, now), hud_feed(W, now);
            }
            if (S.gun != 2 && !BUILDING && !SPEC) hud_weapons(W, H, now);
            if (S.mode == SPRAY || S.mode == COUNTER) hud_drill(W, H, now);
            if ((S.speedGraph || S.mode == COUNTER) && !dead && !FNITE) hud_speed(W, H);
            if (S.mode == LINEUP) { // keys, and the saved throws you can see
                static const char *NN[4] = {"HE", "FLASH", "SMOKE", "MOLOTOV"};
                int n = 0, at = 0;
                for (int i = 0; i < nlu; i++) if (lus[i].map == S.siteMap) {
                    n++, at = i == luSel ? n : at;
                    Vector3 p = {lus[i].x, lus[i].y + 0.35f, lus[i].z};
                    Vector2 q = GetWorldToScreenEx(p, cam, W, H);
                    if (Vector3DotProduct(Vector3Subtract(p, cam.position), Vector3Subtract(cam.target, cam.position)) > 0 && Vector3Distance(p, cam.position) < 40) ctxt(NN[lus[i].type], q.x, q.y, 18, Fade(i == luSel ? C_ACCENT : WHITE, 0.85f));
                }
                static const int K[5] = {B_NADE, B_BUY, B_USE, B_LAST, B_INSPECT};
                char nx[40]; // own buffer: TextFormat only keeps 4
                snprintf(nx, sizeof nx, n ? "next saved  %d / %d" : "next saved", at, n);
                const char *w[6] = {"throw", "back, try again", "save this throw", nx, luPathOn ? "hide the path" : "show the path", "delete the saved one you stand on"};
                Rectangle b = {24 * U, H - 344 * U, 460 * U, 200 * U};
                panel(b, 0.55f);
                for (int i = 0; i < 6; i++) txt(i < 5 ? key_name(S.bind[K[i]]) : "DEL", b.x + 18 * U, b.y + (12 + 30 * i) * U, 22, C_GOLD), txt(w[i], b.x + 100 * U, b.y + (12 + 30 * i) * U, 22, C_TEXT);
            }
            if (FNITE) hud_build(W, H, now, kcam ? NULL : &eye);
            int frozen = state == PAUSE || state == SETTINGS, running = state == PLAY || (frozen && pausedFrom == PLAY);
            float left = running ? fmaxf(0, RLEN - ((frozen ? pausedAt : now) - t0)) : RLEN;
            float acc = shotsFired ? 100.0f * hits / shotsFired : 0; // same as the results screen
            char ls[16], rs[16]; // own buffers: TextFormat only rotates 4
            snprintf(ls, sizeof ls, "%d", kills);
            if (S.mode == ARENA || S.mode == BOXF || S.mode == LINEUP || ROUNDS) snprintf(rs, sizeof rs, "%d", S.mode == LINEUP ? hits : ROUNDS ? mt.them : deaths);
            float clk = frozen ? pausedAt : now, buy = S.mode == TAC && clk < tac.live, full = !ROUNDS ? RLEN : bombT ? BLAST : buy ? FREEZE : ROUND_T;
            if (ROUNDS) snprintf(ls, sizeof ls, "%d", mt.you), left = running ? fmaxf(0, full - (clk - (bombT ? bombT : S.mode == TAC && !buy ? tac.live : roundT))) : full;
            else snprintf(rs, sizeof rs, "%.1f%%", acc);
            int untimed = UNTIMED(S.mode);
            if (FNITE && S.mode != BOXF) snprintf(ls, sizeof ls, "%d", untimed ? npc : kills), untimed ? snprintf(rs, sizeof rs, "%.0f m", fmaxf(0, pos.y) / GS) : snprintf(rs, sizeof rs, "%.2f s", kills ? ttkSum / kills : 0);
            hud_top(W, S.mode == ARENA || S.mode == BOXF || S.mode == MATCH ? "YOU" : S.mode == TAC ? VAL ? "" : "YOUR TEAM" : S.mode == LINEUP ? "THROWN" : S.mode == EDSH ? "HITS" : S.mode == SPRAY ? "SPRAYS" : S.mode == COURSE ? "WALLS" : S.mode == CLIMB ? "LEVEL" : FNITE ? "PIECES" : "KILLS", ls, S.mode == ARENA ? "1V1" : S.mode == CREATIVE ? "BUILD" : S.mode == LINEUP ? "PRACTICE" : TextFormat("%d:%04.1f", (int)left / 60, fmodf(left, 60)), S.mode == ARENA ? "ENEMY" : S.mode == BOXF ? "BOT" : S.mode == MATCH ? "BOTS" : S.mode == TAC ? "ENEMIES" : S.mode == CREATIVE ? "HEIGHT" : S.mode == LINEUP ? "ON SPOT" : FNITE ? "AVERAGE" : "ACCURACY", rs, untimed ? -1 : left / full, !untimed && left < 10);
            for (int i = 0; S.mode == MATCH && i < mt.nb; i++) DrawPoly((Vector2){W / 2.0f + (VAL ? 356 + 28 * i : 248 + 22 * i) * U, (VAL ? 50 : 34) * U}, 4, 8 * U, 0, VAL && bots[i].hp > 0 ? V_CREAM : bots[i].hp > 0 ? C_RED : Fade(C_MUTED, 0.4f));
            if (S.mode == TAC && VAL) hud_faces(W);
            else for (int i = 0; S.mode == TAC && i < 10; i++) { int t = TEAM(i), k = t ? i - 4 : i == ME ? 4 : i; DrawPoly((Vector2){W / 2.0f + (t ? 1 : -1) * (VAL ? 356 + 28 * k : 248 + 22 * k) * U, (VAL ? 50 : 34) * U}, 4, 8 * U, 0, pl[i].up ? VAL ? V_CREAM : tac_col(t) : Fade(C_MUTED, 0.4f)); }
            if (S.mode == TAC && VAL) { if (!kcam) hud_round(W, H, now); }
            else if (ROUNDS && mt.over && !kcam && VAL) strip(W / 2.0f, H * 0.2f - 8 * U, 900 * U, 92 * U, Fade(mt.won ? (Color){34, 132, 116, 255} : (Color){170, 44, 54, 255}, 0.62f));
            if (ROUNDS && mt.over && !kcam && !(S.mode == TAC && VAL)) ctxt(mt.won ? "ROUND WON" : "ROUND LOST", W / 2.0f, H * 0.2f, 72, VAL ? V_CREAM : mt.won ? C_ACCENT : C_RED), ctxt(TextFormat("%s     %d : %d", mt.why, mt.you, mt.them), W / 2.0f, H * 0.2f + 84 * U, 30, C_TEXT);
            float sy = 0; // score box moves under the radar
            if (ONMAP && !CUSTOM && S.mode != SOUND && S.mode != RANGE && !FNITE) { // top left. CS2: round, turns with you, 36 m across. Valorant: the whole map, fixed. Enemies show while in sight or just after they fire
                float R0 = (MD->v ? 340 : VAL ? 270 : 240) * U, k = R0 / (VAL ? MD->v ? 1000 * MD->v->s : 42 : 36), ang = VAL ? 0 : yaw, yr = ang * DEG2RAD;
                Vector2 c = VAL ? (Vector2){228 * U, 250 * U} : (Vector2){24 * U + R0 / 2, 16 * U + R0 / 2}, fw = {sinf(yr), -cosf(yr)}, rg = {cosf(yr), sinf(yr)}, at = VAL ? (Vector2){0, MD->v ? 0 : -2} : (Vector2){pos.x, pos.z}; // at: the spot in the middle
#define RP(PX, PZ) ((Vector2){c.x + (((PX) - at.x) * rg.x + ((PZ) - at.y) * rg.y) * k, c.y - (((PX) - at.x) * fw.x + ((PZ) - at.y) * fw.y) * k})
                if (VAL) DrawCircleV(c, 210 * U, Fade(V_NAVY, 0.22f)), DrawRing(c, 208.5f * U, 210 * U, 0, 360, 96, Fade(WHITE, 0.4f));
                else {
                    float cl[3] = {c.x, H - c.y, R0 / 2};
                    DrawCircleV(c, R0 / 2, Fade(BLACK, 0.55f));
                    SetShaderValue(clipSh, clipLoc, cl, SHADER_UNIFORM_VEC3), BeginShaderMode(clipSh);
                }
                Color wall = VAL ? Fade(V_CREAM, 0.85f) : (Color){225, 215, 195, 235}, crate = VAL ? Fade(V_CREAM, 0.4f) : (Color){150, 112, 70, 230};
                Vector2 fq = RP(0, MD->v ? 0 : -2);
                float fw0 = MD->v ? 1024 * MD->v->s * k : 0;
                if (MD->v) DrawTexturePro(radarT, (Rectangle){0, 0, 256, 256}, (Rectangle){fq.x, fq.y, fw0, fw0}, (Vector2){fw0 / 2, fw0 / 2}, -ang, WHITE);
                else DrawRectanglePro((Rectangle){fq.x, fq.y, 31 * k, 41 * k}, (Vector2){15.5f * k, 20.5f * k}, -ang, VAL ? Fade(V_NAVY, 0.55f) : Fade((Color){196, 176, 140, 255}, 0.18f));
                for (int i = 0; i < NMAP; i++) {
                    Vector2 q = RP(MAP[i].c.x, MAP[i].c.z);
                    float bw = fmaxf(MAP[i].s.x * k, 1.5f), bh = fmaxf(MAP[i].s.z * k, 1.5f);
                    if (MAP[i].k == MB_ROOF || MAP[i].k == MB_FLOOR) continue;
                    DrawRectanglePro((Rectangle){q.x, q.y, bw, bh}, (Vector2){bw / 2, bh / 2}, -ang - MAP[i].yaw * RAD2DEG, MAP[i].s.y < 4 ? crate : wall);
                }
                float hf = atanf(tanf(FOV * DEG2RAD / 2)); // view cone
                Vector2 me = RP(pos.x, pos.z), ce[2]; // you: the middle of the CS2 radar
                float my = VAL ? yaw * DEG2RAD : 0;
                for (int e = 0; e < 2; e++) { float t = my + (e ? hf : -hf), l = VAL ? 70 * U : R0; ce[e] = (Vector2){me.x + sinf(t) * l, me.y - cosf(t) * l}; if (!VAL) DrawLineEx(me, ce[e], 1.5f * U, Fade(WHITE, 0.25f)); }
                if (VAL) DrawTriangle(me, ce[0], ce[1], Fade(V_CREAM, 0.22f)), DrawTriangle(me, ce[1], ce[0], Fade(V_CREAM, 0.22f)); // either winding
                for (int i = 0; S.mode == TAC && i < 10; i++) { // your team, and the others while one of you sees them
                    int t = TEAM(i);
                    if (!pl[i].up || i == tac.spec || (i == ME && !SPEC) || (t && now - pl[i].seenT > 1.5f)) continue;
                    Vector3 p = t ? pl[i].at : i == ME ? pos : bots[i].p;
                    Vector2 q = RP(p.x, p.z);
                    float a = (pl[i].yaw - ang) * DEG2RAD;
                    if (!t && VAL) { Vector2 v1 = {q.x + sinf(a - hf) * 44 * U, q.y - cosf(a - hf) * 44 * U}, v2 = {q.x + sinf(a + hf) * 44 * U, q.y - cosf(a + hf) * 44 * U}; DrawTriangle(q, v2, v1, Fade(C_ACCENT, 0.16f)), DrawTriangle(q, v1, v2, Fade(C_ACCENT, 0.16f)); } // what your mates look at
                    else if (!t) DrawLineEx(q, (Vector2){q.x + sinf(a) * 12 * U, q.y - cosf(a) * 12 * U}, 2.5f * U, WHITE);
                    DrawCircleV(q, 6 * U, tac.carry == i && !t ? C_GOLD : tac_col(t)), DrawCircleLinesV(q, 6 * U, BLACK);
                }
                for (int i = 4; i < ME && VAL && S.mode == TAC; i++) if (pl[i].up && now - pl[i].seenT > 1.5f && now - pl[i].seenT < 5) ctxt("?", RP(pl[i].at.x, pl[i].at.z).x, RP(pl[i].at.x, pl[i].at.z).y - 13 * U, 26, Fade(C_RED, Clamp(5 - (now - pl[i].seenT), 0, 1))); // last seen there
                if (VAL && S.mode == TAC && ping.t > 0 && now - ping.t < 6) DrawPolyLinesEx(RP(ping.p.x, ping.p.z), 4, 10 * U, 0, 3 * U, ping.foe ? C_RED : C_ACCENT);
                if (S.mode == TAC && !tac.atk && tac.carry < 0 && !bombT) DrawPoly(RP(bombP.x, bombP.z), 4, 7 * U, 0, C_GOLD);
                for (int i = 0; i < NBOT && S.mode != TAC; i++) {
                    Bot *b = &bots[i];
                    if (b->hp <= 0 || (S.mode == ARENA && !netLink)) continue;
                    Vector3 h = bot_head(b, now);
                    if (now - b->shotT < 1.5f || clear_line(eye, h)) DrawCircleV(RP(h.x, h.z), 6 * U, C_RED), DrawCircleLinesV(RP(h.x, h.z), 6 * U, BLACK);
                }
                for (int i = 0; i < NSITE; i++) {
                    Rectangle z = site_rc(i);
                    Vector2 sq = RP(z.x + z.width / 2, z.y + z.height / 2);
                    DrawRectanglePro((Rectangle){sq.x, sq.y, z.width * k, z.height * k}, (Vector2){z.width * k / 2, z.height * k / 2}, -ang, VAL ? (Color){196, 190, 108, 120} : Fade(C_RED, 0.25f)); // bomb site
                    if (MD->v) ctxt((const char *[]){"A", "B", "C"}[i], sq.x, sq.y - 11 * U, 22, V_CREAM);
                }
                if (BUYS && bombT) DrawCircleV(RP(bombP.x, bombP.z), 5 * U, fmodf(now * 2, 1) < 0.5f ? C_RED : C_GOLD);
                if (VAL) DrawCircleV(me, 8 * U, V_NAVY), DrawCircleV(me, 6 * U, C_ACCENT);
                else DrawTriangle((Vector2){c.x, c.y - 10 * U}, (Vector2){c.x - 7 * U, c.y + 7 * U}, (Vector2){c.x + 7 * U, c.y + 7 * U}, WHITE), EndShaderMode(), DrawRing(c, R0 / 2 - 2 * U, R0 / 2, 0, 360, 64, Fade(CS_HUD, 0.5f));
#undef RP
                if (VAL && S.mode == TAC) ctxt(place(pos), c.x, c.y + 216 * U, 24, Fade(V_CREAM, 0.9f));
                sy = VAL ? 456 * U : R0 + 12 * U;
            }
            if (S.scoreHud && S.mode != CREATIVE && S.mode != LINEUP && !(S.mode == TAC && VAL)) { // Valorant 5v5: the combat score on the board is the score
                hbox((Rectangle){24 * U, 16 * U + sy, 150 * U, 62 * U}, 0.55f);
                txt("SCORE", 38 * U, 22 * U + sy, 16, Fade(WHITE, 0.65f));
                txt(TextFormat("%d", (int)roundf(dispScore)), 38 * U, 36 * U + sy, 36, WHITE);
            }
            if (state == COUNTDOWN) {
                float f = now - t0 - floorf(now - t0);
                ctxt(TextFormat("%d", (int)CD - (int)(now - t0)), W / 2.0f, H / 2 - (200 + f * 20) * U, 160 * (1.2f - 0.2f * f), Fade(C_ACCENT, 1 - f * 0.6f));
                if (warm >= 0) panel((Rectangle){W / 2 - 380 * U, H / 2 + 46 * U, 760 * U, 192 * U}, 0.6f);
                ctxt(warm >= 0 ? TextFormat("WARM-UP  %d / %d", warm + 1, NWARM) : "GET READY", W / 2.0f, H / 2 + 60 * U, 28, C_MUTED);
                if (warm >= 0) ctxt(MODES[S.mode].name, W / 2.0f, H / 2 + 92 * U, 56, C_TEXT), ctxt(MODES[S.mode].desc, W / 2.0f, H / 2 + 156 * U, 24, C_MUTED);
                if (warm > 0) ctxt(TextFormat("%s: level %.0f", MODES[WARM[warm - 1]].name, warmLv[warm - 1]), W / 2.0f, H / 2 + 200 * U, 22, C_GOLD);
            }
            if (S.mode == TAC && (state == PLAY || state == COUNTDOWN) && BDOWN(B_SCORE)) { if (VAL) val_board(W, H); else tac_board(W, H); }
            else if ((state == PLAY || state == COUNTDOWN) && BDOWN(B_SCORE)) { // CS2-style scoreboard while held
                Rectangle sb = {W / 2 - 420 * U, H * 0.2f, 840 * U, (ONMAP && !FNITE ? 250 : 190) * U};
                panel(sb, 0.88f);
                ctxt(MODES[S.mode].name, W / 2.0f, sb.y + 16 * U, 30, C_TEXT);
                const char *hd[6] = {"PLAYER", "K", "D", "HS%", "ACC", "SCORE"};
                float cxs[6] = {sb.x + 30 * U, sb.x + 330 * U, sb.x + 420 * U, sb.x + 510 * U, sb.x + 610 * U, sb.x + 720 * U};
                for (int i = 0; i < 6; i++) txt(hd[i], cxs[i], sb.y + 64 * U, 18, C_MUTED);
                DrawRectangle((int)(sb.x + 20 * U), (int)(sb.y + 90 * U), (int)(sb.width - 40 * U), (int)fmaxf(1, U), Fade(WHITE, 0.15f));
                char me[6][32] = {"You"}; // own buffers: TextFormat only rotates 4
                snprintf(me[1], 32, "%d", kills), snprintf(me[2], 32, "%d", deaths), snprintf(me[3], 32, "%.0f", kills ? 100.0f * heads / kills : 0), snprintf(me[4], 32, "%.1f%%", acc), snprintf(me[5], 32, "%d", score);
                rrect((Rectangle){sb.x + 20 * U, sb.y + 98 * U, sb.width - 40 * U, 44 * U}, 8 * U, Fade(C_ACCENT, 0.25f));
                for (int i = 0; i < 6; i++) txt(me[i], cxs[i], sb.y + 106 * U, 26, C_TEXT);
                if (ONMAP && !FNITE) {
                    int left = 0;
                    for (int i = 0; i < NBOT; i++) left += bots[i].hp > 0;
                    char op[3][32];
                    snprintf(op[0], 32, "%s", S.mode == ARENA ? (netLink ? "Enemy" : "Enemy (not connected)") : TextFormat("Bots (%d alive)", left)), snprintf(op[1], 32, "%d", deaths), snprintf(op[2], 32, "%d", kills);
                    rrect((Rectangle){sb.x + 20 * U, sb.y + 150 * U, sb.width - 40 * U, 44 * U}, 8 * U, Fade(C_RED, 0.2f));
                    for (int i = 0; i < 3; i++) txt(op[i], cxs[i], sb.y + 158 * U, 26, C_TEXT);
                }
                char ft[48] = "";
                if (S.mode == SITE && errN) snprintf(ft, sizeof ft, "    Avg pre-aim error %.1f deg", errSum / errN);
                ctxt(TextFormat("Best streak %d    Time %.0f s%s", bestStreak, state == PLAY ? now - t0 : 0, ft), W / 2.0f, sb.y + sb.height - 40 * U, 20, C_MUTED);
            }
        }
        float fla = flashA * Clamp((flashT + 2.6f * flashA - now) / 1.2f, 0, 1); // flashed: white, fading out
        if (fla > 0 && showGun && state != PAUSE) DrawRectangle(0, 0, W, H, Fade(WHITE, fla));
        if (state != MENU && (!showGun || state == PAUSE || state == SETTINGS))
            DrawRectangleGradientH(0, 0, W, H, Fade(C_BG, 0.96f), Fade(C_BG, state == MENU ? 0.45f : 0.8f));

        if (state == PLAY && buyOpen) buy_menu(W, H, now); // over the HUD
        // ---------- screens ----------
        if (state == MENU) {
            quit = menu_screen(W, H);
        } else if (state == SETTINGS) {
            settings_screen(W, H);
        } else if (state == INVENTORY) {
            inventory_screen(W, H);
        } else if (state == PROGRESS) {
            progress_screen(W, H);
        } else if (state == DOWNLOADS) {
            downloads_screen(W, H);
        } else if (state == PAUSE) {
            Rectangle p = {W / 2 - 250 * U, H / 2 - 290 * U, 500 * U, 470 * U};
            panel(p, 0.85f);
            ctxt("Paused", W / 2.0f, p.y + 26 * U, 52, C_TEXT);
            float bx = p.x + 36 * U, bw = p.width - 72 * U, by = p.y + 104 * U;
            if (button(14, "Resume", bx, by, bw, 1)) resume();
            if (button(15, "Restart", bx, by + 70 * U, bw, 0)) start_round();
            if (button(16, "Settings", bx, by + 140 * U, bw, 0)) open_settings(PAUSE);
            if (button(88, "Loadout", bx, by + 210 * U, bw, 0)) invReturn = PAUSE, invCat = -1, go(INVENTORY);
            if (button(17, "Main Menu", bx, by + 280 * U, bw, 0)) go(MENU);
            media_player(p.x, p.y + p.height + 16 * U, p.width);
        } else if (state == RESULTS && warm >= 0) { // warm-up report
            float k = 1 - powf(1 - Clamp((now - resultT) / 0.9f, 0, 1), 3), sum = 0, pw = fminf(900 * U, W * 0.9f), px = W / 2 - pw / 2, py = H * 0.1f + 210 * U;
            int wk = weakest(warmLv, NWARM);
            for (int i = 0; i < NWARM; i++) sum += warmLv[i] / NWARM;
            ctxt("Warm-up done", W / 2.0f, H * 0.1f, 34, C_MUTED);
            ctxt(TextFormat("%.0f", sum * k), W / 2.0f, H * 0.1f + 30 * U, 130, C_TEXT);
            ctxt(TextFormat("AVERAGE LEVEL   %s", rank_of(sum)), W / 2.0f, H * 0.1f + 160 * U, 24, C_GOLD);
            panel((Rectangle){px, py, pw, (NWARM * 62 + 24) * U}, 0.7f);
            for (int i = 0; i < NWARM; i++) {
                float ry = py + (12 + i * 62) * U, bx = px + 250 * U, bw = pw - 510 * U;
                Color c = i == wk ? C_RED : C_ACCENT;
                txt(MODES[WARM[i]].name, px + 28 * U, ry + 16 * U, 28, C_TEXT);
                rrect((Rectangle){bx, ry + 24 * U, bw, 14 * U}, 7 * U, Fade(WHITE, 0.1f));
                if (warmLv[i] > 0) rrect((Rectangle){bx, ry + 24 * U, fmaxf(14 * U, bw * warmLv[i] / 100 * k), 14 * U}, 7 * U, c);
                txt(TextFormat("%.0f", warmLv[i] * k), bx + bw + 24 * U, ry + 14 * U, 32, C_TEXT);
                txt(warmLv[i] > 0 ? rank_of(warmLv[i]) : "-", bx + bw + 90 * U, ry + 18 * U, 24, C_MUTED);
            }
            float bw = (pw - 32 * U) / 3, by = py + (NWARM * 62 + 48) * U;
            if (wk < 0) wk = 0; // nothing hit at all
            if (button(4, TextFormat("Train %s", MODES[WARM[wk]].name), px, by, bw, 1) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) warm = -1, select_mode(WARM[wk]), start_round();
            else if (button(6, "Warm Up Again", px + bw + 16 * U, by, bw, 0)) warm_go(0);
            else if (button(5, "Main Menu", px + 2 * (bw + 16 * U), by, bw, 0) || IsKeyPressed(KEY_ESCAPE)) go(MENU);
            ctxt("Weakest drill in red. SPACE trains it now.", W / 2.0f, by + 70 * U, 20, C_MUTED);
        } else if (state == RESULTS && S.mode == TAC && VAL) {
            float bw = 260 * U, by = H - 92 * U, x0 = W / 2 - bw - 8 * U;
            val_end(W, H, now - resultT);
            if (button(4, "Play Again", x0, by, bw, 1) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) start_round();
            else if (button(5, "Main Menu", x0 + bw + 16 * U, by, bw, 0) || IsKeyPressed(KEY_ESCAPE)) go(MENU);
        } else if (state == RESULTS) {
            float k = Clamp((now - resultT) / 0.9f, 0, 1), shown = score * (1 - powf(1 - k, 3));
            int best = S.best[S.mode], prev = S.recent[S.mode][1];
            ctxt(MODES[S.mode].name, W / 2.0f, H * 0.08f, 34, C_MUTED);
            ctxt(TextFormat("%d", (int)shown), W / 2.0f, H * 0.08f + 40 * U, 170, C_TEXT);
            float cy = H * 0.08f + 226 * U;
            if (newBest && k >= 1) {
                Rectangle b = {W / 2 - 100 * U, cy, 200 * U, 40 * U};
                rrect(b, 20 * U, C_GOLD);
                ctxt("New Best", W / 2.0f, b.y + 6 * U, 28, (Color){40, 28, 0, 255});
            } else if (!newBest) ctxt(TextFormat("Best %d   /   %+d vs last round", best, prev ? score - prev : 0), W / 2.0f, cy + 6 * U, 26, C_MUTED);
            if (ROUNDS) ctxt(TextFormat("%s  %d : %d", mt.you > mt.them ? "WON" : "LOST", mt.you, mt.them), W / 2.0f, H * 0.08f - 40 * U, 34, mt.you > mt.them ? C_GOLD : C_RED);
            if (*rank_name(S.mode, score)) ctxt(TextFormat("RANK  %s", rank_name(S.mode, score)), W / 2.0f, H * 0.08f - 34 * U, 26, C_GOLD);
            if (S.mode == SITE && errN) ctxt(TextFormat("Avg pre-aim error  %.1f deg", errSum / errN), W / 2.0f, cy + 46 * U, 22, C_MUTED);
            else if (missN >= 3) ctxt(TextFormat("Misses: %d%% overflick   bias %s / %s", 100 * overN / missN, 2 * missR >= missN ? "right" : "left", 2 * missLo >= missN ? "low" : "high"), W / 2.0f, cy + 46 * U, 22, C_MUTED);
            for (int i = 0; newBest && i < 80; i++) { // confetti
                float ct = now - resultT - (i % 10) * 0.05f, x = fmodf(i * 97.3f, 1) * W + sinf(ct * 3 + i) * 30 * U, y = -20 * U + ct * (220 + (i * 37) % 160) * U;
                if (ct > 0 && y < H) DrawRectanglePro((Rectangle){x, y, 10 * U, 5 * U}, (Vector2){5 * U, 2.5f * U}, ct * 300 + i * 40, Fade(i % 3 ? TG_COLORS[i % 6] : C_GOLD, Clamp(4 - ct, 0, 1)));
            }
            float acc = shotsFired ? 100.0f * hits / shotsFired : 0, cw = 216 * U, cg = 16 * U, cx0 = W / 2 - (5 * cw + 4 * cg) / 2, cy0 = cy + 76 * U;
            const char *lab[5] = {"Kills", "Accuracy", S.mode == 5 ? "Avg reaction" : "Avg time to kill", S.mode == SITE || ROUNDS ? "Deaths" : "Best streak", S.mode == SITE || ROUNDS ? "Headshots" : S.movement ? "Moving shots" : "Kills / sec"};
            char val[5][24]; // own buffers: TextFormat only keeps 4
            snprintf(val[0], 24, "%d", kills), snprintf(val[1], 24, "%.1f%%", acc), snprintf(val[2], 24, "%.0f ms", kills ? ttkSum / kills * 1000 : 0);
            snprintf(val[3], 24, "%d", bestStreak), snprintf(val[4], 24, "%.2f", kills / RLEN);
            if (S.movement) snprintf(val[4], 24, "%.0f%%", shotsFired ? 100.0f * shotsMoving / shotsFired : 0); // lower = better counter-strafing
            if (S.mode == SITE || ROUNDS) snprintf(val[3], 24, "%d", deaths), snprintf(val[4], 24, "%.0f%%", kills ? 100.0f * heads / kills : 0);
            if (S.mode == SPRAY) lab[0] = "Sprays", lab[1] = "On the spot", lab[2] = "Avg error", lab[3] = "Best spray", lab[4] = "Longest streak", snprintf(val[2], 24, "%.2f deg", kills ? spr.all / kills : 0), snprintf(val[3], 24, "%.2f deg", spr.best), snprintf(val[4], 24, "%d", bestStreak);
            if (S.mode == COUNTER) lab[2] = "Avg timing", lab[3] = "Within 100 ms", lab[4] = "Too early", snprintf(val[2], 24, "%.0f ms", cst.n ? cst.sum / cst.n * 1000 : 0), snprintf(val[3], 24, "%.0f%%", cst.n ? 100.0f * cst.good / cst.n : 0), snprintf(val[4], 24, "%.0f%%", cst.n ? 100.0f * cst.early / cst.n : 0);
            if (S.mode == RANGE) lab[0] = "Bots hit", lab[4] = "Headshots", snprintf(val[0], 24, "%d / 30", kills), snprintf(val[4], 24, "%.0f%%", kills ? 100.0f * heads / kills : 0);
            if (S.mode == BOXF) lab[3] = "Deaths", lab[4] = "Headshots", snprintf(val[3], 24, "%d", deaths), snprintf(val[4], 24, "%.0f%%", kills ? 100.0f * heads / kills : 0);
            else if (S.mode == EDSH) lab[0] = "Hits", lab[2] = "Avg time to hit", lab[3] = "Fastest cycle", lab[4] = "Avg to close", snprintf(val[3], 24, "%.2f s", drillBest), snprintf(val[4], 24, "%.2f s", drillC ? closeSum / drillC : 0);
            else if (FNITE) {
                int up = S.mode == CLIMB;
                lab[0] = up ? "Levels" : "Walls", lab[1] = up ? "Pieces" : "Edits", lab[2] = up ? "Avg per level" : "Avg per wall", lab[3] = up ? "Fastest level" : "Fastest wall", lab[4] = up ? "Pieces / sec" : "Walls / sec";
                snprintf(val[1], 24, "%d", drillN), snprintf(val[2], 24, "%.2f s", kills ? ttkSum / kills : 0), snprintf(val[3], 24, "%.2f s", drillBest), snprintf(val[4], 24, "%.2f", (up ? drillN : kills) / RLEN);
            }
            for (int i = 0; i < 5; i++) {
                float x = cx0 + i * (cw + cg), a = Clamp((now - resultT - 0.1f * i) / 0.4f, 0, 1); // cards rise in one by one
                Rectangle c = {x, cy0 + (1 - a) * 20 * U, cw, 112 * U};
                panel(c, 0.7f * a);
                txt(lab[i], c.x + 20 * U, c.y + 14 * U, 20, Fade(C_MUTED, a));
                txt(val[i], c.x + 20 * U, c.y + 42 * U, 50, Fade(i == 1 && acc >= 90 ? C_ACCENT : C_TEXT, a));
            }
            float bw2 = (5 * cw + 4 * cg - 32 * U) / 3, by2 = cy0 + 140 * U;
            int nx = S.mode; // next mode in the same playlist (drills / combat), skipping the 1v1 that needs a host first
            do nx = (nx + 1) % NM; while (menu_tab(nx) != menu_tab(S.mode) || UNTIMED(nx));
            if (button(4, "Play Again", cx0, by2, bw2, 1) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) start_round();
            else if (button(6, TextFormat("Next: %s", MODES[nx].name), cx0 + bw2 + 16 * U, by2, bw2, 0) || IsKeyPressed(KEY_TAB)) select_mode(nx), start_round();
            else if (button(5, "Main Menu", cx0 + 2 * (bw2 + 16 * U), by2, bw2, 0) || IsKeyPressed(KEY_ESCAPE)) go(MENU);
            ctxt("SPACE play again     TAB next mode     ESC main menu", W / 2.0f, by2 + 64 * U, 18, Fade(C_MUTED, 0.8f));
            Rectangle ch = {cx0, by2 + 100 * U, 5 * cw + 4 * cg, 170 * U}; // progress from history.csv: score (blue) and accuracy (gold), oldest left
            panel(ch, 0.7f);
            txt(TextFormat("Last %d rounds   score", histN), ch.x + 20 * U, ch.y + 12 * U, 20, C_MUTED);
            if (!FNITE) txt("accuracy", ch.x + 20 * U + tw(TextFormat("Last %d rounds   score  ", histN), 20), ch.y + 12 * U, 20, C_GOLD);
            float top = 1, gh = ch.height - 64 * U, gy = ch.y + ch.height - 22 * U;
            for (int i = 0; i < histN; i++) top = fmaxf(top, histS[i]);
            if (best) DrawLineEx((Vector2){ch.x + 20 * U, gy - gh * best / top * k}, (Vector2){ch.x + ch.width - 20 * U, gy - gh * best / top * k}, 1, Fade(C_ACCENT, 0.35f));
            for (int i = 0; i < histN; i++) {
                float x = ch.x + 40 * U + (histN > 1 ? i * (ch.width - 80 * U) / (histN - 1) : 0);
                Vector2 ps = {x, gy - gh * histS[i] / top * k}, pa = {x, gy - gh * histA[i] / 100 * k};
                if (i) {
                    float px = ch.x + 40 * U + (i - 1) * (ch.width - 80 * U) / (histN - 1);
                    DrawLineEx((Vector2){px, gy - gh * histS[i - 1] / top * k}, ps, 3 * U, C_ACCENT);
                    if (!FNITE) DrawLineEx((Vector2){px, gy - gh * histA[i - 1] / 100 * k}, pa, 2 * U, Fade(C_GOLD, 0.8f));
                }
                DrawCircleV(ps, (i == histN - 1 ? 6 : 3) * U, i == histN - 1 ? WHITE : C_ACCENT);
            }
        }
        static float ft[256];
        static int ftN;
        ft[ftN++ & 255] = GetFrameTime();
        if (S.showFps) { // average, and the slowest of the last 256 frames: that one is the stutter you feel
            float worst = 0;
            for (int i = 0; i < 256; i++) worst = fmaxf(worst, ft[i]);
            txt(TextFormat("%d FPS   %.1f ms   slowest %.1f ms", GetFPS(), GetFPS() ? 1000.0f / GetFPS() : 0, worst * 1000), 12 * U, H - 34 * U, 22, C_MUTED);
        }
        float fa = 1 - Clamp((now - fadeT) / 0.3f, 0, 1); // screen transition, eased
        if (fa > 0) DrawRectangle(0, 0, W, H, Fade(C_BG, 0.75f * fa * fa * (3 - 2 * fa)));
        if (stretch) EndTextureMode(), DrawTexturePro(rt.texture, (Rectangle){0, 0, (float)W, (float)-H}, (Rectangle){0, 0, (float)SW, (float)SH}, (Vector2){0, 0}, 0, WHITE);
        EndDrawing();
    }
    net_shutdown();
    if (IsMusicValid(mus)) UnloadMusicStream(mus);
    UnloadDirectoryFiles(songs);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
