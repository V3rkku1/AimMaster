// AimMaster - aim trainer FPS (Gridshot, Spidershot, Microshot, Sixshot, Tracking, Reflex). C + raylib only.
// Skipped: asset loading at runtime (font + CC0 weapon scans embedded via .incbin, gun = shaded primitives, sounds synthesized), physics, ECS, UI lib.
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "cgltf.h" // no CGLTF_IMPLEMENTATION: links against the copy inside raylib
#include "valmaps.h"
#include "realmaps.h"
#include <ctype.h>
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
EMBED(wp_sheriff, "assets/guns/sheriff.glb")
EMBED(wp_deagle, "assets/guns/deagle.glb")
EMBED(wp_wasp, "assets/guns/wasp.glb")
EMBED(wp_kestrel, "assets/guns/kestrel.glb")
EMBED(wp_stag, "assets/guns/stag.glb")
EMBED(wp_finch, "assets/guns/finch.glb")
EMBED(wp_hornet, "assets/guns/hornet.glb")
EMBED(wp_rook, "assets/guns/rook.glb")
EMBED(wp_stub, "assets/guns/stub.glb")
EMBED(wp_gnat, "assets/guns/gnat.glb")
EMBED(wp_mastiff, "assets/guns/mastiff.glb")
EMBED(wp_bastion, "assets/guns/bastion.glb")
EMBED(wp_ram, "assets/guns/ram.glb")
EMBED(wp_tusk, "assets/guns/tusk.glb")
EMBED(wp_gavel, "assets/guns/gavel.glb")
EMBED(wp_lynx, "assets/guns/lynx.glb")
EMBED(wp_karambit, "assets/guns/karambit.glb")
EMBED(wp_butterfly, "assets/guns/butterfly.glb")
EMBED(wp_bayonet, "assets/guns/bayonet.glb")
EMBED(wp_dagger, "assets/guns/dagger.glb")
EMBED(wp_kukri, "assets/guns/kukri.glb")
EMBED(wp_he, "assets/guns/he.glb")
EMBED(wp_flash, "assets/guns/flash.glb")
EMBED(wp_smoke, "assets/guns/smoke.glb")
EMBED(wp_molotov, "assets/guns/molotov.glb")
EMBED(wp_incend, "assets/guns/incend.glb")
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
EMBED(sf_fx, "assets/sfx/fx.ogg") // hits, kills, rounds, menus: made by assets/sfx/make.py
EMBED(sf_nade, "assets/sfx/nade.ogg")
EMBED(sf_gak, "assets/sfx/gun_ak.ogg") // shots, cut from the CC0 Free Firearm Sound Library by assets/sfx/make.py
EMBED(sf_gm4, "assets/sfx/gun_m4.ogg")
EMBED(sf_gvandal, "assets/sfx/gun_vandal.ogg")
EMBED(sf_gstag, "assets/sfx/gun_stag.ogg")
EMBED(sf_gpistol, "assets/sfx/gun_pistol.ogg")
EMBED(sf_gsheriff, "assets/sfx/gun_sheriff.ogg")
EMBED(sf_gdeagle, "assets/sfx/gun_deagle.ogg")
EMBED(sf_gawp, "assets/sfx/gun_awp.ogg")
EMBED(sf_gheron, "assets/sfx/gun_heron.ogg")
EMBED(sf_gkestrel, "assets/sfx/gun_kestrel.ogg")
EMBED(sf_gbreaker, "assets/sfx/gun_breaker.ogg")
EMBED(sf_gpump, "assets/sfx/gun_pump.ogg")
EMBED(sf_gsmg, "assets/sfx/gun_smg.ogg")
EMBED(sf_ghush, "assets/sfx/gun_hush.ogg")
EMBED(sf_gmoth, "assets/sfx/gun_moth.ogg")
EMBED(sf_gfinch, "assets/sfx/gun_finch.ogg")
EMBED(sf_ghornet, "assets/sfx/gun_hornet.ogg")
EMBED(sf_grook, "assets/sfx/gun_rook.ogg")
EMBED(sf_gstub, "assets/sfx/gun_stub.ogg")
EMBED(sf_ggnat, "assets/sfx/gun_gnat.ogg")
EMBED(sf_gmastiff, "assets/sfx/gun_mastiff.ogg")
EMBED(sf_gbastion, "assets/sfx/gun_bastion.ogg")
EMBED(sf_gram, "assets/sfx/gun_ram.ogg")
EMBED(sf_gtusk, "assets/sfx/gun_tusk.ogg")
EMBED(sf_ggavel, "assets/sfx/gun_gavel.ogg")
EMBED(sf_glynx, "assets/sfx/gun_lynx.ogg")
EMBED(sf_bolt, "assets/sfx/bolt.ogg") // CC0 reload / bolt sounds by Joaken
EMBED(sf_reload, "assets/sfx/reload.ogg")
EMBED(sf_akreload, "assets/sfx/akreload.ogg")
EMBED(sf_step0, "assets/sfx/step0.ogg") // CC0 footsteps on stone by Fantozzi
EMBED(sf_step1, "assets/sfx/step1.ogg")
EMBED(sf_step2, "assets/sfx/step2.ogg")
EMBED(sf_step3, "assets/sfx/step3.ogg")
EMBED(sf_step4, "assets/sfx/step4.ogg")
EMBED(sf_step5, "assets/sfx/step5.ogg")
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
static int netOn, netHost, netLink; // on a server, it is ours, it has answered. See server.h
static int netWins; // online 5v5: rounds to win, 0 while you play none
#define CD (netWins ? 0 : warm >= 0 || S.mode == ARENA ? 3.0f : (float)S.countdown)
#define RLEN RLENM(S.mode)
#define RLENM(m) (warm >= 0 ? 30.0f : (m) == DAILY ? 60.0f : (m) == BOXF ? 120.0f : (m) == MATCH || (m) == TAC ? 1e6f : (m) == DM && VAL ? 540.0f : (m) == RANGE ? 30 * (RANGE_UP + 0.5f) + 1 : S.roundLen == 0 ? 30.0f : S.roundLen == 2 ? 120.0f : ROUND) // Daily is always 60 s: same round for everyone
#define VERSION "v9.9"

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
#define WINS (S.mode == TAC && (netWins ? netWins == 5 : S.shortM) ? 5 : 13) // rounds to win; 5v5 has a short match
#define HALF (WINS - 1) // rounds before the sides change
#define ROUND_T 100.0f // seconds to plant or clear the site
#define PLANT_T (VAL ? 4.0f : 3.2f)
#define DEFUSE_T (VAL ? 7.0f : 5.0f)
#define BLAST (VAL ? 45.0f : 40.0f) // seconds from the plant to the bang
#define BUYS (S.mode == BOMB || ROUNDS) // money, the buy menu, the bomb
#define SHOPS (BUYS || S.mode == DM) // your guns come from the buy menu. Deathmatch: all of them free, at any time
#define UNTIMED(m) ((m) == ARENA || (m) == CREATIVE || (m) == LINEUP) // run until you leave
#define FNM(m) ((m) == CREATIVE || ((m) >= COURSE && (m) <= EDSH)) // Fortnite tab: building, edits, third person
#define FOE (S.mode == ARENA || S.mode == BOXF || S.mode == EDSH) // bots[0] is one whole player: drawn and hit as they stand, crouch and look
#define FNITE FNM(S.mode)
#define MAPMODE(m) ((m) == SITE || (m) == LINEUP || (m) == MATCH || (m) == TAC || (m) == RANGE || (m) == ARENA || ((m) >= DM && (m) <= PREFIRE) || FNM(m))
#define ONMAP MAPMODE(S.mode)
#define BOTTED (S.mode == BOXF || (ONMAP && !FNITE && S.mode != LINEUP && S.mode != ARENA)) // modes where bot difficulty counts
static const char *LEVELS[3] = {"Easy", "Normal", "Hard"};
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
    {"Online", "SERVERS", "Host your own server or join one. Deathmatch and Team Deathmatch, up to 10 players.", 0, 0.3f, {120, 20, 30, 255}, {255, 120, 40, 255}},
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
#define NSKIN 17 // weapon finishes
#define NPROF 12 // bots with settings of their own: 0..3 your team, 4..8 the enemies; a deathmatch takes them in order
#define NBOT 16
typedef struct {
    float sens, dpi, fov, volume, chLen, chGap, chThick, chCol[3]; // chCol: red, green, blue of a custom crosshair (chColor 6)
    int w, h, fullscreen, fps, showFps, chColor, chDot, chOutline, mode, best[NM], recent[NM][8];
    int quality, gun, gunSound, hitSound, uiSounds, targetColor; // quality: 0 minimal, 1 low, 2 medium, 3 high, 4 realistic
    int vsync, hitMarker, pointsPopup, scoreHud, editRelease, shotHint; // sounds: 3 = off, 4 = custom file
    float musicVol, trained, sensB, sensE, sensA, sensS; // trained = seconds played in total; sensB / sensE: times the sensitivity while building / editing; sensA / sensS: Valorant's ADS and scoped multipliers
    int ownPistol, ownKnife, ownReload, ownStep, turn[4]; // your own files. turn: of rifle, sniper, pistol, knife. bit 0: end to end, bit 1: upside down
    int shuffle, plays[NM], env, movement, gunSkin, customMap, customBody, countdown, roundLen, botLevel, headLine, knife, pistolModel, hands, recoil, rifleModel, sniperModel, shortM, edgeCol, charm; // shortM 5v5 to 5 rounds, edgeCol enemies' edge red, purple, yellow;  rifleModel 0 M4 (Valorant: Hush), 1 AK-47 (Valorant: Vandal), 2 custom file; pistolModel 0 silenced, 1 plain; sniperModel 0 AWP, 1 custom file; env = arena theme; movement 0 off, 1 CS2, 2 Valorant; roundLen 0 30 s, 1 60 s, 2 120 s
    float cScale, cX, cY, cZ, cRot, mapScale; // custom gun model transform; mapScale multiplies the auto map size
    int style; // the game this plays and looks like: 0 CS2, 1 Valorant
    int siteMap, dailyDay, dailyBest, recoilPat, recoilXh, bindVer, sensCs; // siteMap: see MAP_NAMES; recoilPat 0 AK, 1 M4; recoilXh: crosshair follows the spray; bindVer: settings file already has the v3.9 keys; sensCs: the game whose sensitivity numbers show: 0 Valorant, 1 CS2, 2 Fortnite
    int chDyn, speedGraph; // chDyn: the crosshair opens to the real spread
    int autoQ, bot[NPROF], dmBots; // each bot from the lobby: how good + 10 * look + 100 * gun + 1000 * style, 0 in each place leaves it to the game; how many there are in a deathmatch
    int srvKind, srvMax, srvLimit, srvA, srvB, srvOpen, key[2], card, skin[30]; // the server you host: K_*, seats, which score limit, players in team A and B, in the public list. key: makes your party code. card: your player card. skin: a finish per weapon model, -1 the one for all (gunSkin)
    int bind[32]; // raylib key code, 400 + mouse button, 500 wheel up, 501 wheel down, 0 unbound
} Settings;
enum { B_FWD, B_BACK, B_LEFT, B_RIGHT, B_JUMP, B_JUMP2, B_CROUCH, B_WALK, B_RIFLE, B_PISTOL, B_KNIFE, B_PING, B_LAST, B_INSPECT, B_RESTART, B_SCORE, B_USE, B_NADE, B_NEXTNADE, B_BUY, B_THIRD, B_RELOAD, B_DROP, B_WALL, B_FLOOR, B_RAMP, B_CONE, B_EDIT, NB };
#define DEFAULTS {.dmBots = 11, .srvMax = 10, .srvLimit = 1, .srvA = 5, .srvB = 5, .skin = {[0 ... 29] = -1}, .sens = 0.4f, .dpi = 800, .fov = 103, .volume = 60, .chLen = 6, .chGap = 3, .chThick = 2, .chCol = {255, 136, 0}, .w = 0, .h = 0, \
                  .fullscreen = 2, .charm = 1, .fps = 0, .chDot = 1, .chOutline = 1, .quality = 4, .uiSounds = 1, .cScale = 1, .autoQ = 1, .hitMarker = 1, .pointsPopup = 1, .scoreHud = 1, .shotHint = 1, .musicVol = 40, .movement = 1, .countdown = 3, .roundLen = 1, .botLevel = 1, .mapScale = 1, .rifleModel = 1, .pistolModel = 1, .recoil = 1, .editRelease = 1, .sensB = 1, .sensE = 1, .sensA = 1, .sensS = 1, .speedGraph = 0, \
                  .bind = {KEY_W, KEY_S, KEY_A, KEY_D, KEY_SPACE, 0, KEY_LEFT_CONTROL, KEY_LEFT_SHIFT, KEY_ONE, KEY_TWO, KEY_THREE, KEY_Z, KEY_Q, KEY_F, KEY_R, KEY_TAB, KEY_E, KEY_G, KEY_X, KEY_B, KEY_F5, KEY_R, KEY_T, KEY_Q, KEY_E, KEY_C, KEY_V, KEY_G}}
enum { M_ASCENT, M_BIND, M_HAVEN, M_SPLIT, M_LOTUS, M_ICEBOX, M_CORRODE, NMAPS };
#define DUEL NMAPS // the small arena: only on servers
static const char *MAP_NAMES[NMAPS + 1] = {"Ascent", "Bind", "Haven", "Split", "Lotus", "Icebox", "Corrode", "Pit"};
static const Settings DEF = DEFAULTS;
static Settings S = DEFAULTS;
#define VAL (S.style == 1)
#define VDM (VAL && (S.mode == DM || (S.mode == ARENA && net.kind == K_DM))) // Valorant's deathmatch: first to 40 in 9 minutes, a health pack where somebody falls
#define VDM_KILLS 40
static struct { Vector3 p; float t; } packs[16]; // its health packs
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
    {"show_fps", 0, &S.showFps}, {"edit_on_release", 0, &S.editRelease}, {"build_sens", &S.sensB, 0}, {"edit_sens", &S.sensE, 0}, {"ads_sens", &S.sensA, 0}, {"scoped_sens", &S.sensS, 0}, {"mode", 0, &S.mode}, {"ch_color", 0, &S.chColor}, {"ch_red", &S.chCol[0], 0}, {"ch_green", &S.chCol[1], 0}, {"ch_blue", &S.chCol[2], 0}, {"ch_length", &S.chLen, 0},
    {"ch_gap", &S.chGap, 0}, {"ch_thickness", &S.chThick, 0}, {"ch_dot", 0, &S.chDot}, {"ch_outline", 0, &S.chOutline},
    {"quality", 0, &S.quality}, {"gun", 0, &S.gun}, {"gun_sound", 0, &S.gunSound}, {"hit_sound", 0, &S.hitSound},
    {"ui_sounds", 0, &S.uiSounds}, {"target_color", 0, &S.targetColor}, {"custom_scale", &S.cScale, 0},
    {"custom_x", &S.cX, 0}, {"custom_y", &S.cY, 0}, {"custom_z", &S.cZ, 0}, {"custom_rotation", &S.cRot, 0},
    {"vsync", 0, &S.vsync}, {"hit_marker", 0, &S.hitMarker}, {"points_popup", 0, &S.pointsPopup}, {"score_hud", 0, &S.scoreHud}, {"shot_hint", 0, &S.shotHint},
    {"music_volume", &S.musicVol, 0}, {"shuffle", 0, &S.shuffle}, {"environment", 0, &S.env}, {"movement", 0, &S.movement}, {"gun_skin", 0, &S.gunSkin}, {"custom_map", 0, &S.customMap}, {"custom_player", 0, &S.customBody}, {"custom_pistol", 0, &S.ownPistol}, {"custom_knife", 0, &S.ownKnife}, {"custom_reload", 0, &S.ownReload}, {"custom_steps", 0, &S.ownStep}, {"turn_rifle", 0, &S.turn[0]}, {"turn_sniper", 0, &S.turn[1]}, {"turn_pistol", 0, &S.turn[2]}, {"turn_knife", 0, &S.turn[3]}, {"countdown", 0, &S.countdown}, {"round_length", 0, &S.roundLen}, {"bot_level", 0, &S.botLevel}, {"dm_bots", 0, &S.dmBots}, {"auto_quality", 0, &S.autoQ}, {"head_line", 0, &S.headLine}, {"knife", 0, &S.knife}, {"pistol_model", 0, &S.pistolModel}, {"hand_color", 0, &S.hands}, {"recoil", 0, &S.recoil}, {"rifle_model", 0, &S.rifleModel}, {"sniper_model", 0, &S.sniperModel}, {"short_match", 0, &S.shortM}, {"edge_color", 0, &S.edgeCol}, {"gun_charm", 0, &S.charm}, {"map_scale", &S.mapScale, 0}, {"trained_seconds", &S.trained, 0},
    {"key_forward", 0, &S.bind[0]}, {"key_back", 0, &S.bind[1]}, {"key_left", 0, &S.bind[2]}, {"key_right", 0, &S.bind[3]}, {"key_jump", 0, &S.bind[4]}, {"key_jump2", 0, &S.bind[5]},
    {"key_crouch", 0, &S.bind[6]}, {"key_walk", 0, &S.bind[7]}, {"key_primary", 0, &S.bind[8]}, {"key_pistol", 0, &S.bind[9]}, {"key_knife", 0, &S.bind[10]}, {"key_sniper", 0, &S.bind[11]},
    {"key_last_weapon", 0, &S.bind[12]}, {"key_inspect", 0, &S.bind[13]}, {"key_restart", 0, &S.bind[14]}, {"key_scoreboard", 0, &S.bind[15]}, {"key_use", 0, &S.bind[16]}, {"key_grenade", 0, &S.bind[17]}, {"key_next_grenade", 0, &S.bind[18]}, {"key_buy", 0, &S.bind[19]}, {"key_third_person", 0, &S.bind[20]}, {"key_reload", 0, &S.bind[21]}, {"key_drop", 0, &S.bind[22]}, {"key_build_wall", 0, &S.bind[23]}, {"key_build_floor", 0, &S.bind[24]}, {"key_build_ramp", 0, &S.bind[25]}, {"key_build_cone", 0, &S.bind[26]}, {"key_edit", 0, &S.bind[27]},
    {"server_teams", 0, &S.srvKind}, {"server_seats", 0, &S.srvMax}, {"server_limit", 0, &S.srvLimit}, {"server_team_a", 0, &S.srvA}, {"server_team_b", 0, &S.srvB}, {"server_public", 0, &S.srvOpen}, {"party_key_1", 0, &S.key[0]}, {"party_key_2", 0, &S.key[1]}, {"player_card", 0, &S.card}, {"site_map", 0, &S.siteMap}, {"daily_day", 0, &S.dailyDay}, {"daily_best", 0, &S.dailyBest}, {"recoil_pattern", 0, &S.recoilPat}, {"recoil_crosshair", 0, &S.recoilXh}, {"binds_version", 0, &S.bindVer}, {"sens_cs2", 0, &S.sensCs}, {"crosshair_spread", 0, &S.chDyn}, {"speed_graph", 0, &S.speedGraph}, {"style", 0, &S.style},
};
#define NKEYS (int)(sizeof(KEYS) / sizeof(KEYS[0]))

static int skin_at(int i) { return i < 13 ? i : i == 18 ? 13 : i < 18 ? i + 12 : i - 5; } // number in the file to weapon model: the Deagle (18) and the guns of v9.0 (19 on) came after the knives (13 to 17)
static void save_settings(void) {
    char tmp[600];
    snprintf(tmp, sizeof tmp, "%s", data_path("settings.tmp")); // written beside the old file, then swapped in: a crash or a full disk never costs you your scores
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    for (int i = 0; i < NKEYS; i++)
        if (KEYS[i].f) fprintf(f, "%s=%g\n", KEYS[i].k, *KEYS[i].f);
        else fprintf(f, "%s=%d\n", KEYS[i].k, *KEYS[i].i);
    for (int i = 0; i < 30; i++) fprintf(f, "skin_%d=%d\n", i, S.skin[skin_at(i)]);
    for (int i = 0; i < NPROF; i++) if (S.bot[i]) fprintf(f, "bot_%d=%d\n", i, S.bot[i]);
    for (int m = 0; m < NM; m++) {
        fprintf(f, "best_%d=%d\nplays_%d=%d\n", m, S.best[m], m, S.plays[m]);
        for (int i = 0; i < 8; i++) fprintf(f, "recent_%d_%d=%d\n", m, i, S.recent[m][i]);
    }
    if (!(ferror(f) | fclose(f))) file_swap(tmp, data_path("settings.txt"));
}

