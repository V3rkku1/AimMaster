// Servers: any player can host one, up to nine others join. Everybody waits in the lobby until the host starts, later ones drop into the running match.
// Included by main.c after the bots and grenades. The host passes on what everybody sends about themself, and keeps the score, the clock and the map.
// Arena: rounds without coming back. A team that is down gives the other one a point, then everybody starts on the other side.
// shortcut: each game decides its own hits (as in the old 1v1), so nothing stops a cheater. Play with people you trust; the host would have to check every shot to change that.
#define NPL 10
#define MAGIC "AM78" // another number when the packets or the maps change
#define MATCH_T 600.0f
#define ROUND_L 100.0f // seconds of an arena round
#define LAG 0.05f // others are shown this far in the past, so that there is always a packet to move them toward
#define SRV_LOST 10.0f // seconds of silence until somebody counts as gone
typedef struct { // what a player sends about themself. Places in 1/128, angles in 1/90 degree
    short x, y, z, yaw, pitch, nx, ny, nz, vx, vy, vz; // n, v: the last throw
    unsigned short dealt[NPL]; // damage done to each player, counted up: a lost packet costs nothing
    unsigned char duck, hp, gun, skin, shot, nade, nadeType, deaths, hitHead, hitGun, by, byHead, byGun, act, rnd; // act: how far into the reload, 0: not. rnd: the round they came in. hit*: my last hit. by*: who killed me last
    unsigned short ms; // their clock
} PState;
typedef struct { char name[16]; unsigned short level, ping, kills, deaths; unsigned char used, team, card, rank; } PInfo;
typedef struct { char magic[4]; unsigned char type, team, card, rank; unsigned short level, ping; unsigned pass; float t; char name[16]; PState s; } CPkt; // 'S': player to host. t comes back in Snap.echo, team 255: any
typedef struct { // 'A': host to every player, only as many p[] as there are players
    char magic[4]; unsigned char type, id, phase, map, style, kind, max, limit, match, win, round, rst, rwin, size[2]; unsigned short left, tk[2]; float echo; char name[24];
    struct { PInfo i; PState s; } p[NPL];
} Snap;
typedef struct { char magic[4]; unsigned char type, map, style, kind, n, max, lock, phase, size[2], pad[2]; float t; char name[24]; } Info; // 'Q': who is there? 'I': me. Same size both ways, so nobody can use a server to flood somebody else
typedef struct { char magic[4]; unsigned char type, why; } Note; // 'L': I leave. 'N': no, see NO
static const char *NO[] = {"The server was closed", "The server is full", "Wrong password", "The host removed you", "The server runs another version"};
enum { K_DM, K_TDM, K_ARENA, NKIND };
static const char *KINDS[NKIND] = {"Deathmatch", "Team Deathmatch", "Arena"};
static const int LIMITS[2][4] = {{20, 30, 50, 100}, {5, 7, 10, 13}}; // kills, rounds
#define LIMIT LIMITS[S.srvKind == K_ARENA][S.srvLimit]
enum { PH_LOBBY, PH_PLAY, PH_OVER };
enum { R_WAIT, R_LIVE, R_OVER }; // an arena round
typedef struct { float t; Vector3 p; float yaw, pitch, duck; } Look; // a moment of somebody, on their own clock
static struct { PInfo i; PState s, was; unsigned ip; int port, shown; unsigned short hurt; float t, echo; Look h[16]; int hn; float off; } P[NPL]; // off: from their clock to ours
static struct { unsigned ip, pass, ban[8]; int port, id, phase, map, style, kind, max, limit, match, win, round, rst, rwin, seen, size[2], tk[2], nban, in, wish; float left, overT, sendT, openT, rT; char name[24]; } net; // size: players a team. round: its number, seen: the one this game is in, rst: R_*, rwin: who won it, rT: when that began. in: this game is in the match, not in the lobby
static PState mine; // counters that live as long as the program: throws, shots, damage
static struct { unsigned ip; int port, ping, recent; float seen; char code[8]; Info i; } srvs[32]; // what the browser found. code: it came from the public list, joined by its party code
static int nsrv;
static char myName[16] = "Player", srvName[24], srvPass[16], joinPass[16], recents[6][64];
static struct { int mode, style, map, env, skin, sens, xh, rifle, pat, pist, snip; float fov; } keepS; // yours, while you play in somebody else's style
#define BI(i) ((i) - ((i) > net.id)) // player number to bots[]: everybody but you
#define PID(b) ((b) + ((b) >= net.id))
#define FID(i) ((i) == net.id ? ME : BI(i)) // as the kill feed counts
#define QS 128.0f // positions and speeds are sent as whole numbers of 1/QS
#define QP(v) (short)Clamp((v) * QS, -32000, 32000)

static int net_team(int b) { return P[b == ME ? net.id : PID(b)].i.team; }
static int net_mates(int a, int b) { return netOn && net.kind && net_team(a) == net_team(b); }
static const char *net_name(int b) { return P[b == ME ? net.id : PID(b)].i.name; }
static int net_count(void) { int n = 0; for (int i = 0; i < NPL; i++) n += P[i].i.used; return n; }
static void clean(char *s, int n) { s[n - 1] = 0; for (; *s; s++) if (*s < 32 || *s > 126) *s = '?'; } // names come from strangers
static unsigned hash(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static int gun_ok(int g) { return g < 4 || g == 8 || g == 9 || g == 11 || g == 16 || g == 24; }

// ---------- join codes: an IPv4 address and 3 check bits in 7 letters ----------
static const char B32[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
static unsigned ip_sum(unsigned ip) { return (ip ^ ip >> 5 ^ ip >> 11 ^ ip >> 18 ^ ip >> 25) & 7; }
static const char *code_of(unsigned ip) { // ip in network order
    static char c[9];
    const unsigned char *b = (const unsigned char *)&ip;
    unsigned h = (unsigned)b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3];
    unsigned long long v = (unsigned long long)h << 3 | ip_sum(h);
    for (int i = 0, k = 30; i < 8; i++) if (i == 4) c[i] = '-'; else c[i] = B32[v >> k & 31], k -= 5;
    return c;
}
static int code_ip(const char *s, unsigned *ip) { // 0: not a code
    unsigned long long v = 0;
    int n = 0;
    for (; *s; s++) {
        int c = *s >= 'a' && *s <= 'z' ? *s - 32 : *s;
        if (c == '-' || c == ' ') continue;
        const char *p = strchr(B32, c == 'O' ? '0' : c == 'I' || c == 'L' ? '1' : c);
        if (!p || ++n > 7) return 0;
        v = v << 5 | (unsigned)(p - B32);
    }
    unsigned h = (unsigned)(v >> 3);
    if (n != 7 || ip_sum(h) != (v & 7)) return 0;
    unsigned char b[4] = {h >> 24, h >> 16, h >> 8, h};
    return memcpy(ip, b, 4), 1;
}
#include "hub.h"
static const char *my_code(void) { // what friends type: the one the meeting place gave us, or our address on the internet, or the one in this network
    static float t = -9;
    static char c[9];
    unsigned ip;
    int p;
    if (netOn && netHost && *hub.code) return hub.code;
    if ((float)GetTime() - t > 1) t = (float)GetTime(), snprintf(c, sizeof c, "%s", !net_resolve(*upnp_ip() ? upnp_ip() : net_lan_ip(), NET_PORT, &ip, &p) ? code_of(ip) : "");
    return c;
}

// ---------- profile.txt: your name, your server's name, the servers you were on ----------
static void profile_save(void) {
    char t[640];
    int n = snprintf(t, sizeof t, "%s\n%s\n", myName, srvName);
    for (int i = 0; i < 6 && *recents[i]; i++) n += snprintf(t + n, sizeof t - n, "%s\n", recents[i]);
    SaveFileText(data_path("profile.txt"), t);
}
static void profile_load(void) {
    char *t = FileExists(data_path("profile.txt")) ? LoadFileText(data_path("profile.txt")) : NULL, *l = t;
    for (int i = 0; l && *l && i < 8; i++) {
        int n = (int)strcspn(l, "\r\n");
        if (i == 0) snprintf(myName, sizeof myName, "%.*s", n, l), clean(myName, sizeof myName);
        else if (i == 1) snprintf(srvName, sizeof srvName, "%.*s", n, l), clean(srvName, sizeof srvName);
        else snprintf(recents[i - 2], sizeof recents[0], "%.*s", n, l);
        l += n, l += *l == '\r', l += *l == '\n';
    }
    if (t) UnloadFileText(t);
    if (!*myName) strcpy(myName, "Player");
}
static void recent_add(const char *a) { // to the front of the list
    char s[64];
    int k = 0;
    snprintf(s, sizeof s, "%s", a);
    while (k < 5 && strcmp(recents[k], s)) k++;
    memmove(recents[1], recents[0], k * sizeof recents[0]), strcpy(recents[0], s), profile_save();
}
static int my_level(void) { int n = 0; for (int i = 0; i < NM; i++) n += S.plays[i]; return 1 + n / 5; }
static int my_rank(void) { float s = 0; int n = 0; for (int i = 0; i < NSK; i++) if (skill[i] > 0) s += skill[i], n++; return n ? 1 + (int)(0.1799f * s / n) : 0; } // 0: no rounds yet

// ---------- finding servers ----------
static void srv_ask(const char *addr, int recent, float now) {
    unsigned ip;
    int port, k = 0;
    if (net_resolve(addr, NET_PORT, &ip, &port)) return;
    Info q = {MAGIC, 'Q', .t = now};
    net_send(&q, sizeof q, ip, port);
    if (!recent) return;
    while (k < nsrv && (srvs[k].ip != ip || srvs[k].port != port)) k++;
    if (k == nsrv && nsrv < 32) memset(&srvs[nsrv], 0, sizeof *srvs), srvs[nsrv].ip = ip, srvs[nsrv].port = port, snprintf(srvs[nsrv].i.name, 24, "%s", addr), srvs[nsrv++].seen = -99;
    if (k < nsrv) srvs[k].recent = 1;
}
static void srv_search(float now) { // everyone in this network, the public list, and where you were before
    hub_look(now);
    char lan[32];
    snprintf(lan, sizeof lan, "%s", net_lan_ip());
    char *dot = strrchr(lan, '.');
    if (dot) strcpy(dot, ".255"), srv_ask(lan, 0, now);
    srv_ask("255.255.255.255", 0, now);
    for (int i = 0; i < 6 && *recents[i]; i++) srv_ask(recents[i], 1, now); // shortcut: a host name here waits for its DNS answer; addresses and codes don't
    for (int i = 0; i < nsrv; i++) if (now - srvs[i].seen > 7 && !srvs[i].recent) srvs[i--] = srvs[--nsrv];
}
static void srv_found(const Info *p, unsigned ip, int port, float now) {
    int k = 0;
    if (p->map > DUEL || p->style > 1 || p->kind >= NKIND || p->max > NPL || !(now - p->t >= 0 && now - p->t < 5)) return;
    while (k < nsrv && (srvs[k].ip != ip || srvs[k].port != port)) k++;
    if (k == nsrv && nsrv < 32) memset(&srvs[nsrv++], 0, sizeof *srvs);
    if (k == nsrv) return;
    srvs[k].ip = ip, srvs[k].port = port, *srvs[k].code = 0, srvs[k].seen = now, srvs[k].ping = (int)((now - p->t) * 1000), srvs[k].i = *p, clean(srvs[k].i.name, 24);
}

// ---------- opening, joining, leaving ----------
static void net_keep(void) { keepS.mode = S.mode, keepS.style = S.style, keepS.map = S.siteMap, keepS.env = S.env, keepS.skin = S.gunSkin, keepS.sens = S.sensCs, keepS.xh = S.recoilXh, keepS.fov = S.fov, keepS.rifle = S.rifleModel, keepS.pat = S.recoilPat, keepS.pist = S.pistolModel, keepS.snip = S.sniperModel; }
static void net_begin(int host) {
    net_keep(), memset(P, 0, sizeof P);
    memset(&hub, 0, sizeof hub);
    netOn = 1, netHost = host, netLink = host, net.id = net.in = net.phase = net.nban = 0, net.wish = 255, net.openT = net.sendT = (float)GetTime();
}
static void srv_rules(void) { // from your settings, also when they change in the lobby
    int t[2] = {0};
    net.kind = S.srvKind, net.limit = LIMIT, net.size[0] = S.srvA, net.size[1] = S.srvB, net.max = net.kind ? S.srvA + S.srvB : S.srvMax;
    for (int i = 0; i < NPL; i++) if (P[i].i.used && t[P[i].i.team]++ >= net.size[P[i].i.team]) P[i].i.team ^= 1; // no room there any more
}
static int team_room(int t) { int n = net.size[t]; for (int i = 0; i < NPL; i++) n -= P[i].i.used && P[i].i.team == t; return n > 0; }
static int srv_open(void) { // host with the settings of the server page
    float now = (float)GetTime();
    if (net_open(NET_PORT)) { msg = "Port 27015 is busy. Is another AimMaster hosting?", msgT = now; net_open(0); return 0; }
    net_begin(1);
    P[0].i.used = 1, srv_rules(), net.pass = *srvPass ? hash(srvPass) : 0;
    snprintf(net.name, sizeof net.name, "%s", *srvName ? srvName : TextFormat("%.13s's server", myName));
    P[0].t = now;
    if (!*upnp_ip()) upnp_start(NET_PORT);
    return S.mode = ARENA, 1;
}
static int srv_join(const char *to) { // a join code, "ip", "ip:port" or a name
    float now = (float)GetTime();
    unsigned ip;
    int port = NET_PORT;
    char code[8] = "";
    if (ONHUB && room_code(to, code)) ip = 0;
    else if (!code_ip(to, &ip) && net_resolve(to, NET_PORT, &ip, &port)) { msg = "Could not find that address", msgT = now; return 0; }
    if (net_open(0)) { msg = "No network", msgT = now; return 0; }
    net_begin(0), net.ip = ip, net.port = port, net.pass = *joinPass ? hash(joinPass) : 0;
    if (*code) return strcpy(hub.join, code), S.mode = ARENA, 1; // the rest: hub_tick
    const unsigned char *b = (const unsigned char *)&ip;
    recent_add(port == NET_PORT ? TextFormat("%d.%d.%d.%d", b[0], b[1], b[2], b[3]) : TextFormat("%d.%d.%d.%d:%d", b[0], b[1], b[2], b[3], port));
    return S.mode = ARENA, 1;
}
static void net_note(int i, int type, int why) { Note n = {MAGIC, type, why}; net_send(&n, sizeof n, i < 0 ? net.ip : P[i].ip, i < 0 ? net.port : P[i].port); }
static float quickT; // looking for somebody to play with since then
static void quick_play(void) { quickT = (float)GetTime(), hub.listT = 0; if (!net_open(0)) srv_search(quickT); }
static void quick_tick(float now) { // the fullest open server, else our own
    int b = -1;
    if (!quickT || now - quickT < 1.8f) return;
    for (int i = 0; i < nsrv; i++) if (now - srvs[i].seen < 4 && !srvs[i].i.lock && srvs[i].i.n < srvs[i].i.max && (b < 0 || srvs[i].i.n > srvs[b].i.n)) b = i;
    quickT = 0;
    if (b >= 0) { const unsigned char *a = (const unsigned char *)&srvs[b].ip; *joinPass = 0; srv_join(*srvs[b].code ? srvs[b].code : TextFormat("%d.%d.%d.%d:%d", a[0], a[1], a[2], a[3], srvs[b].port)); return; }
    S.srvOpen = 1, *srvPass = 0;
    if (srv_open()) msg = "Nobody is waiting right now. Your server is open, the next one lands here", msgT = now;
}
static void net_shutdown(void) { // also runs when the program ends: no window here any more
    if (!netOn) return;
    for (int k = 0; k < 3; k++) if (!netHost) net_note(-1, 'L', 0); else for (int i = 1; i < NPL; i++) if (P[i].i.used) net_note(i, 'N', 0); // three times: one may get lost
    netOn = netLink = net.in = 0, net_close();
    if (netHost) upnp_stop();
    if (S.style != keepS.style) set_style(keepS.style), S.env = keepS.env, S.gunSkin = keepS.skin, S.sensCs = keepS.sens, S.recoilXh = keepS.xh, S.fov = keepS.fov, S.rifleModel = keepS.rifle, S.recoilPat = keepS.pat, S.pistolModel = keepS.pist, S.sniperModel = keepS.snip;
    S.mode = keepS.mode, S.siteMap = keepS.map, save_settings();
}
static void net_home(void) { // back to the lobby
    if (net.in || (state != MENU && !netOn)) EnableCursor(), homePg = 0, go(MENU);
    net.in = 0;
}
static void net_leave(const char *why) {
    int link = netLink;
    net_shutdown();
    if (why) msg = why, msgT = (float)GetTime();
    net.in = 1, net_home();
    if (why && !link) homePg = 2; // never got in: pick another one
}

// ---------- the match ----------
static void arena_spawn(void) { dm_respawn(), pitch = 0, protT = (float)GetTime() + CD + 1.5f; } // out of everybody's sight, safe for a moment
static void arena_side(int t) { // to the start of team t. The arena changes sides every round
    t ^= net.kind == K_ARENA && !(net.round & 1);
    Vector3 p = t ? MD->spawn2 : SITE_SPAWN, q = p;
    for (int k = 0; k < 20; k++) { q.x = p.x + (frand() - 0.5f) * 8, q.z = p.z + (frand() - 0.5f) * 3; if (!in_block(q.x, q.z, 0.5f)) { p = q; break; } }
    pos = (Vector3){p.x, MD->v ? floor_h(p.x, p.z) : 0, p.z}, vel = (Vector3){0}, yaw = t ? 180 : 0, pitch = 0;
}
static void arena_round(float now) { // everybody back on their feet, for the next round
    mine.rnd = net.round, tac.spec = -1, deadUntil = 0, php = 100, parmor = ARMOR0, scope = recN = 0, reloadT = boltT = 0, duck = 0, dmgT = -9;
    memset(nades, 0, sizeof nades), memset(areas, 0, sizeof areas);
    for (int i = 0; i < 5; i++) ammo[i] = mag(i);
    wep = PRIM, lastWep = SLOT2, drawT = t0 = now, inspT = swingT = -9, gun_reset(), arena_side(P[net.id].i.team), protT = now + CD;
    if (state == PLAY) go(COUNTDOWN);
    play(fxS[FX_GO]);
}
static void arena_watch(float now, Vector3 *eye) { // out of the round: through the eyes of a mate
    if (!deadUntil || net.kind != K_ARENA) { tac.spec = -1; return; }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && now - deathT > 0.8f) { if (now < tac.specT) tac.specT = now; else tac.spec++; }
    if (now < tac.specT) return;
    for (int k = 0, i = tac.spec < 0 ? 0 : tac.spec; k <= ME; k++, i++) {
        if (k == ME) { tac.spec = -1; return; } // nobody left
        i %= ME;
        if (bots[i].hp <= 0 || !net_mates(ME, i)) continue;
        Opp *o = &opp[i];
        tac.spec = i, pos = bots[i].p, vel = o->vel, yaw = o->yaw, pitch = o->pitch, duck = o->duck, wep = o->wep & 7, ammo[wep] = mag(wep), php = bots[i].hp, stepLag = scope = 0, gk[wep] = o->wep >> 3, nadeType = wep == 5 ? o->wep >> 3 : nadeType, *eye = bot_head(&bots[i], now);
        return;
    }
}
static void arena_reset(void) {
    memset(bots, 0, sizeof bots), memset(opp, 0, sizeof opp), memset(nades, 0, sizeof nades), memset(areas, 0, sizeof areas), deadUntil = 0;
    for (int i = 0; i < NPL; i++) P[i].shown = 0; // hidden until their next packet
    arena_spawn(), tac.spec = -1, net.seen = mine.rnd = 0;
    if (net.kind || net.max == 2) arena_side(net.kind ? P[net.id].i.team : net.id > 0); // the first time everybody starts on their side
}
static void arena_hit(int b, int dmg, int head, Vector3 at, float now) { // the shooter decides hits; the one who is hit takes them from `dealt`
    if (bots[b].hp <= 0 || net.phase != PH_PLAY || net_mates(ME, b)) return;
    mine.dealt[PID(b)] += dmg, mine.hitHead = head, mine.hitGun = killGun > 0 ? killGun : GID(wep), lastPts = dmg, hitT = now, bots[b].hitT = now;
    play_hit();
    if (S.quality >= 2) burst(at, head == 1 ? WHITE : (Color){255, 90, 90, 255}, head ? 14 : 6, 4);
    if (head == 1) head_fx(at);
}
static void net_died(int v, float now) { // everybody hears of every death from the one who died
    PState *s = &P[v].s;
    int by = s->by < NPL && P[s->by].i.used ? s->by : v;
    if (!gun_ok(s->byGun) && s->byGun != 5 && s->byGun != 6) s->byGun = 0; // picks a picture: never out of the table
    memmove(feed + 1, feed, 3 * sizeof(Feed)), feed[0] = (Feed){now, 0, s->byHead, s->byGun, FID(by), FID(v)}, nfeed += nfeed < 4;
    if (by == net.id && v != by) kill_fx(s->byHead, now), heads += s->byHead == 1, streak++, bestStreak = streak > bestStreak ? streak : bestStreak;
    if (!netHost || net.phase != PH_PLAY) return;
    P[v].i.deaths++;
    if (by != v) P[by].i.kills++, net.tk[P[by].i.team] += net.kind != K_ARENA;
}
static void net_hurt(int by, int d, float now) {
    if (deadUntil || now < protT || net.phase != PH_PLAY || !net.in) return;
    Bot *b = &bots[BI(by)];
    php -= d, deathT = now - 0.3f, tag = 1, dmgT = now, dmgFrom = b->p;
    if (php > 0) return;
    php = 0, deaths++, streak = 0, scope = 0, deadUntil = now + (net.kind == K_ARENA ? 1e6f : 2.5f + KILLCAM), tac.specT = now + 1.6f + KILLCAM, deathT = now, killerP = bot_head(b, now);
    mine.deaths++, mine.by = by, mine.byHead = P[by].s.hitHead, mine.byGun = P[by].s.hitGun, P[net.id].s = mine, net_died(net.id, now);
}
static void look_add(int i, float now) { // keeps where player i was
    PState *s = &P[i].s;
    Look *l = &P[i].h[(P[i].hn + 15) % 16];
    float dt = P[i].hn ? (unsigned short)(s->ms - P[i].was.ms) / 1000.0f : 0, t = P[i].hn ? l->t + dt : 0, off = now - t;
    if (P[i].hn && (!dt || dt > 30)) return; // the same packet again, or one that came late
    if (!P[i].hn || fabsf(off - P[i].off) > 0.4f) P[i].hn = 0, P[i].off = off; // new here, or was away
    else P[i].off = off < P[i].off ? off : Lerp(P[i].off, off, 0.003f); // the fastest packet sets the clock
    P[i].h[P[i].hn++ % 16] = (Look){t, {s->x / QS, s->y / QS, s->z / QS}, s->yaw / 90.0f, Clamp(s->pitch / 90.0f, -89, 89), s->duck / 255.0f};
}
static Vector3 look_v(int i, int k) { // their speed at moment k, from the ones around it
    int n = P[i].hn, a = k > 0 && k > n - 15 ? k - 1 : k, b = k < n - 1 ? k + 1 : k;
    Look p = P[i].h[a % 16], q = P[i].h[b % 16];
    return a == b || Vector3Distance(p.p, q.p) > 3 ? (Vector3){0} : Vector3Scale(Vector3Subtract(q.p, p.p), 1 / (q.t - p.t));
}
static Look look_at(int i, float now, Vector3 *v) { // where to show player i: on a curve through their packets, up to 60 ms further on if the next one is late
    float t = now - P[i].off - LAG;
    *v = (Vector3){0};
    for (int n = P[i].hn, k = n - 1; k > 0 && k > n - 15; k--) {
        Look a = P[i].h[(k - 1) % 16], b = P[i].h[k % 16];
        if (t < a.t) continue;
        float d = b.t - a.t, u = fminf((t - a.t) / d, 1), u2 = u * u, u3 = u2 * u;
        if (Vector3Distance(a.p, b.p) > 3) return b; // came back somewhere else
        Vector3 va = look_v(i, k - 1), vb = look_v(i, k), s = Vector3Subtract(b.p, a.p);
        Vector3 p = Vector3Add(Vector3Add(a.p, Vector3Scale(s, 3 * u2 - 2 * u3)), Vector3Scale(Vector3Add(Vector3Scale(va, u3 - 2 * u2 + u), Vector3Scale(vb, u3 - u2)), d));
        if (t < b.t + 0.15f) *v = Vector3Add(Vector3Scale(s, 6 * (u - u2) / d), Vector3Add(Vector3Scale(va, 3 * u2 - 4 * u + 1), Vector3Scale(vb, 3 * u2 - 2 * u)));
        if (t > b.t) p = Vector3Add(p, Vector3Scale(vb, fminf(t - b.t, 0.06f)));
        return (Look){t, p, a.yaw + wrap180(b.yaw - a.yaw) * u, Lerp(a.pitch, b.pitch, u), Lerp(a.duck, b.duck, u)};
    }
    return P[i].h[P[i].hn > 15 ? (P[i].hn + 2) % 16 : 0];
}
static void net_player(int i, float now, float dt) { // what changed about player i since the last look
    int k = BI(i);
    Bot *b = &bots[k];
    Opp *o = &opp[k];
    PState *s = &P[i].s, *w = &P[i].was;
    if (!P[i].i.used || !(s->hp | s->x | s->z)) { if (P[i].shown) b->hp = 0, b->deadT = 0; P[i].shown = P[i].hn = 0; return; }
    look_add(i, now);
    Vector3 v0;
    Look l = look_at(i, now, &v0);
    if (!P[i].shown) P[i].shown = 1, *w = *s, P[i].hurt = s->dealt[net.id], b->hp = 0, b->deadT = 0;
    o->yaw = l.yaw, o->pitch = l.pitch, o->duck = l.duck, o->wep = gun_ok(s->gun) || ((s->gun & 7) == 5 && s->gun < 45) ? s->gun : 0, o->skin = s->skin % NSKIN, o->pos = l.p;
    if (s->hp) { // the dead lie where they fell
        float dy = l.p.y - b->p.y - o->lag, fl = MD->v ? floor_h(l.p.x, l.p.z) : 0;
        o->lag = l.p.y - fl < 0.3f && fabsf(dy) > 9 * dt && fabsf(dy) < 1 ? o->lag + dy : o->lag, o->lag *= expf(-dt * 14); // a stair comes at once: shown as a climb
        b->p = l.p, b->p.y -= o->lag;
    }
    if (s->act && !w->act) play_at(s->gun == 9 && VAL ? fxS[FX_RVOPEN] : sRl[(s->gun & 7) != 1][0], b->p);
    o->rel = s->act ? (s->act - 1) / 254.0f + 1e-3f : 0;
    unsigned short d = s->dealt[net.id] - P[i].hurt;
    P[i].hurt = s->dealt[net.id];
    if (d && d <= 1000 && !net_mates(ME, k)) net_hurt(i, d, now);
    if (s->deaths != w->deaths) net_died(i, now);
    if (s->nade != w->nade) { // simulated here for its flash, smoke and fire; whoever threw it deals the damage
        Vector3 v = {s->vx / QS, s->vy / QS, s->vz / QS};
        if (Vector3Length(v) > 40) v = Vector3Scale(Vector3Normalize(v), 40);
        nades[nadeIdx++ % NNADE] = (Nade){{s->nx / QS, s->ny / QS, s->nz / QS}, v, now, s->nadeType % 5, 1, 1, 0, k};
        play_at(sWhoosh, nades[(nadeIdx - 1) % NNADE].p), o->throwT = now;
    }
    if (s->shot != w->shot && s->hp) { // sound, and a tracer along their view
        Vector3 h = bot_head(b, now), f = forward_dir(o->yaw, o->pitch);
        b->shotT = now;
        if (o->wep == 2) { play_at(sWhoosh2, h); goto done; } // a knife
        foe_shot(o->wep, h, Vector3Add(h, Vector3Scale(f, 0.6f)), Vector3Add(h, Vector3Scale(f, fminf(map_hit((Ray){h, f}), 60))), now);
    }
done:
    if (!s->hp && b->hp > 0) b->deadT = now;
    if (s->hp) b->deadT = 0;
    b->hp = s->hp, *w = *s;
    if (b->hp <= 0) return;
    o->vel = Vector3Lerp(o->vel, v0, 1 - expf(-dt * 40)), o->spd = hypotf(o->vel.x, o->vel.z);
    int ground = b->p.y - (MD->v ? floor_h(b->p.x, b->p.z) : 0) < 0.3f;
    if (step_due(&o->stepT, BID_BOT(k), dt * o->spd / 2.2f, now) && ground && o->spd > 2.5f) step_at(b->p); // you hear them run
}
static void match_go(void) { // into the running match
    if (S.style != net.style) set_style(net.style);
    S.siteMap = net.map, S.mode = ARENA, warm = -1, net.in = 1, typeId = dragId = bindWait = -1;
    start_round();
}
static void next_round(float now) { net.round = net.round % 255 + 1, net.rst = R_WAIT, net.left = ROUND_L, net.rT = now; }
static void round_tick(float now, float dt) { // the host's arena: who is still up, who gets the point
    int here[2] = {0}, came[2] = {0}, up[2] = {0}, hp[2] = {0};
    for (int i = 0; i < NPL; i++) {
        PState *s = i ? &P[i].s : &mine;
        int t = P[i].i.team;
        if (!P[i].i.used) continue;
        here[t]++;
        if (s->rnd == net.round) came[t]++, up[t] += s->hp > 0, hp[t] += s->hp;
    }
    if (net.rst == R_WAIT) { if (now - net.rT >= CD) net.rst = R_LIVE, net.rT = now; return; }
    if (net.rst == R_OVER) { if (now - net.rT > 5) next_round(now); return; } // long enough for the killcam
    if (!here[0] || !here[1]) { net.left = ROUND_L; if (now - net.rT > 2 && !up[0] && !up[1]) next_round(now); return; } // waits for somebody to play against
    net.left -= dt;
    if (now - net.rT < 1) return; // the last ones are still on their way
    if (!came[0] || !came[1]) { next_round(now); return; } // somebody new sat the round out
    if (up[0] && up[1] && net.left > 0) return;
    int d = up[0] != up[1] ? up[0] - up[1] : hp[0] - hp[1]; // out of time: more players, then more health
    net.rwin = d ? d < 0 : 255, net.rst = R_OVER, net.rT = now;
    if (d) net.tk[net.rwin]++;
}
static void host_start(void) { // START in the lobby
    for (int i = 0; i < NPL; i++) P[i].i.kills = P[i].i.deaths = 0;
    net.tk[0] = net.tk[1] = net.round = 0, net.left = MATCH_T, net.win = 255, net.match++, net.phase = PH_PLAY;
    if (net.kind == K_ARENA) next_round((float)GetTime());
}
static int lead(int t) { int b = -1; for (int i = 0; i < NPL; i++) if (P[i].i.used && i != t && (b < 0 || P[i].i.kills > P[b].i.kills)) b = i; return b; } // most kills, t left out
static void host_packet(const CPkt *p, unsigned ip, int port, float now) {
    int k = 1, free = -1;
    for (; k < NPL && !(P[k].i.used && P[k].ip == ip && P[k].port == port); k++) if (!P[k].i.used && free < 0 && k < net.max) free = k;
    if (k == NPL) { // somebody new
        int no = net_count() >= net.max || free < 0 ? 1 : net.pass && p->pass != net.pass ? 2 : 0, t[2] = {0};
        for (int i = 0; i < net.nban && i < 8; i++) if (net.ban[i] == ip) no = 3;
        if (no) { Note n = {MAGIC, 'N', no}; net_send(&n, sizeof n, ip, port); return; }
        for (int i = 0; i < NPL; i++) if (P[i].i.used) t[P[i].i.team]++;
        int more = net.kind ? net.size[1] - t[1] - net.size[0] + t[0] : 0; // the team with more empty places, else the smaller one
        k = free, memset(&P[k], 0, sizeof P[k]), P[k].ip = ip, P[k].port = port, P[k].i.team = more ? more > 0 : t[1] < t[0], P[k].i.used = 1;
        play(fxS[FX_JOIN]);
    }
    PInfo *i = &P[k].i;
    memcpy(i->name, p->name, sizeof i->name), clean(i->name, sizeof i->name), i->level = p->level, i->ping = p->ping, i->card = p->card, i->rank = p->rank % 19;
    if (p->team < 2 && p->team != i->team && net.phase == PH_LOBBY && team_room(p->team)) i->team = p->team;
    P[k].s = p->s, P[k].t = now, P[k].echo = p->t;
}
static void client_snap(const Snap *p, int n, float now) {
    if (p->id >= NPL || p->map > DUEL || p->style > 1 || p->kind >= NKIND || p->phase > 2 || p->max > NPL || p->max < 2) return;
    if (!netLink) play(fxS[FX_JOIN]);
    int go = p->phase == PH_PLAY && (!net.in || p->match != net.match);
    if (p->phase == PH_OVER && net.phase != PH_OVER) net.overT = now + 8;
    netLink = 1, net.openT = now, net.id = p->id, net.phase = p->phase, net.map = p->map, net.style = p->style, net.kind = p->kind, net.max = p->max, net.limit = p->limit, net.match = p->match, net.win = p->win, net.left = p->left, net.round = p->round, net.rst = p->rst, net.rwin = p->rwin, net.size[0] = p->size[0], net.size[1] = p->size[1], net.tk[0] = p->tk[0], net.tk[1] = p->tk[1];
    memcpy(net.name, p->name, sizeof net.name), clean(net.name, sizeof net.name);
    if (p->echo > 0 && now >= p->echo) P[net.id].echo = Lerp(P[net.id].echo, (now - p->echo) * 1000, P[net.id].echo ? 0.1f : 1); // your ping
    for (int i = 0; i < NPL; i++) {
        if (i < n) P[i].i = p->p[i].i, clean(P[i].i.name, sizeof P[i].i.name), P[i].i.team &= 1, P[i].i.rank %= 19;
        else P[i].i.used = 0;
        if (i < n && i != net.id) P[i].s = p->p[i].s;
    }
    if (go) match_go();
    else if (net.phase == PH_LOBBY && S.siteMap != net.map) S.siteMap = net.map;
    if (net.phase == PH_LOBBY && net.in) net_home();
}
static void net_tick(float now, float dt) { // every frame, in the browser too
    union { char magic[5]; CPkt c; Snap s; Info i; Note n; } u;
    unsigned ip;
    int port, n;
    const char *no = hub_tick(now);
    if (no) { net_leave(no); return; }
    while ((n = net_recv(&u, sizeof u, &ip, &port))) {
        if (stun_read((unsigned char *)&u, n)) continue;
        int host = netOn && !netHost && ip == net.ip && port == net.port, ty = n > 4 ? u.magic[4] : 0;
        if (n < (int)sizeof(Note) || memcmp(u.magic, MAGIC, 4)) continue; // somebody else's packet
        if (ty == 'I' && n == sizeof(Info) && netOn && !netHost) { for (int i = 0; i < hub.np && !net.ip; i++) if (hub.to[i].ip == ip && hub.to[i].port == port) net.ip = ip, net.port = port; } // this way works
        else if (ty == 'I' && n == sizeof(Info)) srv_found(&u.i, ip, port, now);
        else if (ty == 'Q' && n == sizeof(Info) && netOn && netHost) {
            u.i.type = 'I', u.i.map = S.siteMap, u.i.style = S.style, u.i.kind = net.kind, u.i.n = net_count(), u.i.max = net.max, u.i.lock = !!net.pass, u.i.phase = net.phase, u.i.size[0] = net.size[0], u.i.size[1] = net.size[1];
            memcpy(u.i.name, net.name, sizeof u.i.name), net_send(&u.i, sizeof u.i, ip, port);
        } else if (ty == 'S' && n == sizeof(CPkt) && netOn && netHost && isfinite(u.c.t)) host_packet(&u.c, ip, port, now);
        else if (ty == 'L' && netOn && netHost) { for (int i = 1; i < NPL; i++) if (P[i].ip == ip && P[i].port == port) P[i].i.used = 0; }
        else if (ty == 'A' && host && n >= (int)offsetof(Snap, p) && isfinite(u.s.echo)) client_snap(&u.s, (n - (int)offsetof(Snap, p)) / (int)sizeof u.s.p[0], now);
        else if (ty == 'N' && host) { net_leave(NO[u.n.why % 5]); return; }
    }
    if (!netOn) return;
    hub_knock(now);
    if (!netHost && now - net.openT > (netLink ? SRV_LOST : *hub.join ? 14 : 6)) { net_leave(netLink ? "Lost the server" : hub.np ? "Your two routers do not let each other through. Let the other one host" : "No answer from that server"); return; }
    if (net.in && (state == MENU || state == RESULTS)) { if (!netHost) { net_leave(NULL); return; } net.phase = PH_LOBBY, net.in = 0; } // Main Menu in the pause menu
    PInfo *me = &P[net.id].i;
    if (netHost) {
        me->used = 1, me->level = my_level(), me->rank = my_rank(), me->card = S.card, me->ping = 0, snprintf(me->name, sizeof me->name, "%s", myName);
        if (net.wish < 2 && net.wish != me->team && net.phase == PH_LOBBY && team_room(net.wish)) me->team = net.wish;
        for (int i = 1; i < NPL; i++) if (P[i].i.used && now - P[i].t > SRV_LOST) P[i].i.used = 0;
        net.map = S.siteMap, net.style = S.style;
        if (net.phase == PH_PLAY && !net.in) match_go();
        if (net.phase == PH_PLAY) {
            int b = lead(-1), c = lead(b);
            if (net.kind == K_ARENA) round_tick(now, dt); else net.left -= dt;
            int last = net.kind == K_ARENA && net.rst == R_OVER && now - net.rT < 4; // the last kill still plays
            if (!last && ((net.kind != K_ARENA && net.left <= 0) || (net.kind ? net.tk[0] >= net.limit || net.tk[1] >= net.limit : P[b].i.kills >= net.limit)))
                net.phase = PH_OVER, net.overT = now + 8, net.win = net.kind ? net.tk[0] == net.tk[1] ? 255 : net.tk[1] > net.tk[0] : c >= 0 && P[c].i.kills == P[b].i.kills ? 255 : b;
        } else if (net.phase == PH_OVER && now > net.overT) net.phase = PH_LOBBY, net_home();
    }
    if (net.in) {
        kills = score = me->kills;
        static int wasR;
        if (net.kind == K_ARENA && net.rst == R_OVER && wasR != R_OVER && net.rwin < 2) play(fxS[net.rwin == me->team ? FX_WIN : FX_LOSE]);
        wasR = net.rst;
        if (net.kind == K_ARENA && net.round != net.seen) {
            net.seen = net.round;
            if (net.rst == R_WAIT) arena_round(now);
            else php = 0, deadUntil = now + 1e6f, deathT = now - 9, tac.specT = 0; // came too late for this one: watches
        }
        for (int i = 0; i < NPL; i++) if (i != net.id) net_player(i, now, dt);
        if (deadUntil && net.kind != K_ARENA && (now >= deadUntil || (now - deathT > 1 && state == PLAY && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))) deadUntil = 0, clickHold = 1, arena_spawn(), php = 100;
    } else mine.hp = 0;
    mine.x = QP(pos.x), mine.y = QP(pos.y), mine.z = QP(pos.z), mine.yaw = (short)(remainderf(yaw, 360) * 90), mine.pitch = (short)(pitch * 90), mine.duck = (unsigned char)(255 * Clamp(duck, 0, 1)), mine.hp = net.in && !deadUntil ? php : 0, mine.ms = (unsigned short)(int)fmod(now * 1000.0, 65536), mine.act = net.in && reloadT ? 1 + (int)(254 * Clamp(1 - (reloadT - now) / RELOAD(wep), 0, 1)) : 0, mine.gun = GID(wep), mine.skin = skin_of(wp_of(GID(wep), S.knife));
    mine.shot = shotCnt, mine.nade = throwCnt, mine.nadeType = throwT, mine.nx = QP(throwP.x), mine.ny = QP(throwP.y), mine.nz = QP(throwP.z), mine.vx = QP(throwV.x), mine.vy = QP(throwV.y), mine.vz = QP(throwV.z);
    P[net.id].s = mine;
    if (now < net.sendT) return;
    net.sendT = now + (net.in ? 1 / 60.0f : 0.1f);
    if (!netHost && !net.ip) return;
    if (!netHost) {
        CPkt c = {MAGIC, 'S', net.wish, S.card, my_rank(), my_level(), (unsigned short)Clamp(P[net.id].echo, 0, 999), net.pass, now, "", mine};
        memcpy(c.name, myName, sizeof c.name), net_send(&c, sizeof c, net.ip, net.port);
        return;
    }
    Snap *o = &u.s;
    memset(o, 0, sizeof *o), memcpy(o->magic, MAGIC, 4), o->type = 'A', o->phase = net.phase, o->map = S.siteMap, o->style = S.style, o->kind = net.kind, o->max = net.max, o->limit = net.limit, o->match = net.match, o->win = net.win, o->round = net.round, o->rst = net.rst, o->rwin = net.rwin, o->size[0] = net.size[0], o->size[1] = net.size[1], o->left = (unsigned short)fmaxf(net.left, 0), o->tk[0] = net.tk[0], o->tk[1] = net.tk[1], memcpy(o->name, net.name, sizeof o->name);
    for (int i = n = 0; i < NPL; i++) if (P[i].i.used) o->p[i].i = P[i].i, o->p[i].s = P[i].s, n = i + 1;
    for (int i = 1; i < NPL; i++) if (P[i].i.used) o->id = i, o->echo = P[i].echo, net_send(o, (int)offsetof(Snap, p) + n * (int)sizeof o->p[0], P[i].ip, P[i].port);
}
static void host_kick(int i) { // and not back in until the server closes
    for (int k = 0; k < 3; k++) net_note(i, 'N', 3);
    net.ban[net.nban++ % 8] = P[i].ip, P[i].i.used = 0;
}
static int arena_mate_hit(void) { // a shot at your own team: 1 if it counted
    int was = mine.dealt[2];
    bots[BI(2)].hp = 100, arena_hit(BI(2), 50, 0, (Vector3){0}, 0), bots[BI(2)].hp = 0;
    return mine.dealt[2] != was;
}
static int net_test(void) { // --selftest
    int ok = 1;
    unsigned ip, a;
    for (unsigned k = 0; k < 5000; k++) ip = k * 2654435761u, ok &= code_ip(code_of(ip), &a) && a == ip;
    ok &= !code_ip("192.168.1.20", &a) && !code_ip("ABC", &a) && !code_ip("", &a) && sizeof(Snap) < 1400 && sizeof(CPkt) % 4 == 0;
    for (net.id = 0; net.id < NPL; net.id++) for (int i = 0; i < NPL; i++) if (i != net.id) ok &= BI(i) < ME && PID(BI(i)) == i;
    net.id = 0;
    char s[8] = {'a', '\n', (char)200, 'b', 'c', 'd', 'e', 'f'};
    clean(s, 8), ok &= !strcmp(s, "a??bcde");
    { // codes from the meeting place; the address in a STUN answer
        char c[8];
        static const unsigned char A[32] = {1, 1, 0, 12, 0x21, 0x12, 0xA4, 0x42, [20] = 0, 0x20, 0, 8, 0, 1, 0x21 ^ 0x69, 0x12 ^ 0x87, 0x21 ^ 9, 0x12 ^ 8, 0xA4 ^ 7, 0x42 ^ 6};
        unsigned char ip4[4] = {9, 8, 7, 6};
        ok &= room_code("Join me in AimMaster. Code: 48Q-9ar", c) && !strcmp(c, "48Q9AR") && !room_code("48Q9AS", c) && !room_code("ABC-DEFG", c) && !room_code("HELLO1", c);
        ok &= stun_read(A, 32) && !memcmp(&hub.ip, ip4, 4) && hub.port == 0x6987 && !stun_read(A, 31) && !stun_read((const unsigned char *)"AM70x", 5);
        memset(&hub, 0, sizeof hub);
    }
    { // somebody runs past at 5 units a second, packets up to 25 ms late: shown without a jerk
        float at = 0, worst = 0;
        memset(P, 0, sizeof P);
        for (int f = 0, sent = 0; f < 144 * 4; f++) {
            float now = f / 144.0f;
            for (; sent / 60.0f + 0.005f * (sent * 7 % 6) < now; sent++) P[1].s.x = QP(sent / 12.0f), P[1].s.ms = (unsigned short)(60000 + sent * 1000 / 60), look_add(1, now), P[1].was = P[1].s;
            if (!P[1].hn) continue;
            Vector3 v;
            float x = look_at(1, now, &v).p.x;
            if (now > 1) worst = fmaxf(worst, fabsf((x - at) * 144 - 5)), ok &= fabsf(v.x - 5) < 0.6f && now * 5 - x < 0.6f;
            at = x;
        }
        ok &= worst < 1.6f;
    }
    // a host's door: seats, password, teams, leaving, kicked players, who gets the points
    static CPkt c = {MAGIC, 'S', 255, .t = 1, .name = "Ann"};
    netOn = netHost = 1, memset(P, 0, sizeof P), P[0].i.used = 1, net.kind = 1, net.max = 3, net.size[0] = 2, net.size[1] = 1, net.limit = 20, net.pass = 7;
    host_packet(&c, 11, 1, 0), ok &= net_count() == 1;
    c.pass = 7, host_packet(&c, 11, 1, 0), host_packet(&c, 11, 1, 1), ok &= net_count() == 2 && P[1].i.team == 1 && P[1].t == 1 && !strcmp(P[1].i.name, "Ann");
    host_packet(&c, 11, 2, 0), host_packet(&c, 11, 3, 0), ok &= net_count() == 3 && !P[2].i.team;
    net.phase = PH_PLAY, P[2].s.by = 1, net_died(2, 0), P[0].s.by = 0, net_died(0, 0), P[2].s.by = 77, P[2].s.byGun = 200, net_died(2, 0), ok &= !feed[0].gun && !arena_mate_hit() && P[1].i.kills == 1 && net.tk[1] == 1 && P[2].i.deaths == 2 && !P[0].i.kills && lead(-1) == 1;
    // an arena, 1 against 2: 1 dies, then both of the others; nobody new gives a point away
    net.kind = K_ARENA, net.size[0] = 1, net.size[1] = 2, net.tk[0] = net.tk[1] = 0, P[0].i.team = 0, P[1].i.team = P[2].i.team = 1, net.round = 0, S.mode = ARENA, next_round(0);
    ok &= net.round == 1, round_tick(4, 0), ok &= net.rst == R_LIVE;
    mine.rnd = P[1].s.rnd = P[2].s.rnd = 1, mine.hp = P[1].s.hp = P[2].s.hp = 100, round_tick(6, 1), ok &= net.rst == R_LIVE && net.left == ROUND_L - 1;
    P[1].s.hp = 0, round_tick(7, 1), ok &= net.rst == R_LIVE, mine.hp = 0, round_tick(8, 1), ok &= net.rst == R_OVER && net.rwin == 1 && net.tk[1] == 1 && !net.tk[0];
    round_tick(14, 0), ok &= net.round == 2 && net.rst == R_WAIT, round_tick(18, 0), mine.rnd = P[1].s.rnd = 2, mine.hp = 100, round_tick(20, 1), ok &= net.tk[0] == 1 && net.rwin == 0;
    round_tick(26, 0), round_tick(30, 0), mine.rnd = 3, round_tick(32, 1), ok &= net.round == 4 && net.tk[0] == 1; // team B never came: again, without a point
    round_tick(36, 0), mine.rnd = P[1].s.rnd = P[2].s.rnd = 4, mine.hp = 60, P[1].s.hp = 100, P[2].s.hp = 0, round_tick(38, ROUND_L), ok &= net.rst == R_OVER && net.rwin == 1; // time is up: more health left
    ok &= !team_room(0) && !team_room(1), S.srvKind = K_ARENA, S.srvA = 2, S.srvB = 1, srv_rules(), ok &= net.max == 3 && P[2].i.team == 0 && P[1].i.team == 1 && net.limit == LIMITS[1][S.srvLimit];
    memset(&mine, 0, sizeof mine), S.mode = S.srvKind = 0, S.srvA = S.srvB = 5;
    host_kick(1), host_packet(&c, 11, 1, 0), ok &= net_count() == 2;
    netOn = netHost = nfeed = 0, memset(&net, 0, sizeof net), memset(P, 0, sizeof P);
    if (!ok) printf("server test failed\n");
    return ok;
}