static int rifle_item(int k) { return k > 3 ? k + 1 : (int[]){1, 0, 3, 4}[k]; } // the inventory item of a Valorant rifle, 2 is the custom one
static void val_rifle(void) { // the Valorant rifles shoot differently: the model follows the gun
    if (!VAL) { if (S.rifleModel > 2) S.rifleModel = 1; if (S.pistolModel > 2) S.pistolModel = 1; if (S.sniperModel > 1) S.sniperModel = 0; if (S.recoilPat > 1) S.recoilPat = 0; }
    else if (S.rifleModel != 2) S.rifleModel = rifle_item(S.recoilPat);
}
// ---------- the bots as set in the lobby ----------
static const char *SKILLS[4] = {"As all", "Easy", "Normal", "Hard"}, *LOOKSB[6] = {"Default", "Visor", "Ponytail", "Hood", "Heavy", "Cap"}, *STYLESB[3] = {"Balanced", "Aggressive", "Careful"};
static char botName[NPROF][14];
#define NGUNB 8
static int bot_ok(int v) { return v > 0 && v < 3000 && v % 10 < 4 && v / 10 % 10 < 6 && v / 100 % 10 < NGUNB ? v : 0; } // from a file
static int bot_opt(int i, int at) { return i < NPROF ? S.bot[i] / at % 10 : 0; }
static int bot_lv(int i) { int k = bot_opt(i, 1); return k ? k - 1 : S.botLevel; }
static int bot_gun(int i) { return ((int[2][NGUNB]){{-1, 0, -1, -1, 3, 9, -1, 4}, {-1, 0, 8, 16, 3, 9, 24, 12}})[VAL][bot_opt(i, 100) % NGUNB]; } // gun number, -1: any (or not in this style)
static int bot_style(int i) { return bot_opt(i, 1000); }
static int bot_fit(int i, int foe) { int k = bot_opt(i, 10); k = k ? k - 1 : i % 5; return foe ? 5 + (k + 3) % 5 : k; } // what fitI wants, see KIT
static int bots_key(void) { int k = 1 + S.quality; for (int i = 0; i < NPROF; i++) k = k * 31 + S.bot[i] / 10 % 10; return k; } // the portraits are drawn again when a look changes
static void bots_save(void) { char t[NPROF * 16] = ""; for (int i = 0; i < NPROF; i++) strcat(strcat(t, botName[i]), "\n"); SaveFileText(data_path("bots.txt"), t); }
static const char *bot_name(int i) { return i < NPROF && *botName[i] ? botName[i] : ((const char *[NBOT]){"Mika", "Juno", "Taro", "Nils", "Ivar", "Lena", "Bruno", "Kato", "Dara", "Remy", "Olli", "Sana", "Tove", "Pike", "Wren", "Zuri"})[i]; }
static void load_settings(void) {
    FILE *f = fopen(data_path("settings.txt"), "r");
    if (f) {
        char k[32]; float v; int a, b;
        while (fscanf(f, " %31[^=]=%f", k, &v) == 2) {
            if (!(fabsf(v) < 1e7f)) v = 0; // also catches nan
            if (sscanf(k, "recent_%d_%d", &a, &b) == 2 && a >= 0 && a < NM && b >= 0 && b < 8) S.recent[a][b] = (int)v;
            else if (sscanf(k, "best_%d", &a) == 1 && a >= 0 && a < NM) S.best[a] = (int)v;
            else if (sscanf(k, "skin_%d", &a) == 1 && a >= 0 && a < 30) S.skin[skin_at(a)] = v >= 0 && v < NSKIN ? (int)v : -1;
            else if (sscanf(k, "bot_%d", &a) == 1 && a >= 0 && a < NPROF) S.bot[a] = bot_ok((int)v);
            else if (sscanf(k, "plays_%d", &a) == 1 && a >= 0 && a < NM) S.plays[a] = (int)v;
            else if (sscanf(k, "recent%d", &b) == 1 && b >= 0 && b < 8) S.recent[0][b] = (int)v; // v1.5 files: Gridshot only
            else if (!strcmp(k, "best")) S.best[0] = (int)v;
            for (int i = 0; i < NKEYS; i++)
                if (!strcmp(k, KEYS[i].k)) { if (KEYS[i].f) *KEYS[i].f = v; else *KEYS[i].i = (int)v; }
        }
        fclose(f);
    }
    if (S.sens <= 0) S.sens = 0.4f;
    S.dmBots = (int)Clamp(S.dmBots, 3, 15);
    if (S.w < 640 || S.h < 480) S.w = S.h = 0; // 0: the monitor's own resolution, filled in once the window exists
    S.fov = Clamp(S.fov, 70, 130);
    S.dpi = Clamp(S.dpi, 100, 32000);
    for (int i = 0; i < 3; i++) S.chCol[i] = Clamp(roundf(S.chCol[i]), 0, 255);
    S.chColor = abs(S.chColor) % 7, S.targetColor = abs(S.targetColor) % 6, S.quality = abs(S.quality) % 5, S.fullscreen = abs(S.fullscreen) % 3, S.mode = abs(S.mode) % NM, S.env = abs(S.env) % NENV, S.movement = abs(S.movement) % 3, S.gunSkin = abs(S.gunSkin) % NSKIN, S.countdown = abs(S.countdown) % 4, S.roundLen = abs(S.roundLen) % 3, S.botLevel = abs(S.botLevel) % 3, S.knife = abs(S.knife) % 5, S.pistolModel = abs(S.pistolModel) % 6, S.hands = abs(S.hands) % 3, S.recoil = abs(S.recoil) % 2, S.rifleModel = abs(S.rifleModel) % 10, S.sniperModel = abs(S.sniperModel) % 4, S.shortM = !!S.shortM, S.edgeCol = abs(S.edgeCol) % 3, S.charm = abs(S.charm) % 4;
    S.mapScale = Clamp(S.mapScale, 0.25f, 4), S.sensB = Clamp(S.sensB, 0.1f, 3), S.sensE = Clamp(S.sensE, 0.1f, 3), S.sensA = Clamp(S.sensA, 0.1f, 3), S.sensS = Clamp(S.sensS, 0.1f, 3);
    if (S.movement == 2) S.style = 1; // before v4.4 this was the Valorant movement preset
    S.movement = !!S.movement, S.style = !!S.style;
    for (int i = 0; i < 4; i++) S.turn[i] &= 3;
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
    if (S.bindVer < 55 && S.quality == 3) S.quality = 4; // v5.5: the new top level replaces "High" once
    if (S.bindVer < 56 && !VAL) S.recoilXh = 1; // v5.6: as in CS2 since September 2026
    if (S.bindVer < 59) S.bind[B_PING] = KEY_Z; // v5.9: the place of the old sniper key
    if (S.bindVer < 60) for (int i = 0; i < B_WALL; i++) if (i != B_DROP && S.bind[i] == S.bind[B_DROP]) S.bind[B_DROP] = 0; // v9.0: the drop key, unless you use T for something else
    if (S.bindVer < 61) S.siteMap = S.siteMap == 4 ? M_SPLIT : S.siteMap == 5 ? M_CORRODE : S.siteMap == 6 ? M_HAVEN : S.siteMap > 15 && S.siteMap < 19 ? (int[]){M_BIND, M_LOTUS, M_ICEBOX}[S.siteMap - 16] : M_ASCENT; // v9.2: seven maps are left
    S.bindVer = 61;
    S.siteMap = S.siteMap < 0 || S.siteMap >= NMAPS ? 0 : S.siteMap, S.recoilPat = abs(S.recoilPat) % 9, S.recoilXh = !!S.recoilXh, S.chDyn = !!S.chDyn, S.speedGraph = !!S.speedGraph, S.sensCs = abs(S.sensCs) % 3;
    S.srvKind = abs(S.srvKind) % 4, S.srvA = S.srvA < 1 || S.srvA > 5 ? 5 : S.srvA, S.srvB = S.srvB < 1 || S.srvB > 5 ? 5 : S.srvB, S.srvOpen = !!S.srvOpen, S.srvMax = S.srvMax < 2 || S.srvMax > 10 ? 10 : S.srvMax, S.srvLimit = abs(S.srvLimit) % 4, S.card = abs(S.card) % 8;
    if (S.mode == ARENA) S.mode = 0; // the game ended while on a server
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

// ---------- rendering ----------
static Model cube, sphere, sphereLo, cyl;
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
// Weapon finishes, drawn from maths so they fit every gun and knife. s: along the weapon and up its side, in metres; the top continues the sides without a seam
#define SKIN_FN \
    " uniform float pat; uniform vec3 paint3; vec3 gs=vec3(0.0);" /* gs: light the finish gives off */ \
    " float ln(float d,float w){ float f=fwidth(d)+1e-5; return 1.0-smoothstep(w-f,w+f,abs(d)); }" \
    " vec3 hue(float h){ return clamp(abs(fract(h+vec3(0.0,2.0,1.0)/3.0)*6.0-3.0)-1.0,0.0,1.0); }" \
    " float tri(float x){ return abs(fract(x)*2.0-1.0); }" \
    " vec3 skin(vec2 s,float k,inout float ro,inout float mt){ vec3 a=paint.rgb,b=paint2,g=paint3,c=a; ro=0.3; mt=0.0; const vec3 gold=vec3(0.93,0.62,0.20);" \
    "  if(k<5.5){ float n=fbm(s*24.0),v=1.0-smoothstep(0.0,0.055,abs(fbm(s*vec2(10.0,14.0)+4.0)-0.5)),t=1.0-smoothstep(0.0,0.03,abs(fbm(s*vec2(22.0,30.0))-0.5));" /* Nightbloom: violet lacquer, veins that breathe */ \
    "   c=mix(a*0.18,a*1.15,n*n*1.6); v=max(v,t*0.35); c=mix(c,g*0.5,v); gs=g*v*(0.62+0.38*sin(time*1.8+s.x*13.0+n*8.0)); ro=0.22; }" \
    "  else if(k<6.5){ float y=s.y+0.002-(clamp(tri(s.x*2.3+0.55)*2.4-0.7,0.0,1.0)-0.5)*0.07,m=smoothstep(-0.385,-0.390,s.x)+smoothstep(0.375,0.380,s.x),l=ln(y,0.0032)+ln(y+0.011,0.0010)+ln(s.y-0.061,0.0016)+m; c=mix(a*(1.0+0.25*step(0.5,fract((s.x+s.y)*46.0))),b,smoothstep(-0.0006,0.0006,y));" /* Regalia: ivory over navy, a gold seam between them */ \
    "   c=mix(c,gold,min(l,1.0)); gs=g*ln(y+0.022,0.0022)*(1.0-min(m,1.0))*(0.65+0.35*sin(s.x*26.0-time*3.0)); ro=0.16; }" \
    "  else if(k<7.5){ vec2 p=s*vec2(30.0,40.0); float r=floor(p.x)-1.0,o=0.5*mod(r,2.0),t=p.x-r,d=p.y-(floor(p.y+o)-o+0.5),w=0.58*sqrt(max(0.0,1.0-pow(t/1.6,3.0)))-abs(d);" /* Wyrm: overlapping scales with embers underneath */ \
    "   if(w<0.0){ r+=1.0; o=0.5*mod(r,2.0); t=p.x-r; d=p.y-(floor(p.y+o)-o+0.5); w=0.58*sqrt(max(0.0,1.0-pow(t/1.6,3.0)))-abs(d); }" \
    "   float e=smoothstep(0.13,0.0,w),h=h21(vec2(r,floor(p.y+o))),f=fbm(s*7.0+vec2(time*0.22,-time*0.07)); c=mix(a*0.28,a*(1.0+0.6*h),smoothstep(0.0,1.5,t))*(1.0-0.55*e)+0.10*smoothstep(0.10,0.0,abs(d))*a; gs=g*(e*smoothstep(0.38,0.7,f)*1.6+0.10*e); ro=0.34; }" \
    "  else if(k<8.5){ float f=s.y*9.0+(fbm(vec2(s.x*7.0+s.y*5.0,s.y*6.0))-0.5)*3.4-0.10,l=ln(f,0.040)+ln(f-0.17,0.014)+ln(f+0.20,0.014)+ln(f+0.36,0.008); c=mix(b,a,smoothstep(-0.02,0.02,f)); c*=0.82+0.36*fbm(s*vec2(9.0,60.0));" /* Lacquer: red over black in tongues of flame, edged with gold */ \
    "   c=mix(c,gold,min(l,1.0)); ro=0.09; }" \
    "  else if(k<9.5){ float t=floor(time*7.0),w=floor(s.y*110.0),j=step(0.95,h21(vec2(w,t)))*(h21(vec2(t,w))-0.5)*0.09; vec2 p=s+vec2(j,0.0),q=floor(p*vec2(17.0,44.0)); float h=h21(q),m=fbm(p*vec2(7.0,11.0));" /* Static: a bad signal in neon */ \
    "   c=mix(a,b,smoothstep(0.35,0.62,m)); c=mix(c,vec3(0.03,0.02,0.07),smoothstep(0.02,0.0,0.53-m)*step(0.5,fract((p.x+p.y)*17.0))); c=mix(c,c*0.45,ln(length(fract(p*85.0)-0.5),0.10+0.32*smoothstep(0.3,0.7,fbm(p*5.0+9.0)))*0.5);" \
    "   if(h>0.90) c=h>0.955?vec3(1.0,0.86,0.10):g; gs=(h>0.90?c*0.55:vec3(0.0))+g*step(0.001,abs(j))*0.8; ro=0.4; }" \
    "  else if(k<10.5){ float y=s.y-0.004-clamp(tri(s.x*1.35+0.35)*3.0-1.0,0.0,1.0)*0.034,l=ln(y,0.0026),r=ln(y,0.0075),q=ln(fract(s.x*6.0+0.5*step(0.0,y))-0.5,0.011)+ln(y-0.024,0.0008)+ln(y+0.024,0.0008);" /* Halo: white shell, a line of light running through it */ \
    "   c=a*(0.94+0.06*fbm(s*9.0)); c=mix(c,vec3(0.33,0.36,0.42),min(q,1.0)*0.8); c=mix(c,vec3(0.05,0.06,0.09),r); c=mix(c,g,l); gs=g*l*(0.75+0.55*pow(tri(s.x*2.6-time*0.55),6.0)*2.0); ro=0.16; }" \
    "  else if(k<11.5){ vec2 p=s-vec2(-0.05,0.02); float r=length(p),x=0.34/(r+0.07)+time*0.10; p=mat2(cos(x),sin(x),-sin(x),cos(x))*p; float n=fbm(p*vec2(11.0,17.0)+3.0),m=smoothstep(0.42,0.75,n); vec2 u=s*230.0; float h=h21(floor(u)),z=step(0.965,h)*smoothstep(0.42,0.05,length(fract(u)-0.5));" /* Event Horizon: a galaxy going down the drain */ \
    "   vec3 q=mix(g,b,smoothstep(0.02,0.30,r+0.1*n)); c=vec3(0.012,0.010,0.028)+q*m*0.55; float w=exp(-pow((r-0.036)*140.0,2.0)); gs=q*pow(m,1.6)*0.75+vec3(1.0,0.86,0.72)*w*0.9+z*(0.5+0.5*sin(time*2.5+h*900.0)); c*=smoothstep(0.018,0.034,r); gs*=smoothstep(0.018,0.034,r); ro=0.14; }" \
    "  else if(k<12.5){ vec2 p=s*27.0,r=vec2(1.0,1.7320508),h=r*0.5,x=mod(p,r)-h,y=mod(p-h,r)-h,q=dot(x,x)<dot(y,y)?x:y,i=p-q; q=abs(q); float d=0.5-max(dot(q,normalize(r)),q.x),e=smoothstep(0.075,0.02,d),z=h21(floor(i*2.0+0.5)); vec2 v=fract(s*260.0)-0.5;" /* Hexcore: carbon plates, the gaps run through the rainbow */ \
    "   c=a*(0.8+0.5*step(0.0,v.x*v.y))*(0.75+0.5*z); c=mix(c,vec3(0.0),smoothstep(0.12,0.05,d)); vec3 l=hue(s.x*1.1-time*0.11); gs=l*e*(0.75+1.2*pow(tri(i.x*0.045-time*0.32),5.0))+l*step(0.9,z)*smoothstep(0.12,0.3,d)*(0.35+0.3*sin(time*2.0+z*90.0)); ro=0.3; }" \
    "  else if(k<13.5){ vec2 w=vec2(fbm(s*9.0+time*0.07),fbm(s*9.0+7.0-time*0.06)); float n=1.0-abs(2.0*fbm(s*vec2(9.0,15.0)+w*1.7)-1.0),f=pow(n,12.0); c=mix(b,a,fbm(s*6.0+w)); c=mix(c,vec3(0.86,0.97,1.0),smoothstep(0.45,0.85,f));" /* Undertow: deep water, foam on the crests */ \
    "   gs=g*pow(n,6.0)*0.5; ro=0.10; }" \
    "  else if(k<14.5){ vec2 p=s*15.0,q0=floor(p); float n=fbm(s*vec2(5.0,8.0)+2.6); c=mix(a,mix(a,b,0.45),smoothstep(-0.02,0.10,s.y+0.03*n)); c=mix(c,vec3(0.20,0.11,0.10),ln(n-0.5,0.012+0.010*fbm(s*30.0)));" /* Hanami: cherry blossom on ivory */ \
    "   for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++){ vec2 q=q0+vec2(i,j); float h=h21(q+3.7),u=h21(q*1.7+9.1); if(h<0.40) continue; vec2 d=p-q-0.5-(vec2(h,u)-0.5)*0.8; float R=0.24+0.24*u,A=atan(d.y,d.x)+h*20.0,l=length(d),e=R*(0.60+0.40*pow(abs(cos(A*2.5)),0.55)),x=l/e;" \
    "    if(x<1.0){ c=mix(b*0.80,mix(b,vec3(1.0),0.62),smoothstep(0.1,0.85,x)); c=mix(c,b*0.55,ln(sin(A*2.5),0.10)*smoothstep(0.2,0.5,x)*0.5); c=mix(c,vec3(0.95,0.72,0.20),smoothstep(0.30,0.16,l/R)); } else c*=1.0-0.28*smoothstep(1.28,1.0,x); }" \
    "   ro=0.28; }" \
    "  else if(k<15.5){ float n=fbm(s*vec2(7.0,12.0)),m=fbm(s*vec2(26.0,30.0)+5.0),l=sin((s.y*2.2+n*0.62+m*0.10)*230.0),t=smoothstep(-0.95,-0.25,l); c=mix(b,a,t)*(0.86+0.28*fbm(s*vec2(3.0,40.0))); ro=mix(0.30,0.12,t); }" /* Damascus: folded steel */ \
    "  else { float n=fbm(s*vec2(6.0,9.0)+vec2(1.3,4.0)),m=fbm(s*vec2(6.0,9.0)+n*1.5),f=fract(m*7.0),l=ln(f-0.5,0.055)*smoothstep(0.30,0.55,n)+ln(f-0.2,0.02)*0.8,y=smoothstep(0.10,0.42,s.x+0.10*m); c=mix(b*(0.8+0.5*fbm(s*50.0)),a,y); c=mix(c,a,min(l,1.0));" /* Laurel: gold filigree on black, a shine passes over it */ \
    "   ro=mix(0.30,0.16,max(min(l,1.0),y)); gs=g*(min(l,1.0)+y*0.4)*exp(-pow((fract(time*0.16)*2.6-1.3-s.x-s.y)*11.0,2.0))*0.9; }" \
    "  return c; }"
static const char *FS =
    "#version 330\nin vec3 op; in vec3 n; in vec3 wp; in vec2 uv; in vec4 tg; in vec4 vc; uniform sampler2D texture0; uniform sampler2D texture1; uniform sampler2D texture2; uniform float rough; uniform float wpn; uniform vec4 paint; uniform vec3 paint2; uniform vec3 rest; uniform float nrm; uniform float grid; uniform vec4 colDiffuse; uniform vec3 camPos; uniform float emissive; uniform float fx; uniform float surf; uniform vec3 lineCol; uniform vec3 fogCol; uniform float site; uniform float headLine; uniform vec4 flash; uniform float alb; uniform mat4 lightVP; uniform sampler2D shadowMap; uniform float shOn; uniform float val; uniform vec2 ol; uniform vec3 olCol; uniform float sky; uniform vec3 sunCol; uniform float hdr; uniform float time; uniform int nb; uniform vec3 bc[24]; uniform vec3 bs[24]; uniform vec4 tg3[6]; uniform vec3 tgCol; uniform vec3 neonCol; out vec4 o;\n"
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
    REAL_FN SKIN_FN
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
    "  float mk=paint.a*smoothstep(0.03,0.16,pm.r); if(pat<4.5) col.rgb=mix(col.rgb,mix(paint.rgb,paint2,0.5+0.5*sin(op.z/wpn*3.6+op.y*9.0))*pm.r*1.25,mk);"
    "  else { float ro,mt; vec3 k=skin(vec2(op.z,op.y+op.x)*0.6/wpn,pat,ro,mt); col.rgb=mix(mix(col.rgb,dot(col.rgb,vec3(0.3,0.59,0.11))*rest*2.2,0.92),k*pm.r*1.25,mk); gs*=mk*smoothstep(0.05,0.5,pm.r); pm.g=mix(pm.g,ro*(0.75+0.5*pm.g),mk); pm.b=mix(pm.b,mt,step(0.5,mk)); } }"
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
    " if(wpn>0.0) c+=gs*(0.75+0.9*hdr); c+=col.rgb*max(emissive-0.75,0.0)*6.0*hdr;"  // glowing parts go past 1.0 so the bloom pass picks them up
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
static void depth_slice(double far) { static void (*f)(double, double); if (!f) f = glfwGetProcAddress("glDepthRange"); rlDrawRenderBatchActive(); if (f) f(0, far); } // what is drawn with a small one stands in front of everything drawn with 1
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
static int flashLoc, surfLoc, lineLoc, fogLoc, siteLoc, shOnLoc, headLoc, roughLoc, wpnLoc, paintLoc, paint2Loc, paint3Loc, restLoc, patLoc, nrmLoc, gridLoc;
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
typedef struct { Vector3 c, s; int k; float yaw, f; int sh; } Blk; // center, size, kind: 0 wall (crate if under 4 m), 1 shipping container, 2 barrels, 3 low stone wall, 4 raised floor or step, 5 roof; yaw: turned about y, radians; f: height of the ground it stands on; sh: drawn as something else than a box, see SH_WELL
static const Blk MAP_PIT[] = { // "Pit": 1v1 to 2v2, 20 by 26 m. Both halves are the same, turned half round about (0, -2)
    {{-10.3f, 3, -2}, {0.6f, 6, 27.2f}}, {{10.3f, 3, -2}, {0.6f, 6, 27.2f}}, {{0, 3, 11.3f}, {21, 6, 0.6f}}, {{0, 3, -15.3f}, {21, 6, 0.6f}}, // outer walls
    {{0, 3, 5.6f}, {11, 6, 0.6f}}, {{0, 3, -9.6f}, {11, 6, 0.6f}}, // hides the start
    {{0, 1.75f, -2}, {2.6f, 3.5f, 2.6f}}, {{2.4f, 1.05f, -2.2f}, {2.2f, 2.1f, 2.2f}}, {{-2.4f, 1.05f, -1.8f}, {2.2f, 2.1f, 2.2f}}, // the middle
    {{6.6f, 3, 1.6f}, {0.6f, 6, 4.4f}}, {{-6.6f, 3, -5.6f}, {0.6f, 6, 4.4f}}, {{-6.4f, 1.05f, 2.4f}, {2.2f, 2.1f, 2.2f}}, {{6.4f, 1.05f, -6.4f}, {2.2f, 2.1f, 2.2f}}, // the sides
    {{-8.6f, 0.6f, -2}, {2.8f, 1.2f, 0.6f}, 3}, {{8.6f, 0.6f, -2}, {2.8f, 1.2f, 0.6f}, 3}, {{9, 0.47f, 6}, {1.4f, 0.94f, 1.4f}, 2}, {{-9, 0.47f, -10}, {1.4f, 0.94f, 1.4f}, 2},
};
static const float SPOTS_PIT[][2] = {{0, 8.5f}, {0, -12.5f}, {-8, 7}, {8, -11}, {8.3f, 2}, {-8.3f, -6}, {-4, 0.8f}, {4, -4.8f}, {-8.5f, -0.5f}, {8.5f, -3.5f}};
typedef struct { const Blk *b; int n; const float (*sp)[2]; int ns; Vector3 spawn, spawn2; Vector2 site; const Theme *th; int mWall, mSide, mFloor; Color tint; Vector2 door[2], via[2]; float lane[2]; const VMap *v; int nOut, mood; } MapDef; // mood: the Valorant style's sky when it is not the theme's; v: a Valorant layout, vm_build() fills in the rest; nOut: walls of the outer outline
// spawn2: arena joiner; site: 6x6 m bomb site center; tint: light on the photo materials; bomb rotators: lane x on the spawn side -> door (2 m past it) -> via -> bomb
#define NA(a) (int)(sizeof(a) / sizeof(a[0]))
static const Theme TH_FROST = {{206, 216, 230, 255}, {180, 194, 216, 255}, {222, 230, 240, 255}, {128, 160, 214, 255}, {206, 214, 226, 255}, {255, 122, 40, 255}, {0, 0, 0, 0}, {204, 214, 232, 255}, {250, 244, 240, 255}, 3};
static const Theme TH_JADE = {{224, 214, 190, 255}, {196, 204, 190, 255}, {150, 152, 140, 255}, {150, 180, 176, 255}, {222, 212, 186, 255}, {24, 168, 144, 255}, {0, 0, 0, 0}, {222, 214, 180, 255}, {255, 232, 186, 255}, 4};
static const Theme TH_SPLIT = {{214, 220, 224, 255}, {196, 206, 212, 255}, {126, 134, 142, 255}, {96, 156, 214, 255}, {220, 226, 230, 255}, {40, 200, 190, 255}, {0, 0, 0, 0}, {178, 204, 224, 255}, {255, 246, 226, 255}, 1};
static const Theme TH_CORRODE = {{204, 192, 172, 255}, {186, 172, 152, 255}, {140, 132, 120, 255}, {122, 158, 178, 255}, {214, 200, 180, 255}, {230, 110, 60, 255}, {0, 0, 0, 0}, {204, 206, 196, 255}, {255, 232, 196, 255}, 2};
static const Theme TH_HAVEN = {{226, 204, 172, 255}, {206, 178, 146, 255}, {152, 134, 112, 255}, {110, 170, 222, 255}, {226, 206, 176, 255}, {220, 80, 60, 255}, {0, 0, 0, 0}, {206, 214, 218, 255}, {255, 238, 204, 255}, 0};
static const Theme TH_ASCENT = {{230, 200, 170, 255}, {214, 172, 146, 255}, {158, 150, 142, 255}, {104, 170, 226, 255}, {230, 206, 178, 255}, {196, 84, 66, 255}, {0, 0, 0, 0}, {206, 218, 226, 255}, {255, 240, 212, 255}, 1};
static const Theme TH_SUN = {{226, 196, 150, 255}, {212, 180, 136, 255}, {198, 172, 132, 255}, {104, 164, 220, 255}, {230, 204, 162, 255}, {178, 60, 40, 255}, {0, 0, 0, 0}, {224, 208, 182, 255}, {255, 238, 206, 255}, 0}; // desert noon
static const float SKY_WET[6] = {0, 0, 0.7f, 1, 0, 1}, SKY_EXPO[6] = {1, 1.05f, 1.1f, 1.2f, 1, 2.6f}; // puddles under cloud and at night; exposure
static const Color PSKY[10][7] = { // Valorant style, the colours of each sky: sun, shade, more of it from above, zenith, horizon, lit cloud, shaded cloud. Set so that brightness, saturation and tint match the recordings
    {{196, 184, 152}, {150, 138, 140}, {52, 58, 72}, {82, 158, 232}, {192, 226, 244}, {255, 252, 244}, {178, 206, 234}},
    {{192, 186, 160}, {148, 141, 145}, {52, 60, 76}, {74, 156, 236}, {188, 226, 246}, {255, 254, 248}, {174, 204, 236}},
    {{198, 180, 144}, {150, 137, 139}, {54, 56, 68}, {104, 170, 224}, {214, 228, 230}, {255, 248, 232}, {190, 204, 222}},
    {{168, 170, 166}, {160, 156, 162}, {62, 68, 78}, {124, 176, 218}, {206, 224, 234}, {248, 250, 252}, {188, 204, 224}},
    {{210, 164, 124}, {150, 130, 152}, {58, 54, 78}, {104, 134, 214}, {250, 196, 172}, {255, 226, 206}, {196, 156, 196}},
    {{112, 126, 152}, {76, 86, 120}, {34, 42, 62}, {18, 30, 78}, {58, 78, 140}, {112, 134, 190}, {52, 66, 122}},
    {{206, 196, 190}, {128, 138, 176}, {58, 72, 104}, {92, 112, 206}, {214, 204, 232}, {252, 240, 246}, {168, 172, 216}}, // ice
    {{222, 186, 118}, {140, 142, 132}, {52, 66, 66}, {110, 170, 176}, {250, 226, 160}, {255, 240, 196}, {206, 196, 150}}, // golden mist
    {{214, 180, 150}, {146, 132, 170}, {58, 52, 86}, {104, 100, 196}, {226, 190, 222}, {255, 232, 232}, {184, 156, 208}}, // violet evening
    {{210, 198, 160}, {142, 150, 150}, {50, 66, 76}, {46, 150, 226}, {170, 232, 238}, {255, 255, 250}, {170, 212, 232}}, // tropics
};
static MapDef MAPS[NMAPS + 1] = {
    {.th = &TH_ASCENT, .mWall = MT_PLASTER, .mSide = MT_BRICK, .mFloor = MT_PAVE, .tint = {255, 238, 218, 255}, .v = &VM_ASCENT},
    {.th = &TH_SUN, .mWall = MT_SANDBLK, .mSide = MT_PLASTER, .mFloor = MT_PAVE, .tint = {255, 240, 218, 255}, .v = &VM_BIND},
    {.th = &TH_HAVEN, .mWall = MT_PLASTER, .mSide = MT_SANDBLK, .mFloor = MT_PAVE, .tint = {255, 240, 218, 255}, .v = &VM_HAVEN},
    {.th = &TH_SPLIT, .mWall = MT_CONCRETE, .mSide = MT_PLASTER, .mFloor = MT_ASPHALT, .tint = {236, 242, 246, 255}, .v = &VM_SPLIT},
    {.th = &TH_JADE, .mWall = MT_SANDBLK, .mSide = MT_SANDBLK, .mFloor = MT_PAVE, .tint = {240, 240, 224, 255}, .v = &VM_LOTUS, .mood = 9},
    {.th = &TH_FROST, .mWall = MT_CONCRETE, .mSide = MT_CONT, .mFloor = MT_SAND, .tint = {228, 236, 248, 255}, .v = &VM_ICEBOX, .mood = 6},
    {.th = &TH_CORRODE, .mWall = MT_SANDBLK, .mSide = MT_CONCRETE, .mFloor = MT_PAVE, .tint = {236, 228, 214, 255}, .v = &VM_CORRODE},
    {MAP_PIT, NA(MAP_PIT), SPOTS_PIT, NA(SPOTS_PIT), {0, 0, 9}, {0, 0, -13}, {0, -2}, &TH_SPLIT, MT_CONCRETE, MT_PLASTER, MT_PAVE, {240, 240, 244, 255}, {{-5, -2}, {5, -2}}, {{-5, -6}, {5, -6}}, {-5, 5}},
};
#define MD (&MAPS[S.siteMap])
#define WS (VAL && ONMAP && !FNITE && !CUSTOM && MD->v && MD->v->real ? VS_ : 1.0f) // the real layouts are this much bigger: speeds, jumps and the ranges of the guns too. Not the knife and the grenades
#define TOPV (MOVES[MV].maxSpeed * WS)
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
    if (S.quality && !once) once = 1, load_soldier();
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
        const unsigned char *c = &PSKY[MD->mood ? MD->mood : k][i].r;
        for (int j = 0; j < 3; j++) (&pl[i].x)[j] = powf(c[j] / 255.0f, 2.2f) * (i == 0 ? 0.86f * PI : i < 3 ? 0.86f / 1.6f : 1);
    }
    SetShaderValue(sh, sunDLoc, SKIES[k].dir, SHADER_UNIFORM_VEC3), SetShaderValue(sh, sunELoc, PAINT ? &pl[0].x : SKIES[k].sun, SHADER_UNIFORM_VEC3), SetShaderValue(sh, wetLoc, &wet, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, expoLoc, &ex, SHADER_UNIFORM_FLOAT);
    SetShaderValueV(sh, shcLoc, PAINT ? (const void *)&pl[1] : SKIES[k].sh, SHADER_UNIFORM_VEC3, PAINT ? 6 : 9);
    rlEnableShader(sh.id), rlActiveTextureSlot(11), rlEnableTexture(skyTex.id), rlSetUniform(skyTLoc, &slot, SHADER_UNIFORM_INT, 1);
    rlActiveTextureSlot(12), rlEnableTexture(noiseTex.id), rlSetUniform(noiseLoc, &slotN, SHADER_UNIFORM_INT, 1), rlActiveTextureSlot(0);
}
static float vm_gnd(const VMap *v, float px, float py) { // height of the ground at a point of the minimap
    float y = 0;
    for (int i = 0; i < v->ngnd; i++) {
        const Mb *g = &v->gnd[i];
        if (px < g->x0 || px > g->x1 || py < g->y0 || py > g->y1) continue;
        y = fmaxf(y, Lerp(g->h0, g->h1, g->k == MB_RAMPX ? (px - g->x0) / (g->x1 - g->x0) : g->k == MB_RAMPY ? (py - g->y0) / (g->y1 - g->y0) : 1));
    }
    return y * VS_;
}
static void vm_build(MapDef *m) { // outlines become walls, ramps become steps
    const VMap *v = m->v;
    const float T = 0.5f; // wall thickness
    int n = 0, cap = 1024, poly = 0;
    Blk *b = malloc(cap * sizeof *b);
    for (const short *w = v->edge; *w != -2; w++, poly++) {
        int c = 0;
        while (w[2 * c] != -1) c++;
        float hi = 0; // the highest ground along the walls. Every wall starts at its own ground: cut into pieces on a slope
#define ALONG(p, q, t) vm_gnd(v, 512 + (Lerp(p.y, q.y, t) + d.x * 0.6f) / v->s, 512 - (Lerp(p.x, q.x, t) - d.y * 0.6f) / v->s)
        for (int i = 0; poly && v->ngnd && i < c; i++) {
            const short *a = &w[2 * i], *e = &w[2 * ((i + 1) % c)];
            Vector2 p = vm_at(v, a[0], a[1]), q = vm_at(v, e[0], e[1]), d = Vector2Normalize(Vector2Subtract(q, p));
            for (int k = 0; k <= 8; k++) hi = fmaxf(hi, ALONG(p, q, k / 8.0f));
        }
        for (int i = 0; i < c && n < cap; i++) { // the solid side is on the left of every edge
            const short *o = &w[2 * ((i + c - 1) % c)], *a = &w[2 * i], *e = &w[2 * ((i + 1) % c)], *f = &w[2 * ((i + 2) % c)];
            Vector2 p = vm_at(v, a[0], a[1]), q = vm_at(v, e[0], e[1]), d = Vector2Normalize(Vector2Subtract(q, p)), s = {d.y * T / 2, -d.x * T / 2};
            if ((a[0] - o[0]) * (e[1] - a[1]) > (a[1] - o[1]) * (e[0] - a[0])) p = Vector2Subtract(p, Vector2Scale(d, T)); // inside corner: both walls run on to close it
            if ((e[0] - a[0]) * (f[1] - e[1]) > (e[1] - a[1]) * (f[0] - e[0])) q = Vector2Add(q, Vector2Scale(d, T));
            int ns = v->ngnd ? (int)(Vector2Distance(p, q) / 0.4f) + 1 : 1, from = 0, k0 = v->steel >> poly & 1 ? MB_CONT : MB_CRATE;
            float top = hi, lo = 1e9f, up = 0, y[200];
            for (int k = 0; k < ns && k < 200; k++) y[k] = v->ngnd ? ALONG(p, q, (k + 0.5f) / ns) : 0, top = fmaxf(top, y[k]);
            for (int k = 0; k <= ns && n < cap; k++) {
                if (k < ns && (k == from || fmaxf(up, y[k]) - fminf(lo, y[k]) < 0.55f)) { lo = k == from ? y[k] : fminf(lo, y[k]), up = k == from ? y[k] : fmaxf(up, y[k]); continue; }
                b[n] = vm_bar(Vector2Add(Vector2Lerp(p, q, (float)from / ns), s), Vector2Add(Vector2Lerp(p, q, (float)k / ns), s), T, lo, fmaxf(10 + lo, top > 0 ? top + 6.5f : 0) + poly % 3 * 0.7f, k0), b[n++].f = lo, from = k--;
                if (from == ns) break;
            }
        }
        w += 2 * c;
        if (!poly) m->nOut = n;
    }
    for (int i = -v->ngnd; i < v->nmb; i++) {
        Mb k1 = i < 0 ? v->gnd[i + v->ngnd] : v->mb[i], *k = &k1;
        float f = i < 0 ? 0 : vm_gnd(v, (k->x0 + k->x1) / 2.0f, (k->y0 + k->y1) / 2.0f), z = i < 0 ? VS_ : 1; // what stands on the ground goes up with it
        k->h0 = k->h0 * z + f, k->h1 = k->h1 * z + f;
        if (i < 0 && k->k == MB_FLOOR) k->h0 = -0.1f; // hills go down to the bottom
        int st = k->k >= MB_RAMPX ? (int)ceilf(fabsf(k->h1 - k->h0) / 0.25f) : 0;
        for (int j = 0; j < st && n < cap; j++) { // steps of 25 cm at most
            float f0 = (float)j / st, f1 = (j + 1.0f) / st, h = Lerp(k->h0, k->h1, (j + 0.5f) / st);
            int ax = k->k == MB_RAMPX;
            Vector2 p = vm_at(v, ax ? Lerp(k->x0, k->x1, f0) : k->x0, ax ? k->y0 : Lerp(k->y0, k->y1, f0)), q = vm_at(v, ax ? Lerp(k->x0, k->x1, f1) : k->x1, ax ? k->y1 : Lerp(k->y0, k->y1, f1));
            b[n++] = (Blk){{(p.x + q.x) / 2, h / 2, (p.y + q.y) / 2}, {fabsf(q.x - p.x), h, fabsf(q.y - p.y)}, MB_FLOOR};
        }
        if (st || n >= cap) continue;
        Vector2 p = vm_at(v, k->x0, k->y0), q = vm_at(v, k->x1, k->y1);
        float h = k->h1 - k->h0, lo = k->h0, x0 = k->x0, x1 = k->x1, y0 = k->y0, y1 = k->y1;
        int box = i >= 0 && v->real && !k->w && k->k <= MB_LOW, nl = box && k->k <= MB_CONT && (x1 - x0) * v->s > 1.2f ? (int)ceilf(h / BX - 0.2f) : 1; // crates over one high: one box each, the topmost may be a half
        for (int c = 0; box && c < 4; c++) { float g = vm_gnd(v, c & 1 ? x1 - 1 : x0 + 1, c & 2 ? y1 - 1 : y0 + 1); if (g < lo && g > lo - 1) lo = g; } // on a slope it goes down to the ground at every corner
        for (int l = 0; l < fmaxf(nl, 1) && n < cap; l++) {
            float a = l ? k->h0 + l * BX : lo, e = l + 1 < nl ? k->h0 + (l + 1) * BX : k->h1;
            b[n] = k->w ? vm_bar(p, q, k->w * v->s, a, e, k->k) : (Blk){{(p.x + q.x) / 2, (a + e) / 2, (p.y + q.y) / 2}, {fabsf(q.x - p.x), e - a, fabsf(q.y - p.y)}, k->k}, b[n].sh = k->sh, b[n++].f = f;
        }
    }
    for (int i = 0; i < n; i++) { float g = b[i].k == MB_LOW || b[i].k == MB_SLAB ? 0.02f : b[i].k == MB_FLOOR || b[i].k == MB_ROOF ? 0.008f : 0; b[i].s.x += g, b[i].s.z += g; } // rails on stairs, floors on walls: faces in one plane would flicker
    float (*sp)[2] = malloc(v->nsp * sizeof *sp);
    for (int i = 0; i < v->nsp; i++) { Vector2 p = vm_at(v, v->sp[i][0], v->sp[i][1]); sp[i][0] = p.x, sp[i][1] = p.y; }
    Vector2 h = vm_at(v, v->duel[0], v->duel[1]), j = vm_at(v, v->duel[2], v->duel[3]);
    m->b = b, m->n = n, m->sp = (const float (*)[2])sp, m->ns = v->nsp, m->spawn = (Vector3){h.x, vm_gnd(v, v->duel[0], v->duel[1]), h.y}, m->spawn2 = (Vector3){j.x, vm_gnd(v, v->duel[2], v->duel[3]), j.y};
#undef ALONG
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
    gw = (int)fminf((x1 - gx0) / GC, 4095) + 1, gh = (int)fminf((z1 - gz0) / GC, 4095) + 1; // shortcut: the part of a map beyond 16 km cannot be hit, raise it if somebody brings one
    cellStart = calloc((size_t)gw * gh + 1, sizeof(int)), cellTri = NULL;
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
#include "pieces.h"
#include "nav.h"
static int shotCnt, throwCnt;
static struct { Vector3 eye; float yaw, pitch; int how; } aimed; // your last shot, for the host to judge. how: 0 bullets, 1 the Breaker's slug, 2 a slash, 3 a stab
static int homePg; // the menu: 0 lobby, 1 modes, 2 servers
static Vector3 throwP, throwV; // last grenade you threw, sent to the other players
static int throwT;
static float pinT, relT, jumpT, latT = -9; // the grenade in your hand: pin pulled, button let go; last jump whose pose is not taken yet; when one was taken (0: not)
static float aimS = 1; // how hard the next throw is: 1 left button, 0 right, a half both
static float deadUntil;
typedef struct { Vector3 pos, vel; float yaw, pitch, duck, spd, stepT, ph, rel, throwT, lag, ads; int wep, skin; } Opp;
static Opp opp[NBOT]; // how the whole players among the bots[] stand, look and move: people on a server, the one of Box Fight
static int net_mates(int a, int b), net_test(void);
static int deaths, heads, php = 100; // php: player health in Site Clear
static float msgT = -9, deathT = -9, clearAt;
static Vector3 killerP; // death cam looks here
#define DM_WAIT 1.5f // seconds until you are back in a deathmatch
typedef struct { Vector3 p, v; float t; int type, live, remote; float age; int by, hits; unsigned met; } Nade; // type 0 HE, 1 flash, 2 smoke, 3 molotov, 4 incendiary; remote: somebody else on the server threw it (the host works out its damage); age: how much of its flight is worked out; by: 5v5, who threw it; hits: loud bounces; met: who it has hit
typedef struct { Vector3 p; float t, r, tick; int type, remote, by, nf, dmg; Vector3 f[16]; unsigned out; } Area; // smoke cloud or fire on the ground: its flames, which of them smoke has put out, what the next burn does
#define NNADE 16 // in the air at once, and clouds and fires at once
static Nade nades[NNADE];
typedef struct { int map, type; float x, y, z, yaw, pitch; Vector3 hit; } Lineup; // standing at x, y, z and looking there lands at hit
static Lineup lus[256], luBack; // luBack: where you threw last
static int nlu, luSel = -1, luPathOn = 1, luN, luBackOn;
static Vector3 luPath[330];
static const char *luFile = "lineups.csv";
static void lus_save(void), lus_load(void), lu_go(const Lineup *u), lu_path(Vector3 eye), throw_nade(Vector3 eye, float now), nades_tick(float now, Vector3 eye);
static int nade_sel(int d);
static void nade_take(int type, float now), nade_hand(int l, int r, Vector3 eye, float now, float dt);
static Area areas[NNADE];
static int nadeType, nadeIdx, areaIdx;
static float boomT = -9; // last explosion: fireball
static Vector3 boomP;
static float flashT = -9, flashFull, flashAll, nadeT = -9; // player flashed at, for how long: see flash_len; last throw
static float dmgT = -9, parmor = 100; // damage indicator time; player armor (Kevlar + helmet)
static Vector3 dmgFrom;
static int net_person(int b);
static void host_hurt(int j, int by, int dmg, int head, int gun, float now);
static int net_no(int b);
static void arena_hit(int b, int dmg, int head, Vector3 at, float now), pack_drop(Vector3 p, float now);
static int smoke_blocks(Vector3 a, Vector3 b);
static void nades_shift(float d);
static float protT; // deathmatch spawn protection: bots hold fire until then
static const char *msg = "";
static int gateIn = 1; // standing in a gate: it only takes you once you step in again
static float gateT = -9, doorNear = -9;

static Model barrelM;
static float barrelS = 1, barrelY; // scales the barrel model to 0.93 m tall, lifts its base onto the floor
#include "mapdraw.h"
// ---------- game state ----------
enum { MENU, SETTINGS, COUNTDOWN, PLAY, RESULTS, PAUSE, INVENTORY, DOWNLOADS, PROGRESS };
#define LPRESS (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !uiEat)
static int uiEat, clickHold; // uiEat: screen changed this frame, later widgets ignore the click (DisableCursor warps the mouse onto them). clickHold: the menu click that started play is still held, don't shoot it
enum { T_AIM, T_XH, T_KEYS, T_GAME, T_GUNS, T_FN, T_VIDEO, T_HUD, T_AUDIO, NTAB }; // settings tabs
static int state = MENU, settingsReturn = MENU, pausedFrom = PLAY, tab = 0;
static Vector3 tp[6], trackV;
static float laneV[6], laneT[6]; // Target Switch: speed along each lane, next turn // target positions; tracking velocity
static int alive[6], thp[6], kills, streak, bestStreak, spiderOut, score, hits, shotsFired, lastPts, newBest, skipDelta;
void raw_mouse_grab(void *hwnd); // net.c: Windows raw mouse counts (exact sensitivity, no pointer acceleration)
int raw_mouse_take(float *x, float *y);
static void grab_mouse(void) { DisableCursor(), raw_mouse_grab(GetWindowHandle()); }
static int wep, lastWep = 1, swingHeavy, swingSide = 1; // swingSide 1: from the right. weapon: 0 AK, 1 pistol, 2 knife, 3 AWP, 4 shotgun, 5 grenade. Slots: 1 primary (AK or AWP), 2 pistol (Fortnite: shotgun), 3 knife
#define SLOT2 (FNITE ? 4 : 1) // what slot 2 holds
#define BARE (wep == 2 || wep == 5) // nothing in your hands that shoots
static int scope, sprayN, ammo[6]; // scope: 0 off, 1 / 2 zoom levels
static float boltT, reloadT, lastShotT = -9, fireT, zoomFov; // boltT: sniper, shotgun ready again; reloadT: 0 = not reloading
static Vector2 rc; // recoil in degrees (x right, y up): bullets go here, the view shows a part of it (RVIEW)
// Valorant rifle: Vandal, or Hush (the Phantom's numbers) when the second spray pattern is picked
#define FIRE(type) ((type) > 2)
#define NSLOT(type) ((type) > 3 ? 3 : (type)) // molotov and incendiary share a pocket
static int nade_kind(int slot, int team);
static int gk[6], ownPist; // which gun sits in each slot where you buy them; ownPist: the bought pistol
static const unsigned char PI_KIND[6] = {2, 0, 1, 3, 4, 5}; // inventory item to pistol, and back
static int load_kind(int w) { return w == 0 ? S.recoilPat : w == 1 ? VAL ? PI_KIND[S.pistolModel] : S.pistolModel == 2 : w == 3 && S.sniperModel > 1 ? S.sniperModel - 1 : 0; } // the one from your inventory
static int gkind(int w) { // Valorant has several guns for a slot. Rifle: 0 Vandal, 1 Hush, 2 Stag, 3 Wasp, 4 Mastiff, 5 Gnat, 6 Ram, 7 Tusk, 8 Bastion; pistol: 0 Finch, 1 Sheriff, 2 Moth, 3 Hornet, 4 Rook, 5 Stub; sniper: 1 Kestrel, 2 Lynx; shotgun: 1 Gavel. CS2: rifle 1 M4, pistol 1 Deagle. Grenades: their type
    if (w == 5) return nade_kind(nadeType, 0);
    if (FNITE || (!VAL && w != 1)) return w || S.recoilPat != 1 ? 0 : 1;
    return SHOPS || (S.mode == ARENA && deadUntil) ? gk[w] : load_kind(w);
}
#define GID(w) ((w) + 8 * gkind(w)) // gun number: the slot, and which gun of that slot
static int mag(int w);
static const unsigned char VGUN[20] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 1, 9, 17, 25, 33, 41, 3, 11, 19, 4, 12}; // every gun number of the Valorant style
#define NGUN 65
static const float RELOADS[2][5] = {{2.467f, 2.2f, 0, 3.667f, 4.2f}, {3.067f, 2.2f, 0, 3.667f, 4.2f}}; // AK, M4
#define RELOAD(w) (VAL ? (w) == 4 && FNITE ? 4.2f : VG[gun_i(w)].reload : RELOADS[S.recoilPat][w])
#define ARMOR0 (VAL && !FNITE ? 50 : 100) // heavy shields / Kevlar + helmet / Fortnite shield
static const char *gun_name(int g) { // g: gun number
    int w = g & 7, k = g >> 3;
    if (w == 5) return (const char *[]){"HE GRENADE", "FLASHBANG", "SMOKE GRENADE", "MOLOTOV", "INCENDIARY"}[k];
    return w == 4 ? k ? "GAVEL" : "BREAKER" : w == 3 ? !VAL ? "AWP" : (const char *[]){"HERON", "KESTREL", "LYNX"}[k] : w == 1 ? VAL ? (const char *[]){"FINCH", "SHERIFF", "MOTH", "HORNET", "ROOK", "STUB"}[k] : k ? "DEAGLE" : "PISTOL" : VAL ? (const char *[]){"VANDAL", "HUSH", "STAG", "WASP", "MASTIFF", "GNAT", "RAM", "TUSK", "BASTION"}[k] : S.rifleModel ? "AK-47" : "M4A1";
}
static float cs_fov(void);
static float val_zoom(void), val_run(int scoped);
static float scope_fov(void) { // across the screen. Valorant: 103 degrees divided by the zoom, so 1.25x makes the picture 1.436 times as large (measured in Riot's clips). CS2: 40 and 10 degrees across a 4:3 frame
    return VAL ? 103 / val_zoom() : 2 * atanf(tanf(cs_fov() * DEG2RAD / 2) * tanf((scope == 1 ? 20 : 5) * DEG2RAD)) * RAD2DEG;
}
static float bloom; // pistol: spread grows with fast follow-up shots
#define AMMO (ONMAP || S.mode == SPRAY)
#define MANUAL (wep == 3 ? gkind(3) < 2 : wep == 4 && !gkind(4)) // a bolt or a pump to work after every shot
#define SCOPED (wep == 3 && scope && (gkind(3) || GetTime() >= boltT)) // the Kestrel stays at your eye between shots
#define BOLT (VAL ? 1 / (VLW->rate * (gkind(3) == 1 && scope ? 0.8f : 1)) : 1.455f) // sniper: seconds a shot, Operator 0.6 a second, AWP 41 a minute
static float drawT = -9, swingT = -9; // last weapon switch, last knife attack
#define SWAP 0.06f // Valorant cuts from one weapon to the next and has the new one up within a tenth of a second; here the old one drops out of view in that gap. Firing waits for DEPLOY as before
static float swapT = -9, dropK; // when the old weapon began to drop; how far it is while it is drawn
static float inspT = -9, errSum, aimYaw, aimPitch; // inspect start; pre-aim error sum; view at last kill
static int errN, missN, overN, missR, missLo; // miss analysis
static float yaw, pitch, t0, lastKill, ttkSum, kick, kickSide, hitT = -9, dispScore, spawnT[6], nextT, turnT, fadeT, pausedAt, resultT;
static Vector2 sway;
typedef struct { Vector3 p, v; float life, dust; Color c; } Particle; // dust > 0: a soft puff that grows to that radius, else a spark
typedef struct { Vector3 p, v, ax; float t, spin; int smoke, tink, gun; } Shell; // brass casing kicked out to the right, or a muzzle smoke puff. gun: weapon slot it came from
static Shell shells[24];
static int shellIdx;
static Vector2 punch, punchV; // view punch (deg): the camera jolts up and settles on a spring, aim is untouched
static float vmK, vmKV; // viewmodel recoil spring: gun snaps back into the shoulder and settles
static Particle parts[192];
static int partIdx;
typedef struct { Vector3 p; float t, r; } Pop; // expanding fade-out shell where a target died
static Pop pops[8];
typedef struct { Vector3 a, b; float t; int fin; } Tracer; // fin: the finish that colours it, -1: somebody else's
static Tracer tracers[8];
static int tracerIdx;

// ---------- movement ----------
// Meters (1 Source unit = 0.0254 m). CS2: its console variables. AK 215 u/s, sv_accelerate 5.5, sv_friction 5.2, sv_stopspeed 80, sv_jump_impulse 301.99338, sv_gravity 800.
// Valorant: run speed from the weapon files, stopping times published by Riot (VSTOP), jump 0.91 m high and 0.65 s long as measured from footage.
#define MV (FNITE ? 3 : S.movement || ONMAP || S.mode == COUNTER ? 1 + S.style : 0) // maps always move; Creative: builder preset
typedef struct { float maxSpeed, accel, friction, stopSpeed, jump, gravity, accurate; } Move; // accurate = fraction of max speed. accel: Valorant's in run speeds a second
static const Move MOVES[4] = {{0}, {5.461f, 5.5f, 5.2f, 2.032f, 7.6706f, 20.32f, 0.34f}, {5.4f, 6.6f, 0, 0, 5.6f, 17.2f, 0.28f},
                               {7.31f, 18, 12, 4.9f, 12.2f, 32.5f, 0.3f}}; // builder (Creative): only maxSpeed and accurate are read here, the rest is move_builder
#define BUILDER (MV == 3)
static Vector3 pos, vel; // feet position (y = jump height) and velocity
static float footT, moveFrac, jumpH, duck, walkPh, vmTilt, landT = -9, landV, stamina, jumpBuf = -9; // stamina: CS2 sv_stamina*, 0..80; jumpBuf: time of the last jump press
// jumpH: feet above the floor; walkPh: step phase; vmTilt: strafe lean of the gun
static int airborne;
static float airV, bobK, tiltK; // eased for the gun in your hands (CS2, Fortnite; Valorant: hands_move): rising 1 .. falling -1, how much it bobs, strafe lean
static float tag; // just shot: 1, back to 0 in 0.25 s (Valorant) or 1.5 s (CS2). Hits slow you down in both games
static float mvT, landAt, pressT = -9, duckT = -9, duckSp = 8; // the clock of move_player, and on it: the last landing, jump press and crouch press. duckSp: crouch spam gets slower
static Vector2 landVel;
static int jumpHit, ducked; // jump pressed since the last step; the crouch key is down and counts
static int player_hurt(int dmg, Vector3 from, float now);
static void slab_shot(int blk, int dmg, float now), slab_dmg(int i, int dmg, float now);
static void step_sound(void), land_sound(float hard); // snd.h
static void dm_start(void), dm_shift(float d), dm_fell(int v, int by, int gun, int head, float now), box_reset(void), team_tick(float now), box_tick(float now, float dt, Vector3 eye), edsh_spawn(float now), bot_hit(Bot *b, int dmg, int kind, Vector3 at, Vector3 eye, float now), gates_doors(float now), site_reset(void), arena_reset(void), dm_respawn(void), bomb_plant(float now, Vector3 at), bots_tick(float now, float dt, Vector3 eye);
static void cs_landed(float fall);
static void land(float vy) {
    stamina = VAL ? 0 : fminf(0.05f * -vy / 0.0254f, 80), landAt = mvT, landVel = (Vector2){vel.x, vel.z}; // since January 2026 only the landing slows you, by how hard it was and how long ago; jumping costs nothing
    if (!VAL && !FNITE && vy < -2) cs_landed(-vy / 0.0254f);
    if (vy < -3) landV = Clamp(-vy / 12, 0, 1), landT = (float)GetTime(), land_sound(landV);
}
static struct { float v[256], top, stop; unsigned char on[256]; int n; } spd; // speed graph: share of the run speed, 64 a second. on: 1 shot, 2 shot while moving, 4 in the air; top: when you last ran at full speed, stop: how long the last stop took
static float adsK; // 0 hip .. 1 looking down the sights
static float spring(float x, float to, float *v, float w, float dt) { // to the place without overshooting, with a soft start and end. w: how fast (rad/s), exact at any frame rate
    float d = x - to, e = expf(-w * dt), t = (*v + w * d) * dt;
    return *v = (*v - w * t) * e, to + (d + t) * e;
}
static float sstep(float a, float b, float x) { x = Clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static float land_dip(void) { float k = ((float)GetTime() - landT) / (VHUD ? 0.17f : 0.28f); k = k < 1 ? sinf(powf(k, 0.7f) * PI) : 0; return landV * k * k; } // 0..1, down and back up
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
static float stepLag, stepV; // eyes trail a step-up and catch up, so hurdles don't jolt the view
static void step_ease(float dt) { if (!stepLag) stepV = 0; stepLag = spring(stepLag, 0, &stepV, 17, dt); }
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
static void doors_reset(void) { int was = vdMap == S.siteMap; doors_find(); for (int i = 0; was && i < nslab; i++) nav_near(slab[i].c[0]); vdT[0] = vdT[1] = -9, doors_set(0); }
static float hspeed(void) { return sqrtf(vel.x * vel.x + vel.z * vel.z); }
static float wep_speed(int scoped) { // CS2 run speeds over the AK's 215 u/s: knife 250, pistol 240, Deagle 230, M4 225, AWP 200 (100 scoped)
    if (MV == 2) return BARE ? 1.25f : val_run(scoped); // Valorant over the rifle's 5.4 m/s (80 % of the knife's 6.75): Ghost 85 %, Operator 76 % (72 % scoped), rifles 76 % while aiming
    if (wep == 2) return 1.163f;
    if (MV != 1) return 1;
    if (wep == 5) return 1.1395f; // 245
    return wep == 1 ? gkind(1) ? 1.07f : 1.116f : wep == 3 ? (scoped ? 0.465f : 0.93f) : S.recoilPat ? 1.047f : 1;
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
static int mag(int w) { return w == 2 ? 0 : w == 4 && !VAL ? 5 : VAL ? VG[gun_i(w)].mag : w ? w > 2 ? 5 : gkind(1) ? 7 : 12 : 30; }
static float val_run(int scoped) { return VLW->pace[scoped && VLW->pace[1]] / 0.8f; }
static float val_zoom(void) { return VLW->zoom[scope > 1 && VLW->zoom[1]]; }
static void move_builder(float dt) {
    float now = (float)GetTime();
    Vector3 f = forward_dir(yaw, 0), rt = {-f.z, 0, f.x};
    float fw = (float)(BDOWN(B_FWD) - BDOWN(B_BACK)), sw = (float)(BDOWN(B_RIGHT) - BDOWN(B_LEFT));
    Vector3 wish = Vector3Add(Vector3Scale(f, fw), Vector3Scale(rt, sw));
    float wl = Vector3Length(wish);
    if (wl > 0) wish = Vector3Scale(wish, 1 / wl);
    stamina = 0, step_ease(dt);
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
    vmTilt = Lerp(vmTilt, (vel.x * rt.x + vel.z * rt.z) / MB_WALK, Clamp(dt * 14, 0, 1));
    if (!airborne && moveFrac > 0.6f && !sliding && (footT += dt * hs / 2.2f) > 1) footT = 0, step_sound();
}
static float vstop(float f, int counter) { // Valorant: how fast you lose speed at this part of the run speed (parts a second). Riot's times from a full run to 61 % / 25 % / standing: 55 / 104 / 160 ms with the opposite key, 65 / 110 / 170 without
    static const float V[2][3] = {{6, 8, 4.167f}, {7.091f, 7.347f, 4.464f}};
    return V[counter][f > 0.61f ? 0 : f > 0.25f ? 1 : 2];
}
#define EYE_AT(duck) (EYE * (1 - 0.28f * sstep(0, 1, duck))) // eases into a crouch and out of it
static float eye_y(void) { return EYE_AT(duck) + pos.y - (VHUD ? 0.21f : FNITE ? 0.05f : 0.02f) * land_dip() - stepLag; } // CS2 dips the view by angle instead, see cs_landed
static int ropeOn; // 1 + the rope you hang on
static Vector2 rope_dir(const short *r) { return Vector2Normalize(Vector2Subtract(vm_at(MD->v, r[0] + (abs(r[3]) > 1) * r[3], r[1] + (abs(r[3]) < 2) * r[3]), vm_at(MD->v, r[0], r[1]))); } // towards the ledge
static int zip_ends(Vector3 *a, Vector3 *b) { // where your feet hang at the ends of the zipline. 0: there is none
    const short *z = MD->v && !FNITE && !CUSTOM ? MD->v->zip : 0;
    if (!z || !z[2]) return 0;
    Vector2 p = vm_at(MD->v, z[0], z[1]), q = vm_at(MD->v, z[2], z[3]);
    return *a = (Vector3){p.x, top_at(p.x, p.y, 99, 0) + 0.35f, p.y}, *b = (Vector3){q.x, top_at(q.x, q.y, 99, 0) + 0.35f, q.y}, 1;
}
static float zip_at(Vector3 p, float *u) { // how far feet at p are from hanging on it, 99: no line. u: 0..1 along it
    Vector3 a, b;
    if (!zip_ends(&a, &b)) return 99;
    Vector3 d = Vector3Subtract(b, a);
    return *u = Clamp(Vector3DotProduct(Vector3Subtract(p, a), d) / Vector3DotProduct(d, d), 0, 1), Vector3Distance(p, Vector3Add(a, Vector3Scale(d, *u)));
}
static int on_line(Vector3 p) { // somebody at p can hold on to a rope there
    float u;
    if (zip_at(p, &u) < 2) return 1;
    for (int i = 0; i < NROPE && MD->v; i++) if (MD->v->rope[i][2] && Vector2Distance((Vector2){p.x, p.z}, vm_at(MD->v, MD->v->rope[i][0], MD->v->rope[i][1])) < 1.8f && p.y < MD->v->rope[i][2] / 100.0f + 0.1f) return 1;
    return 0;
}
static int rope_near(void) { // the rope in reach, -1 none
    for (int i = 0; i < NROPE && ONMAP && MD->v && !FNITE && !CUSTOM; i++) {
        const short *r = MD->v->rope[i];
        if (r[2] && pos.y < r[2] / 100.0f - 0.6f && Vector2Distance((Vector2){pos.x, pos.z}, vm_at(MD->v, r[0], r[1])) < 1.4f) return i;
    }
    return -1;
}
#define ZIP_V (9 * WS) // m/s
static int zipOn;
static int zip_move(float dt, int fw, int grab, int jump) { // Use: hang on. Forward takes you the way you look, back the other way, jump lets go. It brakes before the ends. 1: you hang
    Vector3 a, b, f = forward_dir(yaw, 0);
    float u, l, k = zip_at(pos, &u), sp = hspeed();
    if (k > (zipOn ? 3 : 1.6f) || !(zipOn || grab) || !zip_ends(&a, &b)) return zipOn = 0;
    if (!zipOn) step_sound(), sp = 0;
    zipOn = 1, stepLag = 0, l = Vector3Distance(a, b);
    Vector3 d = Vector3Scale(Vector3Subtract(b, a), 1 / l);
    float want = fw * (Vector3DotProduct(f, d) > 0 ? ZIP_V : -ZIP_V), v = copysignf(sp, vel.x * d.x + vel.z * d.z);
    v += Clamp(want - v, -30 * dt, 30 * dt), v = Clamp(v, -sqrtf(30 * u * l) - 1, sqrtf(30 * (1 - u) * l) + 1), u += v * dt / l, vel = Vector3Scale(d, v);
    if (jump || u < 0 || u > 1) { vel.y = jump ? 2.5f : 0; return zipOn = 0; }
    pos = Vector3Add(pos, Vector3Scale(vel, dt)), pos = Vector3Lerp(pos, Vector3Add(a, Vector3Scale(d, u * l)), Clamp(dt * 14, 0, 1));
    if (fw && (footT += dt * 5) > 1) footT = 0, step_sound();
    return 1;
}
static int rope_move(float dt, int up, int grab, int jump, int quiet) { // Use: hold on. Forward and back climb, jump lets go. 1: you hang
    int n = ropeOn ? ropeOn - 1 : grab ? rope_near() : -1;
    if (n < 0 || !MD->v || !MD->v->rope[n][2]) return ropeOn = 0;
    const short *r = MD->v->rope[n];
    Vector2 q = vm_at(MD->v, r[0], r[1]), l = rope_dir(r), at = Vector2Subtract(q, Vector2Scale(l, 0.5f)); // l: towards the ledge
    float top = r[2] / 100.0f, fl = floor_h(at.x, at.y);
    if (Vector2Distance((Vector2){pos.x, pos.z}, at) > 3) return ropeOn = 0; // moved elsewhere: a new round
    if (!ropeOn) step_sound();
    ropeOn = n + 1, stepLag = 0;
    if (jump) { Vector3 f = forward_dir(yaw, 0); vel = (Vector3){f.x * 4, 2.5f, f.z * 4}; return ropeOn = 0; }
    at = Vector2MoveTowards((Vector2){pos.x, pos.z}, at, dt * 6);
    vel = (Vector3){0, up * (quiet ? 2.4f : 4.3f) * WS, 0}, pos = (Vector3){at.x, pos.y + vel.y * dt, at.y};
    if (up && !quiet && (footT += dt * 4.3f / 1.3f) > 1) footT = 0, step_sound();
    if (pos.y >= top) { pos.y = top, vel = (Vector3){l.x * 4.5f, 3, l.y * 4.5f}; return ropeOn = 0; } // over the edge
    if (pos.y <= fl) { pos.y = fl, vel.y = 0; if (up < 0) return ropeOn = 0; }
    return 1;
}
static void move_player(float dt) {
    if (BUILDER) { move_builder(dt); return; }
    Move mw = MOVES[MV], *mv = &mw;
    float ws = WS;
    mw.maxSpeed *= ws, mw.jump *= ws, mw.gravity *= ws;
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
    if (zip_move(dt, BDOWN(B_FWD) - BDOWN(B_BACK), BPRESS(B_USE), pressed)) { airborne = 1, moveFrac = hspeed() / mv->maxSpeed, jumpH = 0, vmTilt *= expf(-8 * dt); return; }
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
    step_ease(dt);
    float wl = Vector3Length(wish), top = mv->maxSpeed * wep_speed(SCOPED || ADS), mod = Lerp(walk ? cs ? 0.52f : 0.56f : 1, cs ? 0.34f : 0.33f, duck), slow = 1 - stamina / 100; // shift = walk; crouching overrides it
    if (cs) top *= (1 - 0.6f * tag) * slow * slow; // a rifle hit leaves 40 % (m_flFlinchVelocityModifierLarge)
    else if (tag > 0) top = Clamp((1 - tag) * 5 * ws, 0.15f * top, top); // the weapon files' tagging curve: up to 5 m/s within 0.25 s, never under 15 %
    tag = fmaxf(0, tag - dt / (cs ? 1.5f : 0.25f));
    if (wl > 0) wish = Vector3Scale(wish, 1 / wl);
    float fl = floor_at(), wishSpeed = top * mod;
    if (cs && pressed && vel.y < 0 && pos.y > fl && pos.y - fl < 0.0508f) land(vel.y), pos.y = fl, vel.y = 0; // within 2 units of the floor counts as landed
    int ground = pos.y <= fl + 0.001f && vel.y <= 0;
    if (ground && jumpBuf > landAt - 0.0039f) { // sv_bhop_time_window: a press within 3.9 ms of a landing faster than your run speed is a bunny hop and keeps that speed. Any other waits for the next 1/64 s tick
        int hop = cs && jumpBuf - landAt < 0.0039f && Vector2Length(landVel) > top;
        if (hop) vel.x = landVel.x, vel.z = landVel.y;
        if (hop || !cs || mvT - landAt >= 1 / 64.0f) {
            vel.y = mv->jump * (cs ? 1 - stamina / 100 : 1), ground = 0, jumpBuf = -9, jumpT = (float)GetTime();
            float k = cs ? 7.264f / fmaxf(hspeed(), 0.01f) : 1; // never over 286 units a second out of a jump
            if (k < 1) vel.x *= k, vel.z *= k;
        }
    }
    if (ground && !cs) { // Valorant: towards the speed you ask for at a set rate, no slope to coast down
        Vector2 v = {vel.x, vel.z}, to = {wish.x * wishSpeed * (wl > 0), wish.z * wishSpeed * (wl > 0)};
        float run = mv->maxSpeed * wep_speed(SCOPED || ADS), sp = Vector2Length(v), along = v.x * to.x + v.y * to.y;
        v = Vector2MoveTowards(v, to, dt * (wl > 0 && along >= 0 && sp <= wishSpeed + 0.01f ? mv->accel * run - 5.5f * (Vector2Length(to) - Vector2Distance(v, to)) : run * vstop(sp / run, wl > 0 && along < 0))); // quick at first, less and less towards the full speed: half of it after 0.1 s, all after 0.33 s, measured from footage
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
    if (!airborne) walkPh += dt * hs / ws * 1.5f; // bob only on the ground
    vmTilt = Lerp(vmTilt, (vel.x * rt.x + vel.z * rt.z) / mv->maxSpeed, Clamp(dt * 14, 0, 1));
    if (!airborne && hs > 0.6f * mv->maxSpeed * wep_speed(SCOPED || ADS) && (footT += dt * hs / ws / (cs ? 1.64f : 2.2f)) > 1) footT = 0, step_sound(); // walking (shift) is silent. CS2: a step every 0.3 s at full speed
}
// Weapon models, embedded in the exe. raylib has no load-from-memory for models, so its file callback serves the bytes.
static Vector3 magOff, magRot; // reload pose: magazine offset, rotation (deg about its front lip); zero = in place
static float boltZ, boltR, cylO; // bolt or slide: pulled back (units), bolt handle turned up (deg). Revolver: hammer 0..1, cylinder turned (deg), cylO: swung out 0..1
enum { WP_PISTOL, WP_AK, WP_M4, WP_AWP, WP_VANDAL, WP_HUSH, WP_MOTH, WP_HERON, WP_PUMP, WP_SHERIFF, WP_WASP, WP_KESTREL, WP_STAG, WP_DEAGLE, WP_FINCH, WP_HORNET, WP_ROOK, WP_STUB, WP_GNAT, WP_MASTIFF, WP_BASTION, WP_RAM, WP_TUSK, WP_GAVEL, WP_LYNX, WP_KNIFE, WP_HE = WP_KNIFE + 5, NWP = WP_HE + 5 }; // knives follow in S.knife order, grenades by type. Parts (meshes): 0 body, 1 magazine (shotgun: a shell), 2 bolt (pistols: silencer, shotgun: pump), 3 pistol slide (revolver: 1 speedloader, 2 hammer, 3 cylinder; Stub: 1 shells, 2 hammers, 3 barrels; Lynx: 1 rounds, 2 barrels); butterfly: handle, blade, latch. Grenades: 1 pin (molotov: lighter), 2 lever
#include "snd.h"
static Model wpModel[NWP], handM, botM; // rigged hand; bot body
static BoundingBox wpBox[NWP][4]; // per part
#define RIFLE wp_of(0, 0) // what bots hold
#define PIST(mi) ((mi) == WP_PISTOL || (mi) == WP_MOTH || (mi) == WP_SHERIFF || ((mi) >= WP_DEAGLE && (mi) <= WP_STUB))
#define BRK(mi) ((mi) == WP_STUB || (mi) == WP_LYNX) // two barrels that tip down to load
#define SNIP(mi) ((mi) == WP_AWP || (mi) == WP_HERON || (mi) == WP_KESTREL)
#define GUN_PARTS(mi) ((mi) == WP_PISTOL && S.pistolModel ? 11 : (mi) == WP_SHERIFF || BRK(mi) ? 13 : 15) // no silencer; the speedloader shows only in the hand
static int wp_of(int g, int knife) { // the model of a gun number
    int w = g & 7, k = g >> 3;
    return w == 0 ? VAL ? (int[]){WP_VANDAL, WP_HUSH, WP_STAG, WP_WASP, WP_MASTIFF, WP_GNAT, WP_RAM, WP_TUSK, WP_BASTION}[k] : S.rifleModel ? WP_AK : WP_M4 : w == 1 ? VAL ? (int[]){WP_FINCH, WP_SHERIFF, WP_MOTH, WP_HORNET, WP_ROOK, WP_STUB}[k] : k ? WP_DEAGLE : WP_PISTOL : w == 2 ? WP_KNIFE + knife : w == 5 ? WP_HE + k : w == 3 ? !VAL ? WP_AWP : (int[]){WP_HERON, WP_KESTREL, WP_LYNX}[k] : k ? WP_GAVEL : WP_PUMP;
}
static ModelAnimation *botA;
static int botAN, bArm[2][3] = {{-1, -1, -1}, {-1, -1, -1}}; // [right, left][upper arm, forearm, hand]
static Transform botPose[128];
static int bone_under(int j, int root) { // j is root or one of its descendants
    for (; j >= 0; j = botM.bones[j].parent) if (j == root) return 1;
    return 0;
}
static Model solM; // the players, same skeleton as the simple figure of the Minimal quality
static Model plM; // player.glb, out of another game: same skeleton again
#define IMPORTED (S.customBody && plM.meshCount)
#define SOLDIER (!IMPORTED && S.quality && solM.meshCount)
static void bot_bones(void) { Transform *p = botPose; UpdateModelAnimationBones(IMPORTED ? plM : SOLDIER ? solM : botM, (ModelAnimation){botM.boneCount, 1, botM.bones, &p}, 0); } // botPose to the shader
static const unsigned char *embedP;
static int embedN;
static unsigned char *embed_file(const char *name, int *size) {
    (void)name;
    unsigned char *d = RL_MALLOC(embedN);
    memcpy(d, embedP, embedN), *size = embedN;
    return d;
}
static const char *plMsg = "Get one with Downloads > From your games";
static void load_player(void) { // the imported player and how everybody moves. After load_weapons, before body_init
    if (plM.meshCount) UnloadModel(plM), plM = (Model){0};
    if (botA) UnloadModelAnimations(botA, botAN), botA = NULL;
    if (S.customBody && FileExists("player.glb")) {
        plM = LoadModel("player.glb"), botA = LoadModelAnimations("player.glb", &botAN);
        if (plM.meshCount && plM.boneCount == botM.boneCount && botAN && botA[0].boneCount == botM.boneCount) {
            for (int i = 0; i < plM.materialCount; i++) {
                Texture *t = &plM.materials[i].maps[MATERIAL_MAP_ALBEDO].texture;
                plM.materials[i].shader = sh;
                if (t->id && t->id != rlGetTextureIdDefault()) GenTextureMipmaps(t), SetTextureFilter(*t, TEXTURE_FILTER_ANISOTROPIC_8X);
            }
            plMsg = "Using player.glb";
            return;
        }
        if (botA) UnloadModelAnimations(botA, botAN);
        UnloadModel(plM), plM = (Model){0}, plMsg = "player.glb has another skeleton";
    }
    embedP = md_bot, embedN = (int)(md_bot_end - md_bot);
    SetLoadFileDataCallback(embed_file), botA = LoadModelAnimations("bot.glb", &botAN), SetLoadFileDataCallback(NULL);
}
static void load_weapons(void) {
    embedP = md_hands, embedN = (int)(md_hands_end - md_hands);
    SetLoadFileDataCallback(embed_file);
    handM = LoadModel("hands.glb");
    embedP = md_bot, embedN = (int)(md_bot_end - md_bot);
    botM = LoadModel("bot.glb");
    SetLoadFileDataCallback(NULL);
    for (int m = 0; m < botM.materialCount; m++) botM.materials[m].shader = sh;
    static const char *an[3] = {"DEF-upper_arm", "DEF-forearm", "DEF-hand"};
    for (int i = 0; i < botM.boneCount; i++) {
        for (int s = 0; s < 2; s++)
            for (int k = 0; k < 3; k++) if (!strcmp(botM.bones[i].name, TextFormat("%s.%c", an[k], s ? 'L' : 'R'))) bArm[s][k] = i;
    }
    for (int m = 0; m < handM.materialCount; m++) {
        MaterialMap *mp = handM.materials[m].maps;
        handM.materials[m].shader = sh;
        mp[MATERIAL_MAP_METALNESS] = mp[MATERIAL_MAP_OCCLUSION], mp[MATERIAL_MAP_OCCLUSION] = (MaterialMap){0}; // the mask goes to the shader's texture1
        for (int k = 0; k < 3; k++) if (mp[k].texture.id > 1) GenTextureMipmaps(&mp[k].texture), SetTextureFilter(mp[k].texture, TEXTURE_FILTER_ANISOTROPIC_8X);
    }
    const unsigned char *b[NWP] = {wp_pistol, wp_ak47, wp_m4, wp_awp, wp_vandal, wp_hush, wp_moth, wp_heron, wp_breaker, wp_sheriff, wp_wasp, wp_kestrel, wp_stag, wp_deagle, wp_finch, wp_hornet, wp_rook, wp_stub, wp_gnat, wp_mastiff, wp_bastion, wp_ram, wp_tusk, wp_gavel, wp_lynx, wp_karambit, wp_butterfly, wp_bayonet, wp_dagger, wp_kukri, wp_he, wp_flash, wp_smoke, wp_molotov, wp_incend}, *e[NWP] = {wp_pistol_end, wp_ak47_end, wp_m4_end, wp_awp_end, wp_vandal_end, wp_hush_end, wp_moth_end, wp_heron_end, wp_breaker_end, wp_sheriff_end, wp_wasp_end, wp_kestrel_end, wp_stag_end, wp_deagle_end, wp_finch_end, wp_hornet_end, wp_rook_end, wp_stub_end, wp_gnat_end, wp_mastiff_end, wp_bastion_end, wp_ram_end, wp_tusk_end, wp_gavel_end, wp_lynx_end, wp_karambit_end, wp_butterfly_end, wp_bayonet_end, wp_dagger_end, wp_kukri_end, wp_he_end, wp_flash_end, wp_smoke_end, wp_molotov_end, wp_incend_end};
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
static void build_sound(Vector3 p), build_tick(void), play_hit(void); // below the sound setup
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
static float turn_k(void) { // times the hip sensitivity
    if (!SCOPED && !ADS) return !FNITE ? 1 : editI >= 0 ? S.sensE : buildP >= 0 ? S.sensB : 1;
    if (FNITE) return tanf(scope_fov() * DEG2RAD / 2) / tanf(FOV * DEG2RAD / 2); // the same distance on screen per count
    return VAL ? (ADS ? S.sensA : S.sensS) / val_zoom() : scope == 1 ? 4 / 9.0f : 1 / 9.0f; // Valorant: by the zoom, so 1:1 on screen is 0.87 for the rifles and 0.747 for the Operator. CS2: by the zoom angle over 90 (zoom_sensitivity_ratio 1)
}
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
    Ray v = view_ray((Vector3){pos.x, pos.y + EYE_AT(duck), pos.z});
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
    play_hit();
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
    if (e < SPOT) hits++, streak++, bestStreak = streak > bestStreak ? streak : bestStreak, hitT = now, play_hit();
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
    float f = hspeed() / (TOPV * wep_speed(0));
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
#define MATES(i, j) (S.mode == TAC ? TEAM(i) == TEAM(j) : S.mode == ARENA && net_mates(i, j))
typedef struct {
    Vector3 eye, v, push, at, look, hold; // push: side steps, on top of the way. at: where the other team saw it last. look: turned to until lookT. hold: the angle it watches
    float yaw, pitch, seenT, lookT, fireT, goT, loadT, tossT; // loadT: reloading until then. tossT: threw a grenade of type toss
    int toss;
    int up, gun, armor, nade[4], money, k, d, a, hurt, tgt, burst, job, stand, miss, post, rk, sc, shots, hum, use, nShot, nThrow, killBy, killGun, killHead, ask, given; Nade thr; // ask: 1 + the gun they want a mate to buy, given: they got one this round. hum: a person at another computer plays it, their gun, armor and money are copies of their Kit, use: who holds the Use key. nShot, nThrow, thr, kill*: what the host tells the others about a bot: shots and throws so far, the last throw, who killed it. rk: kills this round, sc: combat score of the match. shots: gone from the magazine. gun: weapon number. hurt: a bit for everyone who hit it (assists). job: attack: which way in, defence: which site. miss: grenades it found no throw for
} Plr;
static Plr pl[10];
#define HOST (netOn && netHost)
enum { EV_BUY, EV_SELL, EV_TAKE, EV_LAY, EV_TREAT, EV_DOOR, EV_HIT }; // what a guest did that the host has to agree to. a, b: shop number; drop number; gun, 255 the bomb; player number and gun; door; stone and damage
#define NEV 8 // in every packet: each one is sent until seven others came after it
typedef struct { unsigned char what, a, b; } Ev;
static Ev evs[NEV];
static unsigned char nEv;
static void ev_add(int what, int a, int b) { if (netOn && !netHost) evs[nEv++ % NEV] = (Ev){what, a, b}; }
#define GUEST (netOn && !netHost) // on somebody else's server: its host plays the bots and the rounds
#define AFAR(i) (netWins && (GUEST || pl[(i)].hum)) // bots[i] is moved by another computer
#define BOTUP(i, t) (TEAM(i) == (t) && bots[i].hp > 0 && !pl[i].hum) // a bot of team t that is still up
static struct { int atk, carry, who, on, half, spec, shots, pick, ask, by, gun, lost[2]; float live, prog, dropT, beep, specT, steps, sayT; int bars, clutch[2], worth[2], callBy; const char *call; char los[10][10]; } tac; // bars: the barriers of the buy phase stand. atk: the attacking team. carry: who has the bomb, -1 nobody. who: plants or defuses, prog 0..1. live: the round starts. spec: the mate you watch. pick: weapon at your feet. ask: 1 + the gun you want a mate to buy. by, gun: what killed you
#define SPEC ((S.mode == TAC || S.mode == ARENA) && tac.spec >= 0) // you watch a mate: the view, the health and the weapon are theirs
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
static float dm_duck(int i);
static Vector3 bot_head(const Bot *b, float now) { // strafes across your line of sight
    if (FOE || S.mode == TAC) return (Vector3){b->p.x, b->p.y + EYE_AT(opp[b - bots].duck), b->p.z};
    if (S.mode == DM) return (Vector3){b->p.x, b->p.y + EYE_AT(dm_duck(b - bots)), b->p.z};
    Vector3 d = Vector3Normalize((Vector3){pos.x - b->p.x, 0, pos.z - b->p.z});
    float o = bot_strafe(b, now);
    return (Vector3){b->p.x - d.z * o, b->p.y + EYE, b->p.z + d.x * o};
}
static Vector3 body_mid(int i, float now);
static void foe_trace(int i, int g, Vector3 h, Vector3 b, float now);
static int body_ray(Ray ray, Vector3 h, Vector3 m, float fat, float *best) { // somebody with their head at h and the middle of the body under m: 1 head, 0 body, -1 missed or behind *best
    int r = -1;
    RayCollision rh = GetRayCollisionSphere(ray, h, 0.3f + fat), rb = GetRayCollisionBox(ray, (BoundingBox){{m.x - 0.42f - fat, h.y - EYE, m.z - 0.42f - fat}, {m.x + 0.42f + fat, h.y - 0.3f, m.z + 0.42f + fat}});
    if (rh.hit && rh.distance < *best) *best = rh.distance, r = 1;
    if (rb.hit && rb.distance < *best) *best = rb.distance, r = 0;
    return r;
}
static int gun_dmg(int g, int part, float d) { // a bullet of gun number g at d metres. part: 0 head, 1 body, 2 leg
    int w = g & 7;
    if (!VAL) return !part ? w == 1 && g < 8 ? 90 : 150 : w == 3 ? 150 : w == 1 && g > 7 ? 49 : 34; // CS2 helmets: a pistol head shot leaves 10 hp, the Deagle's does not (53 x 3.9 x 0.93), its body shot does 49
    int raw = val_dmg(vg_of(g), d, part);
    return S.mode == TAC ? raw : (raw * 2 + 2) / 3; // 5v5 has real shields; elsewhere against 150 (100 health + 50 shield), scaled to the bots' 100 hp and rounded up
}
static int bot_ray(Ray ray, float now, float *best, int *head) { // nearest living bot closer than *best, -1 none
    int bi = -1;
    for (int i = 0; i < NBOT; i++) {
        if (bots[i].hp <= 0 || MATES(ME, i)) continue; // no friendly fire: bullets pass your team
        Vector3 h = bot_head(&bots[i], now);
        int r = body_ray(ray, h, Vector3Add(h, body_mid(i, now)), 0, best); // they bend forward: the box goes where you see the body
        if (r >= 0) bi = i, *head = r;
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
static float bot_rt(int i) { int l = bot_lv(i); return l == 0 ? 0.75f + frand() * 0.3f : l == 2 ? 0.25f + frand() * 0.15f : 0.45f + frand() * 0.3f; } // easy, normal, hard
static Vector3 bombP;
// Bomb Plant economy, CS-style: start $800, +$300 a kill, +$3500 a won round, +$1900 a lost one. Dying loses what you bought
static int money = 800, ownGun = -1, ownArmor, nadeCnt[4], buyOpen; // ownGun: gun number of the bought primary, -1 none; ownArmor: points
static unsigned bought; // what you bought this round, by shop number: that much can go back
static float roundT; // when this bomb round started: buying is open for 20 s
#define PRIM (SHOPS ? (ownGun < 0 ? -1 : ownGun & 7) : S.gun == 1 && !HOLDFIRE && S.mode != SPRAY ? 3 : 0) // primary weapon; Bomb Plant: what you bought, -1 none
static const int PRICES[2][7] = {{2700, 4750, 1000, 300, 200, 300, 400}, {2900, 4700, 1000, 300, 200, 300, 400}}; // rifle, sniper, kevlar + helmet, HE, flash, smoke, molotov
#define PRICE PRICES[S.style]
typedef struct { const char *name; int price, gun, armor, nade, col; } Ware; // gun: gun number or -1; armor: points; nade: 1 + the type; col: column of the menu
static const Ware SHOP_CS[8] = {{0, 2700, 0}, {0, 4750, 3}, {"Kevlar + Helmet", 1000, -1, 100, 0, 1}, {"HE Grenade", 300, -1, 0, 1, 2}, {"Flashbang", 200, -1, 0, 2, 2}, {"Smoke Grenade", 300, -1, 0, 3, 2}, {"Molotov", 400, -1, 0, 4, 2}, {0, 700, 9, 0, 0, 3}},
    SHOP_VAL[] = {{0, 0, 1}, {0, 300, 41}, {0, 450, 25}, {0, 500, 17}, {0, 600, 33}, {0, 800, 9}, {0, 1100, 40, 0, 0, 1}, {0, 1600, 24, 0, 0, 1}, {0, 850, 4, 0, 0, 1}, {0, 1850, 12, 0, 0, 1}, {0, 2050, 32, 0, 0, 2}, {0, 2250, 16, 0, 0, 2}, {0, 2900, 8, 0, 0, 2}, {0, 2900, 0, 0, 0, 2}, {0, 2900, 64, 0, 0, 2},
        {0, 950, 11, 0, 0, 3}, {0, 2400, 19, 0, 0, 3}, {0, 4700, 3, 0, 0, 3}, {0, 1600, 48, 0, 0, 3}, {0, 3200, 56, 0, 0, 3}, {"Light Shields", 400, -1, 25, 0, 4}, {"Heavy Shields", 1000, -1, 50, 0, 4}, {"Frag", 300, -1, 0, 1, 5}, {"Flash", 200, -1, 0, 2, 5}, {"Smoke", 300, -1, 0, 3, 5}, {"Molotov", 400, -1, 0, 4, 5}};
#define SHOP (VAL ? SHOP_VAL : SHOP_CS)
#define NSHOP (VAL ? NA(SHOP_VAL) : 8)
static int gun_price(int g) { for (int i = 0; i < NSHOP; i++) if (SHOP[i].gun == g) return SHOP[i].price; return 0; }
#define MY_GUN (ownGun >= 0 ? ownGun : 1 + 8 * ownPist)
static void own_gun(int g) { if ((g & 7) == 1) ownPist = g >> 3; else ownGun = g; gk[g & 7] = g >> 3; } // it takes the place of what was in that slot
static void own_none(void) { ownGun = -1, ownPist = ownArmor = gk[1] = 0, memset(nadeCnt, 0, sizeof nadeCnt); }
#define BURN_CT (nade_kind(3, 0) == 4) // your side carries incendiaries, a hundred more than a molotov
#define COST(i) cost(i, BURN_CT)
static const char *buy_name(int i) { return SHOP[i].nade == 4 && BURN_CT ? "Incendiary" : SHOP[i].name ? SHOP[i].name : gun_name(SHOP[i].gun); }
#define CASH (VAL ? "%d cr" : "$%d")
typedef struct { int money, gun, pist, vest, nade[4]; float armor; unsigned bought; } Kit; // what somebody owns, the names as above. The host keeps one for every guest, with the same rules
static Kit my_kit(void) { return (Kit){money, ownGun, ownPist, ownArmor, {nadeCnt[0], nadeCnt[1], nadeCnt[2], nadeCnt[3]}, parmor, bought}; }
static void kit_use(const Kit *k) { money = k->money, ownGun = k->gun, ownPist = gk[1] = k->pist, ownArmor = k->vest, parmor = k->armor, bought = k->bought, memcpy(nadeCnt, k->nade, sizeof nadeCnt); if (ownGun >= 0) gk[ownGun & 7] = ownGun >> 3; }
static void kit_none(Kit *k) { *k = (Kit){.money = k->money, .gun = -1}; }
static void kit_round(Kit *k) { if (VAL && k->vest) k->vest = (int)k->armor; k->armor = k->vest, k->bought = 0; } // the next round: what the last one left of the armor
static int cost(int i, int ct) { return SHOP[i].price + 100 * (SHOP[i].nade == 4 && ct); } // ct: their side carries incendiaries
static int swaps(const Kit *o, int i) { // Valorant: what they bought this round and would lose by buying i. It is paid back
    for (int k = 0; VAL && k < NSHOP; k++) if (k != i && o->bought >> k & 1 && (SHOP[i].gun >= 0 ? SHOP[k].gun >= 0 && ((SHOP[k].gun & 7) == 1) == ((SHOP[i].gun & 7) == 1) : SHOP[i].armor && SHOP[k].armor)) return k;
    return -1;
}
#define BUY_T (VAL && S.mode == TAC ? FREEZE : 20.0f) // seconds to buy
static int kit_ok(const Kit *o, int i, int ct) { // 0 can buy, 1 owned / at the limit, 2 too poor
    const Ware *w = &SHOP[i];
    const int *c = o->nade;
    int got = w->gun >= 0 ? w->gun == o->gun || w->gun == 1 + 8 * o->pist : w->armor ? VAL ? o->armor >= w->armor : o->vest : c[w->nade - 1] >= (w->nade == 2 ? 2 : 1) || c[0] + c[1] + c[2] + c[3] > 3, k = swaps(o, i); // CS limits: 2 flashes, 1 of the rest, 4 in all
    return got ? 1 : o->money + (k < 0 ? 0 : cost(k, ct)) < cost(i, ct) ? 2 : 0;
}
static int buy_ok(int i) { if (S.mode == DM) return SHOP[i].gun == ownGun || SHOP[i].gun == 1 + 8 * ownPist; Kit k = my_kit(); return kit_ok(&k, i, BURN_CT); }
static int kit_sell(Kit *o, int i, int ct) { // Valorant: what was bought this round goes back for its price. 1: done
    if (!VAL || i >= NSHOP || !(o->bought >> i & 1) || !SHOP[i].price) return 0;
    const Ware *w = &SHOP[i];
    if (w->gun >= 0 && (w->gun & 7) == 1) { if (w->gun != 1 + 8 * o->pist) return 0; o->pist = 0; }
    else if (w->gun >= 0) { if (w->gun != o->gun) return 0; o->gun = -1; }
    else if (w->armor) { if (o->vest != w->armor) return 0; o->armor = o->vest = 0; }
    else if (!o->nade[w->nade - 1]) return 0;
    else o->nade[w->nade - 1]--;
    o->money += cost(i, ct), o->bought &= ~(w->nade && o->nade[w->nade - 1] ? 0 : 1u << i);
    return 1;
}
static void kit_gun(Kit *o, int g) { if ((g & 7) == 1) o->pist = g >> 3; else o->gun = g; }
static int kit_buy(Kit *o, int i, int ct) {
    if (i >= NSHOP || kit_ok(o, i, ct)) return 0;
    const Ware *w = &SHOP[i];
    int k = swaps(o, i);
    if (k >= 0) kit_sell(o, k, ct);
    o->money -= cost(i, ct), o->bought |= 1u << i;
    if (w->gun >= 0) kit_gun(o, w->gun);
    if (w->armor) o->armor = o->vest = w->armor;
    if (w->nade) o->nade[w->nade - 1]++;
    return 1;
}
static int kit_lose(Kit *o, int g) { // a dropped gun; no money back for it. 0: they do not have it
    if (g == 1 + 8 * o->pist && o->pist) o->pist = 0; else if (g >= 0 && g == o->gun) o->gun = -1; else return 0;
    for (int k = 0; VAL && k < NSHOP; k++) if (SHOP[k].gun == g) o->bought &= ~(1u << k);
    return 1;
}
#define KIT_BEST(k) ((k)->gun >= 0 ? (k)->gun : 1 + 8 * (k)->pist)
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
    play(fxS[won ? FX_WIN : FX_LOSE]), mt.you += won, mt.them += !won, mt.won = won, mt.why = why, mt.over = fmaxf(now + 3.5f, deadUntil), score += won ? 500 : 0, buyOpen = 0, msgT = -9;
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
    if (BUYS) { Kit k = my_kit(); kit_round(&k), kit_use(&k), doors_reset(); }
    clearAt = 0, php = 100, parmor = ARMOR0;
    memset(nades, 0, sizeof nades), memset(areas, 0, sizeof areas);
    if (BUYS && ownGun >= 0) gk[ownGun & 7] = ownGun >> 3; // watching a mate may have changed them
    if (BUYS) gk[1] = ownPist, roundT = (float)GetTime(), buyOpen = 0, parmor = ownArmor, wep = PRIM >= 0 ? PRIM : 1, lastWep = 2, drawT = roundT;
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
            bots[nb] = (Bot){b, 100, 0, bot_rt(nb), frand() * 6}, nb++, c = Vector3Add(c, b);
        }
        for (int i = nb; i < NBOT; i++) bots[i] = (Bot){0}; // unused slot: dead, no corpse
        c = Vector3Scale(c, 1.0f / (nb ? nb : 1));
        pos = sp, vel = (Vector3){0, 0, 0}, pitch = 0, lastKill = (float)GetTime();
        yaw = atan2f(c.x - sp.x, -(c.z - sp.z)) * RAD2DEG; // face the bots' side of the map
        return;
    }
    if (S.mode == RANGE) { memset(bots, 0, sizeof bots), bombT = plantP = 0, range_start(); return; }
    if (S.mode == TAC) {
        bombT = plantP = 0, tac_round((float)GetTime());
        return;
    }
    siteI = MD->v ? (siteI + 1) % NSITE : 0; // another site every time
    int s0 = SP0, ns = SPN, idx[ns], nb = S.mode == LINEUP ? 0 : S.mode == MATCH ? 2 + S.botLevel : S.mode == PREFIRE ? ns : 4; // prefire: every spot
    for (int i = 0; i < ns; i++) idx[i] = i;
    memset(bots, 0, sizeof bots), bombT = plantP = 0;
    for (int i = 0; i < nb; i++) {
        int j = GetRandomValue(i % ns, ns - 1), t = idx[i % ns];
        idx[i % ns] = idx[j], idx[j] = t;
        bots[i] = (Bot){spot_at(s0 + idx[i % ns]), 100, 0, S.mode == PREFIRE ? bot_rt(i) + 0.25f : bot_rt(i), frand() * 6};
        bots[i].walk = S.mode == SOUND;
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
    if (S.mode == DM) dm_start(), dm_respawn();
}
static float ang_to(Vector3 from, Vector3 to) { return acosf(Clamp(Vector3DotProduct(forward_dir(yaw, pitch), Vector3Normalize(Vector3Subtract(to, from))), -1, 1)) * RAD2DEG; }
typedef struct { float t, err; int head, gun, by, who; } Feed; // by, who: 5v5, players
static Feed feed[4];
static int nfeed;
static float bot_react(const Bot *b, Vector3 h, Vector3 eye) { return b->react + Vector3Distance(h, eye) * 0.025f + (b->walk ? 0.2f : 0); } // slower at range: 17 m adds ~0.4 s

static int histN; // last 30 rounds of this mode from history.csv: score, accuracy
static float histS[30], histA[30];
static float level(int mode, float sc, float secs) { return RANK_REF[mode] ? 100 * sqrtf(Clamp(sc / secs / RANK_REF[mode], 0, 1)) : 0; } // 0..100: points per second vs the mode's top level
static float roundS; // how long the last round was: a deathmatch ends early with the last kill
static const char *rank_of(float lv) { return RANKS[(int)(0.1799f * lv)]; }
static const char *rank_name(int mode, int score) {
    if (!RANK_REF[mode] || score <= 0) return "";
    int m = S.mode;
    S.mode = mode;
    float secs = mode == DM && roundS ? roundS : RLEN;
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
    if (m != S.mode || (!ROUNDS && !(m == DM && VAL) && fabsf(secs - RLEN) > 1)) return; // graph: same mode, same round length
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
    memset(nades, 0, sizeof nades), memset(areas, 0, sizeof areas), flashT = dmgT = -9, parmor = ARMOR0;
    memset(parts, 0, sizeof parts), memset(decals, 0, sizeof decals), memset(pops, 0, sizeof pops), memset(tracers, 0, sizeof tracers), memset(shells, 0, sizeof shells), punch = punchV = (Vector2){0, 0}, vmK = vmKV = 0;
    pos = vel = (Vector3){0, 0, 0}, shotsMoving = 0, moveFrac = 0, jumpH = duck = stamina = deadUntil = hurdleT = sliding = 0, tag = 0, sprintSt = 100, airborne = 0, vmTilt = 0, landT = jumpBuf = splatT = -9, deaths = heads = 0, msgT = deathT = -9;
    if (S.mode == DM) buyOpen = 0, own_gun(S.gun == 1 ? 3 + 8 * load_kind(3) : 8 * load_kind(0)), own_gun(1 + 8 * load_kind(1));
    wep = BUYS ? 0 : PRIM, lastWep = SLOT2, drawT = now, swingT = -9, scope = 0, boltT = reloadT = 0, gun_reset(), memset(&spd, 0, sizeof spd);
    for (int i = 0; i < 5; i++) ammo[i] = mag(i);
    pinT = relT = jumpT = 0, latT = -9, nadeType = NSLOT(nadeType);
    if (S.mode == LINEUP) lus_load(), luBackOn = 0, wep = 5;
    if (BUYS) money = 800, own_none(), memset(&mt, 0, sizeof mt), memset(tb, 0, sizeof tb);
    for (int i = 0; i < 4; i++) tb[i].money = 800;
    php = 100, memset(bots, 0, sizeof bots); // nobody left over from the last mode
    if (S.mode == TAC) memset(opp, 0, sizeof opp);
    if (BOTS) site_reset();
    doors_reset(), gateIn = 1;
    if (S.mode == ARENA) arena_reset();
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
    float d = netOn ? 0 : (float)GetTime() - pausedAt; // shift all timers by the paused time; a server does not wait for you
    t0 += d, lastKill += d, nextT += d, turnT += d, skipDelta = 1;
    for (int i = 0; i < 6; i++) spawnT[i] += d, laneT[i] += d;
    if (clearAt) clearAt += d;
    if (mt.over) mt.over += d;
    tm.t += d, tm.go += d, tac_shift(d), dm_shift(d);
    if (cst.stop) cst.stop += d;
    if (cst.pend) cst.pend += d;
    boltT += d, drawT += d, swingT += d, inspT += d, lastShotT += d, splatT += d;
    for (int i = 0; i < npc; i++) pcs[i].t += d, pcs[i].die += pcs[i].die ? d : 0; // building up, falling down
    if (bombT) bombT += d;
    roundT += d, protT += d, nadeT += d, latT += d, pinT += pinT ? d : 0, relT += relT ? d : 0, jumpT += jumpT ? d : 0, reloadT += reloadT ? d : 0;
    nades_shift(d);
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

// Custom models: first of these files found next to the exe (rifle slot, sniper slot, then any pistol and any knife). Formats are the ones raylib loads.
static const char *CUSTOM_FILES[4][6] = {{"gun.glb", "gun.gltf", "gun.obj", "gun.iqm", "gun.m3d", "gun.vox"}, {"sniper.glb", "sniper.gltf", "sniper.obj", "sniper.iqm", "sniper.m3d", "sniper.vox"},
    {"pistol.glb", "pistol.gltf", "pistol.obj", "pistol.iqm", "pistol.m3d", "pistol.vox"}, {"knife.glb", "knife.gltf", "knife.obj", "knife.iqm", "knife.m3d", "knife.vox"}};
static Model ownM[4];
static BoundingBox ownBox[4]; // as fitted
static char usePath[3][192]; // gun, sniper, map picked in Downloads (downloads/active.txt); tried before the files next to the exe
static float ownEm[4][64]; // per raylib material: 1 = glows
static const char *ownName[4], *ownErr[4];
#define OWN_PISTOL (S.ownPistol && ownName[2] && !preview) // the loadout and the HUD show the built-in one
#define OWN_KNIFE (S.ownKnife && ownName[3] && !preview)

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
        sc *= S.mapScale; // user multiplier, Game tab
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
static Matrix turn_mtx(int k) { return MatrixMultiply(MatrixRotateY(S.turn[k] & 1 ? PI : 0), MatrixRotateZ(S.turn[k] & 2 ? PI : 0)); }
static BoundingBox own_box(int k, float from) { // of what lies behind from
    BoundingBox b = {{9, 9, 9}, {-9, -9, -9}};
    for (int i = 0; i < ownM[k].meshCount; i++)
        for (int v = 0; v < ownM[k].meshes[i].vertexCount; v++) {
            Vector3 p = Vector3Transform(((Vector3 *)ownM[k].meshes[i].vertices)[v], ownM[k].transform);
            if (p.z >= from) b.min = Vector3Min(b.min, p), b.max = Vector3Max(b.max, p);
        }
    return b;
}
static void own_turn(int k) { // S.turn has just been set: middle, handle and size once more
    Matrix *t = &ownM[k].transform;
    BoundingBox b = own_box(k, -9);
    Vector3 c = Vector3Scale(Vector3Add(b.min, b.max), -0.5f);
    *t = MatrixMultiply(MatrixMultiply(*t, MatrixTranslate(c.x, c.y, c.z)), turn_mtx(k)), b = own_box(k, -9);
    if (k == 3) { // the handle in the hand, a curved blade next to it
        BoundingBox h = own_box(k, Lerp(b.max.z, b.min.z, 0.3f));
        c = (Vector3){-(h.min.x + h.max.x) / 2, -(h.min.y + h.max.y) / 2, 0};
        *t = MatrixMultiply(*t, MatrixTranslate(c.x, c.y, 0)), b.min = Vector3Add(b.min, c), b.max = Vector3Add(b.max, c);
    }
    ownBox[k] = b;
}
static void load_custom(int k) {
    Model *md = &ownM[k];
    const char **name = &ownName[k], **err = &ownErr[k];
    if (*name || *err) return;
    for (int i = -1; i < 6; i++) {
        const char *f = i >= 0 ? CUSTOM_FILES[k][i] : k < 2 ? usePath[k] : "";
        if (!*f || !FileExists(f)) continue;
        if (IsFileExtension(f, ".obj")) { // raylib's OBJ loader crashes without UVs/normals: check first
            char *t = LoadFileText(f);
            int ok = t && strstr(t, "vt ") && strstr(t, "vn ");
            UnloadFileText(t);
            if (!ok) { *err = "The .obj needs UVs and normals: re-export with them, or use .glb"; return; }
        }
        *md = LoadModel(f), *name = f;
        if (IsFileExtension(f, ".glb;.gltf")) memset(ownEm[k], 0, sizeof ownEm[k]), fix_gltf(f, md, ownEm[k]);
        // auto-fit: center, turn the longest horizontal axis to z, scale to rifle length (~1 unit, sniper 1.15). Sliders fine-tune from here.
        BoundingBox bb = GetModelBoundingBox(*md);
        Vector3 sz = Vector3Subtract(bb.max, bb.min), c = Vector3Scale(Vector3Add(bb.min, bb.max), 0.5f);
        float len = fmaxf(fmaxf(sz.x, sz.y), sz.z) / (k == 1 ? 1.15f : 1);
        md->transform = MatrixMultiply(MatrixMultiply(md->transform, MatrixTranslate(-c.x, -c.y, -c.z)), MatrixScale(1 / len, 1 / len, 1 / len));
        if (sz.x > sz.z) md->transform = MatrixMultiply(md->transform, MatrixRotateY(PI / 2));
        for (int m = 0; m < md->materialCount; m++) md->materials[m].shader = sh; // game lighting, textures sampled
        own_turn(k);
        return;
    }
}
#define QUIET (wep == 1 ? VAL ? gkind(1) == 2 : !gkind(1) && !(S.pistolModel & 1) : wep == 0 && VAL && (gkind(0) == 1 || gkind(0) == 3)) // silenced: Moth, Hush, Wasp
static int thumbGen; // goes up when a custom gun was loaded: its pictures in the inventory are old
static void load_custom_gun(void) { thumbGen++; if (S.rifleModel == 2) load_custom(0); if (S.sniperModel == 1) load_custom(1); if (S.ownPistol) load_custom(2); if (S.ownKnife) load_custom(3); }
static void draw_own(int k, Matrix tf) {
    Model *m = &ownM[k];
    tf = MatrixMultiply(m->transform, tf);
    for (int pass = 0; pass < 2; pass++) // opaque first, see-through parts (glass) after
        for (int i = 0; i < m->meshCount; i++) {
            int n = m->meshMaterial[i];
            if ((m->materials[n].maps[MATERIAL_MAP_ALBEDO].color.a < 255) != pass) continue;
            set_em(n < 64 ? ownEm[k][n] : 0), DrawMesh(m->meshes[i], m->materials[n], tf);
        }
    set_em(0);
}
static void draw_own_as(int k, int mi) { // in the place of a built-in one, which has the hands and the moves: same length, same back end, a pistol with the same top
    BoundingBox a = wpBox[mi][0], b = ownBox[k];
    if (k == 2) a.min.z = fminf(a.min.z, wpBox[mi][3].min.z), a.max.z = fmaxf(a.max.z, wpBox[mi][3].max.z), a.max.y = fmaxf(a.max.y, wpBox[mi][3].max.y);
    float s = (a.max.z - a.min.z) / fmaxf(b.max.z - b.min.z, 0.01f);
    draw_own(k, MatrixMultiply(MatrixScale(s, s, s), MatrixTranslate(0, k == 2 ? a.max.y - s * b.max.y : 0, a.max.z - s * b.max.z)));
}

// Finishes. 0 = the models as built, up to 4 the paint runs from a to b along the weapon, from 5 on a pattern of the shader (SKIN_FN). c: its light, also of the sights and the tracer; rest: what the unpainted parts turn to
static int skin_of(int mi) { return mi >= WP_HE ? 0 : S.skin[mi] < 0 ? S.gunSkin : S.skin[mi]; } // the finish of a weapon model
static int fin_key(void) { unsigned k = 0; for (int i = 0; i < NWP; i++) k = k * 31 + skin_of(i); return (int)(k << 16); } // changes with any finish
typedef struct { Color a, b, c, rest; } Skin;
static const Skin SKINS[NSKIN] = {
    {{58, 62, 72, 255}, {0, 200, 255, 255}, {255, 150, 50, 255}},
    {{236, 226, 204, 255}, {222, 176, 96, 255}, {255, 206, 110, 255}},
    {{255, 70, 165, 255}, {60, 150, 255, 255}, {255, 120, 210, 255}},
    {{190, 24, 34, 255}, {84, 12, 26, 255}, {255, 80, 84, 255}},
    {{104, 116, 138, 255}, {58, 64, 80, 255}, {255, 150, 50, 255}},
    {{66, 40, 96, 255}, {30, 18, 48, 255}, {168, 70, 255, 255}, {150, 140, 176, 255}},      // Nightbloom
    {{26, 32, 62, 255}, {226, 222, 214, 255}, {190, 110, 255, 255}, {112, 112, 130, 255}},  // Regalia
    {{120, 26, 20, 255}, {40, 10, 10, 255}, {255, 108, 24, 255}, {96, 76, 70, 255}},        // Wyrm
    {{186, 16, 18, 255}, {14, 12, 14, 255}, {255, 190, 90, 255}, {70, 64, 62, 255}},        // Lacquer
    {{255, 40, 150, 255}, {92, 50, 220, 255}, {40, 230, 255, 255}, {92, 84, 130, 255}},     // Static
    {{232, 236, 242, 255}, {180, 190, 206, 255}, {40, 140, 255, 255}, {120, 128, 142, 255}}, // Halo
    {{18, 14, 36, 255}, {60, 90, 255, 255}, {226, 70, 255, 255}, {72, 68, 100, 255}},       // Event Horizon
    {{40, 42, 48, 255}, {20, 20, 24, 255}, {90, 255, 160, 255}, {84, 86, 92, 255}},         // Hexcore
    {{14, 88, 128, 255}, {6, 22, 52, 255}, {40, 220, 230, 255}, {90, 108, 126, 255}},       // Undertow
    {{240, 232, 222, 255}, {244, 128, 168, 255}, {255, 150, 190, 255}, {120, 92, 84, 255}}, // Hanami
    {{186, 192, 203, 255}, {112, 118, 130, 255}, {220, 236, 255, 255}, {116, 96, 78, 255}},    // Damascus
    {{246, 178, 66, 255}, {18, 18, 22, 255}, {255, 214, 120, 255}, {104, 92, 70, 255}},     // Laurel
};
static BoundingBox wp_box(void) { // the equipped weapon, for framing its preview
    int mi = wp_of(GID(wep), S.knife);
    BoundingBox a = wpBox[mi][0], b = PIST(mi) && GUN_PARTS(mi) & 4 ? wpBox[mi][2] : wep == 2 ? S.knife == 1 ? wpBox[mi][1] : a : wpBox[mi][1];
    if (PIST(mi)) a.max.y = fmaxf(a.max.y, wpBox[mi][3].max.y);
    return (BoundingBox){Vector3Min(a.min, b.min), Vector3Max(a.max, b.max)};
}
#define BORE 0.0299f // height of the barrel in every gun
static Matrix part_mtx(int mi, int i) { // where a moving part of a gun is now
    if (mi == WP_SHERIFF && i == 2) return MatrixMultiply(MatrixMultiply(MatrixTranslate(0, -0.01f, -0.057f), MatrixRotateX(-32 * (1 - boltZ) * DEG2RAD)), MatrixTranslate(0, 0.01f, 0.057f)); // hammer
    if ((mi >= WP_KNIFE && mi < WP_HE) || !i || (PIST(mi) && i == 2)) return MatrixIdentity();
    if (BRK(mi)) { // the barrels tip down about their hinge, the rounds go with them
        Matrix m = MatrixMultiply(MatrixMultiply(MatrixTranslate(0, 0, 0.0345f), MatrixRotateX(-38 * cylO * DEG2RAD)), MatrixTranslate(0, 0, -0.0345f)); // see stub() in make.py
        return i > 1 ? m : MatrixMultiply(MatrixTranslate(magOff.x, magOff.y, magOff.z), m);
    }
    if (mi == WP_SHERIFF && i == 3) { // the cylinder turns about its middle and swings out to the left on its arm
        const float c = 0.01495f; // see sheriff() in make.py
        const Vector3 arm = {-0.00805f, -0.01035f, 0};
        return MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixTranslate(0, -c, 0), MatrixRotateZ(boltR * DEG2RAD)), MatrixTranslate(-arm.x, c - arm.y, 0)), MatrixMultiply(MatrixRotateZ(95 * cylO * DEG2RAD), MatrixTranslate(arm.x, arm.y, 0)));
    }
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
    Vector4 c = ColorNormalize(k->c), r = ColorNormalize(k->rest);
    float pat = finish;
    SetShaderValue(sh, patLoc, &pat, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, paint3Loc, &c, SHADER_UNIFORM_VEC3), SetShaderValue(sh, restLoc, &r, SHADER_UNIFORM_VEC3);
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
// Hands: one rigged right hand (18 bones: forearm, hand, thumb 1-3 .. little finger 1-3, upper arm), skinned in the vertex shader, mirrored for the left.
// How each weapon is held comes from grips.h: fitted to the gun's surface offline, so fingers wrap it and do not go through it.
#include "grips.h"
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
static int iconPass; // 1: drawing the HUD silhouettes, side view, muzzle right. 2: the same view, filling the picture (inventory)
static int preview; // inventory preview: centered, turning, no hands
static float vmSpin;
// Arms: the shoulders stay with the view, the elbow follows from where the wrist is. Lengths as drawn: forearm, upper arm.
#define FOREARM 0.169f
#define UPARM 0.19f
static const Vector3 SHOULDER = {0.2f, -0.26f, 0.02f}; // the right one, view space
static Matrix eyeM; // view space in the world
static Vector3 elbow_at(Vector3 w, Vector3 *sh, const Vector3 *axis) { // right arm, w: wrist, sh: shoulder, comes along when the hand reaches further than the arm is long. axis: where a straight wrist wants the elbow (guns), NULL: a free arm
    Vector3 u = Vector3Subtract(w, *sh), pole = {0.55f, -0.8f, 0.25f}; // down and out
    float k = axis ? 0 : sstep(0.06f, 0.3f, -u.x), far = 0.9f * (FOREARM + UPARM);
    *sh = Vector3Add(*sh, (Vector3){-0.08f * k, 0.08f * k, -0.16f * k}), u = Vector3Subtract(w, *sh); // reaching across turns the shoulder in and lifts the elbow
    float d = Vector3Length(u);
    u = Vector3Scale(u, 1 / d);
    if (d > far) *sh = Vector3Subtract(w, Vector3Scale(u, far)), d = far;
    float a = (UPARM * UPARM - FOREARM * FOREARM + d * d) / (2 * d);
    if (axis) pole = Vector3Add(Vector3Scale(pole, 0.03f), Vector3Subtract(Vector3Add(w, Vector3Scale(*axis, FOREARM)), Vector3Add(*sh, Vector3Scale(u, a))));
    else pole = Vector3Lerp(pole, (Vector3){0.5f, 0.5f, -0.6f}, k);
    pole = Vector3Normalize(Vector3Subtract(pole, Vector3Scale(u, Vector3DotProduct(pole, u))));
    return Vector3Add(*sh, Vector3Add(Vector3Scale(u, a), Vector3Scale(pole, sqrtf(fmaxf(0, UPARM * UPARM - a * a)))));
}
static Matrix basis_m(Vector3 x, Vector3 y, Vector3 z, Vector3 at) { return (Matrix){x.x, y.x, z.x, at.x, x.y, y.y, z.y, at.y, x.z, y.z, z.z, at.z, 0, 0, 0, 1}; }
static Matrix arm_pose(const float *a, Vector3 sh) { // the right hand from its joints: wrist, then the bend of the wrist (+ back), to the side (+ thumb) and the twist of the forearm (+ palm down, 0: thumb up), degrees
    Vector3 w = {a[0], a[1], a[2]}, e = elbow_at(w, &sh, NULL), z = Vector3Normalize(Vector3Subtract(e, w)), y = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(sh, e), z));
    return MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixRotateX(a[3] * DEG2RAD), MatrixRotateY(a[4] * DEG2RAD)), MatrixRotateZ(a[5] * DEG2RAD)), basis_m(Vector3CrossProduct(y, z), y, z, w));
}
static void draw_hand(const Grip *g, int left) { // in the weapon frame
    const int n = handM.boneCount;
    if (preview || handM.meshCount < 3 || n < 17 || n > 18) return; // 17: hands of a mod, without the upper arm
    const Transform *b = handM.bindPose;
    Quaternion q[18];
    Matrix at = MatrixMultiply(rlGetMatrixTransform(), MatrixInvert(eyeM));
    Vector3 t[18], sh = SHOULDER, back = Vector3RotateByQuaternion((Vector3){0, 0, 1}, g->q), w = {left ? -g->p.x : g->p.x, g->p.y, g->p.z};
    if (left) back.x = -back.x;
    back = Vector3Normalize(Vector3Subtract(Vector3Transform(Vector3Add(w, back), at), Vector3Transform(w, at))), w = Vector3Transform(w, at);
    if (left) w.x = -w.x, back.x = -back.x;
    Vector3 e = elbow_at(w, &sh, BARE ? NULL : &back);
    if (left) e.x = -e.x, sh.x = -sh.x;
    rlPushMatrix();
    if (left) rlScalef(-1, 1, 1), rlDisableBackfaceCulling();
    rlTranslatef(g->p.x, g->p.y, g->p.z), rlMultMatrixf(MatrixToFloat(QuaternionToMatrix(g->q))), rlScalef(HAND_SC, HAND_SC, HAND_SC);
    Matrix in = MatrixMultiply(eyeM, MatrixInvert(rlGetMatrixTransform()));
    Vector3 rest = Vector3Normalize(b[0].translation);
    e = Vector3Normalize(Vector3Transform(e, in));
    float bend = Vector3Angle(rest, e);
    q[1] = QuaternionIdentity(), t[1] = b[1].translation;
    q[0] = QuaternionSlerp(QuaternionIdentity(), QuaternionFromVector3ToVector3(rest, e), bend > 1 ? 1 / bend : 1), t[0] = t[17] = Vector3RotateByQuaternion(b[0].translation, q[0]); // wrists stop at 57 degrees
    q[17] = QuaternionMultiply(QuaternionFromVector3ToVector3(Vector3Normalize(t[0]), Vector3Normalize(Vector3Subtract(Vector3Transform(sh, in), t[0]))), q[0]);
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
        for (int k = 0; k < n; k++) ms->boneMatrices[k] = MatrixMultiply(MatrixMultiply(MatrixTranslate(-b[k].translation.x, -b[k].translation.y, -b[k].translation.z), QuaternionToMatrix(q[k])), MatrixTranslate(t[k].x, t[k].y, t[k].z));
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
    Grip a = GRIPS[mi][g != AWAY ? g : mi < WP_HE ? L_FORE : L_MAG];
    if (g == AWAY) { // the left hand down at your side, however the gun is turned
        Matrix m = MatrixMultiply(eyeM, MatrixInvert(rlGetMatrixTransform()));
        a.p = Vector3Transform((Vector3){-0.16f, -0.42f, -0.22f}, m), a.p.x = -a.p.x;
        for (int i = 0; i < 3; i++) (&m.m0)[i] *= 0.6f, (&m.m1)[i] *= 0.6f, (&m.m2)[i] *= 0.6f;
        a.q = QuaternionFromMatrix(m), a.q.y = -a.q.y, a.q.z = -a.q.z;
        for (int i = 0; i < 20; i++) a.a[i] *= 0.45f;
    }
    else if (g == L_MAG) a = grip_on(a, part_mtx(mi, 1), left);
    else if (g == L_BOLT || g == R_BOLT || (g == L_FORE && (mi == WP_PUMP || mi == WP_LYNX))) a = grip_on(a, part_mtx(mi, PIST(mi) ? 3 : 2), left);
    return a;
}
static Grip hand_at(int mi, const Hold *h, float u, int left) {
    Grip a = hand_grip(mi, !left ? R_GRIP : mi < WP_HE ? L_FORE : AWAY, left);
    for (; h->t1 > 0 && u > h->t0; h++) {
        float w = sstep(h->t0, h->t1, u);
        if (w >= 1) { a = hand_grip(mi, h->g, left); continue; }
        a = grip_mix(a, hand_grip(mi, h->g, left), w), a.p = Vector3Add(a.p, Vector3Scale(h->arc, sinf(w * PI)));
    }
    return a;
}
// Reloads, u 0..1. gun: view space; mag: weapon frame. ev: when the three sounds play (mag out, mag in, bolt)
typedef struct { Key gun[14], mag[13]; Hold left[6], right[3]; float ev[3], drop; } Reload; // drop: the old magazine falls out by itself from here on; 0: the hand takes it out and mag shows it
#define CLEAR {-0.02f, 0.02f, 0.04f} // hand swings clear of the gun
static const Reload RL_AK = {
    {{0}, {.10f, {-.035f, .055f, -.01f, 9, 6, -26}}, {.16f, {-.04f, .06f, -.01f, 12, 7, -30}}, {.22f, {-.045f, .05f, -.02f, 5, 9, -34}}, {.36f, {-.05f, .075f, -.02f, 11, 9, -33}}, {.50f, {-.05f, .07f, -.02f, 9, 8, -35}}, {.545f, {-.048f, .09f, -.03f, 13, 7, -31}},
     {.60f, {-.05f, .065f, -.02f, 7, 9, -26}}, {.71f, {-.07f, .035f, -.06f, 2, 16, 16}}, {.775f, {-.068f, .032f, -.02f, 7, 17, 20}}, {.82f, {-.07f, .036f, -.07f, 0, 15, 14}}, {1}},
    {{0}, {.13f, {0}}, {.19f, {0, -.012f, 0, 26}}, {.32f, {-.10f, -.60f, .12f, 40, 0, 10}}, {.38f, {-.10f, -.60f, .12f, 40, 0, 10}}, {.49f, {0, -.014f, 0, 24}}, {.545f, {0}}, {1}},
    {{.03f, .12f, L_MAG, CLEAR}, {.57f, .69f, L_BOLT, {.03f, .12f, .02f}}, {.83f, .96f, L_FORE, {.05f, .07f, .02f}}},
    {{0}}, {.17f, .53f, .76f}, 0};
static const Reload RL_BOX = { // M4, Phantom and the like: the old magazine drops, the hand comes up with a new one, then a palm on the bolt release
    {{0}, {.05f, {0, -.012f, 0, -3, 1, -5}}, {.13f, {-.01f, .035f, -.01f, 13, 5, -24}}, {.18f, {-.012f, .05f, -.01f, 15, 6, -29}}, {.32f, {-.005f, .032f, -.01f, 8, 7, -27}}, {.46f, {-.01f, .035f, -.01f, 9, 7, -29}}, {.50f, {-.012f, .062f, -.02f, 15, 6, -27}},
     {.57f, {-.015f, .045f, -.01f, 10, 6, -25}}, {.70f, {-.02f, .05f, -.01f, 10, 5, -26}}, {.735f, {-.005f, .045f, -.02f, 7, 1, -18}}, {.82f, {-.005f, .028f, -.01f, 6, 2, -11}}, {1}},
    {{0, {-.14f, -.62f, .14f, 18, 0, 10}}, {.30f, {-.14f, -.62f, .14f, 18, 0, 10}}, {.44f, {-.008f, -.085f, .012f, 4}}, {.50f, {0}}, {1}},
    {{.02f, .13f, AWAY, CLEAR}, {.24f, .30f, L_MAG}, {.56f, .70f, L_SLAP, {.05f, -.01f, .02f}}, {.77f, .92f, L_FORE, {.05f, -.03f, 0}}}, {{0}},
    {.13f, .49f, .725f}, .13f};
static const Reload RL_VANDAL = { // the new magazine knocks the old one out, then the right hand pulls the charging handle. Watched in Riot's clips; draw_gun adds 20 degrees of pitch from .2 to .58
    {{0}, {.05f, {0, -.015f, 0, -4, 1, -4}}, {.13f, {-.01f, .03f, -.01f, 4, 5, -20}}, {.185f, {-.012f, .035f, 0, 5, 5, -24}}, {.23f, {-.005f, .06f, -.02f, 15, 3, -27}}, {.35f, {.005f, .03f, -.01f, 8, 5, -24}}, {.46f, {0, .03f, -.01f, 8, 5, -26}}, {.515f, {-.005f, .062f, -.02f, 15, 4, -26}},
     {.58f, {-.02f, .05f, -.01f, 13, 3, -16}}, {.68f, {-.085f, .045f, -.03f, 15, 9, 22}}, {.735f, {-.085f, .04f, .0f, 18, 9, 27}}, {.79f, {-.075f, .036f, -.035f, 14, 8, 21}}, {.90f, {-.02f, .01f, 0, 5, 2, 5}}, {1}},
    {{0, {-.16f, -.50f, .16f, -20, 0, 20}}, {.07f, {-.12f, -.34f, .17f, -34, 0, 20}}, {.15f, {-.012f, -.045f, .12f, -56, 0, 4}}, {.195f, {-.008f, -.035f, .055f, -50}}, {.235f, {-.07f, -.05f, .0f, -34, 0, 14}}, {.31f, {-.24f, -.34f, .08f, -10, 0, 24}}, {.37f, {-.18f, -.52f, .12f, 0, 0, 20}},
     {.46f, {0, -.014f, 0, 24}}, {.515f, {0}}, {1}},
    {{.01f, .08f, L_MAG, CLEAR}, {.54f, .66f, L_FORE, {.05f, -.02f, 0}}}, {{.61f, .705f, R_BOLT, {.04f, 0, .02f}}, {.795f, .90f, R_GRIP, {.04f, 0, .02f}}},
    {.19f, .505f, .74f}, .19f};
static const Reload RL_AWP = { // new magazine, then the gun swings across to the left and the bolt side turns up to the right hand (bolt_cycle)
    {{0}, {.03f, {0, -.01f, 0, -3, 0, -3}}, {.08f, {-.03f, .07f, 0, 24, 4, -18}}, {.13f, {-.02f, .06f, -.01f, 26, 3, -18}}, {.22f, {0, .03f, -.01f, 10, 5, -16}}, {.38f, {-.01f, .035f, -.01f, 10, 6, -18}}, {.44f, {-.02f, .075f, -.02f, 20, 5, -17}}, {.50f, {-.02f, .06f, -.01f, 16, 4, -10}},
     {.62f, {-.10f, .03f, -.03f, 10, 18, 30}}, {.86f, {-.10f, .03f, -.03f, 10, 17, 28}}, {.93f, {-.03f, .02f, -.01f, 5, 5, 8}}, {1}},
    {{0}, {.09f, {0}}, {.14f, {0, -.06f, 0}}, {.22f, {-.10f, -.60f, .12f, 18, 0, 10}}, {.28f, {-.10f, -.60f, .12f, 18, 0, 10}}, {.38f, {0, -.08f, 0}}, {.43f, {0}}, {1}},
    {{.02f, .08f, L_MAG, CLEAR}, {.46f, .57f, L_FORE, {.05f, -.03f, 0}}}, {{0}},
    {.11f, .42f, .72f}, 0};
static const Reload RL_PISTOL = { // muzzle to the sky, the magazine drops, a new one is driven in from below
    {{0}, {.06f, {-.005f, -.008f, .01f, -3, 2, 3}}, {.18f, {-.04f, .05f, .03f, 38, 6, 5}}, {.26f, {-.045f, .062f, .03f, 45, 6, 6}}, {.40f, {-.045f, .045f, .03f, 40, 7, 8}}, {.56f, {-.045f, .05f, .03f, 42, 7, 8}}, {.61f, {-.045f, .085f, .02f, 49, 6, 6}},
     {.68f, {-.042f, .055f, .03f, 40, 6, 6}}, {.765f, {-.025f, .035f, .02f, 22, 4, 5}}, {.80f, {-.02f, .028f, .005f, 13, 3, 4}}, {.87f, {-.008f, .014f, .008f, 7, 1, 2}}, {1}},
    {{0, {-.10f, -.46f, .22f, 0, 0, 14}}, {.38f, {-.10f, -.46f, .22f, 0, 0, 14}}, {.54f, {0, -.12f, .029f}}, {.61f, {0}}, {1}},
    {{.02f, .14f, AWAY, {.05f, -.05f, .02f}}, {.34f, .44f, L_MAG}, {.66f, .82f, L_FORE, {.05f, -.05f, 0}}}, {{0}},
    {.12f, .60f, .785f}, .12f};
static const Reload RL_REV = { // revolver: flick it open, tip the empties out, six at once from a speedloader, flick it shut
    {{0}, {.07f, {-.02f, .04f, .02f, 10, 10, 20}}, {.12f, {-.045f, .055f, .02f, 14, 12, -14}}, {.20f, {-.05f, .09f, .03f, 52, 8, -6}}, {.255f, {-.05f, .075f, .03f, 46, 8, -4}}, {.36f, {-.03f, .07f, .0f, 4, -34, -16}}, {.50f, {-.03f, .075f, .0f, 2, -38, -18}}, {.535f, {-.03f, .06f, -.01f, -3, -38, -17}},
     {.63f, {-.04f, .06f, .0f, 0, -8, -10}}, {.69f, {-.03f, .055f, .01f, 6, 8, 26}}, {.76f, {-.02f, .035f, .01f, 4, 5, 10}}, {1}},
    {{0, {-.10f, -.40f, .26f}}, {.27f, {-.10f, -.40f, .26f, 20}}, {.41f, {-.004f, .014f, .10f, 4}}, {.47f, {0, .002f, .05f}}, {.535f, {0}}, {.565f, {0}}, {.61f, {-.01f, .01f, .07f}}, {.70f, {-.12f, -.36f, .24f, 20}}, {1, {-.12f, -.36f, .24f}}},
    {{.04f, .13f, L_MAG, CLEAR}, {.70f, .84f, L_FORE, {.05f, -.05f, 0}}},
    {{0}}, {.10f, .52f, .685f}, 0};
static const Reload RL_BRK = { // two barrels: tip them down, tip the empties out, push two in, close
    {{0}, {.07f, {-.02f, .04f, .02f, 10, 10, 14}}, {.12f, {-.045f, .055f, .02f, 14, 12, -8}}, {.20f, {-.05f, .09f, .03f, 44, 8, -6}}, {.255f, {-.05f, .075f, .03f, 38, 8, -4}}, {.36f, {-.03f, .07f, .0f, 14, -12, -12}}, {.50f, {-.03f, .075f, .0f, 12, -14, -12}}, {.535f, {-.03f, .06f, -.01f, 7, -14, -12}},
     {.63f, {-.04f, .06f, .0f, 6, -4, -8}}, {.69f, {-.03f, .055f, .01f, 14, 4, 6}}, {.76f, {-.02f, .035f, .01f, 6, 3, 4}}, {1}},
    {{0, {-.10f, -.40f, .26f}}, {.27f, {-.10f, -.40f, .26f}}, {.41f, {-.004f, .014f, .10f}}, {.47f, {0, .002f, .05f}}, {.535f, {0}}, {1}},
    {{.04f, .13f, L_MAG, CLEAR}, {.57f, .66f, L_FORE, {.05f, -.05f, 0}}},
    {{0}}, {.10f, .52f, .685f}, 0};
#define REV_OPEN(u) (sstep(.09f, .135f, u) - sstep(.655f, .69f, u)) // the cylinder
#define REV_LOADER(u) ((u) > .26f && (u) < .70f)
#define SHELL_T(k) (.05f + .15f * (k)) // five shells pushed in from below, one every .15; the empty hand fetches the next
#define SHELL(k) {SHELL_T(k), {-.05f, -.24f, .10f, 0, 0, 0}}, {SHELL_T(k) + .085f, {0}}
static const Reload RL_PUMP = {
    {{0}, {.05f, {-.035f, .06f, .0f, 10, 8, -24}}, {.135f, {-.04f, .072f, .0f, 13, 8, -27}}, {.2f, {-.04f, .06f, .0f, 10, 8, -25}}, {.285f, {-.04f, .072f, .0f, 13, 8, -27}}, {.35f, {-.04f, .06f, .0f, 10, 8, -25}}, {.435f, {-.04f, .072f, .0f, 13, 8, -27}},
     {.585f, {-.04f, .068f, .0f, 12, 8, -27}}, {.735f, {-.04f, .072f, .0f, 13, 8, -27}}, {.88f, {-.02f, .03f, .02f, 4, 4, -8}}, {1}},
    {{0}, SHELL(0), SHELL(1), SHELL(2), SHELL(3), SHELL(4), {1}},
    {{.01f, .05f, L_MAG, CLEAR}, {.76f, .86f, L_FORE, {.05f, -.03f, 0}}},
    {{0}}, {.135f, .435f, .90f}, 0};
static const Reload *reload_mi(int mi) { return mi == WP_PUMP ? &RL_PUMP : SNIP(mi) ? &RL_AWP : mi == WP_SHERIFF ? &RL_REV : BRK(mi) ? &RL_BRK : PIST(mi) ? &RL_PISTOL : mi == WP_AK ? &RL_AK : mi == WP_VANDAL ? &RL_VANDAL : &RL_BOX; }
#define reload_of(w) reload_mi(wp_of(GID(w), 0))
static float bolt_cycle(float x) { // AWP, x 0..1: the hand goes to the knob, up, back, forward, down and home. Sets the bolt, returns how much of the hand is on it
    boltR = 62 * (sstep(.24f, .33f, x) - sstep(.66f, .74f, x)), boltZ = 0.115f * (sstep(.33f, .43f, x) - sstep(.54f, .64f, x));
    return sstep(.08f, .24f, x) - sstep(.76f, .94f, x);
}
static const Key INSPECT[] = {{0}, {.16f, {-.045f, .045f, .03f, -6, 30, 22}}, {.40f, {-.055f, .055f, .03f, -9, 40, 30}}, {.62f, {-.10f, .045f, -.03f, 58, -2, 46}}, {.84f, {-.11f, .05f, -.04f, 66, -12, 56}}, {1}}; // the left side, then muzzle up in one hand to show the right side: as far as a wrist turns
static const Hold INSPECT_L[] = {{.38f, .54f, AWAY, {.04f, 0, 0}}, {.84f, .98f, L_FORE, {.04f, 0, 0}}, {0}};
static const Key PI_INSPECT[] = {{0}, {.16f, {-.03f, .04f, .04f, -4, 34, 16}}, {.40f, {-.035f, .05f, .04f, -8, 46, 22}}, {.62f, {-.07f, .045f, 0, 52, -4, 44}}, {.84f, {-.08f, .05f, -.01f, 60, -14, 54}}, {1}};
#define VSTILL (VHUD && wep < 3) // Valorant: the gun moves little when it fires, straight back into the shoulder; the slide and the bolt do the rest
static float vkick(void) { return (gkind(0) == 1 && !wep ? 0.7f : wep == 1 ? gkind(1) == 1 ? 1.8f : 1.2f : VLW->semi ? 1.5f : 1) * (1 - 0.6f * adsK); } // how hard; through the sights less, they stay on the target
static float act_u(float t) { // how far into the reload the gun and hands are, below 0: not. Valorant rifles come up as at the end of one: muzzle high, a hand on the bolt
    if (reloadT) return 1 - (reloadT - t) / RELOAD(wep);
    float u = (t - drawT) / DEPLOY;
    return VHUD && !preview && wep == 0 && DEPLOY > 0.5f && u < 1 && (S.rifleModel != 2 || gkind(0) > 1) ? 0.58f + 0.42f * u : -1;
}
static void guns_and_hands(int mi, float t) { // t: seconds
    int w = PIST(mi) ? 1 : SNIP(mi) ? 3 : mi == WP_PUMP || mi == WP_GAVEL ? 4 : mi == WP_LYNX ? 3 : 0, parts = GUN_PARTS(mi) & (mi == WP_PUMP ? 13 : 15); // the shell shows only in the loading hand
    float u = act_u(t), since = t - lastShotT, up = t - drawT, o[6], onBolt = 0;
    Grip l = GRIPS[mi][L_FORE], r = GRIPS[mi][R_GRIP];
    if (!preview) {
        boltZ = mi == WP_PUMP ? 0.05f * (sstep(.24f, .36f, since) - sstep(.44f, .58f, since)) : mi == WP_AK || mi == WP_VANDAL || PIST(mi) ? (PIST(mi) ? 0.045f : 0.07f) * (sstep(0, .015f, since) - (VAL ? sstep(.05f, .085f, since) : sstep(.025f, .08f, since))) : 0; // cycles with every shot
        if (u >= 0) {
            const Reload *k = reload_mi(mi);
            track(k->mag, u, o), magOff = (Vector3){o[0], o[1], o[2]}, magRot = (Vector3){o[3], o[4], o[5]};
            if (mi == WP_AK || mi == WP_VANDAL) boltZ = 0.075f * (sstep(.71f, .77f, u) - sstep(.785f, .81f, u));
            if (mi == WP_PUMP) boltZ = 0.05f * (sstep(.87f, .90f, u) - sstep(.92f, .95f, u)), parts |= u < .75f && fmodf(u + .1f, .15f) < .09f ? 2 : 0;
            if (PIST(mi) && !ammo[1]) boltZ = 0.045f * (1 - sstep(.77f, .79f, u)); // locked open until the thumb drops it
            if (mi == WP_SHERIFF) cylO = REV_OPEN(u), boltR = 200 * sstep(.60f, .72f, u), parts |= REV_LOADER(u) ? 2 : 0;
            if (BRK(mi)) cylO = REV_OPEN(u), parts |= u > .26f && u < .69f ? 2 : 0;
            if (SNIP(mi)) onBolt = bolt_cycle((u - .54f) / .46f);
            l = hand_at(mi, k->left, u, 1), r = hand_at(mi, k->right, u, 0);
        } else {
            if (PIST(mi) && AMMO && !ammo[1]) boltZ = 0.045f;
            if (mi == WP_SHERIFF) boltR = 60 * sstep(.04f, .14f, since);
            l = hand_grip(mi, L_FORE, 1);
            if (SNIP(mi)) onBolt = bolt_cycle((t - boltT + BOLT) / BOLT);
            if (t - inspT < 3) l = hand_at(mi, INSPECT_L, (t - inspT) / 3, 1);
            else if (up < .55f) l = grip_mix(hand_grip(mi, AWAY, 1), l, fmaxf(sstep(.08f, .5f, up), since < up ? 1 : 0)); // the support hand joins as the gun comes up
        }
        if (mi == WP_SHERIFF) boltZ = sstep(.06f, .16f, since); // falls with the shot, then cocks again
        if (onBolt > 0) r = grip_mix(r, hand_grip(mi, R_BOLT, 0), onBolt), r.p.x += 0.05f * sinf(onBolt * PI);
        float pull = since < 1 ? expf(-since * 18) : 0; // trigger
        r.a[4] += 2 * pull, r.a[5] += (10 * pull - 4) * (1 - onBolt);
    }
    if (PIST(mi) && OWN_PISTOL) {
        draw_own_as(2, mi);
        if (Vector3Length(magOff) > 0.02f) draw_wp(mi, 2, skin_of(mi)); // shortcut: its magazine is part of the model, so the hand brings a built-in one
    } else draw_wp(mi, parts, skin_of(mi));
    const Reload *k = reload_mi(mi);
    if (!preview && u >= 0 && k->drop && u < k->drop + .25f) { // the old magazine: in place, then tipping out and gone
        float q = fmaxf(0, u - k->drop) * RELOAD(w);
        Matrix m = MatrixMultiply(eyeM, MatrixInvert(rlGetMatrixTransform())); // straight down on the screen, however the gun is turned
        Vector3 mo = magOff, mr = magRot, v = mi == WP_VANDAL ? (Vector3){-1.6f * q, 0.6f * q, -0.8f * q} : (Vector3){0, -0.8f * q, 0.8f * PIST(mi) * 0.24f * q};
        magOff = Vector3Add(v, Vector3Scale((Vector3){m.m4, m.m5, m.m6}, -5 * q * q)), magRot = (Vector3){(mi == WP_VANDAL ? 500 : 60) * q, 0, 90 * q}, draw_wp(mi, 2, skin_of(mi)), magOff = mo, magRot = mr;
    }
    draw_hand(&r, 0), draw_hand(&l, 1);
}

// Knives, knife frame: pommel behind the fist (+z), blade forward (-z), edge down.
static const char *KNIFE_NAMES[5] = {"Karambit", "Butterfly", "M9 Bayonet", "Dagger", "Kukri"};
static void draw_balisong(float blade, float free, int finish) { // how far the blade is folded into the held handle, and the free handle onto the blade: 0 open .. 180, the two joints of the real thing
    float pin = 0.0063f; // the tang pins sit this far off the blade's middle
    rlPushMatrix();
    rlTranslatef(0, -pin, 0); // on the pin of the held (bite) handle
    rlPushMatrix();
    rlRotatef(180, 0, 0, 1), draw_wp(WP_KNIFE + 1, 1, finish); // its channel faces out when open, the blade when closed
    rlTranslatef(0, 0.0055f, 0.13f), rlRotatef(35 + 80 * fabsf(sinf(free * DEG2RAD)), 1, 0, 0), draw_wp(WP_KNIFE + 1, 4, finish); // latch dangles
    rlPopMatrix();
    rlRotatef(-blade, 1, 0, 0), rlTranslatef(0, pin, 0), draw_wp(WP_KNIFE + 1, 2, finish);
    rlTranslatef(0, pin, 0), rlRotatef(-free, 1, 0, 0), draw_wp(WP_KNIFE + 1, 1, finish);
    rlPopMatrix();
}
// Knife moves. Timing and shape follow Riot's own first-person clips of a butterfly knife, a karambit and two daggers, watched frame by frame; the moves are put together anew.
// hand: the joints of arm_pose, from the resting pose. kn: turn round the finger, blade and free handle folded (butterfly), thrown up (m), twist along the blade
typedef struct { float len; Key hand[16], kn[24]; } Trick;
#include "knives.h"
static void draw_knife(const float *k) { // k: a point of a kn track
    int fin = skin_of(WP_KNIFE + S.knife), kb = S.knife == 0;
    if (preview) { // the bare knife, side on
        if (S.knife == 1) draw_balisong(0, 0, fin);
        else draw_wp(WP_KNIFE + S.knife, 1, fin);
        return;
    }
    Grip g = GRIPS[WP_KNIFE + S.knife][R_GRIP];
    float open = fminf(1, 1.6f * (fabsf(sinf(k[0] * DEG2RAD / 2)) + fabsf(sinf((k[1] + k[2]) * DEG2RAD / 2)) + fabsf(sinf(k[4] * DEG2RAD / 2)) + k[3] * 20)); // the fingers let go of whatever leaves the palm
    for (int i = 0; i < 20; i++) if (i % 4 != 3 && !(kb && i / 4 == 1)) g.a[i] *= 1 - 0.7f * open; // the karambit stays on the index finger
    draw_hand(&g, 0); // the knife hangs on the hand
    const Vector3 pv = {0, 0, kb ? 0 : S.knife == 1 ? 0.012f : 0.05f}; // what it turns about: the ring, the pins, the balance point
    rlTranslatef(pv.x, pv.y + k[3], pv.z), rlRotatef(k[0], 1, 0, 0), rlRotatef(k[4], 0, 0, 1), rlTranslatef(-pv.x, -pv.y, -pv.z);
    if (OWN_KNIFE) draw_own_as(3, WP_KNIFE + S.knife);
    else if (S.knife == 1) draw_balisong(k[1], k[2], fin);
    else draw_wp(WP_KNIFE + S.knife, 1, fin);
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
static void fit_colors(Color suit, Color *f) { // top, trousers, vest and helmet
    static const Color FIT[2][5][3] = {{{{226, 232, 234}, {58, 72, 92}, {40, 150, 160}}, {{70, 120, 168}, {52, 58, 72}, {232, 226, 210}}, {{46, 62, 86}, {150, 140, 124}, {86, 190, 176}}, {{120, 176, 184}, {60, 66, 86}, {48, 78, 122}}, {{212, 196, 168}, {54, 82, 98}, {60, 112, 146}}},
                                           {{{236, 226, 214}, {66, 58, 72}, {202, 62, 64}}, {{92, 60, 118}, {48, 46, 60}, {236, 168, 66}}, {{52, 50, 62}, {166, 130, 100}, {214, 92, 52}}, {{198, 92, 70}, {74, 64, 70}, {70, 66, 84}}, {{226, 178, 96}, {84, 52, 62}, {130, 56, 92}}}};
    memcpy(f, FIT[fitI > 4][fitI % 5], 3 * sizeof *f);
    if (!ROUNDS && fitI > 4) f[2] = ColorLerp(f[2], RED, Clamp((suit.r - 58) / 92.0f, 0, 1)); // the vest turns red while it aims at you
    for (int i = 0; i < 3; i++) f[i].a = 255;
}
#include "kit.h"
static void draw_soldier(Color suit, float flash, int legs) { // meshes: shirt, trousers, vest, helmet, gloves, boots, hood, gear, lens. legs: only what you see of yourself
    Color cloth = ColorLerp(ColorLerp(suit, (Color){104, 102, 92, 255}, 0.6f), WHITE, flash), vest = ColorLerp(ColorBrightness(ColorLerp(suit, (Color){84, 78, 66, 255}, 0.45f), -0.15f), WHITE, flash), legsC = cloth;
    if (VHUD) { // clear plain colours, a different agent every time: top, trousers, vest and helmet
        Color f[3];
        fit_colors(suit, f);
        cloth = ColorLerp(f[0], WHITE, flash), legsC = ColorLerp(f[1], WHITE, flash), vest = ColorLerp(f[2], WHITE, flash), cloth.a = legsC.a = vest.a = 255;
    }
    set_bones(1), set_nrm(3), set_em(0);
    for (int m = 0; m < solM.meshCount; m++) {
        if (legs && m != 1 && m != 5) continue;
        int k = VHUD && !legs ? KIT(fitI) : -1;
        if (!k && m == 8) continue;
        if ((k == 1 || k == 2 || k == 4) && (m == 3 || m == 8 || (m == 7 && k > 1))) continue; // no helmet under hair, a hood or a cap; no goggles with a visor
        Material mt = solM.materials[solM.meshMaterial[m]];
        float c = m < 2 && !VHUD ? 1 : m < 4 ? 0.5f : 0;
        SetShaderValue(sh, camoLoc, &c, SHADER_UNIFORM_FLOAT);
        mt.maps[MATERIAL_MAP_ALBEDO].color = !m ? cloth : m < 2 ? legsC : m < 4 ? vest : WHITE;
        DrawMesh(solM.meshes[m], mt, solM.transform);
    }
    float z = 0;
    SetShaderValue(sh, camoLoc, &z, SHADER_UNIFORM_FLOAT), set_nrm(0), set_bones(0);
}
static void draw_player(Color suit, float flash) { // as they came, with a touch of the side they are on
    set_bones(1), set_em(flash);
    for (int m = 0; m < plM.meshCount; m++) {
        Material mt = plM.materials[plM.meshMaterial[m]];
        Color c = mt.maps[MATERIAL_MAP_ALBEDO].color;
        mt.maps[MATERIAL_MAP_ALBEDO].color = ColorTint(c, ColorLerp(WHITE, ColorBrightness(suit, 0.4f), 0.3f));
        DrawMesh(plM.meshes[m], mt, plM.transform);
        plM.materials[plM.meshMaterial[m]].maps[MATERIAL_MAP_ALBEDO].color = c; // the maps are shared
    }
    set_em(0), set_bones(0);
}
#include "body.h"
static const Color TG_COLORS[6] = {{0, 212, 255, 255}, {255, 70, 80, 255}, {255, 220, 40, 255}, {40, 255, 130, 255}, {255, 80, 220, 255}, {235, 240, 248, 255}};
static Body self_body(Vector3 eye, float now) { return (Body){pos, vel, eye, yaw, pitch, duck, walkPh, GID(wep), airborne, S.knife, {70, 78, 64, 255}, {40, 150, 255, 255}, 1 + skin_of(wp_of(GID(wep), S.knife)), BID_ME, lastShotT, .throwT = nadeT, .rel = reloadT ? 1 - (reloadT - now) / RELOAD(wep) : 0, .swingT = swingT, .ads = ADS || SCOPED}; } // olive suit, blue joints: not a bot
static Body opp_body(int i, float now) { Opp *o = &opp[i]; return (Body){bots[i].p, o->vel, bot_head(&bots[i], now), o->yaw, o->pitch, o->duck, o->ph, o->wep, bots[i].p.y - (MD->v && !FNITE ? floor_h(bots[i].p.x, bots[i].p.z) : 0) > 0.05f + 0.25f * !!MD->v, -1, WHITE, WHITE, netOn ? 1 + o->skin : 0, .rel = o->rel, .ads = o->ads, .throwT = o->throwT, .swingT = (o->wep & 7) == 2 ? bots[i].shotT : 0}; }
static struct { Vector3 a, b; float t; } trails[2][32]; // where the outer blade (middle, tip) and the free handle of the butterfly were, newest first
static void slash_trail(int id, Matrix vm, Vector3 mid, Vector3 tip, float t, float since, float life) { // ribbon swept by the blade
    typeof(&trails[0][0]) trail = trails[id];
    if (t - trail[0].t > 1 / 250.0f || t < trail[0].t) {
        Matrix inv = MatrixInvert(vm);
        memmove(trail + 1, trail, sizeof trails[0] - sizeof *trail);
        trail[0].a = Vector3Transform(mid, inv), trail[0].b = Vector3Transform(tip, inv), trail[0].t = t;
    }
    rlPushMatrix(), rlLoadIdentity(), rlMultMatrixf(MatrixToFloat(vm)), sprites(1, 1);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < 30 && trail[i + 1].t >= since && t - trail[i + 1].t < life; i++) {
        Vector3 p[3][2]; // round between two frames, not a corner
        for (int e = 0; e < 2; e++) {
            Vector3 q0 = e ? trail[i].b : trail[i].a, q1 = e ? trail[i + 1].b : trail[i + 1].a, q2 = e ? trail[i + 2].b : trail[i + 2].a, q9 = !i ? q0 : e ? trail[i - 1].b : trail[i - 1].a;
            Vector3 d0 = i ? Vector3Scale(Vector3Subtract(q1, q9), 0.5f) : Vector3Subtract(q1, q0), d1 = trail[i + 2].t >= since ? Vector3Scale(Vector3Subtract(q2, q0), 0.5f) : Vector3Subtract(q1, q0);
            p[0][e] = q0, p[1][e] = Vector3CubicHermite(q0, d0, q1, d1, 0.5f), p[2][e] = q1;
        }
        float dt = trail[i].t - trail[i + 1].t, fast = Clamp(Vector3Distance(trail[i].b, trail[i + 1].b) / fmaxf(dt, 1e-4f) / 1.2f - 0.4f, 0, 1); // nothing behind a slow blade
        for (int m = 0; m < 2; m++) for (int k = 0; k < 6; k++) {
            int c = (int[]){0, 1, 2, 0, 2, 3}[k], far = m + (c > 1), tipv = c == 1 || c == 2;
            float al = fast * (1 - (t - trail[i].t + dt * far / 2) / life);
            rlColor4f(0.85f, 0.93f, 1, tipv ? 0.5f * fmaxf(al, 0) : 0), rlVertex3f(p[far][tipv].x, p[far][tipv].y, p[far][tipv].z); // bright at the tip, nothing at the middle
        }
    }
    rlEnd(), sprites(0, 1), rlPopMatrix();
}
static void draw_charm(int mi, Vector3 at, float t) { // a pendulum on the left of the gun: gravity and the string. In recordings of Valorant it hangs almost still: it rides along with the gun and only feels a fifth of its moves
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
        Vector3 q = Vector3Lerp(a0, a, (float)i / n), o = p = Vector3Add(p, Vector3Scale(Vector3Subtract(a, a0), 0.8f / n));
        v = Vector3Scale(v, expf(-12 * h)), v.y -= 9.8f * h, p = Vector3Add(p, Vector3Scale(v, h));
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
static const Grip OPEN = {{0}, {0, 0, 0, 1}, {-8, -8, -4, -8, 4, 26, 16, 5, 10, 30, 20, 1, 16, 32, 22, -2, 20, 30, 22, -7}}; // a free hand
static void flame(Vector3 p, Vector3 x, float h, float now);
#define THROWN (relT && nadeT >= relT) // it has left your hand
#define PULL_T 0.62f // pulling the pin, s
static void nade_arms(int mi, float t) { // a grenade in your hands: pin out, held back, thrown. View space from where it rests, then degrees: a wrist can do all of them. Right button, left button
    static const Key PULL[] = {{0}, {.22f, {-.055f, -.015f, .01f, 4, 10, 6}}, {.40f, {-.06f, -.015f, .01f, 5, 14, 8}}, {.54f, {-.035f, .01f, .015f, 9, 4, -6}}, {1, {-.03f, .02f, .02f, 9, 2, -6}}},
        RING[] = {{0}, {.37f, {0}}, {.50f, {-.06f, .01f, .05f, 0, 0, 20}}, {.85f, {-.32f, -.50f, .15f, 0, 0, 30}}, {1, {-.32f, -.50f, .15f, 0, 0, 30}}}, // with the left hand on it, weapon frame
        LIGHT[] = {{0, {-.12f, -.50f, .1f}}, {.32f, {.125f, .0f, .015f}}, {.58f, {.13f, .005f, .015f}}, {1, {-.12f, -.50f, .1f}}},
        GO[2][5] = {{{0, {.005f, -.06f, .05f, 24, -4, 0}}, {.167f, {-.05f, .03f, -.07f, 4, 3, -13}}, {.36f, {-.08f, .12f, -.10f, 19, 1, -6}}, {.78f, {-.06f, -.30f, 0, 10, 5, 0}}, {1, {-.06f, -.30f, 0, 10, 5, 0}}},
                    {{0, {.02f, .11f, .06f, 32, -11, -10}}, {.167f, {-.08f, .17f, -.07f, 5, 8, -12}}, {.36f, {-.17f, .03f, -.07f, -15, 22, -4}}, {.72f, {-.20f, -.28f, .02f, -20, 25, 0}}, {1, {-.20f, -.28f, .02f, -20, 25, 0}}}};
    static const Hold TO_RING[] = {{.03f, .33f, L_MAG, {.03f, .05f, .04f}}, {0}};
    static float was[6];
    static Matrix lm; // the left hand when you let go, and its fingers
    static Grip lw;
    int fire = mi == WP_HE + 3, lit = fire && pinT && (relT || t - pinT > 0.27f);
    float o[6] = {0}, m[6], a[6], b[6], u = pinT ? fminf(((relT ? relT : t) - pinT) / PULL_T, 1) : 0, g = relT ? fminf((t - relT) / 0.6f, 1) : 0; // thrown at g .167
    if (pinT) {
        track(PULL, u, o), track(GO[0], g, a), track(GO[1], g, b);
        for (int i = 0; i < 6; i++) o[i] = Lerp(o[i], Lerp(a[i], b[i], aimS), sstep(.5f, 1, u));
        if (!relT) memcpy(was, o, sizeof was);
        else for (int i = 0; i < 6; i++) o[i] = Lerp(was[i], Lerp(a[i], b[i], aimS), sstep(0, .15f, g));
    }
    rlTranslatef(o[0] / 0.6f, o[1] / 0.6f, o[2] / 0.6f), rlRotatef(o[4], 0, 1, 0), rlRotatef(o[3], 1, 0, 0), rlRotatef(o[5], 0, 0, 1);
    track(fire ? LIGHT : RING, u, m), magOff = (Vector3){m[0], m[1], m[2]}, magRot = (Vector3){m[3], m[4], m[5]};
    draw_wp(mi, THROWN ? 0 : u < .95f && !relT ? 7 : 5, 0);
    Grip r = GRIPS[mi][R_GRIP], l = fire ? hand_grip(mi, L_MAG, 1) : hand_at(mi, TO_RING, u, 1);
    for (int i = 0; i < 20; i++) if (i % 4 != 3) r.a[i] *= 1 - 0.7f * sstep(.13f, .22f, g);
    draw_hand(&r, 0);
    int busy = pinT && u > .05f && u < .95f; // a quick throw: the left hand gives up on the pin and drops
    if (!relT) lm = MatrixMultiply(rlGetMatrixTransform(), MatrixInvert(eyeM)), lw = l;
    if (busy && !relT) draw_hand(&l, 1);
    else if (busy && g < .2f) rlPushMatrix(), rlLoadIdentity(), rlMultMatrixf(MatrixToFloat(eyeM)), rlTranslatef(-g, -12 * g * g, 0), rlMultMatrixf(MatrixToFloat(lm)), draw_hand(&lw, 1), rlPopMatrix();
    if (lit && !THROWN) for (int i = 0; i < 3; i++) flame((Vector3){-.031f + .005f * i, .058f + .03f * i, 0}, (Vector3){1, 0, 0}, fminf(1, (t - pinT - 0.27f) * 4) * (.075f - .012f * i), t + i); // the rag
    if (fire && !relT && u > .12f && u < .75f) flame((Vector3){m[0] - .181f, m[1] + .033f, m[2]}, (Vector3){1, 0, 0}, .035f, t);
    float in = sstep(busy ? .18f : .06f, busy ? .32f : .22f, g) - sstep(.45f, .85f, g), h[6] = {.075f, -.42f + .29f * in, -.36f, 18, 6, 72}; // the other arm swings forward against the throw
    if (in > 0) rlPushMatrix(), rlLoadIdentity(), rlMultMatrixf(MatrixToFloat(eyeM)), rlScalef(-1, 1, 1), rlMultMatrixf(MatrixToFloat(arm_pose(h, SHOULDER))), rlScalef(-0.6f, 0.6f, 0.6f), draw_hand(&OPEN, 1), rlPopMatrix();
}
// Valorant's hands while you move, traced frame by frame in a 30 fps recording with the knife: right hand x y, left hand x y, in 1/960 of the screen's width, y down. The recording was squeezed sideways to 4:3, that is taken out here.
// They play the same whichever way you run, only a gun leans into a strafe.
static const Key HIDLE[] = {{0, {0, 0, 0, 0}}, {.07f, {-3, -2, -1, -1}}, {.17f, {-8, -2, -1, -4}}, {.25f, {-6, 2, 2, -7}}, {.33f, {0, 5, 5, -10}}, {.42f, {8, 10, 8, -12}}, {.5f, {13, 13, 9, -13}}, {.6f, {16, 16, 9, -12}}, {.7f, {15, 15, 7, -9}}, {.8f, {12, 11, 5, -4}}, {.9f, {7, 6, 3, -2}}, {1, {0, 0, 0, 0}}}, // 2 s
    HRUN[] = {{0, {41, 4, -41, 26}}, {.1f, {45, 5, -40, 28}}, {.2f, {47, 8, -34, 32}}, {.28f, {47, 11, -27, 31}}, {.35f, {45, 11, -19, 26}}, {.42f, {41, 9, -12, 19}}, {.5f, {40, 4, -12, 19}}, {.58f, {40, 0, -16, 25}}, {.667f, {39, -3, -24, 34}}, {.72f, {38, -2, -28, 39}}, {.78f, {38, 1, -31, 40}}, {.86f, {38, 4, -34, 33}}, {.93f, {40, 4, -38, 27}}, {1, {41, 4, -41, 26}}}, // 0.6 s
    HJUMP[] = {{0, {0, 0, 0, 0}}, {.08f, {3, 49, -3, 15}}, {.13f, {5, 109, -7, 34}}, {.18f, {7, 158, -10, 68}}, {.23f, {9, 180, -13, 82}}, {.28f, {12, 169, -19, 75}}, {.33f, {12, 128, -19, 58}}, {.385f, {12, 101, -18, 40}}, {.435f, {12, 70, -16, 8}}, {.49f, {12, 37, -15, -20}}, {.54f, {12, 10, -15, -36}}, {.64f, {12, -28, -13, -57}}, {.69f, {12, -45, -12, -64}}, {.77f, {12, -49, -12, -68}}, {.85f, {13, -40, -13, -68}}, {.95f, {15, -23, -13, -68}}, {1, {16, -16, -13, -68}}}, // 0.65 s, then held
    HLAND[] = {{0, {18, -6, -13, -64}}, {.045f, {38, 28, -16, -19}}, {.09f, {50, 94, -22, 56}}, {.135f, {50, 150, -24, 98}}, {.2f, {45, 184, -20, 82}}, {.27f, {38, 176, -14, 56}}, {.31f, {32, 161, -8, 46}}, {.355f, {26, 96, 0, 29}}, {.4f, {22, 41, 6, 15}}, {.445f, {18, 3, 9, -2}}, {.49f, {16, -15, 9, -14}}, {.535f, {14, -16, 9, -23}}, {.58f, {12, -10, 8, -27}}, {.665f, {10, 0, 7, -16}}, {.76f, {6, 7, 4, -3}}, {.85f, {3, 4, 1, 1}}, {1, {0, 0, 0, 0}}}; // 0.75 s
// A gun (Vandal, Sheriff), traced the same way: x, y, z in mm towards you, pitch, yaw, roll in degrees about the grip. Standing still it does not move at all.
static const Key GJUMP[] = {{0, {0}}, {.05f, {0, -2, -2, -.3f}}, {.1f, {-3, -4, -1, -1.2f}}, {.15f, {-7, -6, -1, -2.1f, .5f}}, {.2f, {-13, -3, 4, -2.3f, .8f}}, {.25f, {-17, 2, 9, -2.2f, 1}}, {.31f, {-20, 10, 18, -1.7f, .9f}}, {.35f, {-16, 14, 22, -1, .7f}}, {.4f, {-12, 16, 28, -.4f, .4f}}, {.46f, {-5, 18, 29, .3f, .4f}}, {.52f, {0, 19, 31, .8f, .3f}}, {.62f, {1, 20, 33, 1.1f, .3f}}, {.85f, {3, 21, 36, 1.4f, .3f}}, {1, {3, 21, 38, 1.4f, .3f}}}, // 0.65 s, then held
    GLAND[] = {{0, {3, 20, 38, 1.4f, .3f}}, {.07f, {0, -10, 39, -1.5f, -.4f}}, {.13f, {-1, -40, 32, -5.6f, -.4f}}, {.2f, {0, -44, 19, -6}}, {.27f, {-2, -40, 18, -6, .3f}}, {.33f, {-3, -36, 13, -5.7f, .4f}}, {.41f, {-5, -28, 8, -4.8f, .5f}}, {.47f, {-6, -18, 8, -3.6f, .5f}}, {.53f, {-6, -14, 6, -2.9f, .6f}}, {.61f, {-6, -10, 5, -2.2f, .6f}}, {.68f, {-4, -8, 4, -1.8f, .5f}}, {.74f, {-3, -4, 4, -1, .3f}}, {.84f, {0, -3, 2, -.4f, .2f}}, {1, {0}}}; // 0.5 s
static float hands[2][6]; // where they are now: with a gun, with the knife
static void hands_move(float now, float dt) {
    static float w0, runT, cutT = -9, airT = -9, k, ground = 1, jump[2][6], from[2][6]; // k: how much of the track to play. from: where a new track takes over, at cutT
    static int air;
    float w = Clamp(hspeed() / (TOPV * wep_speed(SCOPED || ADS)), 0, 1), a[6], b[6], j[6]; // the speed you really have
    w = w0 = fmaxf(w, w0 - 15 * dt); // run into a wall and the hands are home 0.07 s later. Nothing else happens there: no pulling back, no lowering
    if (w < 0.03f) runT = now; // the run starts over once you stood still, not when you only turn round
    if (air != airborne) air = airborne, memcpy(from, jump, sizeof from), cutT = now, airT = now - (air && now - jumpT > 0.1f ? 0.35f : 0), k = air ? 1 : now - landT < 0.1f ? fminf(landV / (0.467f * WS), 1.2f) : 0; // walked off an edge: no push-off. 0.467: a jump on level ground
    ground = Lerp(ground, !air, 1 - expf(-20 * dt)), w *= ground;
    for (int g = 0; g < 2; g++) {
        track(air ? g ? HJUMP : GJUMP : g ? HLAND : GLAND, Clamp((now - airT) / (air ? 0.65f : g ? 0.75f : 0.5f), 0, 1), j);
        for (int i = 0; i < 6; i++) jump[g][i] = Lerp(from[g][i], j[i] * k, sstep(0, 0.06f, now - cutT));
    }
    track(HIDLE, fmodf(now, 2) / 2, a), track(HRUN, fmodf(now - runT, 0.6f) / 0.6f, b);
    for (int i = 0; i < 6; i++) hands[1][i] = Lerp(a[i], b[i], w) + jump[1][i];
    int light = wep == 1 || wep == 5; // shortcut: the recordings have no grenade, it moves like the pistol, and the pistol jumps like the rifle
    float th = fmodf(now - runT, 0.6f) / 0.6f * 2 * PI, s = w * (light ? 0.65f : 1), side = Clamp(vmTilt / (WS * wep_speed(SCOPED || ADS)), -1, 1) * ground;
    float run[6] = {(light ? 0 : -3 * w) + 2.5f * s * cosf(th - 0.9f) - 5 * side, w * (light ? -2.6f : -13.9f) - 2.8f * s * cosf(2 * th), w * w * (light ? 17 : 37) + 3.4f * s * cosf(th - 1.1f), -0.38f * s * sinf(2 * th), 0, -2.3f * side}; // down and closer to you, two dips a loop, and a lean into a strafe
    for (int i = 0; i < 6; i++) hands[0][i] = run[i] + jump[0][i];
}
static void draw_gun(Vector3 at, float t, int flash) {
    int knifeWas = S.knife;
    if (OWN_KNIFE) S.knife = 3; // held and swung like the dagger
    rlPushMatrix();
    rlTranslatef(at.x, at.y, at.z);
    rlRotatef(-yaw, 0, 1, 0);
    rlRotatef(pitch + (VSTILL ? vpun.y : 0), 1, 0, 0); // Valorant: the gun goes up with the view, on screen it stays
    Matrix vm = rlGetMatrixTransform(); // view space: the slash trail lives here, so it turns with you
    eyeM = vm, magOff = magRot = (Vector3){0}, boltZ = boltR = cylO = 0;
    int knife = wep == 2, nade = wep == 5, sniper = wep == 3, custom = (wep == 0 && S.rifleModel == 2 && ownName[0] && gkind(0) < 2) || (sniper && S.sniperModel == 1 && ownName[1] && !gkind(3));
    int silenced = QUIET && wep == 1, mi = wp_of(GID(wep), S.knife);
    int rifle = wep == 0 || (wep > 2 && !nade); // long guns share the rifle position
    if (custom || knife || nade) flash = 0; // shortcut: muzzle position of a custom model is unknown, so no flash
    float dk = Clamp((t - drawT - SWAP / 2) / (VHUD ? 0.21f : fmaxf(0.37f, DEPLOY * 0.85f)), 0, 1), low = (knife ? 0 : powf(1 - dk, VHUD ? 3 : 5)) + dropK; // how far below its place: comes up when drawn (a knife has its own track), drops when put away
    float bx = knife ? 0.12f : nade ? 0.18f : custom ? 0.21f : sniper ? 0.19f : rifle ? 0.17f : 0.12f, by = knife ? -0.09f : nade ? -0.095f : custom ? -0.21f : sniper ? -0.18f : rifle ? -0.165f : -0.12f, bz = knife ? -0.4f : nade ? -0.36f : custom ? -0.56f : sniper ? -0.45f : rifle ? -0.51f : -0.47f; // low-right and held out at arm's length like CS2, so the gun takes less of the screen
    if (VSTILL && !knife && !custom) bx = rifle ? 0.135f : 0.115f, by = rifle ? -0.1f : -0.08f, bz = rifle ? -0.33f : -0.35f; // Valorant: higher and closer
    float hm = VHUD && knife ? 5.5e-4f : 0, gm = VHUD && !knife ? 1 - 0.75f * adsK : 0; // hm: to metres at arm's length
    const float *kh = hands[1], *gh = hands[0];
    float ik = (t - inspT) / (custom ? 2.2f : 3), ie = custom && ik < 1 ? sinf(ik * PI) : 0, o[6]; // inspect: turn the gun to show its side, then back
    Vector3 mid = Vector3Scale(Vector3Add(wp_box().min, wp_box().max), 0.3f); // 0.6 scale / 2
    if (preview) rlRotatef(vmSpin, 0, 1, 0), rlRotatef(-8, 0, 0, 1), rlTranslatef(0, custom ? 0 : -mid.y, custom ? 0.08f : -mid.z); // inventory: turn on the spot about the middle of the weapon
    else {
    float ads = 1 - adsK, wb = walkPh * (FNITE ? 1 : 0.78f), top = -wp_box().max.y * 0.6f - (mi == WP_HUSH ? 0.02f : 0.036f); // wb: CS2 bobs once in 0.98 s at full speed. top: Valorant holds the sights a tenth of the screen under the crosshair, the frame of light is on it (hud_ads)
    bx *= ads, by = Lerp(by, top, adsK), bz = Lerp(bz, -0.26f, adsK);
    float mb = VHUD ? 0 : bobK * (1 - 0.5f * duck) * (VAL ? 0.75f : 1) * (0.25f + 0.75f * ads), jv = VHUD ? 0 : airV, ld = VHUD ? 0 : land_dip(), tl = VHUD ? 0 : tiltK; // CS2-style figure-8 bob; jv: +1 takeoff .. -1 falling
    rlTranslatef(bx + sway.x + sinf(wb) * 0.011f * mb - tl * 0.012f * ads, by + (VHUD ? 0 : sinf(t * 1.6f) * 0.004f) + sway.y - sinf(wb) * sinf(wb) * 0.014f * mb - jv * 0.025f - (VHUD ? 0 : jumpH * 0.012f) - ld * 0.035f - low * 0.2f, bz + kick * (VSTILL ? kick * vkick() * 0.017f : 0.02f) + vmK * 0.07f + fabsf(jv) * 0.012f);
    rlTranslatef(hm * kh[0] + gm * gh[0] / 1000, -hm * kh[1] + gm * gh[1] / 1000, gm * gh[2] / 1000), rlRotatef(gm * gh[5], 0, 0, 1), rlRotatef(gm * gh[4], 0, 1, 0), rlRotatef(gm * gh[3] - low * 40, 1, 0, 0);
    if (!FNITE) rlRotatef(rc.y * (1 - RVIEW), 1, 0, 0), rlRotatef(-rc.x * (1 - RVIEW), 0, 1, 0); // the barrel points where the bullets go
    rlRotatef(-tl * 6 * ads + sinf(wb) * 1.6f * mb, 0, 0, 1), rlRotatef(ld * 6 + jv * 5, 1, 0, 0); // lean into strafes and steps; gun lags down on takeoff, lifts while falling, nods on landing
    rlRotatef(vmK * (wep > 2 ? 14 : rifle ? 8 : 16) + kick * (VSTILL ? kick * vkick() * 1.1f : 2) + sway.y * 120, 1, 0, 0);
    if (VSTILL) rlRotatef(kickSide * kick * kick * vkick() * 1.6f, 0, 0, 1);
    float bk = SNIP(mi) ? (t - boltT + BOLT) / BOLT : 1; // bolt cycle: roll the gun over and pull the bolt
    if (SNIP(mi) && reloadT) bk = (1 - (reloadT - t) / RELOAD(3) - .54f) / .46f;
    if (bk > 0 && bk < 1) { // the bolt side turned up to you
        float e = sstep(.06f, .26f, bk) * (1 - sstep(.74f, .96f, bk)), pull = sstep(.33f, .43f, bk) - sstep(.54f, .64f, bk);
        rlTranslatef(-0.075f * e, 0.075f * e - 0.01f * pull, -0.07f * e + 0.018f * pull), rlRotatef(-8 * e, 0, 1, 0), rlRotatef(5 * e + 3 * pull, 1, 0, 0), rlRotatef(15 * e, 0, 0, 1);
    }
    rlRotatef(-sway.x * 120 + kickSide * kick * (VSTILL ? 0.6f * vkick() : 2), 0, 1, 0);
    rlRotatef(ie * 42, 0, 1, 0), rlRotatef(ie * 25, 0, 0, 1), rlRotatef(-ie * 10, 1, 0, 0);
    if (!custom && !nade) rlRotatef((rifle ? 4 : 3) * ads, 0, 1, 0), rlRotatef((rifle ? -5 : -3) * ads, 0, 0, 1); // cant: show the left side, like modern shooters
    float au = act_u(t);
    if (!knife && !nade && (au >= 0 || (ik < 1 && !custom))) {
        track(au >= 0 ? reload_of(wep)->gun : rifle ? INSPECT : PI_INSPECT, au >= 0 ? au : ik, o);
        if (VSTILL && rifle && au >= 0) o[3] += 20 * (sstep(.04f, .2f, au) - sstep(.58f, .78f, au)); // Valorant: muzzle to the sky while the magazine changes
        rlTranslatef(o[0], o[1], o[2]), rlRotatef(o[4], 0, 1, 0), rlRotatef(o[3], 1, 0, 0), rlRotatef(o[5], 0, 0, 1);
    }
    }
    static float kn[6]; // turn, blade, handle, toss, twist, see Trick
    float move = 0; // seconds into a move of the knife
    if (knife && (preview || iconPass)) memset(kn, 0, sizeof kn);
    else if (knife) {
        static float p[6], p0[6]; // where the hand is, and where it was when this move began: any move can be cut short
        static float at, from, in; // in: how far the free hand is in view
        const Trick *m = &KSWING[!S.knife][swingHeavy ? 2 : swingSide < 0];
        float begun = swingT, u = (t - begun) / m->len;
        if (u >= 1 && swingT < drawT) m = &KDRAW[S.knife], begun = drawT + SWAP / 2, u = fmaxf(0, t - begun) / m->len;
        if (u >= 1) m = &KLOOK[S.knife], begun = inspT, u = (t - begun) / m->len;
        int swing = begun == swingT, draw = m == &KDRAW[S.knife];
        if (!dropK) { // put away: it stays as it is
            if (at != begun) at = begun, from = t, memcpy(p0, p, sizeof p);
            memset(o, 0, sizeof o), memset(kn, 0, sizeof kn);
            if (u >= 0 && u < 1) track(m->hand, u, o), track(m->kn, u, kn), move = u * m->len;
            in = u >= 1 || u < 0 ? 1 : swing ? 1 - 0.25f * (sstep(0, 0.15f, u) - sstep(0.5f, 1, u)) : draw ? sstep(0.6f, 1, u) : 1 - sstep(0, 0.1f, u) + sstep(0.9f, 1, u);
            float b = draw ? 1 : sstep(0, 0.05f, t - from);
            for (int i = 0; i < 6; i++) p[i] = Lerp(p0[i], KHOLD[!S.knife][i] + o[i], b);
        }
        if (VHUD) { // Valorant: the free hand waits open on the left. It comes in once the knife has settled and is out of the way while you look at the knife
            float out = 1 - in, a[6] = {bx + 0.195f + 0.05f * out + hm * (kh[0] - kh[2]), -0.1f - by - 0.2f * out + hm * (kh[1] - kh[3]), -0.34f - bz + 0.08f * out, -6 - 20 * out, 4, 42};
            rlPushMatrix(), rlScalef(-1, 1, 1), rlMultMatrixf(MatrixToFloat(arm_pose(a, Vector3Subtract(SHOULDER, (Vector3){-bx, by, bz})))), rlScalef(-0.6f, 0.6f, 0.6f), draw_hand(&OPEN, 1), rlPopMatrix();
        }
        const Grip *g = &GRIPS[WP_KNIFE + S.knife][R_GRIP];
        rlMultMatrixf(MatrixToFloat(arm_pose(p, Vector3Subtract(SHOULDER, (Vector3){bx, by, bz})))), rlMultMatrixf(MatrixToFloat(QuaternionToMatrix(QuaternionInvert(g->q)))), rlTranslatef(-0.6f * g->p.x, -0.6f * g->p.y, -0.6f * g->p.z);
    }
    rlScalef(0.6f, 0.6f, 0.6f);
    if (custom) {
        // shortcut: the rifle and sniper custom models share the scale / position / rotation sliders; give each its own if both get used
        draw_own(sniper, MatrixMultiply(MatrixMultiply(MatrixScale(S.cScale, S.cScale, S.cScale), MatrixRotateY(S.cRot * DEG2RAD)), MatrixTranslate(S.cX, S.cY, S.cZ)));
    } else if (knife) {
        rlPushMatrix(), draw_knife(kn);
        static const Vector2 TIP[5] = {{0.07f, 0.184f}, {-0.002f, -0.137f}, {-0.003f, -0.205f}, {0, -0.208f}, {-0.061f, -0.246f}}; // y, z in the model
        Matrix km = rlGetMatrixTransform();
        Vector3 tip = {0, TIP[S.knife].x, TIP[S.knife].y}, half = {0, tip.y * 0.3f, S.knife ? tip.z * 0.35f : 0.12f};
        if (S.knife == 1) { // the joints, see draw_balisong
            Matrix up = MatrixTranslate(0, 0.0063f, 0), dn = MatrixTranslate(0, -0.0063f, 0), bm = MatrixMultiply(MatrixMultiply(MatrixMultiply(up, MatrixRotateX(-kn[1] * DEG2RAD)), dn), km), hm = MatrixMultiply(MatrixMultiply(MatrixRotateX(-kn[2] * DEG2RAD), up), bm);
            if (move) slash_trail(1, vm, Vector3Transform((Vector3){0, 0, 0.05f}, hm), Vector3Transform((Vector3){0, 0, 0.125f}, hm), t, t - move, 0.06f);
            km = bm;
        }
        if (move) slash_trail(0, vm, Vector3Transform(half, km), Vector3Transform(tip, km), t, t - swingT < 0.4f ? swingT + 0.06f : t - move, t - swingT < 0.4f ? 0.11f : 0.06f); // an attack leaves none while it winds up
        rlPopMatrix();
    } else if (nade) nade_arms(mi, t);
    else guns_and_hands(mi, t);
    if (VAL && !FNITE && S.charm && !BARE && !custom && !(wep == 1 && OWN_PISTOL) && !preview) draw_charm(mi, at, t);
    if (flash) { // muzzle flash: a star across the bore, two crossed tongues along it and a soft glow, turned and sized differently each shot
        float k = kick * kick, r = (silenced || mi == WP_HUSH || mi == WP_WASP ? 0.05f : sniper || wep == 4 ? 0.26f : rifle ? 0.17f : 0.12f) * k * (0.85f + 0.3f * fabsf(kickSide)), an = kickSide * PI, ln = r * 1.7f;
        float muzzle = wpBox[mi][silenced ? 2 : 0].min.z - 0.01f;
        Vector3 m = {0, 0.03f, muzzle};
        Color hot = {255, 200, 120, 200}, or = {255, 140, 50, 255};
        if (skin_of(mi) > 4) or = SKINS[skin_of(mi)].c, hot = Fade(ColorLerp(or, WHITE, 0.4f), 0.8f); // the finish lights up its flash
        sprites(1, 1);
        if (VSTILL) { // Valorant: a short flame out of the barrel, no star
            float f = (silenced || mi == WP_HUSH || mi == WP_WASP ? 0.45f : 1.45f) * (0.8f + 0.2f * fabsf(kickSide));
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
    magOff = magRot = (Vector3){0}, boltZ = boltR = cylO = 0; // bodies draw the same guns
    rlPopMatrix(), S.knife = knifeWas;
}

#include "menu.h"
#include "nades.h"
#include "test.h"
// ---------- 1v1 arena ----------
int net_port(void), net_open(int port), net_resolve(const char *addr, int port, unsigned *ip, int *oport), net_recv(void *b, int n, unsigned *ip, int *port);
void net_send(const void *b, int n, unsigned ip, int port);
void net_close(void);
const char *net_lan_ip(void);
void upnp_start(int port);
int upnp_stop(void);
const char *upnp_msg(void), *upnp_ip(void);
static void build_sound(Vector3 p) { play_at(sImp[1], p); } // wood knock
static void build_tick(void) { play(fxS[FX_TICK]); }
static void foe_trace(int i, int g, Vector3 h, Vector3 b, float now) { if (!HUSHED(wp_of(g, 0))) tracers[tracerIdx++ % 8] = (Tracer){foe_muz(i, h, b, now), b, now, -1}; }
static void foe_shot(int i, int g, Vector3 h, Vector3 b, float now) { shot_at(wp_of(g, 0), h), whizz(h, b), foe_trace(i, g, h, b, now); } // bots[i] shoots gun g from its eye h at b
static int bot_sees(Vector3 a, Vector3 b) { return clear_line(a, b) && !smoke_blocks(a, b); }
static int soak(float *armor, int dmg) { // what gets through to a person
    if (VAL) { int a = (int)fminf(*armor, roundf(dmg * 0.66f)); *armor -= a; return dmg - a; } // Valorant shields soak up two thirds until they are gone
    if (*armor <= 0) return dmg;
    return *armor = fmaxf(0, *armor - dmg * wear), (int)(dmg * pen);
}
static int player_hurt(int dmg, Vector3 from, float now) { // returns 1 on death. Kevlar takes ~22% while it lasts
    if (php <= 0 || deadUntil || S.mode == LINEUP || S.mode == RANGE) return 0;
    if (FNITE) { int a = (int)fminf(parmor, (float)dmg); parmor -= a, dmg -= a; } // Fortnite: the shield goes first
    else dmg = soak(&parmor, dmg);
    dmgFrom = from, dmgT = now, tag = 1, play(fxS[FX_MEAT]);
    if ((php -= dmg) > 0) { deathT = now - 0.3f; return 0; } // hurt: half-strength red flash
    php = 0, deaths++, streak = 0, deathT = msgT = now, msg = S.mode == SITE ? "Killed. Pre-aim the angle at head height" : "Killed", deadUntil = now + (FNITE ? 1.6f : S.mode == DM ? DM_WAIT : 2.2f), killerP = from, scope = 0;
    return 1;
}
static int slug; // the shot is the Breaker's right click: one shell that bursts into five pellets 7.5 m out
static Vector2 pellet(const ValGun *g, int i) { // where pellet i flies beside the aim, degrees. g: Valorant's gun, 0 the CS2 pump
    float r = (!i ? 0 : g ? i < 6 ? 1.4f : 2.7f : i < 4 ? 1.1f : 2.3f) * (g ? g->wide : 1), a = i * (g ? i < 6 ? 1.257f : 0.698f : i < 4 ? 2.094f : 1.047f);
    return (Vector2){r * cosf(a), r * sinf(a)};
}
static Vector2 slug_bit(int i) { return i ? (Vector2){3.4f * cosf(i * PI / 2), 3.4f * sinf(i * PI / 2)} : (Vector2){0}; } // and the five pieces of a slug that has burst
static float pellet_dmg(const ValGun *g, int part, float d) { return g ? val_dmg((int)(g - VG), d, part) * (S.mode == TAC ? 1 : 2 / 3.0f) : (part ? 9.5f : 16.5f) * Clamp(1.25f - d / 28, 0.1f, 1); } // full damage to 7 m
#define SLUG_R (7.5f * WS) // where it bursts
static int pump_fire(Vector3 eye, float ay, float ap, float now, Vector3 *end) { // ten pellets in a fixed pattern, one in the middle, three round it, six outside: aim decides, not luck. Valorant: the Breaker and the Stub fifteen, 1 + 5 + 9, the Gavel twelve. 1 if it hit someone
    float sum[NBOT] = {0}, slabD = 0;
    int slabB = -1;
    int hd[NBOT] = {0}, v = VAL && !FNITE, any = 0;
    Vector3 at[NBOT];
    const ValGun *g = VLW;
    float far = 0; // where the shell of the Breaker's right click bursts
    Vector3 from = eye;
    if (v && slug) { // it flies as one lump first: whoever or whatever it meets before that takes all of it
        Ray ray = {eye, forward_dir(ay, ap)};
        float best = fminf(map_ray(ray).distance, SLUG_R), q = best;
        int head;
        far = bot_ray(ray, now, &q, &head) >= 0 || best < SLUG_R ? 0 : SLUG_R, from = Vector3Add(eye, Vector3Scale(ray.direction, far));
    }
    for (int i = 0; i < (v ? slug ? 5 : g->pel : 10); i++) {
        Vector2 o = v && slug ? Vector2Scale(slug_bit(i), far > 0) : pellet(v ? g : 0, i);
        Ray ray = {from, forward_dir(ay + o.x, ap + o.y)};
        RayCollision m = map_pass(ray, v ? g->pen : -1); // each one goes through what its gun goes through
        float best = m.hit ? m.distance : 1e9f;
        int head = 0, k = pcHit, wall = mapBlk, bi = bot_ray(ray, now, &best, &head);
        Vector3 e = Vector3Add(from, Vector3Scale(ray.direction, fminf(best, 60)));
        if (!i) *end = e;
        if (bi >= 0) sum[bi] += pellet_dmg(v ? g : 0, head ? 0 : e.y < bots[bi].p.y + EYE * 0.42f ? 2 : 1, best) * pass_left(best), hd[bi] += head, at[bi] = e;
        else if (k >= 0) pc_damage(k, 6, e, now);
        else if (nslab && wall >= 0 && MAP[wall].k == MB_SLAB) slabD += pellet_dmg(v ? g : 0, 1, best), slabB = wall;
        else if (m.hit && S.quality >= 2) decals[decalIdx++ % 64] = (Decal){e, m.normal, now, 0};
    }
    for (int i = 0; i < NBOT; i++) if (sum[i] > 0) hits += !any, any = 1, bot_hit(&bots[i], (int)sum[i], hd[i] >= 5, at[i], eye, now);
    slab_shot(slabB, (int)slabD, now);
    return any;
}
#include "boxfight.h"
static int dm_up(int i);
static Vector3 dm_place(int who, float *yw) { // deathmatch: where to come back. Nobody sees it and the next one is 14 to 28 m away, looking along a way out toward them
    Vector3 best = {0}, to = {0};
    float bc = 1e9f, bd = -1e9f;
    for (int t = 0; t < 40 && bc > 0; t++) {
        Vector3 p = spot_rnd(), n = p;
        float near = 60;
        int seen = 0;
        for (int i = 0; i <= NBOT && !seen; i++) {
            Vector3 q = i == NBOT ? pos : bots[i].p;
            float d = Vector3Distance(p, q) / WS;
            if (i == who || !dm_up(i)) continue;
            if (d < near) near = d, n = q;
            seen = clear_line(up_eye(q), up_eye(p));
        }
        float c = seen ? 200 - near : fmaxf(0, fmaxf(14 - near, near - 28));
        if (c < bc) bc = c, best = p, to = n;
    }
    for (int a = 0; a < 360; a += 45) {
        Vector3 f = forward_dir((float)a, 0);
        RayCollision m = map_ray((Ray){up_eye(best), f});
        float d = (m.hit ? fminf(m.distance, 20) : 20) + 8 * Vector3DotProduct(f, Vector3Normalize(Vector3Subtract(to, best)));
        if (d > bd) bd = d, *yw = (float)a;
    }
    return best;
}
static void dm_respawn(void) { // only you come back, with everything loaded
    pos = dm_place(NBOT, &yaw), vel = (Vector3){0, 0, 0}, pitch = duck = 0, php = 100, parmor = ARMOR0, protT = (float)GetTime() + 2;
    wep = PRIM, lastWep = SLOT2, drawT = (float)GetTime(), reloadT = boltT = scope = 0, gun_reset();
    for (int i = 0; i < 5; i++) ammo[i] = mag(i);
}
// ---------- Grenade Practice ----------
static const Color NC[5] = {{92, 110, 70, 255}, {200, 200, 210, 255}, {150, 150, 150, 255}, {200, 110, 40, 255}, {190, 50, 40, 255}}; // HE, flash, smoke, molotov, incendiary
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
        if (sscanf(l, "%31[^,],%d,%f,%f,%f,%f,%f,%f,%f,%f", m, &u.type, &u.x, &u.y, &u.z, &u.yaw, &u.pitch, &u.hit.x, &u.hit.y, &u.hit.z) != 10 || u.type < 0 || u.type > 4 || !(fabsf(u.x) < 500 && fabsf(u.y) < 100 && fabsf(u.z) < 500 && fabsf(u.yaw) < 1e6f && fabsf(u.pitch) <= 89 && isfinite(u.hit.x + u.hit.y + u.hit.z))) continue; // a file people edit and share
        for (u.map = 0; u.map < NMAPS && strcmp(m, MAP_NAMES[u.map]); u.map++) {}
        if (u.map < NMAPS) lus[nlu++] = u;
    }
    if (f) fclose(f);
}
static void lu_go(const Lineup *u) { pos = (Vector3){u->x, u->y, u->z}, vel = (Vector3){0}, yaw = u->yaw, pitch = u->pitch, nadeType = u->type, stepLag = 0, airborne = 0, skipDelta = 1, memset(nades, 0, sizeof nades), memset(areas, 0, sizeof areas), flashT = -9; }
static void lu_path(Vector3 eye) { // where the grenade in your hand would go. Worked out again only when you move
    static Nade was;
    static int map = -1;
    Nade n = nade_from(eye, vel, yaw, pitch, aimS, nadeType, 0);
    if (map == S.siteMap && !memcmp(&n, &was, sizeof n) && luN) return;
    was = n, map = S.siteMap, luN = 0;
    for (int i = 0; i < 1300; i++) { if (i % 4 == 0) luPath[luN++] = n.p; if (nade_step(&n)) break; }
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
    if (BPRESS(B_BUY) && luBackOn) lu_go(&luBack), play(fxS[FX_TICK]);
    if (BPRESS(B_LAST)) for (int i = 1; i <= nlu; i++) if (lus[(luSel + i) % nlu].map == S.siteMap) { luSel = (luSel + i) % nlu, lu_go(&lus[luSel]), play(fxS[FX_TICK]); break; }
    if (BPRESS(B_USE) && now - doorNear > 0.1f) {
        lu_path(eye);
        if (duck > 0.05f || airborne || hspeed() > 0.2f) msg = "Stand still to save", msgT = now;
        else if (nlu == 256) msg = "256 lineups saved, delete one first", msgT = now;
        else lus[luSel = nlu++] = (Lineup){S.siteMap, nadeType, pos.x, pos.y, pos.z, yaw, pitch, luPath[luN - 1]}, msg = "Lineup saved", msgT = now, lus_save(), play(fxS[FX_TICK]);
    }
    if (IsKeyPressed(KEY_DELETE) && luSel >= 0 && luSel < nlu && lus[luSel].map == S.siteMap && hypotf(lus[luSel].x - pos.x, lus[luSel].z - pos.z) < 1) memmove(lus + luSel, lus + luSel + 1, (--nlu - luSel) * sizeof *lus), luSel = -1, msg = "Lineup deleted", msgT = now, lus_save(), play(fxS[FX_TICK]);
}
static struct { Vector3 eye, vel; float yaw, pitch; } lat; // how you stood a tenth of a second into the last jump
static void throw_nade(Vector3 eye, float now) {
    Nade n = now - latT <= 0.2f ? nade_from(lat.eye, lat.vel, lat.yaw, lat.pitch, aimS, IN_HAND, now) : nade_from(eye, vel, yaw, pitch, aimS, IN_HAND, now);
    throwP = n.p, throwV = n.v, throwT = n.type, throwCnt++, n.by = ME, nades[nadeIdx++ % NNADE] = n;
    luBack = (Lineup){S.siteMap, n.type, pos.x, pos.y - jumpH, pos.z, yaw, pitch}, luBackOn = 1, kills += S.mode == LINEUP;
    nadeT = now, play_me(sWhoosh, 1, 1);
}
static int nade_sel(int d) { // the grenade d further on, or the next after it that you have. -1: none
    int n = S.mode == LINEUP ? 5 : 4;
    for (int k = d; k < n + d; k++) if (!BUYS || nadeCnt[(nadeType + k) % n] > 0) return (nadeType + k) % n;
    return -1;
}
#define NADES (ONMAP && !FNITE && nade_sel(0) >= 0)
static void nade_take(int type, float now) { // into your hand
    if (wep != 5) lastWep = wep, swapT = now;
    wep = 5, nadeType = type, drawT = now, pinT = relT = scope = reloadT = 0, inspT = swingT = -9, gun_reset(), play_me(fxS[FX_EQUIP], 1, 1);
}
static void nade_hand(int l, int r, Vector3 eye, float now, float dt) { // as in CS2: a button pulls the pin, letting go throws it a tenth of a second later. Left button full, right one underhand, both in between
    static int late;
    if (jumpT && now >= jumpT + 0.1f) { // a jump throw takes the pose of this moment, whenever in the next 0.2 s it leaves your hand. 1/256 s: measured 218.87 u/s upwards, not 222
        float d = now - jumpT - 0.1f;
        lat.eye = Vector3Subtract(eye, Vector3Scale(vel, d)), lat.vel = Vector3Add(vel, (Vector3){0, MOVES[MV].gravity * WS * (d - 1 / 256.0f), 0}), lat.yaw = yaw, lat.pitch = pitch, latT = jumpT + 0.1f, jumpT = 0;
    }
    if (wep != 5 || deadUntil) { pinT = relT = 0, aimS = 1; return; }
    if (THROWN || (!relT && BUYS && nadeCnt[NSLOT(nadeType)] < 1)) { // gone: the same kind again if you have one, else what you held before
        if (!THROWN || now - nadeT > 0.5f) {
            if ((BUYS || S.mode == LINEUP) && nade_sel(0) == nadeType) nade_take(nadeType, now);
            else wep = lastWep == 5 ? 2 : lastWep, lastWep = wep == 2 ? SLOT2 : 2, pinT = relT = 0, drawT = now, play_me(wep == 2 ? sShing : fxS[FX_EQUIP], 1, 1);
        }
    } else if (relT) {
        if (now < relT + 0.1f * (1 + late)) return;
        if (!late && jumpT) late = 1; // let go just before the jump: once a tenth later, in time for its pose
        else nadeCnt[NSLOT(nadeType)] -= BUYS, throw_nade(eye, now);
    } else if (pinT) {
        float to = l && r ? 0.5f : l;
        if (!l && !r) relT = now, late = 0; else aimS += Clamp(to - aimS, -1.3f * dt, 1.3f * dt);
        if (pinT <= now - 0.24f && pinT > now - 0.24f - dt) IN_HAND == 3 ? play_me(sNade[2], 0.35f, 1.5f) : play_me(sNade[0], 1, 1);
    } else if (aimS = 1, (l || r) && now - drawT > DEPLOY && !(S.mode == TAC && now < tac.live)) pinT = now, aimS = l && r ? 0.5f : l;
}
static void nade_you(int dmg, int by, int gun, Vector3 at, float now) { // your own grenades and theirs hurt you, those of your team do not
    if (GUEST) return; // the host has the same grenade
    if (S.mode == ARENA) host_hurt(net_no(ME), net_no(by), dmg, 0, gun, now);
    else if (S.mode != TAC) player_hurt(dmg, at, now);
    else if (by == ME || TEAM(by)) tac_hurt(ME, dmg, 0, by, gun, at, now);
}
static void nade_hurt(int i, int dmg, int by, int gun, Vector3 at, Vector3 eye, float now) { // bots[i], whoever that is in this mode
    int self = HOST && i == by && net_person(i); // a guest in the way of their own
    if (dmg < 1 || (MATES(i, by) && !self)) return;
    if (HOST && ((by != ME && net_person(by)) || self)) { host_hurt(net_no(i), net_no(by), dmg, 0, gun, now); return; }
    killGun = gun;
    if (S.mode == ARENA) arena_hit(i, dmg, 0, at, now);
    else if (S.mode == TAC && by != ME) tac_hurt(i, dmg, 0, by, gun, at, now);
    else bot_hit(&bots[i], dmg, 0, at, eye, now);
    killGun = -1;
}
static void nade_go(Nade *n, Vector3 eye, float now) { // detonate
    n->live = 0;
    if (S.mode == LINEUP) lu_landed(n, now);
    if (n->type == 0) {
        snd_put(fxS[FX_BOOM], &n->p, 1.3f, 0.95f + frand() * 0.1f, 22, 1), burst(n->p, (Color){255, 170, 70, 255}, 40, 9), boomT = now, boomP = n->p;
        for (int k = 0; k < 6; k++) puff(n->p, (Vector3){frand() - 0.5f, frand(), frand() - 0.5f}, (Color){70, 64, 58, 255}, 1.6f);
        for (int i = 0; i < NNADE; i++) if (areas[i].type == 2 && area_on(&areas[i], now) && Vector3Distance(areas[i].p, n->p) < 250 * UNIT) smk[i].hole = n->p, smk[i].holeT = now;
        pen = 0.6f, wear = 0.2f;
        for (int i = 0; i < NBOT && (!n->remote || HOST); i++) if (bots[i].hp > 0) nade_hurt(i, he_dmg(n->p, bots[i].p), n->by, 5, Vector3Add(bots[i].p, (Vector3){0, 1.2f, 0}), eye, now);
        for (int i = 0; i < nslab && !GUEST; i++) slab_dmg(i, he_dmg(n->p, Vector3Subtract(slab[i].c[0], (Vector3){0, slab[i].b[0]->s.y / 2, 0})) * 2, now);
        int d = (n->remote ? HOST && !deadUntil : BOTS) ? he_dmg(n->p, pos) : 0;
        if (d) n->remote ? nade_hurt(ME, d, n->by, 5, pos, eye, now) : nade_you(d, n->by, 5, n->p, now);
        pen = 0.775f, wear = 0.5f;
    } else if (n->type == 1) {
        float full, all;
        snd_put(fxS[FX_POP], &n->p, 1, 0.95f + frand() * 0.1f, 18, 1), burst(n->p, WHITE, 16, 6);
        if (clear_line(n->p, eye) && (n->by == ME || !MATES(ME, n->by))) {
            flash_len(ang_to(eye, n->p), Vector3Distance(eye, n->p), &full, &all);
            if (now + all > flashT + flashAll) flashT = now, flashFull = full, flashAll = all; // a weaker one does not end a stronger one
        }
        for (int i = 0; i < NBOT && (!n->remote || netHost); i++) { // the host's bots are blinded by everybody's
            Vector3 h = bot_head(&bots[i], now), to = Vector3Subtract(n->p, h);
            if (bots[i].hp <= 0 || MATES(i, n->by) || !clear_line(n->p, h)) continue;
            flash_len(S.mode == TAC ? Vector3Angle(forward_dir(pl[i].yaw, pl[i].pitch), to) * RAD2DEG : 0, Vector3Length(to), &full, &all);
            bots[i].blindT = fmaxf(bots[i].blindT, now + full + 0.12f * (all - full)), bots[i].seen = 0; // they make something out again before it is all gone
        }
    } else {
        RayCollision g = map_ray_to((Ray){Vector3Add(n->p, (Vector3){0, 0.1f, 0}), {0, -1, 0}}, 128 * UNIT);
        play_at(sNade[FIRE(n->type) ? 2 : 3], n->p);
        if (!g.hit || g.distance >= 128 * UNIT) return; // a molotov that bursts high up in the air burns nobody
        Area *a = &areas[areaIdx++ % NNADE];
        *a = (Area){g.point, now, 149 * UNIT, now, n->type, n->remote, n->by};
        if (FIRE(n->type)) fire_lay(a);
    }
}
static void nade_meet(Nade *n, Vector3 eye, float now) { // it bounces off people, for 2 damage. Not between players on a server: each of them would see it land elsewhere
    for (int i = 0; i < 10; i++) {
        int me = i == ME;
        if (n->met >> i & 1 || i == n->by || (me ? !BOTS || php <= 0 || deadUntil : i >= NBOT || bots[i].hp <= 0)) continue;
        Vector3 f = me ? pos : bots[i].p, d = {n->p.x - f.x, 0, n->p.z - f.z};
        if (n->p.y < f.y || n->p.y > f.y + BODY_H || Vector3Length(d) > 0.45f) continue;
        n->met |= 1u << i, d = Vector3Normalize(d);
        if (Vector3DotProduct(n->v, d) < 0) n->v = Vector3Scale(Vector3Reflect(n->v, d), 0.3f);
        pen = 0.5f, wear = 0;
        if (me) nade_you(2, n->by, 5, n->p, now); else if (!n->remote) nade_hurt(i, 2, n->by, 5, n->p, eye, now);
        pen = 0.775f, wear = 0.5f;
    }
}
static void nades_tick(float now, Vector3 eye) {
    nadeNow = now;
    for (int i = 0; i < NNADE; i++) {
        Nade *n = &nades[i];
        while (n->live && n->age < now - n->t) {
            int was = n->hits, go = nade_step(n);
            if (n->hits != was && Vector3Length(n->v) > 0.8f) snd_put(sNade[1], &n->p, fminf(0.25f + Vector3Length(n->v) * 0.08f, 1), (n->type == 1 ? 1.15f : n->type ? 0.9f : 1) * (0.94f + frand() * 0.12f), 9, 0.6f);
            if (!netOn && S.mode != LINEUP) nade_meet(n, eye, now);
            for (int k = 0; n->type == 2 && k < NNADE; k++) go |= FIRE(areas[k].type) && area_on(&areas[k], now) && fire_at(&areas[k], n->p, now); // smoke that comes down in a fire goes off at once
            if (go) nade_go(n, eye, now);
        }
    }
    for (int i = 0; i < NNADE; i++) {
        Area *a = &areas[i];
        if (!area_on(a, now)) continue;
        if (a->type == 2) { smoke_fill(i, now); continue; }
        int lit = 0, wet = 0;
        for (int j = 0; j < a->nf; j++) {
            int in = 0;
            for (int k = 0; k < NNADE; k++) in |= areas[k].type == 2 && area_on(&areas[k], now) && smoke_den(k, Vector3Add(a->f[j], (Vector3){0, 0.3f, 0}), now) > 0.3f;
            lit += fire_lit(a, j, now), wet += in, a->out |= (unsigned)in << j;
        }
        if (wet * 3 > a->nf) { a->t = 0, play_at(sWhoosh2, a->p); continue; } // smoke on more than a third of it puts all of it out
        if (!lit || (a->remote && !HOST) || now - a->tick < 0.2f) continue;
        a->tick += 0.2f, a->dmg = (int)fminf(a->dmg + 1, 8), pen = 1, wear = 0; // 1, 2, 3 .. 8 every 0.2 s, straight through armor
        for (int j = 0; j < NBOT; j++) if (bots[j].hp > 0 && fire_at(a, bots[j].p, now)) nade_hurt(j, a->dmg, a->by, 6, Vector3Add(bots[j].p, (Vector3){0, 1, 0}), eye, now);
        if ((a->remote ? !deadUntil : BOTS) && jumpH < 0.3f && fire_at(a, pos, now)) a->remote ? nade_hurt(ME, a->dmg, a->by, 6, pos, eye, now) : nade_you(a->dmg, a->by, 6, a->p, now);
        pen = 0.775f, wear = 0.5f;
    }
}
static void door_turn_v(int i, float now) { if (now - vdT[i] > 1.4f) vdOpen[i] = !vdOpen[i], vdT[i] = now, play_at(sShing, vdoor[i]->c), play_at(fxS[FX_LAND], vdoor[i]->c); }
static int swNear = -1; // the switch in reach
static int slab_in(int i) { // somebody stands in it
    for (int j = 0; j < 10; j++) if (j == ME ? !deadUntil : j < NBOT && bots[j].hp > 0) { Vector3 p = Vector3Subtract(j == ME ? pos : bots[j].p, Vector3Lerp(slab[i].c[0], slab[i].c[1], 0.5f)); if (fabsf(p.y + BODY_H / 2) < 4 && hypotf(p.x, p.z) < Vector3Length(slab[i].d) + 0.5f) return 1; }
    return 0;
}
static void slab_turn(int i, float now) { if (slab[i].hp > 0 && now - slab[i].t > 1) slab[i].shut = !slab[i].shut, slab[i].t = now, play_at(sShing, slab[i].c[0]), play_at(fxS[FX_LAND], slab[i].c[1]); }
static void slab_dmg(int i, int dmg, float now) {
    if (slab[i].hp <= 0 || dmg < 1) return;
    slab[i].hp -= dmg, slab[i].hitT = now;
    if (slab[i].hp > 0) return;
    slab[i].hp = 0, doors_set(now), nav_near(slab[i].c[0]);
    for (int k = 0; k < 2; k++) { play_at(sImp[1], slab[i].c[k]), burst(slab[i].c[k], (Color){150, 144, 134, 255}, 30, 7); for (int j = 0; j < 5; j++) puff(slab[i].c[k], (Vector3){frand() - 0.5f, frand(), frand() - 0.5f}, (Color){150, 144, 134, 255}, 1.4f); }
    play_at(fxS[FX_BOOM], slab[i].c[0]);
}
static void slab_shot(int blk, int dmg, float now) { // a bullet of yours stopped in that block
    for (int i = 0; blk >= 0 && i < nslab; i++) if (&MAP[blk] == slab[i].b[0] || &MAP[blk] == slab[i].b[1]) { hitT = now; if (GUEST) ev_add(EV_HIT, i, dmg < 255 ? dmg : 255); else slab_dmg(i, dmg, now); }
}
static int slab_way(int i, Vector2 d, float now) { // bots[i] walks toward d and a shut door is in the way: shoots it down. 1: waits
    Bot *b = &bots[i];
    for (int k = 0; k < nslab; k++) {
        Vector3 m = Vector3Lerp(slab[k].c[0], slab[k].c[1], 0.5f), v = Vector3Subtract(m, b->p);
        float l = hypotf(v.x, v.z);
        if (slab[k].hp <= 0 || slab[k].open > 0.8f || l > 4 || fabsf(v.y) > 4 || v.x * d.x + v.z * d.y < 0.5f * l) continue;
        if (now - slab[k].hitT > 0.1f) slab_dmg(k, 39, now), b->shotT = now, foe_shot(i, S.mode == TAC ? pl[i].gun : 0, bot_head(b, now), Vector3Add(m, (Vector3){0, frand() - 0.5f, 0}), now);
        return l < 2.6f;
    }
    return 0;
}
static void gates_doors(float now) { // walk into a gate: out of the other one, or out of its exit. Doors: Use, and bots open what is in their way
    if (vdMap != S.siteMap) doors_find();
    int nd = -1;
    for (int i = 0; i < nvd; i++) {
        if (Vector2Distance((Vector2){pos.x, pos.z}, (Vector2){vdoor[i]->c.x, vdoor[i]->c.z}) < DOOR_R + 1.4f) nd = i;
        for (int j = 0; j < NBOT && !GUEST; j++) if (bots[j].hp > 0 && bots[j].moving && !vdOpen[i] && Vector2Distance((Vector2){bots[j].p.x, bots[j].p.z}, (Vector2){vdoor[i]->c.x, vdoor[i]->c.z}) < DOOR_R + (S.mode == TAC ? 6 : 1.5f)) door_turn_v(i, now); // 5v5: they run, the wing takes 1.4 s
    }
    doorNear = nd >= 0 && now - vdT[nd] > 1.4f ? now : doorNear;
    if (nd >= 0 && BPRESS(B_USE) && !deadUntil) door_turn_v(nd, now), ev_add(EV_DOOR, nd, 0);
    swNear = -1;
    for (int i = 0; i < nslab; i++) {
        if (slab[i].hp > 0 && nd < 0 && Vector2Distance((Vector2){pos.x, pos.z}, slab[i].sw) < 1.8f && fabsf(pos.y - floor_h(slab[i].sw.x, slab[i].sw.y)) < 1.5f) swNear = i, doorNear = now;
        if (slab[i].shut && slab[i].open > 0.05f && !GUEST && slab_in(i)) slab[i].shut = 0, slab[i].t = now - 0.8f * (1 - slab[i].open); // opens again rather than crush somebody
    }
    if (swNear >= 0 && BPRESS(B_USE) && !deadUntil) slab_turn(swNear, now), ev_add(EV_DOOR, 2 + swNear, 0);
    doors_set(now);
    const short *g = MD->v ? MD->v->gate : 0;
    if (!g || !g[0] || CUSTOM || (S.mode == TAC && now < tac.live)) return;
    int in = 0;
    for (int i = 0; i < 2; i++) {
        Vector2 p = vm_at(MD->v, g[3 * i], g[3 * i + 1]), q;
        const short *o = MD->v->gout[0] ? MD->v->gout + 3 * i : g + 3 - 3 * i;
        q = vm_at(MD->v, o[0], o[1]);
        if (Vector2Distance((Vector2){pos.x, pos.z}, p) > 1.3f || deadUntil) continue;
        in = 1;
        if (gateIn) break; // just came out here
        float turn = o[2] - yaw, c = cosf(turn * DEG2RAD), s = sinf(turn * DEG2RAD);
        play_at(sWhoosh2, (Vector3){p.x, 1, p.y}), pos = (Vector3){q.x, floor_h(q.x, q.y), q.y}, yaw += turn, vel = (Vector3){vel.x * c - vel.z * s, vel.y, vel.x * s + vel.z * c}, stepLag = 0, gateT = now;
        play_me(sWhoosh2, 1, 1);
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
            bots[j] = (Bot){p, 100, 0, bot_rt(j), frand() * 6, .walk = 1, .nwp = 1, .wp = {{at.x, at.z}}};
            continue;
        }
        float lx = MD->lane[dr]; // spawn-side lane clear of crates and walls
        bots[j] = (Bot){{lx + (k == 2 ? 0.8f : 0), 0, 15.5f - k * 0.8f}, 100, 0, bot_rt(j), frand() * 6};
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
            if (bombT && navD[k][nav_cell(bots[k].p.x, bots[k].p.z)] * NVC / (4.4f * WS) + DEFUSE_T + 0.5f > BLAST - (now - bombT)) bots[k].walk = 0, bots[k].plan = -1; // too late to defuse: it stays away and keeps its rifle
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
        float y = atan2f(t.x - h.x, h.z - t.z) * RAD2DEG + (tm.k % 3 - 1) * 16, p = -5 + tm.k / 3 * 15;
        for (int go = tm.k >= 12, a = 1; a; a = 0) {
            Nade n = nade_from(h, (Vector3){0}, go ? tm.by : y, go ? tm.bp : p, Vector3Distance(h, t) < 13 ? 0.5f : 1, 1, now);
            n.remote = 1; // its own side looks away
            if (go) { if (tm.best < 9) nades[nadeIdx++ % NNADE] = n, tb[tm.who].flash = 0, play_at(sWhoosh, h); tm.st = 3, tm.go = now + (tm.best < 9 ? 1.65f : 0); break; }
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
static int bot_go(Bot *b, Vector2 want, float dt) { // speeds up, slows down and turns like somebody with a weight, slides along walls. 1: stuck
    float d = Vector2Distance(b->v, want), hit = 0;
    if (d < 1e-4f && Vector2Length(want) < 1e-4f) return 0;
    b->v = Vector2MoveTowards(b->v, want, dt * (9 + 6 * d));
    float nx = b->p.x + b->v.x * dt, nz = b->p.z + b->v.y * dt;
    if (NAV) {
        int c = nav_cell(b->p.x, b->p.z);
        if (!nav_ok(c, nav_cell(nx, b->p.z))) nx = b->p.x, b->v.x = 0, hit++;
        if (!nav_ok(c, nav_cell(nx, nz))) nz = b->p.z, b->v.y = 0, hit++;
        Vector2 l = nav_lean(nx, nz);
        if (fabsf(l.x) > 0.2f) nx -= copysignf(fminf(fabsf(l.x) - 0.2f, 6 * dt), l.x), b->v.x *= b->v.x * l.x < 0;
        if (fabsf(l.y) > 0.2f) nz -= copysignf(fminf(fabsf(l.y) - 0.2f, 6 * dt), l.y), b->v.y *= b->v.y * l.y < 0;
    } else {
        if (in_block(nx, b->p.z, 0.35f)) nx = b->p.x, b->v.x = 0, hit++;
        if (in_block(nx, nz, 0.35f)) nz = b->p.z, b->v.y = 0, hit++;
    }
    if (MD->v) bot_step(b, nx, nz, dt); else b->p.x = nx, b->p.z = nz;
    return hit > 1;
}
static void bots_tick(float now, float dt, Vector3 eye) { // walking, deathmatch respawns, the bomb
    if (S.mode == DM || (S.mode == TAC && now < tac.live && !tac.bars)) return; // deathmatch: dm_tick
    for (int i = 0; i < NBOT; i++) {
        Bot *b = &bots[i];
        b->moving = 0;
        if (b->hp <= 0) continue;
        if (!b->walk || (S.mode == TAC ? pl[i].stand : b->seen) || (b->iwp >= b->nwp && BUYS)) { bot_go(b, (Vector2){0}, dt); continue; } // a bot that sees you stops and fights
        if (b->iwp >= b->nwp) bot_goal(b);
        Vector2 g = b->wp[b->iwp], d = {g.x - b->p.x, g.y - b->p.z};
        float l = sqrtf(d.x * d.x + d.y * d.y);
        if (l < 0.3f || (NAV && l < 0.8f)) { b->iwp++, bot_go(b, b->v, dt); continue; }
        if (NAV && l > 1.5f * NVC) g = nav_ahead(i, b->p.x, b->p.z), d = (Vector2){g.x - b->p.x, g.y - b->p.z}, l = fmaxf(Vector2Length(d), 0.01f);
        float sp = S.mode == TAC ? b->plan ? 2.4f : 4.9f : b->plan == 3 || (S.mode == MATCH && bombT) ? 4.4f : 2.4f; sp *= WS; // a push or a retake runs, and you hear it
        d = Vector2Scale(d, 1 / l);
        if (S.mode == TAC && tac_fire((Vector3){b->p.x + d.x * 0.6f, b->p.y, b->p.z + d.y * 0.6f}, now) > 0 && tac_fire(b->p, now) <= 0) { bot_go(b, (Vector2){0}, dt); continue; } // waits for the fire to burn out
        if (nslab && slab_way(i, d, now)) { bot_go(b, (Vector2){0}, dt); continue; }
        if (bot_go(b, Vector2Scale(d, sp), dt) && !NAV) { if (!BUYS) bot_goal(b); else b->p.x += (frand() - 0.5f) * 0.1f; } // stuck
        if (S.mode == TAC && now < tac.live && bar_stop(&b->p, TEAM(i) != tac.atk)) { b->v = (Vector2){0}; continue; } // waits at the barrier
        sp = Vector2Length(b->v), b->face = sp > 0.5f ? atan2f(b->v.x, b->v.y) : atan2f(d.x, d.y);
        b->moving = 1;
        if (step_due(&b->stepT, BID_BOT(b - bots), dt * sp / 2.2f / WS, now)) step_at(b->p); // footsteps: loud and panned in Sound Hunt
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
static Body dm_body(int i, float now);
static Body bot_body(int i, float now, Vector3 eye) { // bots[i], whoever it is in this mode. Once dead it sinks into the floor; where rounds are played it lies there until the next one
    Bot *b = &bots[i];
    Body o = S.mode == TAC && !AFAR(i) ? tac_body(i, now) : FOE || S.mode == TAC ? opp_body(i, now) : S.mode == DM ? dm_body(i, now) : match_body(i, now, eye);
    if (!FOE && !ROUNDS && S.mode != DM) o.wep = 0, o.skin = 1, o.low = !b->seen || b->hp <= 0 ? 1 : 1 - Clamp((now - b->seen) / bot_react(b, bot_head(b, now), eye) * 3, 0, 1);
    o.id = BID_BOT(i), o.shotT = b->shotT, o.hitT = b->hitT, o.deadT = b->hp > 0 ? 0 : b->deadT;
    if (!netOn || (netWins && !AFAR(i))) o.ads = !((o.wep & 7) % 3) && (b->seen || now - b->shotT < 0.5f) && hypotf(o.v.x, o.v.z) < 2; // bots: rifles and snipers look down the sights where they stand, on the move they shoot from the hip
    if (b->hp <= 0 && !ROUNDS) o.p.y -= 3.5f * fmaxf(0, now - b->deadT - 1.9f);
    return o;
}
#include "server.h"
#include "dm.h"

static void sell_item(int i) {
    Kit k = my_kit();
    int had = ownGun;
    if (!kit_sell(&k, i, BURN_CT)) return;
    kit_use(&k), ev_add(EV_SELL, i, 0), play(fxS[FX_TICK]);
    if (had >= 0 && ownGun < 0 && wep == (had & 7)) wep = lastWep = 1;
}
static void throw_shell(Vector3 eye, float now) { // out of the right side of the gun
    Vector3 f = forward_dir(yaw, pitch), rt = Vector3Normalize(Vector3CrossProduct(f, (Vector3){0, 1, 0}));
    int slow = MANUAL; // pulled out by hand, not blown out, and closer to the middle: the gun is turned over then
    shells[shellIdx++ % 24] = (Shell){Vector3Add(Vector3Add(eye, Vector3Scale(f, 0.6f)), Vector3Add(Vector3Scale(rt, slow ? 0.15f : 0.22f), (Vector3){0, slow ? -0.13f : -0.2f, 0})), Vector3Add(vel, Vector3Add(Vector3Scale(rt, (2.2f + frand()) * (slow ? 0.5f : 1)), (Vector3){(frand() - 0.5f) * 0.6f, (2 + frand()) * (slow ? 0.7f : 1), (frand() - 0.5f) * 0.6f})), Vector3Normalize((Vector3){frand() - 0.5f, frand() - 0.5f, frand() - 0.5f}), now, (900 + frand() * 900) * (slow ? 0.6f : 1), 0, 0, wep};
}
#define SHELL_OUT (!MANUAL ? 0 : wep == 4 ? 0.36f : 0.43f * BOLT) // see bolt_cycle
#define BOLT_SND (wep == 3 ? 0.64f * BOLT : 0.75f)
static void buy_item(int i, float now) {
    const Ware *w = &SHOP[i];
    if (S.mode == DM) {
        if (i >= NSHOP || w->gun < 0) return;
        own_gun(w->gun), play(fxS[FX_TICK]), buyOpen = 0, clickHold = 1; // one click and on with it
    } else {
        Kit k = my_kit();
        if (!kit_buy(&k, i, BURN_CT)) { play(fxS[FX_NO]); return; }
        kit_use(&k), ev_add(EV_BUY, i, 0), play(fxS[FX_TICK]);
    }
    if (w->gun >= 0) lastWep = wep, wep = w->gun & 7, ammo[wep] = mag(wep), drawT = now, reloadT = scope = 0, gun_reset();
    if (w->nade) nadeType = w->nade - 1;
}
static RenderTexture buyRT[NA(SHOP_VAL)]; // the guns of the buy menu, drawn before the frame
static void buy_icon(int i, Vector2 c, float s) { // flat 2D icons for gear and grenades
    Color m = {200, 204, 210, 255}, d = {70, 74, 80, 255};
    if (i == 2) { // vest + helmet
        DrawRectangleRounded((Rectangle){c.x - 34 * s, c.y - 20 * s, 68 * s, 50 * s}, 0.3f, 8, m);
        DrawTriangle((Vector2){c.x - 34 * s, c.y + 26 * s}, (Vector2){c.x, c.y + 50 * s}, (Vector2){c.x + 34 * s, c.y + 26 * s}, m);
        DrawCircleSector((Vector2){c.x, c.y - 26 * s}, 24 * s, 180, 360, 24, d);
        DrawRectangle((int)(c.x - 30 * s), (int)(c.y - 28 * s), (int)(60 * s), (int)(5 * s), d);
        return;
    }
    if (i == 6 && !BURN_CT) { // molotov: bottle and flame
        DrawRectangleRounded((Rectangle){c.x - 16 * s, c.y - 10 * s, 32 * s, 58 * s}, 0.4f, 8, (Color){120, 160, 90, 255});
        DrawRectangle((int)(c.x - 6 * s), (int)(c.y - 32 * s), (int)(12 * s), (int)(24 * s), (Color){120, 160, 90, 255});
        DrawTriangle((Vector2){c.x - 10 * s, c.y - 32 * s}, (Vector2){c.x + 10 * s, c.y - 32 * s}, (Vector2){c.x + 2 * s, c.y - 62 * s}, (Color){255, 140, 40, 255});
        return;
    }
    Color b = i == 3 ? (Color){92, 110, 70, 255} : i == 4 ? m : i == 6 ? (Color){190, 60, 55, 255} : (Color){110, 124, 140, 255}; // HE olive, flash light, smoke blue-gray, incendiary red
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
    static const char *COL[2][6] = {{"PRIMARY", "GEAR", "GRENADES", "SIDEARM"}, {"SIDEARMS", "SMG / SHOTGUN", "RIFLES", "SNIPER / HEAVY", "SHIELDS", "UTILITY"}};
    const Color C_MONEY = {120, 220, 120, 255};
    int v = VAL, dmf = S.mode == DM, nc = dmf ? v ? 4 : 2 : v ? 6 : 4, i = 0, at = 0;
    DrawRectangle(0, 0, W, H, Fade(v ? V_NAVY : C_BG, 0.86f));
    float x0 = W * (v ? 0.05f : 0.08f), y0 = 70 * U, gap = (v ? 12 : 18) * U, cw = (W - 2 * x0 - (nc - 1) * gap) / nc, top = y0 + 130 * U, ht = H - top - (v ? 158 : 110) * U, left = fmaxf(0, BUY_T - (now - roundT));
    txt(dmf ? "GUNS" : "BUY", x0, y0, 64, C_TEXT);
    if (!dmf) txt(TextFormat("Buy time  %.0f s", left), x0 + 150 * U, y0 + 26 * U, 24, C_MUTED);
    if (S.mode == TAC && VAL) txt(TextFormat("Next round at least  %d cr", (int)fminf(9000, money + 1900 + 500 * fminf(tac.lost[0], 2))), x0 + 340 * U, y0 + 26 * U, 24, C_MUTED); // what a loss pays
    rrect((Rectangle){x0, y0 + 80 * U, W - 2 * x0, 4 * U}, 2 * U, Fade(WHITE, 0.08f));
    if (!dmf) rrect((Rectangle){x0, y0 + 80 * U, (W - 2 * x0) * left / BUY_T, 4 * U}, 2 * U, left < 5 ? C_RED : C_ACCENT);
    const char *mt = TextFormat(CASH, money);
    if (!dmf) txt(mt, W - x0 - tw(mt, 64), y0, 64, C_MONEY);
    for (int c = 0; i < NSHOP; c++) {
        int n = 0;
        while (i + n < NSHOP && SHOP[i + n].col == c) n++;
        if (dmf && SHOP[i].gun < 0) { i += n; continue; }
        float cx = x0 + at++ * (cw + gap), rh = v ? (ht - 5 * gap) / 6 : n < 2 ? (ht - gap) / 2 : (ht - (n - 1) * gap) / n;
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
            const char *pc = dmf ? st ? "YOURS" : "" : st == 1 && w->nade && !have ? "FULL" : st == 1 ? (lim > 1 ? TextFormat("%d / %d", have, lim) : sell && over ? "SELL" : "OWNED") : v && tac.ask && tac.ask == w->gun + 1 ? "ASKED" : w->price ? TextFormat(v ? "%d" : CASH, COST(i)) : "FREE";
            txt(pc, r.x + r.width - pad - tw(pc, nz), by, nz, st == 1 ? C_ACCENT : st == 2 ? C_RED : C_MONEY);
            if (w->nade && have && st != 1) txt(TextFormat("%d / %d", have, lim), r.x + r.width - pad - tw(TextFormat("%d / %d", have, lim), 20), r.y + (v ? 8 : 16) * U, 20, C_ACCENT);
            if (over && LPRESS) buy_item(i, now);
            if (!dmf && over && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) { if (v && S.mode == TAC && st != 1 && w->gun >= 0 && w->price) tac.ask = tac.ask == w->gun + 1 ? 0 : w->gun + 1, play(fxS[FX_TICK]); else sell_item(i); } // a gun you do not have: ask for it
        }
    }
    for (int k = 0, n = 0; v && S.mode == TAC && k < 4; k++) if (pl[k].ask && pl[k].up) { // the mates who ask you for a gun
        int id = 130 + k, g = pl[k].ask - 1;
        const char *s = TextFormat("%s wants a %s   %d", tac_name(k), gun_name(g), gun_price(g));
        Rectangle r = {x0 + n++ * (W - 2 * x0 + gap) / 4, H - 122 * U, (W - 2 * x0 - 3 * gap) / 4, 38 * U};
        int over = hover_track(id, r);
        DrawRectangleRec(r, Fade(ColorBrightness(C_GLASS, 0.15f * hov[id]), 0.95f)), DrawRectangleLinesEx(r, 1 * U, Fade(C_ACCENT, 0.4f + 0.6f * hov[id])), ctxt(s, r.x + r.width / 2, r.y + 8 * U, 21, money < gun_price(g) ? C_MUTED : C_TEXT);
        if (over && LPRESS) tac_treat(k, now);
    }
    ctxt(TextFormat(dmf ? "Click or 1 - 9: take it, free and as often as you like      %s / ESC close" : v ? S.mode == TAC ? "Click or 1 - 9: buy      Right click: sell, or ask a mate for it      %s / ESC close" : "Click or 1 - 9 to buy      Right click: sell      %s / ESC close" : "Click or 1 - 8 to buy      %s / ESC close", key_name(S.bind[B_BUY])), W / 2.0f, H - 70 * U, 22, C_MUTED);
}

#include "hud.h"
#include "lobby.h"
#include "loadout.h"
#include "import.h"

int main(int argc, char **argv) {
    for (int i = 0; i < NMAPS; i++) vm_build(&MAPS[i]);
    if (argc > 1 && !strcmp(argv[1], "--selftest")) { if (argc > 2) SetRandomSeed(atoi(argv[2])); return selftest(); } // --selftest 7: other dice. A few bot checks need normal luck and can fail then
    if (argc > 1 && !strcmp(argv[1], "--feel")) return !feel_test(1);
    ChangeDirectory(GetApplicationDirectory()); // music/, downloads/ and your models are next to the exe, even from a shortcut
    data_init(), load_settings(), load_hist(), profile_load(), bots_load(), hub_init();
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
    snd_load(), load_custom_sounds();
    if (DirectoryExists("music")) songs = LoadDirectoryFilesEx("music", ".mp3;.ogg;.wav;.flac;.qoa", false);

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
    wpnLoc = GetShaderLocation(sh, "wpn"), paintLoc = GetShaderLocation(sh, "paint"), paint2Loc = GetShaderLocation(sh, "paint2"), paint3Loc = GetShaderLocation(sh, "paint3"), restLoc = GetShaderLocation(sh, "rest"), patLoc = GetShaderLocation(sh, "pat"), roughLoc = GetShaderLocation(sh, "rough"), nrmLoc = GetShaderLocation(sh, "nrm"), gridLoc = GetShaderLocation(sh, "grid"), surfLoc = GetShaderLocation(sh, "surf"), lineLoc = GetShaderLocation(sh, "lineCol"), fogLoc = GetShaderLocation(sh, "fogCol"), siteLoc = GetShaderLocation(sh, "site"), headLoc = GetShaderLocation(sh, "headLine"), flashLoc = GetShaderLocation(sh, "flash");
    active_load(), load_custom_gun();
    load_weapons(), load_player(), body_init();
    if (argc > 1 && !strcmp(argv[1], "--bodies")) return body_test(); // needs the models, so not in --selftest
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
    cyl = LoadModelFromMesh(GenMeshCylinder(1, 1, 20));
    cube.materials[0].shader = sphere.materials[0].shader = sphereLo.materials[0].shader = cyl.materials[0].shader = sh;

    int quit = 0;
    RenderTexture rt = {0};
    atexit(net_shutdown);
    for (int i = 1; i < argc; i++) // --host / --join <code or address>: straight into a server's lobby
        if (!strcmp(argv[i], "--host")) srv_open();
        else if (!strcmp(argv[i], "--join") && i + 1 < argc) srv_join(argv[++i]);
    while (!WindowShouldClose() && !quit && !navQuit) {
        uiEat = 0;
        if (typeId < 0) update_music();
        float now = (float)GetTime(), dt = fminf(even_time(GetFrameTime()), 0.1f); // a hitch (loading, dragging the window) must not fling the springs or the player
        if (state == MENU) warm = -1;
        net_tick(now, dt);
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
        if (LOBBY3D) eye = lobby_eye(eye, &menuYaw);
        Vector2 md = {0, 0};

        // ---------- update ----------
        if (IsKeyPressed(KEY_F11)) S.fullscreen = S.fullscreen ? 0 : 2, prevFs = S.fullscreen, apply_window(), save_settings();
        if (state == PLAY || state == COUNTDOWN) {
            md = GetMouseDelta();
            Vector2 rm;
            if (raw_mouse_take(&rm.x, &rm.y)) md = rm; // Windows: counts read from WM_INPUT ourselves
            if (skipDelta) skipDelta = 0, md = (Vector2){0, 0}; // first delta after grabbing the cursor is a jump
            float deg = YAW_PER_COUNT * S.sens * turn_k();
            yaw += md.x * deg;
            pitch = Clamp(pitch - md.y * deg, -89, 89);
            if (buyOpen) md = (Vector2){0, 0};
            if ((IsKeyPressed(KEY_ESCAPE) && !buyOpen) || !IsWindowFocused()) pausedFrom = state, pausedAt = now, buyOpen = 0, EnableCursor(), go(PAUSE);
            else if (!netOn && BPRESS(B_RESTART) && !(AMMO && S.bind[B_RESTART] == S.bind[B_RELOAD])) start_round(); // same key: reloads on maps (CS2), restarts elsewhere
            else if (MV && !deadUntil && !(S.mode == TAC && now < tac.live && !tac.bars) && !(S.mode == ARENA && net.kind == K_ARENA && state == COUNTDOWN)) {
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
            else if (S.mode == TAC && VAL && IsKeyPressed(KEY_ENTER) && now < tac.live && !netOn) tac_ready(now);
            else if (S.mode == TAC && VAL && BPRESS(B_PING) && !deadUntil) tac_ping(eye, now);
            else if (SHOPS && BPRESS(B_BUY)) buyOpen = !buyOpen && (S.mode == DM || (now - roundT < BUY_T && !bombT)), play(fxS[FX_TICK]);
            if (buyOpen && S.mode != DM && (now - roundT >= BUY_T || bombT)) buyOpen = 0;
            if (buyOpen) for (int i = 0; i < 9; i++) if (IsKeyPressed(KEY_ONE + i)) buy_item(i, now); // number keys buy while the menu is open (clicks: buy_menu)
            if (state == PLAY && buyOpen == IsCursorHidden()) buyOpen ? EnableCursor() : grab_mouse(), skipDelta = 1; // mouse is free while buying
            int sl = wep == SLOT2 ? 1 : wep == 2 ? 2 : wep == 5 ? 3 : 0; // wheel: slot 1 primary, 2 pistol, 3 knife, 4 grenades
            if (wh) do sl = (sl + (wh < 0 ? 1 : 3)) % 4; while ((!sl && PRIM < 0) || (sl == 3 && !NADES)); // past what you do not have
            if (lastWep == 0 || lastWep == 3) lastWep = PRIM >= 0 ? PRIM : SLOT2;
            if (lastWep == 5 && !NADES) lastWep = 2;
            int nw = buyOpen ? wep : BPRESS(B_RIFLE) ? PRIM : BPRESS(B_PISTOL) ? SLOT2 : BPRESS(B_KNIFE) ? 2 : BPRESS(B_LAST) && !cr_key(B_LAST) && S.mode != LINEUP ? lastWep : wh ? (int[]){PRIM, SLOT2, 2, 5}[sl] : wep; // CS slots
            if (nw < 0) nw = wep;
            if (FNITE && (BPRESS(B_RIFLE) || BPRESS(B_PISTOL) || BPRESS(B_KNIFE) || (BPRESS(B_LAST) && !cr_key(B_LAST)) || wh)) buildP = editI = -1; // weapon keys put the piece away
            int in = wep == 5 && !THROWN, nt = NADES && !buyOpen && !deadUntil && !relT ? BPRESS(B_NEXTNADE) ? nade_sel(1) : BPRESS(B_NADE) && !cr_key(B_NADE) ? nade_sel(in) : -1 : -1;
            if (nt >= 0 && !in && BPRESS(B_NEXTNADE)) nadeType = nt, play(fxS[FX_TICK]);
            else if (nt >= 0 && !(in && nt == nadeType)) nade_take(nt, now), nw = wep; // out with it, or the next kind
            if (relT) nw = wep; // it is on its way
            if (nw == 5 && nw != wep) nade_take(nade_sel(0), now);
            if (nw != wep) lastWep = wep, wep = nw, gun_reset(), drawT = swapT = now, inspT = swingT = -9, scope = 0, reloadT = 0, play_me(wep == 2 ? sShing : fxS[FX_EQUIP], 1, 1);
        } else if (state == PAUSE && IsKeyPressed(KEY_ESCAPE)) resume();
        static float airVV, bobV, tiltV;
        airV = spring(airV, airborne ? Clamp(vel.y / 7.67f, -1, 1) : 0, &airVV, 20, dt), bobK = spring(bobK, fminf(moveFrac, 1), &bobV, 14, dt), tiltK = spring(tiltK, vmTilt, &tiltV, 20, dt), hands_move(now, dt);
        static Vector2 swayV;
        float ms = 0.00025f / 144 / fmaxf(dt, 1e-4f); // by how fast the mouse goes, the same at any frame rate
        sway.x = spring(sway.x, Clamp(-md.x * ms, -0.025f, 0.025f), &swayV.x, 14, dt), sway.y = spring(sway.y, Clamp(md.y * ms, -0.02f, 0.02f), &swayV.y, 14, dt);
        if (state == COUNTDOWN && now - t0 >= CD) tac_shift(GUEST ? 0 : now - roundT), state = PLAY, t0 = lastKill = roundT = now, aimYaw = yaw, aimPitch = pitch;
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
                if (S.mode == DM) dm_tick(now, dt, eye), left = -1;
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
                    if (now - b->seen < bot_react(b, h, eye) || now - b->shotT < 0.4f || now < b->blindT) continue;
                    int hit = frand() < 0.3f + 0.15f * S.botLevel - 0.15f * fminf(moveFrac, 1) - (BOT_RIFLE(i) ? 0 : 0.05f + 0.004f * Vector3Distance(h, eye)); // bots miss, more so while you move, and with a pistol from afar
                    b->shotT = now;
                    foe_shot(i, !BOT_RIFLE(i), h, Vector3Add(eye, hit ? (Vector3){0, -0.3f, 0} : (Vector3){frand() - 0.5f, frand() * 0.6f - 0.4f, frand() - 0.5f}), now);
                    if (!hit) continue;
                    if (player_hurt(BOT_RIFLE(i) ? 34 : 20, h, now)) { left = -1; break; }
                }
                if (!left && !clearAt && S.mode == PREFIRE) { // every angle cleared: time left is the bonus, round over
                    float tl = fmaxf(0, RLEN - (now - t0));
                    lastPts = (int)(tl * 50), score += lastPts, t0 = now - RLEN;
                } else if (!left && !clearAt && !BUYS && S.mode != LINEUP) score += 500, msgT = now, msg = "Site cleared  +500", clearAt = now + 1.2f; // let the last bot fall first
                if (clearAt && now >= clearAt && !deadUntil) site_reset(); // killed by your own grenade: the respawn does it
            }
            if (S.mode == ARENA) arena_watch(now, &eye), nades_tick(now, eye);
            if (ONMAP && !FNITE && !CUSTOM) gates_doors(now);
            if (VDM && !netOn) packs_tick(now);
            if (S.mode == BOXF || S.mode == EDSH) box_tick(now, dt, eye);
            if (FNITE && !deadUntil) creative_tick(eye, now), drill_tick(now);
            int building = BUILDING;
            if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) clickHold = 0;
            if (!building) nade_hand(IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !clickHold && !buyOpen, IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && !buyOpen, eye, now, dt);
            int kn = wep == 2 && !building && !deadUntil && !buyOpen && !clickHold && now - drawT > 0.3f ? IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ? 1 : IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) ? 2 : 0 : 0;
            if (kn && now - swingT > (swingHeavy ? 0.9f : 0.4f)) { // knife: left slash 55, right stab 200, reach 2.2 m
                swingSide = now - swingT < 0.6f && !swingHeavy ? -swingSide : 1, swingT = now, swingHeavy = kn == 2, inspT = -9; // back and forth while you go on
                play_me(kn == 2 ? sStab : swingSide > 0 ? sWhoosh : sWhoosh2, 1, 1), shotCnt += netOn;
                Bot *hb = 0;
                float hd = 2.2f;
                aimed.eye = eye, aimed.yaw = yaw, aimed.pitch = pitch, aimed.how = 1 + kn;
                for (int i = 0; ONMAP && i < NBOT; i++) {
                    Vector3 c = Vector3Subtract(bot_head(&bots[i], now), (Vector3){0, 0.6f, 0});
                    float d = Vector3Distance(eye, c);
                    if (bots[i].hp > 0 && !MATES(ME, i) && d < hd && ang_to(eye, c) < 35 && clear_line(eye, c)) hb = &bots[i], hd = d; // no stabs through walls
                }
                if (hb && S.mode == ARENA) play_me(sKnHit, 1, 1), arena_hit((int)(hb - bots), kn == 2 ? 200 : 55, 2, Vector3Subtract(bot_head(hb, now), (Vector3){0, 0.6f, 0}), now);
                else if (hb) play_me(sKnHit, 1, 1), bot_hit(hb, kn == 2 ? 200 : 55, 2, Vector3Subtract(bot_head(hb, now), (Vector3){0, 0.6f, 0}), eye, now);
                else if (npc) { RayCollision pr = pc_ray((Ray){eye, forward_dir(yaw, pitch)}, 2.6f); if (pr.hit) build_sound(pr.point), pc_damage(pcHit, kn == 2 ? 100 : 50, pr.point, now); } // knife breaks pieces
            }
            if (wep == 3 && !building && now - drawT > DEPLOY && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) scope = (scope + 1) % (gkind(3) ? 2 : 3), play(fxS[FX_ZOOM]); // zoom 1, zoom 2 (not the Kestrel), off
            if (wep == 0) scope = VAL && !FNITE && !building && !deadUntil && !buyOpen && !reloadT && now - drawT > DEPLOY && IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && (S.rifleModel != 2 || gkind(0) > 1); // held: Valorant rifles aim down the sights
            ammo[wep] = (int)fminf(ammo[wep], mag(wep)); // another game style or rifle picked while paused: a smaller magazine
            if (AMMO && !BARE && (!ammo[wep] || (BPRESS(B_RELOAD) && !building && ammo[wep] < mag(wep) && (!scope || wep == 0))) && !reloadT && (wep < 3 || now >= boltT)) reloadT = now + RELOAD(wep), inspT = -9;
            if (reloadT) for (int k = 0; k < 3; k++) { // each sound on the frame its movement lands
                float at = reloadT - RELOAD(wep) * (1 - reload_of(wep)->ev[k]);
                if (S.ownReload && sndC[2].n) { if (now >= at && now - dt < at && (!k || sndC[2].n < 0.6f * RATE)) play_me(sndC[2], 1, 1); continue; } // a whole reload once, a single click with every movement
                if (now >= at && now - dt < at) play_me(VAL && !FNITE && ((wep == 1 && gkind(1) % 4 == 1) || (wep == 3 && gkind(3) == 2)) ? fxS[FX_RVOPEN + k] : k == 2 && wep > 2 ? sBolt : sRl[!wep][k], 1, wep == 1 && !VAL && gkind(1) ? 0.86f : 1);
                if (wep == 4 && !gkind(4) && !k) for (int j = 1; j < 5; j++) if (now >= at + .15f * j * RELOAD(4) && now - dt < at + .15f * j * RELOAD(4)) play_me(sRl[0][1], 1, 1); // a click per shell
            }
            if (act_u(now) >= .755f && act_u(now - dt) < .755f && !reloadT) play_me(sRl[1][2], 1, 1);
            static float shellOf; // the shot whose casing is out
            if (wep > 2 && !BARE && lastShotT != shellOf && now - lastShotT >= SHELL_OUT && now - lastShotT < 1) shellOf = lastShotT, SCOPED || (VAL && wep == 3 && gkind(3) == 2) ? (void)0 : throw_shell(eye, now); // out when the bolt or the pump is all the way back
            if (MANUAL && boltT - now < BOLT_SND && boltT - now > BOLT_SND - dt) play_me(sBolt, 1, 1); // bolt pulled 0.45 s after the shot, pump 0.25 s
            if (reloadT && now >= reloadT) ammo[wep] = mag(wep), reloadT = 0;
            int autoF = HOLDFIRE || (VAL && !FNITE ? !VLW->semi : wep == 0), rmb = VAL && !FNITE && !building && !buyOpen && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
            gun_tick(dt, now - lastShotT - SHOT_GAP);
            if (AMMO && !BARE && !ammo[wep] && !building && !deadUntil && !buyOpen && !clickHold && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) play(fxS[FX_DRY]);
            int can = !BARE && !building && !deadUntil && !buyOpen && !clickHold && now - drawT > DEPLOY && (wep < 3 || now >= boltT) && !(AMMO && (!ammo[wep] || reloadT)), three = ADS && VLW->burst;
            slug = rmb && wep == 4 && !gkind(4);
            if (!can) burstL = 0;
            else if (!burstL && now >= burstT && now - lastShotT >= SHOT_GAP && (three ? IsMouseButtonDown(MOUSE_BUTTON_LEFT) : rmb && ALT_CLASSIC)) burstL = three ? VLW->burst : 3, burstT = three ? 0 : now + 0.45f; // 2.22 of the Finch's a second
            int fire = can && (burstL ? now - lastShotT >= SHOT_GAP || burstL == (three ? VLW->burst : 3) : slug || (!three && now >= burstT && (autoF ? IsMouseButtonDown(MOUSE_BUTTON_LEFT) && now >= fireT : IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && (!REALGUN || now - lastShotT >= SHOT_GAP)))); // the time it takes to raise the gun after a switch; pistols no faster than the real ones
            if (fire) {
                inspT = -9;
                if (burstL) burstL--;
                if (autoF) fireT = fmaxf(fireT, now - dt) + (wep == 1 && !(VAL && !VLW->semi) ? 0.1f : SHOT_GAP); // AK 600 rpm, M4 666 rpm, Vandal 9.75 and Phantom 11 a second
                shotsFired++;
                kick = 1, kickSide = frand() * 2 - 1;
                if (VAL && !FNITE) val_jolt(0);
                else if (!REALGUN) punchV.y += wep > 2 ? 80 : wep == 1 ? 30 : 18, punchV.x += (frand() * 2 - 1) * (wep > 2 ? 16 : 8); // deg/s kicks; small, as bullets still go where the crosshair was. CS2 guns have their view punch in gun_kick
                if (!VSTILL) vmKV += wep > 2 ? 14 : wep == 1 ? 11 : 9;
                play_gun(shotsFired);
                bloom = wep == 1 && !REALGUN ? HOLDFIRE ? 1.1f : fminf(4, bloom * expf(-(now - lastShotT) * 4) + 1.1f) : 0; // pistol spam spreads out
                Vector2 miss = miss_by(cone() + fmaxf(bloom - 1.1f, 0)), rk = rc; // drills: the first pistol shot is exact
                if (shot_moving()) shotsMoving++, movT = now, movPct = airborne ? 0 : (int)(100 * hspeed() / (TOPV * wep_speed(SCOPED || ADS)));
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
                shells[shellIdx++ % 24] = (Shell){Vector3Add(muzzle, Vector3Add(Vector3Scale(f, 0.3f), Vector3Scale(rt, 0.06f))), Vector3Add(Vector3Scale(f, 0.8f), (Vector3){0, 0.35f, 0}), {0, 1, 0}, now, 0, 1, 0, 0}; // smoke puff at the muzzle
                if (wep < 2 && !(VAL && wep == 1 && gkind(1) == 5)) throw_shell(eye, now);
                Vector3 end = Vector3Add(eye, Vector3Scale(ray.direction, 40));
                if (ray.direction.z < 0) end = Vector3Add(eye, Vector3Scale(ray.direction, (WALL_Z - eye.z) / ray.direction.z));
                int hitAny = 0;
                aimed.eye = eye, aimed.how = 0, aimed.yaw = ay + rk.x + miss.x, aimed.pitch = ap + rk.y + miss.y;
                if (wep == 4 || (VAL && !FNITE && VLW->pel)) aimed.how = slug, aimed.yaw = ay, aimed.pitch = ap, hitAny = pump_fire(eye, ay, ap, now, &end);
                else if (ONMAP) { // nearest of wall, bot head, bot body
                    RayCollision mh = map_pass(ray, VAL && !FNITE ? VLW->pen : -1);
                    float best = mh.hit ? mh.distance : 1e9f;
                    int head = 0, bi = bot_ray(ray, now, &best, &head);
                    float left = pass_left(best);
                    for (int k = 0; k < npass && S.quality >= 2; k++) if (passed[k].in < best) decals[decalIdx++ % 64] = (Decal){passed[k].p, passed[k].n, now, 0};
                    end = Vector3Add(eye, Vector3Scale(ray.direction, fminf(best, 200)));
                    if (bi >= 0) {
                        hitAny = 1, hits++;
                        int dmg = gun_dmg(GID(wep), head ? 0 : end.y < bots[bi].p.y + EYE * 0.42f ? 2 : 1, best) * left; // CS2 wallbangs do half
                        if (FNITE) dmg = wep == 3 ? head ? 260 : 116 : head ? 50 : 33;
                        if (S.mode == ARENA) arena_hit(bi, dmg, head, end, now);
                        else bot_hit(&bots[bi], dmg, head, end, eye, now); // head = one tap, body = 3 hits, sniper one-shots
                        RayCollision bl = map_ray((Ray){end, ray.direction}); // blood on the surface behind
                        if (!VAL && S.quality >= 2 && bl.hit && bl.distance < 2.5f) decals[decalIdx++ % 64] = (Decal){bl.point, bl.normal, now, 1};
                        if (left < 1) msg = "WALLBANG", msgT = now;
                        if (!head) play_at(sImp[2], end); // thud into the body (heads get the helmet dink)
                    } else if (best < 200) play_at(sImp[(mapBlk >= 0 && THIN(&MAP[mapBlk])) || pcHit >= 0], end); // bullet on wall or crate
                    if (bi < 0 && nslab) slab_shot(mapBlk, gun_dmg(GID(wep), 1, best), now);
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
                        if (S.hitSound != 3) play(hitS[2]);
                        if (S.quality >= 2) burst(end, TG_COLORS[S.targetColor], 3, 4);
                        continue;
                    }
                    hitAny = 1, hits++, kills++, streak++, bestStreak = streak > bestStreak ? streak : bestStreak;
                    float ttk = S.mode == 5 ? now - spawnT[i] : now - lastKill; // reflex scores reaction time
                    lastKill = now, ttkSum += ttk, aimYaw = yaw, aimPitch = pitch;
                    lastPts = TRACKING ? 100 : S.mode == COUNTER ? strafe_pts() : kill_points(ttk, (float)hits / shotsFired);
                    score += lastPts, hitT = now;
                    play_hit();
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
                if (S.quality >= 2) tracers[tracerIdx++ % 8] = (Tracer){muzzle, end, now, wep == 4 ? 0 : skin_of(wp_of(GID(wep), 0))};
                if (!hitAny && !ONMAP && S.mode != SPRAY && ray.direction.z < 0 && S.quality >= 2) { // bullet hole + sparks on the wall
                    Vector3 p = Vector3Add(eye, Vector3Scale(ray.direction, (WALL_Z - eye.z) / ray.direction.z));
                    decals[decalIdx++ % 64] = (Decal){p, {0, 0, 1}, now, 0};
                    if (S.quality >= 3) burst(p, (Color){255, 200, 120, 255}, 5, 2.5f);
                }
            }
            if (!netOn && ((now - t0 >= RLEN && !UNTIMED(S.mode)) || mt.done || (VDM && warm < 0 && (kills >= VDM_KILLS || dm[dm_best()].k >= VDM_KILLS)))) {
                float len = ROUNDS ? now - t0 : fminf(RLEN, now - t0);
                roundS = len;
                mt.done = 0;
                newBest = warm < 0 && score > S.best[S.mode]; // warm-up rounds are short: no records
                if (newBest) S.best[S.mode] = score;
                if (warm < 0) memmove(S.recent[S.mode] + 1, S.recent[S.mode], 7 * sizeof(int)), S.recent[S.mode][0] = score;
                S.plays[S.mode]++, S.trained += len;
                save_settings();
                if (newBest) play_hit();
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
                    if (!c->tink++ && S.gunSound != 2) snd_put(fxS[c->gun == 4 ? FX_HULL : FX_SHELL1 + i % 3], &c->p, 1, 0.94f + frand() * 0.12f, 3, 0.4f); // the recording has the later hops in it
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

        snd_tick(eye, yaw, ONMAP && (state == PLAY || state == COUNTDOWN), state == PLAY ? flashed(now) : 0);
        lobby_render(camLoc, now), inv_render(camLoc, now); import_render(camLoc);
        for (int i = 0; state == MENU && homePg != PG_SRV && menu_tab(S.mode) == 1 && i < NM; i++) if (homePg ? menu_tab(i) == 1 : i == S.mode) render_mode_art(i, camLoc, (int)(modeCard.x * 1.5f), (int)(modeCard.y * 1.5f));
        static int iconKey;
        int ik = 1 + S.rifleModel + 8 * S.pistolModel + 32 * S.knife + 256 * S.sniperModel + 1024 * S.style;
        if (ik != iconKey && (state == PLAY || state == COUNTDOWN)) { // the loadout changed: redraw the HUD's weapon silhouettes
            Vector2 wh = {-1, 0}, no = {0, 0};
            SetShaderValue(sh, olLoc, &wh, SHADER_UNIFORM_VEC2);
            iconKey = ik, iconPass = 1;
            for (int j = 0; j < (VAL ? 21 : 6); j++) { int k = !VAL ? (int[]){0, 1, 2, 3, 4, 9}[j] : j < 20 ? VGUN[j] : 2, w = k & 7; render_preview(&iconT[k], w == 4 ? 7 : w, item_of(k), -1, camLoc, now, 1024, 256, w == 1 || w == 2 ? 1.15f : 1.65f), GenTextureMipmaps(&iconT[k].texture), SetTextureFilter(iconT[k].texture, TEXTURE_FILTER_TRILINEAR); }
            iconPass = 0, SetShaderValue(sh, olLoc, &no, SHADER_UNIFORM_VEC2);
        }
        static int shopKey, faceKey;
        if (S.mode == TAC && VAL && state != MENU && faceKey != bots_key()) faces_render(camLoc), faceKey = bots_key();
        if (state == PLAY && buyOpen && (!VAL || shopKey != ik + fin_key())) { // buy menu cards: the AK and the AWP turning. Valorant: all of them from the side, drawn once
            float zero = 0;
            SetShaderValue(sh, shOnLoc, &zero, SHADER_UNIFORM_FLOAT);
            if (!VAL) for (int k = 0; k < 3; k++) render_preview(&buyRT[k < 2 ? k : 7], (int[]){0, 3, 1}[k], (int[]){S.rifleModel, S.sniperModel, 2}[k], -1, camLoc, now, 768, 360, 1.3f);
            else for (int k = iconPass = 1, g; k < 21; k++, iconPass = k < 21) g = SHOP[k - 1].gun, render_preview(&buyRT[k - 1], (g & 7) == 4 ? 7 : g & 7, item_of(g), -1, camLoc, now, 640, 320, (g & 7) == 1 ? 1.45f : (g & 7) == 3 ? 1.3f : 1.45f);
            shopKey = VAL ? ik + fin_key() : 0;
        }
        // ---------- 3D ----------
        int inMenu = state == MENU || (state == SETTINGS && settingsReturn == MENU);
        int showGun = state == PLAY || state == COUNTDOWN || state == PAUSE || (state == SETTINGS && settingsReturn == PAUSE);
        Camera3D cam = {eye, Vector3Add(eye, forward_dir(yaw + rc.x * RVIEW + punch.x + vpun.x, pitch + rc.y * RVIEW + punch.y + vpun.y)), {0, 1, 0}, 0, CAMERA_PERSPECTIVE}; // the view follows the spray, plus the shot jolt
        if (inMenu) cam.target = Vector3Add(eye, forward_dir(menuYaw + sinf(now * 0.12f) * (FNITE ? 2 : 6) - 16, FNITE ? DEMO_PITCH : sinf(now * 0.2f) * 3 + 2));
        if (LOBBY3D) cam.target = Vector3Add(eye, forward_dir(menuYaw + sinf(now * 0.12f), -3));
        float dead = deadUntil && ONMAP && !inMenu && !SPEC ? 1 - powf(1 - Clamp((now - deathT) / 0.7f, 0, 1), 2) : 0;
        if (dead > 0) { // death cam: drop to the floor, roll over and turn to face the killer
            cam.position.y = Lerp(eye.y, pos.y + 0.35f, dead);
            Vector3 dir = Vector3Normalize(Vector3Lerp(Vector3Normalize(Vector3Subtract(cam.target, eye)), Vector3Normalize(Vector3Subtract(killerP, cam.position)), dead));
            cam.target = Vector3Add(cam.position, dir), cam.up = Vector3RotateByAxisAngle((Vector3){0, 1, 0}, dir, 0.45f * dead);
        }
        int tpv = TP && !inMenu && showGun;
        if (tpv) { // over the right shoulder, looking where you aim
            tp_move(eye, (Vector3){eye.x, eye.y + stepLag, eye.z}, dt); // from where your head really is: the eased eyes can still be inside a ramp just built under you
            Vector3 vd = Vector3Subtract(cam.target, cam.position); // view direction with the recoil jolt
            cam.position = Vector3Subtract(view_ray(eye).position, Vector3Scale(forward_dir(yaw, pitch), camD)), cam.target = Vector3Add(cam.position, vd);
        }
        adsK = !VHUD || wep || !showGun ? 0 : Clamp(adsK + (ADS ? dt : -dt) / 0.083f, 0, 1); // five frames at 60, in a straight line, as in Riot's own clips
        zoomFov = adsK > 0 ? 2 * atanf(Lerp(tanf(FOV * DEG2RAD / 2), tanf(scope_fov() * DEG2RAD / 2), adsK)) * RAD2DEG : SCOPED && showGun ? Lerp(zoomFov ? zoomFov : FOV, scope_fov(), Clamp(dt * 25, 0, 1)) : tpv ? FOV : LOBBY3D ? 62 : S.fov; // quick ease into the zoom
        cam.fovy = 2 * atanf(tanf(zoomFov * DEG2RAD / 2) / ((float)W / H)) * RAD2DEG; // fixed horizontal FOV like Valorant
        SetShaderValue(sh, camLoc, &eye, SHADER_UNIFORM_VEC3);
        float qf = (float)S.quality;
        SetShaderValue(sh, fxLoc, &qf, SHADER_UNIFORM_FLOAT), set_rough(0.6f), set_nrm(0);
        float vf = VAL && !REAL;
        SetShaderValue(sh, valLoc, &vf, SHADER_UNIFORM_FLOAT);
        Vector3 fp = Vector3Add(eye, forward_dir(yaw, pitch));
        float fl4[4] = {fp.x, fp.y, fp.z, showGun && !BARE ? fmaxf(0, kick - 0.5f) * 5 : 0};
        for (int i = 0; !inMenu && !fl4[3] && i < NBOT; i++) { // shortcut: one light, so your own shot or the first of theirs, more with a second one in the shader
            const Anim *a = &anims[BID_BOT(i)];
            if (bots[i].shotT > 0 && now - bots[i].shotT < 0.05f && now - a->t < 0.1f && a->gun && !HUSHED(wp_of(a->wep, 0)) && (a->wep & 7) != 2) fl4[0] = a->muz.x, fl4[1] = a->muz.y, fl4[2] = a->muz.z, fl4[3] = 0.7f;
        }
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
            for (int i = 0; !inMenu && i < NBOT; i++) if ((bots[i].hp > 0 || bots[i].deadT) && !HIDDEN(i)) {
                Vector3 q = Vector3Transform(bots[i].p, lvp);
                if (fabsf(q.x) > 1.1f || fabsf(q.y) > 1.1f) continue; // its shadow falls outside the map
                Body ob = bot_body(i, now, eye);
                if (ob.p.y > bots[i].p.y - 1.8f) draw_body(&ob, now, 0);
            }
            if (!inMenu && !deadUntil && showGun) { Body me = self_body(eye, now); draw_body(&me, now, 0); } // your own shadow
            if (LOBBY3D) lobby_line(eye, menuYaw, now, 0);
            else if (inMenu && FNITE) { Body b = demo_body(); draw_body(&b, now, 0); }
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
        if (LOBBY3D) lobCam = cam, lobby_line(eye, menuYaw, now, 2);
        else if (inMenu && FNITE) { Body b = demo_body(); draw_body(&b, now, 2); }
        if (ONMAP && !inMenu && !deadUntil && showGun) { Body me = self_body(eye, now); draw_body(&me, now, (thirdP && camD > 1.6f) ? 2 : 1); } // camera pushed into your back by a wall: only the legs, not the inside of your head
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
            if ((b->hp <= 0 && !b->deadT) || HIDDEN(i)) continue;
            Body ob = bot_body(i, now, eye);
            if (ob.p.y <= b->p.y - 1.8f) continue; // sunk
            Vector3 h = bot_head(b, now);
            if (!in_view((Vector3){h.x, h.y - 0.8f, h.z}, 2, cam.position, camF, tanf(cam.fovy * DEG2RAD / 2) * W / H, tanf(cam.fovy * DEG2RAD / 2), camR, camU) || (b->hp > 0 && !FNITE && !CUSTOM && walled(cam.position, ob.p))) continue; // each one is 40 draw calls, twice that with an edge
            if ((SPEC && tac.spec == i)) continue;
            int own = S.mode == ARENA ? net_mates(ME, i) : S.mode == TAC && !TEAM(i);
            float aim = b->hp <= 0 || own || (S.mode == TAC && pl[i].tgt != ME) ? 0 : FOE ? 1 : b->seen ? Clamp((now - b->seen) / bot_react(b, h, eye), 0, 1) : 0;
            fitI = S.mode == ARENA || netOn ? i % 5 + 5 * !own : bot_fit(i, !own);
            ob.suit = own ? (Color){44, 92, 132, 255} : FOE || ROUNDS ? (Color){150, 46, 52, 255} : ColorLerp((Color){58, 62, 74, 255}, (Color){150, 40, 50, 255}, aim);
            ob.joint = b->hp <= 0 ? (Color){40, 42, 50, 255} : own ? (Color){90, 220, 200, 255} : ColorLerp(TG_COLORS[S.targetColor], RED, FOE ? 0 : aim); // gloves: the target color, red as it aims at you
            if (S.mode == TAC && tac.carry == i && b->hp > 0) rlPushMatrix(), rlTranslatef(b->p.x, b->p.y + 1.22f * EYE / 1.6f, b->p.z), rlRotatef(-pl[i].yaw, 0, 1, 0), box((Vector3){0, 0, 0.26f}, (Vector3){0.3f, 0.4f, 0.14f}, (Color){72, 68, 52, 255}), set_em(1), ball((Vector3){0.08f, 0.1f, 0.34f}, 0.03f, C_GOLD), set_em(0), rlPopMatrix(); // the bomb on its back
            if (EDGE && !own && b->hp > 0) outline(1, W, H), draw_body(&ob, now, 2), outline(0, W, H);
            draw_body(&ob, now, 2);
        }
        if (S.mode == LINEUP && !inMenu) { // saved throws of this map: a ring where to stand, one where it lands; the path of the one in your hand, faint through walls
            static const float AR[5] = {0.6f, 0.6f, 149 * UNIT, 130 * UNIT, 130 * UNIT};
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
            if (nades[i].live) draw_nade(i, now);
            if (FIRE(areas[i].type) && area_on(&areas[i], now)) draw_fire(&areas[i], now);
        }
        if (!inMenu) draw_smokes(eye, now, T->clear);
        if (S.mode == TAC && !inMenu) bars_draw(now, eye);
        for (int i = 0; i < NROPE && ONMAP && !FNITE && !CUSTOM && MD->v && MD->v->rope[i][2]; i++) { // ropes
            const short *r = MD->v->rope[i];
            Vector2 q = vm_at(MD->v, r[0], r[1]), l = rope_dir(r);
            float t = r[2] / 100.0f + 0.9f, y0 = floor_h(q.x - l.x * 0.5f, q.y - l.y * 0.5f);
            caps((Vector3){q.x, y0 + 0.02f, q.y}, (Vector3){q.x, t, q.y}, 0.03f, (Color){52, 56, 66, 255});
            caps((Vector3){q.x, t, q.y}, (Vector3){q.x + l.x * 1.6f, t, q.y + l.y * 1.6f}, 0.045f, (Color){90, 96, 108, 255}), caps((Vector3){q.x + l.x * 1.6f, t, q.y + l.y * 1.6f}, (Vector3){q.x + l.x * 1.6f, r[2] / 100.0f - 0.4f, q.y + l.y * 1.6f}, 0.045f, (Color){90, 96, 108, 255});
            set_em(0.9f);
            for (float y = y0 + 0.4f; y < t; y += 0.8f) DrawModelEx(cyl, (Vector3){q.x, y, q.y}, (Vector3){0, 1, 0}, 0, (Vector3){0.042f, 0.09f, 0.042f}, MD->v->trim);
            set_em(0);
        }
        Vector3 z0, z1;
        if (ONMAP && zip_ends(&z0, &z1)) { // the zipline: a cable from post to post, a lit handle over whoever rides it
            z0.y += 2.7f, z1.y += 2.7f;
            for (int i = 0; i < 2; i++) { Vector3 p = i ? z1 : z0; caps((Vector3){p.x, p.y - 3.05f, p.z}, (Vector3){p.x, p.y + 0.15f, p.z}, 0.07f, (Color){90, 96, 108, 255}); }
            caps(z0, z1, 0.03f, (Color){52, 56, 66, 255}), set_em(0.9f);
            for (float u = 0.03f; u < 1; u += 0.06f) DrawModelEx(sphere, Vector3Lerp(z0, z1, u), (Vector3){0, 1, 0}, 0, (Vector3){0.05f, 0.05f, 0.05f}, MD->v->trim);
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
        for (int k = 0; VDM && !inMenu && k < NA(packs); k++) if (packs[k].t) { // health packs: a green box with a white cross that turns
            Vector3 p = Vector3Add(packs[k].p, (Vector3){0, 0.35f + 0.05f * sinf(now * 3 + k), 0});
            rlPushMatrix(), rlTranslatef(p.x, p.y, p.z), rlRotatef(now * 90, 0, 1, 0), set_em(0.6f), box((Vector3){0}, (Vector3){0.4f, 0.3f, 0.2f}, (Color){40, 200, 120, 255});
            box((Vector3){0}, (Vector3){0.2f, 0.06f, 0.21f}, WHITE), box((Vector3){0}, (Vector3){0.06f, 0.2f, 0.21f}, WHITE), set_em(0), rlPopMatrix();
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
            for (int i = 0; add && i < 8 && !inMenu; i++) { // bullet tracers: a short streak running down the line
                int his = tracers[i].fin < 0;
                float k = (now - tracers[i].t) / (his ? 0.05f : 0.08f);
                if (tracers[i].t <= 0 || k >= 1) continue;
                if (his) { // thin and pale, off the muzzle, three frames at 60. It ends short of your eye: there it would fill the screen
                    Vector3 a = tracers[i].a, d = Vector3Subtract(tracers[i].b, a), f = Vector3Normalize(d);
                    float l = Vector3Length(d), s = Vector3DotProduct(Vector3Subtract(cam.position, a), f);
                    if (s > 0 && Vector3Distance(cam.position, Vector3Add(a, Vector3Scale(f, s))) < 1) l = fminf(l, s - 2);
                    if (l > 0.5f) streak3(Vector3Add(a, Vector3Scale(f, l * Clamp(k * 1.4f - 0.6f, 0, 1))), Vector3Add(a, Vector3Scale(f, l * Clamp(0.4f + k * 1.5f, 0, 1))), 0.035f, Fade(VAL ? (Color){255, 236, 196, 255} : (Color){255, 206, 130, 255}, 0.6f * (1 - 0.5f * k)));
                    continue;
                }
                Vector3 a = Vector3Lerp(tracers[i].a, tracers[i].b, Clamp(k * 1.3f - 0.3f, 0, 1)), b = Vector3Lerp(tracers[i].a, tracers[i].b, Clamp(k * 1.3f + 0.15f, 0, 1));
                Color tc = tracers[i].fin > 4 ? SKINS[tracers[i].fin].c : VAL ? (Color){90, 235, 215, 255} : (Color){255, 190, 100, 255};
                streak3(a, b, 0.03f, Fade(tc, 0.8f)), streak3(a, b, 0.012f, ColorLerp(tc, WHITE, 0.8f));
            }
            for (int i = 0; add && i < NBOT && !inMenu; i++) if (bots[i].hp > 0 && !HIDDEN(i) && !(SPEC && tac.spec == i)) body_flash(i, bots[i].shotT, now);
            float bk = (now - boomT) / 0.35f;
            if (add && bk >= 0 && bk < 1 && !inMenu) glow(boomP, 1 + 3.5f * sqrtf(bk), Fade((Color){255, 150, 60, 255}, 1 - bk)), glow(boomP, 1.6f * sqrtf(bk) + 0.4f, Fade((Color){255, 235, 190, 255}, (1 - bk) * (1 - bk)));
            for (int i = 0; add && i < 8 && !inMenu; i++) { // light left where a target died
                float k = (now - pops[i].t) / 0.16f;
                if (pops[i].t > 0 && k < 1 && S.quality >= 2 && !ONMAP) glow(pops[i].p, pops[i].r * (2.2f + 1.5f * k), Fade(TG_COLORS[S.targetColor], 0.7f * (1 - k) * (1 - k)));
            }
            sprites(0, add);
        }
        for (int i = 0; !inMenu && S.quality >= 1 && i < 24; i++) {
            Shell *c = &shells[i];
            float a = now - c->t;
            if (c->t <= 0 || a > 1.5f) continue;
            if (c->smoke) continue;
            Vector3 d = Vector3Scale(Vector3RotateByAxisAngle(c->ax.x > 0.9f || c->ax.x < -0.9f ? (Vector3){0, 1, 0} : (Vector3){1, 0, 0}, c->ax, c->spin * a * DEG2RAD), c->gun > 2 ? 0.026f : 0.017f);
            if (c->p.y <= 0.021f) d.y = 0; // lying on the floor
            caps(Vector3Subtract(c->p, d), Vector3Add(c->p, d), c->gun == 4 ? 0.0085f : c->gun == 3 ? 0.0065f : 0.0045f, c->gun == 4 ? (Color){186, 44, 40, 255} : (Color){214, 168, 72, 255});
        }
        EndMode3D();
        float fog = inMenu ? 0 : smoke_in(eye, now);
        if (fog > 0) DrawRectangle(0, 0, W, H, Fade((Color){178, 180, 182, 255}, 0.98f * sstep(0, 0.8f, fog))); // inside a smoke you see your hands and little else
        if (showGun && S.gun != 2 && !SCOPED && !dead && !(thirdP && ONMAP) && !BUILDING) { // own narrower FOV like CS2 viewmodel_fov, so the 103 world FOV doesn't stretch the gun
            Camera3D vm = cam;
            vm.fovy = 2 * atanf(tanf(VM_FOV * DEG2RAD / 2) / ((float)W / H)) * RAD2DEG;
            BeginMode3D(vm), depth_slice(0.05); // no wall you stand at cuts into it
            if (VAL) { float no = 0; SetShaderValue(sh, shOnLoc, &no, SHADER_UNIFORM_FLOAT); } // the gun in your hands stays clear in the shade
            if (now >= swapT && now - swapT < SWAP) { // the old weapon, on its way down
                int w = wep;
                float d = drawT;
                wep = lastWep, drawT = -9, dropK = 1e-3f + (now - swapT) * (now - swapT) / SWAP / SWAP, draw_gun(eye, now, 0), wep = w, drawT = d, dropK = 0;
            } else draw_gun(eye, now, kick > (VSTILL ? 0.4f : 0.6f)); // four frames at 60, as in recordings of Valorant
            depth_slice(1), EndMode3D();
        }
        if (post) {
            float zero = 0;
            SetShaderValue(sh, hdrLoc, &zero, SHADER_UNIFORM_FLOAT);
            EndTextureMode(), post_bloom();
            if (stretch) BeginTextureMode(rt);
            post_draw(W, H, BOTS && showGun && !dead ? Clamp(0.55f * (1 - (now - dmgT) / 0.5f), php < 40 ? 0.35f + 0.1f * sinf(now * 5) : 0, 1) : 0);
        }

        // ---------- HUD ----------
        if (showGun) {
            int cx = W / 2, cy = H / 2;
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
                hud_ads(W, H);
                crosshair(cx + ox, cy + oy, 1, open);
            }
            float ha = 1 - (now - hitT) / 0.18f, hg = (VHUD ? 6 * ha * ha : 0) + (now - killFxT < 0.2f ? 3 : 0); // hg: it opens wide and snaps shut
            if (ha > 0 && state == PLAY && S.hitMarker) // hit marker
                for (int sx = -1; sx <= 1; sx += 2)
                    for (int sy = -1; sy <= 1; sy += 2)
                        DrawLineEx((Vector2){cx + sx * (9 + hg) * U, cy + sy * (9 + hg) * U}, (Vector2){cx + sx * (17 + hg) * U, cy + sy * (17 + hg) * U}, 2.5f * U, Fade(now - killFxT < 0.2f ? (Color){255, 70, 85, 255} : WHITE, ha)); // red on a kill
            if (S.shotHint && now - movT < 0.5f && state == PLAY) ctxt(movPct ? TextFormat("MOVING  %d%%", movPct) : "IN THE AIR", cx, cy + 46 * U, 20, Fade(C_RED, 1 - (now - movT) / 0.5f)); // why that one missed
            float pa = 1 - (now - hitT) / 0.6f;
            if (pa > 0 && state == PLAY && S.pointsPopup) txt(S.mode == SITE && nfeed ? TextFormat("+%d  %.1f deg", lastPts, feed[0].err) : TextFormat("+%d", lastPts), cx + 28 * U, cy - 50 * U - (1 - pa) * 30 * U, 30, Fade(C_ACCENT, pa));
            if (ONMAP) {
                float da = 1 - (now - deathT) / 0.6f, ma = Clamp(2.5f - (now - msgT), 0, 1);
                if (da > 0) DrawRectangle(0, 0, W, H, Fade((Color){200, 20, 30, 255}, (post ? 0.18f : 0.4f) * da));
                if (dead > 0) { // washed-out grey, killer marked, respawn timer
                    DrawRectangle(0, 0, W, H, Fade((Color){60, 60, 64, 255}, 0.45f * dead));
                    Vector2 kp = GetWorldToScreenEx(Vector3Add(killerP, (Vector3){0, 0.45f, 0}), cam, W, H);
                    if (kp.x > 0 && kp.x < W && kp.y > 0 && kp.y < H) DrawPoly(kp, 4, 12 * U, 0, Fade(C_RED, dead)), ctxt(S.mode == ARENA ? net_name(BI(mine.by)) : S.mode == TAC ? tac_name(tac.by) : S.mode == DM ? bot_name(dm[DM_ME].tgt) : "BOT", kp.x, kp.y - 44 * U, 22, Fade(C_RED, dead));
                    ctxt(S.mode == ARENA ? TextFormat("KILLED BY %s", TextToUpper(net_name(BI(mine.by)))) : S.mode == DM ? dm[DM_ME].seenT == deathT ? TextFormat("KILLED BY %s", TextToUpper(bot_name(dm[DM_ME].tgt))) : "KILLED BY YOUR OWN GRENADE" : S.mode != TAC ? "KILLED BY BOT" : tac.gun == 7 ? "KILLED BY THE BOMB" : tac.by == ME ? "KILLED BY YOUR OWN GRENADE" : TextFormat("KILLED BY %s", TextToUpper(tac_name(tac.by))), W / 2.0f, H * 0.62f, 40, Fade(WHITE, dead));
                    if ((BOTS && S.mode != TAC) || (S.mode == ARENA && net.kind < K_ARENA)) ctxt(TextFormat(S.mode == DM ? "Respawn in %.1f     %s  change gun" : "Respawn in %.1f", fmaxf(0, deadUntil - now), key_name(S.bind[B_BUY])), W / 2.0f, H * 0.62f + 50 * U, 24, Fade(C_TEXT, dead));
                }
                if (ma > 0) ctxt(msg, W / 2.0f, H * 0.3f, 34, Fade(WHITE, ma));
                float zu;
                if (!deadUntil && (ropeOn || zipOn || rope_near() >= 0 || zip_at(pos, &zu) < 1.6f)) ctxt(ropeOn || zipOn ? TextFormat("%s   let go", key_name(S.bind[B_JUMP])) : TextFormat(rope_near() < 0 ? "%s   ride" : "%s   climb", key_name(S.bind[B_USE])), W / 2.0f, H * 0.62f, 26, C_TEXT);
                if (now - doorNear < 0.1f) ctxt(TextFormat(swNear < 0 ? "%s   turn the door" : slab[swNear].shut ? "%s   open the door" : "%s   close the door", key_name(S.bind[B_USE])), W / 2.0f, H * 0.62f, 26, C_TEXT);
                int left = 0;
                for (int i = 0; i < NBOT; i++) left += bots[i].hp > 0;
                hud_kill(W, H, now);
                if ((S.mode == SITE || S.mode == PEEK || S.mode == SOUND || S.mode == PREFIRE)) { // alive count under the top strip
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
                    if (VAL && deadUntil && now - deathT > 1) hud_report(W, H);
                }
                else if (BUYS) { // plant prompt and progress, then the bomb timer and any defuse
                    float df = 0;
                    for (int i = 0; i < NBOT; i++) df = fmaxf(df, bots[i].hp > 0 ? bots[i].defuse / 5 : 0);
                    if (!bombT) ctxt(TextFormat("Go to the site (red square) and hold %s to plant", key_name(S.bind[B_USE])), W / 2.0f, 112 * U, 22, C_TEXT);
                    else ctxt(TextFormat("BOMB  %.1f", fmaxf(0, BLAST - (now - bombT))), W / 2.0f, 108 * U, 30, C_RED);
                    float pr = bombT ? df : plantP;
                    if (pr > 0) rrect((Rectangle){W / 2 - 150 * U, 156 * U, 300 * U * pr, 8 * U}, 4 * U, bombT ? C_ACCENT : C_GOLD), ctxt(bombT ? "BOT DEFUSING" : "PLANTING", W / 2.0f, 170 * U, 20, C_TEXT);
                } else if (S.mode == ARENA) net_tags(W, H, cam);
                hud_vitals(W, H, now), hud_feed(W, now);
            }
            if (S.gun != 2 && !BUILDING && !SPEC) hud_weapons(W, H, now);
            if (S.mode == SPRAY || S.mode == COUNTER) hud_drill(W, H, now);
            if ((S.speedGraph || S.mode == COUNTER) && !dead && !FNITE) hud_speed(W, H);
            if (S.mode == LINEUP) { // keys, and the saved throws you can see
                static const char *NN[5] = {"HE", "FLASH", "SMOKE", "MOLOTOV", "INCENDIARY"};
                int n = 0, at = 0;
                for (int i = 0; i < nlu; i++) if (lus[i].map == S.siteMap) {
                    n++, at = i == luSel ? n : at;
                    Vector3 p = {lus[i].x, lus[i].y + 0.35f, lus[i].z};
                    Vector2 q = GetWorldToScreenEx(p, cam, W, H);
                    if (Vector3DotProduct(Vector3Subtract(p, cam.position), Vector3Subtract(cam.target, cam.position)) > 0 && Vector3Distance(p, cam.position) < 40) ctxt(NN[lus[i].type], q.x, q.y, 18, Fade(i == luSel ? C_ACCENT : WHITE, 0.85f));
                }
                static const int K[5] = {B_NEXTNADE, B_BUY, B_USE, B_LAST, B_INSPECT};
                char nx[40]; // own buffer: TextFormat only keeps 4
                snprintf(nx, sizeof nx, n ? "next saved  %d / %d" : "next saved", at, n);
                const char *w[6] = {gun_name(GID(5)), "back, try again", "save this throw", nx, luPathOn ? "hide the path" : "show the path", "delete the saved one you stand on"};
                Rectangle b = {24 * U, H - 344 * U, 460 * U, 200 * U};
                panel(b, 0.55f), txt("Left mouse: throw     Right: underhand     Both: medium", b.x, b.y - 30 * U, 20, C_TEXT);
                for (int i = 0; i < 6; i++) txt(i < 5 ? key_name(S.bind[K[i]]) : "DEL", b.x + 18 * U, b.y + (12 + 30 * i) * U, 22, C_GOLD), txt(w[i], b.x + 100 * U, b.y + (12 + 30 * i) * U, 22, C_TEXT);
            }
            if (FNITE) hud_build(W, H, now, &eye);
            int frozen = state == PAUSE || state == SETTINGS, running = state == PLAY || (frozen && pausedFrom == PLAY);
            float left = running ? fmaxf(0, RLEN - ((frozen ? pausedAt : now) - t0)) : RLEN;
            float acc = shotsFired ? 100.0f * hits / shotsFired : 0; // same as the results screen
            char ls[16], rs[16]; // own buffers: TextFormat only rotates 4
            snprintf(ls, sizeof ls, "%d", kills);
            if (S.mode == BOXF || S.mode == LINEUP || ROUNDS) snprintf(rs, sizeof rs, "%d", S.mode == LINEUP ? hits : ROUNDS ? mt.them : deaths);
            float clk = frozen ? pausedAt : now, buy = S.mode == TAC && clk < tac.live, full = !ROUNDS ? RLEN : bombT ? BLAST : buy ? FREEZE : ROUND_T;
            if (ROUNDS) snprintf(ls, sizeof ls, "%d", mt.you), left = running ? fmaxf(0, full - (clk - (bombT ? bombT : S.mode == TAC && !buy ? tac.live : roundT))) : full;
            else snprintf(rs, sizeof rs, "%.1f%%", acc);
            if (S.mode == DM) snprintf(rs, sizeof rs, "%d", dm[dm_best()].k);
            int untimed = UNTIMED(S.mode);
            if (FNITE && S.mode != BOXF) snprintf(ls, sizeof ls, "%d", untimed ? npc : kills), untimed ? snprintf(rs, sizeof rs, "%.0f m", fmaxf(0, pos.y) / GS) : snprintf(rs, sizeof rs, "%.2f s", kills ? ttkSum / kills : 0);
            if (S.mode == ARENA) net_top(W);
            else hud_top(W, S.mode == BOXF || S.mode == MATCH ? "YOU" : S.mode == TAC ? VAL ? "" : "YOUR TEAM" : S.mode == LINEUP ? "THROWN" : S.mode == EDSH ? "HITS" : S.mode == SPRAY ? "SPRAYS" : S.mode == COURSE ? "WALLS" : S.mode == CLIMB ? "LEVEL" : FNITE ? "PIECES" : S.mode == DM ? dm_rank() : "KILLS", ls, S.mode == CREATIVE ? "BUILD" : S.mode == LINEUP ? "PRACTICE" : TextFormat("%d:%04.1f", (int)left / 60, fmodf(left, 60)), S.mode == BOXF ? "BOT" : S.mode == MATCH ? "BOTS" : S.mode == TAC ? "ENEMIES" : S.mode == CREATIVE ? "HEIGHT" : S.mode == LINEUP ? "ON SPOT" : FNITE ? "AVERAGE" : S.mode == DM ? TextToUpper(bot_name(dm_best())) : "ACCURACY", rs, untimed ? -1 : left / full, !untimed && left < 10);
            for (int i = 0; S.mode == MATCH && i < mt.nb; i++) DrawPoly((Vector2){W / 2.0f + (VAL ? 356 + 28 * i : 248 + 22 * i) * U, (VAL ? 50 : 34) * U}, 4, 8 * U, 0, VAL && bots[i].hp > 0 ? V_CREAM : bots[i].hp > 0 ? C_RED : Fade(C_MUTED, 0.4f));
            if (S.mode == TAC && VAL) hud_faces(W);
            else for (int i = 0; S.mode == TAC && i < 10; i++) { int t = TEAM(i), k = t ? i - 4 : i == ME ? 4 : i; DrawPoly((Vector2){W / 2.0f + (t ? 1 : -1) * (VAL ? 356 + 28 * k : 248 + 22 * k) * U, (VAL ? 50 : 34) * U}, 4, 8 * U, 0, pl[i].up ? VAL ? V_CREAM : tac_col(t) : Fade(C_MUTED, 0.4f)); }
            if (S.mode == TAC && VAL) { if (!(netOn && net.phase == PH_OVER)) hud_round(W, H, now); }
            else if (ROUNDS && mt.over && VAL) strip(W / 2.0f, H * 0.2f - 8 * U, 900 * U, 92 * U, Fade(mt.won ? (Color){34, 132, 116, 255} : (Color){170, 44, 54, 255}, 0.62f));
            if (ROUNDS && mt.over && !(netOn && net.phase == PH_OVER) && !(S.mode == TAC && VAL)) ctxt(mt.won ? "ROUND WON" : "ROUND LOST", W / 2.0f, H * 0.2f, 72, VAL ? V_CREAM : mt.won ? C_ACCENT : C_RED), ctxt(TextFormat("%s     %d : %d", mt.why, mt.you, mt.them), W / 2.0f, H * 0.2f + 84 * U, 30, C_TEXT);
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
                    if (MAP[i].k == MB_ROOF || MAP[i].k == MB_FLOOR || MAP[i].c.y < -9) continue;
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
                    if (b->hp <= 0) continue;
                    Vector3 h = bot_head(b, now);
                    if (MATES(ME, i)) DrawCircleV(RP(h.x, h.z), 6 * U, tac_col(0)), DrawCircleLinesV(RP(h.x, h.z), 6 * U, BLACK);
                    else if (now - b->shotT < 1.5f || clear_line(eye, h)) DrawCircleV(RP(h.x, h.z), 6 * U, C_RED), DrawCircleLinesV(RP(h.x, h.z), 6 * U, BLACK);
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
            if (S.scoreHud && S.mode != ARENA && S.mode != CREATIVE && S.mode != LINEUP && !(S.mode == TAC && VAL)) { // Valorant 5v5: the combat score on the board is the score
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
            if (S.mode == TAC && netOn && net.phase == PH_OVER) net_over(W, H);
            else if (S.mode == TAC && (state == PLAY || state == COUNTDOWN) && BDOWN(B_SCORE)) { if (VAL) val_board(W, H); else tac_board(W, H); }
            else if (S.mode == ARENA) { if (net.phase == PH_OVER) net_over(W, H); else if (BDOWN(B_SCORE)) net_board(W, H * 0.16f); }
            else if (S.mode == DM && (state == PLAY || state == COUNTDOWN) && BDOWN(B_SCORE)) dm_board(W, H);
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
                    snprintf(op[0], 32, "%s", TextFormat("Bots (%d alive)", left)), snprintf(op[1], 32, "%d", deaths), snprintf(op[2], 32, "%d", kills);
                    rrect((Rectangle){sb.x + 20 * U, sb.y + 150 * U, sb.width - 40 * U, 44 * U}, 8 * U, Fade(C_RED, 0.2f));
                    for (int i = 0; i < 3; i++) txt(op[i], cxs[i], sb.y + 158 * U, 26, C_TEXT);
                }
                char ft[48] = "";
                if (S.mode == SITE && errN) snprintf(ft, sizeof ft, "    Avg pre-aim error %.1f deg", errSum / errN);
                ctxt(TextFormat("Best streak %d    Time %.0f s%s", bestStreak, state == PLAY ? now - t0 : 0, ft), W / 2.0f, sb.y + sb.height - 40 * U, 20, C_MUTED);
            }
        }
        float fla = flashed(now);
        if (fla > 0 && showGun && state != PAUSE) DrawRectangle(0, 0, W, H, Fade(WHITE, fla));
        if (state != MENU && (!showGun || state == PAUSE || state == SETTINGS))
            DrawRectangleGradientH(0, 0, W, H, Fade(C_BG, 0.96f), Fade(C_BG, state == MENU ? 0.45f : 0.8f));

        if (state == PLAY && buyOpen) buy_menu(W, H, now); // over the HUD
        // ---------- screens ----------
        if (state == MENU) {
            home_screen(W, H);
        } else if (state == SETTINGS) {
            settings_screen(W, H);
        } else if (state == INVENTORY) {
            inventory_screen(W, H);
        } else if (state == PROGRESS) {
            progress_screen(W, H), nav_bar(W, H, PG_STATS);
        } else if (state == DOWNLOADS) {
            downloads_screen(W, H), nav_bar(W, H, PG_DL);
        } else if (state == PAUSE) {
            Rectangle p = {W / 2 - 250 * U, H / 2 - 290 * U, 500 * U, 470 * U};
            panel(p, 0.85f);
            ctxt("Paused", W / 2.0f, p.y + 26 * U, 52, C_TEXT);
            float bx = p.x + 36 * U, bw = p.width - 72 * U, by = p.y + 104 * U;
            if (button(14, "Resume", bx, by, bw, 1)) resume();
            if (!netOn) { if (button(15, "Restart", bx, by + 70 * U, bw, 0)) start_round(); }
            else if (netHost && button(15, "End the match", bx, by + 70 * U, bw, 0)) net.phase = PH_LOBBY, net_home();
            else if (!netHost && button(15, "Leave the server", bx, by + 70 * U, bw, 0)) net_leave(NULL);
            if (button(16, "Settings", bx, by + 140 * U, bw, 0)) open_settings(PAUSE);
            if (button(88, "Loadout", bx, by + 210 * U, bw, 0)) invReturn = PAUSE, go(INVENTORY);
            if (button(17, netOn ? netHost ? "Close the server" : "Quit" : "Main Menu", bx, by + 280 * U, bw, 0)) { if (!netOn) go(MENU); else if (netHost) net_leave(NULL); else quit = 1; }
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
            ctxt(S.mode == DM ? TextFormat("DEATHMATCH     %s", dm_rank()) : MODES[S.mode].name, W / 2.0f, H * 0.08f, 34, C_MUTED);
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
            const char *lab[5] = {"Kills", "Accuracy", S.mode == 5 ? "Avg reaction" : "Avg time to kill", S.mode == SITE || S.mode == DM || ROUNDS ? "Deaths" : "Best streak", S.mode == SITE || S.mode == DM || ROUNDS ? "Headshots" : S.movement ? "Moving shots" : "Kills / sec"};
            char val[5][24]; // own buffers: TextFormat only keeps 4
            snprintf(val[0], 24, "%d", kills), snprintf(val[1], 24, "%.1f%%", acc), snprintf(val[2], 24, "%.0f ms", kills ? ttkSum / kills * 1000 : 0);
            snprintf(val[3], 24, "%d", bestStreak), snprintf(val[4], 24, "%.2f", kills / fmaxf(roundS, 1));
            if (S.movement) snprintf(val[4], 24, "%.0f%%", shotsFired ? 100.0f * shotsMoving / shotsFired : 0); // lower = better counter-strafing
            if (S.mode == SITE || S.mode == DM || ROUNDS) snprintf(val[3], 24, "%d", deaths), snprintf(val[4], 24, "%.0f%%", kills ? 100.0f * heads / kills : 0);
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
            if (S.mode == DM) dm_final((Rectangle){cx0, by2 + 100 * U, 5 * cw + 4 * cg, 0});
            else {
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
        }
        static float ft[256];
        static int ftN;
        ft[ftN++ & 255] = GetFrameTime();
        if (S.autoQ && S.quality && state == PLAY && (!S.fps || S.fps > 58)) { // four seconds in a row below 50 frames a second: one step down
            static float at, last;
            static int n;
            if (now - last > 0.3f) at = now, n = 0; // a hitch or a pause, not a slow card
            last = now, n++;
            if (now - at > 4) { if (n < 50 * (now - at)) S.quality--, msg = "Quality lowered for a smoother picture", msgT = now, save_settings(); at = now, n = 0; }
        }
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
