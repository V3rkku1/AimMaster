// Servers: any player can host one, up to nine others join. Everybody waits in the lobby until the host starts, later ones drop into the running match.
// Included by main.c after the bots and grenades. The host passes on what everybody sends about themself, and keeps the score, the clock and the map.
// 5v5 Bomb: the host plays the bots, the bomb, the rounds and the money (tac.h) and sends the others a picture of it all; whoever sits on a bot's seat moves, buys, bleeds and hits by themself, as in the other kinds.
// Arena: rounds without coming back. A team that is down gives the other one a point, then everybody starts on the other side.
// The host decides who was hit: your game shows your hit at once and sends the shot, the host puts the target back to where you saw it (up to HIT_OLD ago), shoots again and does the damage. The same for grenades and fire.
// Health, armor, money, guns and grenades are kept by the host too (host_hurt, Kit), and it walks along: whoever is too fast, flies or goes through a wall is put back (walk_ok).
// shortcut: the host does not count bullets in the magazine, and it sends everybody where all the others are, so a wallhack still works. Send only who can be seen or heard before you play for money.
#define NPL 10
#define MAGIC "AM92" // another number when the packets or the maps change
#define MATCH_T (net.style ? 540.0f : 600.0f)
#define ROUND_L 100.0f // seconds of an arena round
#define LAG 0.05f // others are shown this far in the past, so that there is always a packet to move them toward
#define NLOOK 32 // moments of everybody the host remembers, at 60 a second
#define HIT_OLD 0.5f // seconds: ping, LAG and a few lost packets
#define NHIT 6 // hits in every packet: each one is sent until five others came after it
#define SRV_LOST 10.0f // seconds of silence until somebody counts as gone
typedef struct { // what a player sends about themself. Places in 1/128, angles in 1/90 degree
    short x, y, z, yaw, pitch, nx, ny, nz, vx, vy, vz; // n, v: the last throw
    unsigned short dealt[NPL]; // damage done to each player, counted up: a lost packet costs nothing
    unsigned char duck, hp, gun, skin, shot, nade, nadeType, deaths, hitHead, hitGun, by, byHead, byGun, act, own, armor, use, ask, life, fix, ack, pist, grens, ads; // ask: 1 + the gun they want a mate to buy. use: they hold the Use key. The host fills in hp, armor, deaths, by*, and for the 5v5 own: their best gun, pist, grens: pistol and grenades, two bits a kind. life: counts how often they came back, in rounds it is the number of the round, 0: not in the match. ack: how many of their Ev it has seen. fix: counts how often it put them back. act: how far into the reload, 0: not. hit*: my last hit. by*: who killed me last
    unsigned short ms, cash; // ms: their clock
} PState;
typedef struct { char name[16]; unsigned short level, ping, kills, deaths; unsigned char used, team, card, rank; } PInfo;
typedef struct { short eye[3], yaw, pitch, head[3]; signed char mx, mz; unsigned char who, gun, how, shot; } Hit; // a shot that hit somebody, for the host to judge: from where, which way, whom, where their head was on your screen and how far the body leans from under it. shot: its number, one shell can hit two
typedef struct { char magic[4]; unsigned char type, team, card, rank; unsigned short level, ping; unsigned pass; float t; char name[16]; PState s; Hit hit[NHIT]; Ev ev[NEV]; unsigned char nHit, nEv; } CPkt; // 'S': player to host. t comes back in Snap.echo, team 255: any. nHit: hits so far, number i is in hit[i % NHIT]
typedef struct { // the round of a 5v5, as the host has it. Times in 1/100 s, players and teams by number
    unsigned char rd, atk, carry, who, half, prog, over, won, why, call, callBy, lost[2];
    unsigned short hum, since, bomb; // hum: a bit for every person who plays this round. bomb: how long it has been down, 65535: it is not
    short live, at[3];
    struct { unsigned char armor, a; unsigned short sc; } p[NPL];
    struct { short p[3]; unsigned char gun, on; } drop[12];
} TacS;
typedef struct { // 'A': host to every player, only as many p[] as there are players
    char magic[4]; unsigned char type, id, phase, map, style, kind, max, limit, match, win, round, rst, rwin, size[2], doors, slab[2]; unsigned short left, tk[2]; float echo; char name[24];
    struct { PInfo i; PState s; } p[NPL];
    TacS t; // only in a 5v5
} Snap;
typedef struct { char magic[4]; unsigned char type, map, style, kind, n, max, lock, phase, size[2], pad[2]; float t; char name[24]; } Info; // 'Q': who is there? 'I': me. Same size both ways, so nobody can use a server to flood somebody else
typedef struct { char magic[4]; unsigned char type, why; } Note; // 'L': I leave. 'N': no, see NO
static const char *NO[] = {"The server was closed", "The server is full", "Wrong password", "The host removed you", "The server runs another version"};
enum { K_DM, K_TDM, K_ARENA, K_TAC, NKIND };
static const char *KINDS[NKIND] = {"Deathmatch", "Team Deathmatch", "Arena", "5v5 Bomb"};
static const int LIMITS[3][4] = {{20, 40, 50, 100}, {5, 7, 10, 13}, {13, 5, 13, 5}}; // kills, rounds
#define LIMIT LIMITS[S.srvKind > K_TDM ? S.srvKind - 1 : 0][S.srvLimit]
enum { PH_LOBBY, PH_PLAY, PH_OVER };
enum { R_WAIT, R_LIVE, R_OVER }; // an arena round
typedef struct { float t; Vector3 p; float yaw, pitch, duck; } Look; // a moment of somebody, on their own clock
static struct { PInfo i; PState s, was; unsigned ip; int port, shown; unsigned short hurt; float t, echo; Look h[NLOOK]; int hn; float off; unsigned char nHit, shot, gun, gunWas; int met; float hitT, dueT, upT; Kit kit; unsigned char fix, ack; float deadT, protT, moveT, airT, room, base; Vector3 at; } P[NPL]; // off: from their clock to ours. The rest is for judge(): their last hit, whom it met, when the next one may come; upT: last alive. kit: what they own. at, room, base, airT: see walk_ok
static struct { unsigned ip, pass, ban[8]; int port, id, phase, map, style, kind, max, limit, match, win, round, rst, rwin, seen, size[2], tk[2], nban, in, wish; float left, overT, sendT, openT, rT; char name[24]; } net; // size: players a team. round: its number, seen: the one this game is in, rst: R_*, rwin: who won it, rT: when that began. in: this game is in the match, not in the lobby
static Hit myHits[NHIT];
static unsigned char nMyHit;
static PState told; // you, as the host has you
static PState mine; // counters that live as long as the program: throws, shots, damage
static struct { unsigned ip; int port, ping, recent; float seen; char code[8]; Info i; } srvs[32]; // what the browser found. code: it came from the public list, joined by its party code
static int nsrv;
static char myName[16] = "Player", srvName[24], srvPass[16], joinPass[16], recents[6][64];
static struct { int mode, style, map, env, skin, sens, xh, rifle, pat, pist, snip; float fov; } keepS; // yours, while you play in somebody else's style
static int atOf[NPL], idOf[10]; // 5v5: which of the ten a player number is here, and back: 0-3 your team, 4-8 the others, 9 you
#define BI(i) (netWins ? atOf[i] : (i) - ((i) > net.id)) // player number to bots[]: everybody but you
#define PID(b) (netWins ? idOf[b] : (b) + ((b) >= net.id))
#define FID(i) ((i) == net.id ? ME : BI(i)) // as the kill feed counts
#define QS 128.0f // positions and speeds are sent as whole numbers of 1/QS
#define QP(v) (short)Clamp((v) * QS, -32000, 32000)

static int net_team(int b) { return P[b == ME ? net.id : PID(b)].i.team; }
static int net_no(int b) { return b == ME ? net.id : PID(b); }
static int net_mates(int a, int b) { return netOn && net.kind && net_team(a) == net_team(b); }
static const char *net_name(int b) { return P[b == ME ? net.id : PID(b)].i.name; }
static int net_person(int b) { return P[b == ME ? net.id : PID(b)].i.used == 1; }
static int net_count(void) { int n = 0; for (int i = 0; i < NPL; i++) n += P[i].i.used == 1; return n; } // used: 1 a person, 2 a bot in a 5v5
static void clean(char *s, int n) { s[n - 1] = 0; for (; *s; s++) if (*s < 32 || *s > 126) *s = '?'; } // names come from strangers
static unsigned hash(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static int gun_ok(int g) { for (int i = 0; i < NA(VGUN); i++) if (g == VGUN[i]) return 1; return g == 2; }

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
static void bots_load(void) { // bots.txt: a name a line
    char *t = FileExists(data_path("bots.txt")) ? LoadFileText(data_path("bots.txt")) : NULL, *l = t;
    for (int i = 0; l && *l && i < NPROF; i++) { int n = (int)strcspn(l, "\r\n"); snprintf(botName[i], sizeof botName[0], "%.*s", n, l), clean(botName[i], sizeof botName[0]), l += n, l += *l == '\r', l += *l == '\n'; }
    if (t) UnloadFileText(t);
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
    net.kind = S.srvKind, net.limit = LIMIT, net.size[0] = S.srvA, net.size[1] = S.srvB;
    if (net.kind == K_TAC) net.size[0] = net.size[1] = 5; // bots take the empty seats
    if (net.kind == K_TAC && S.siteMap == DUEL) S.siteMap = 0;
    net.max = net.kind ? net.size[0] + net.size[1] : S.srvMax;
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
    for (int k = 0; k < 3; k++) if (!netHost) net_note(-1, 'L', 0); else for (int i = 1; i < NPL; i++) if (P[i].i.used == 1) net_note(i, 'N', 0); // three times: one may get lost
    netOn = netLink = net.in = netWins = 0, net_close();
    if (netHost) upnp_stop();
    if (S.style != keepS.style) set_style(keepS.style), S.env = keepS.env, S.gunSkin = keepS.skin, S.sensCs = keepS.sens, S.recoilXh = keepS.xh, S.fov = keepS.fov, S.rifleModel = keepS.rifle, S.recoilPat = keepS.pat, S.pistolModel = keepS.pist, S.sniperModel = keepS.snip;
    S.mode = keepS.mode, S.siteMap = keepS.map, save_settings();
}
static void net_home(void) { // back to the lobby
    if (net.in || (state != MENU && !netOn)) EnableCursor(), homePg = 0, go(MENU);
    if (netWins) netWins = 0, S.mode = ARENA;
    for (int i = 0; i < NPL; i++) if (P[i].i.used == 2) P[i].i.used = 0; // the bots go home
    net.in = 0;
}
static void net_leave(const char *why) {
    int link = netLink;
    net_shutdown();
    if (why) msg = why, msgT = (float)GetTime();
    net.in = 1, net_home();
    if (why && !link) homePg = 2; // never got in: pick another one
}

static void kit_show(int i) { // the host: what a guest owns, for the others to see and for their own game
    const Kit *o = &P[i].kit;
    PState *s = &P[i].s;
    s->ack = P[i].ack, s->fix = P[i].fix, s->armor = (unsigned char)ceilf(o->armor);
    if (!netWins) return;
    Plr *p = &pl[BI(i)];
    p->gun = s->own = KIT_BEST(o), s->pist = o->pist, s->cash = (unsigned short)(p->money = o->money), p->armor = s->armor, s->grens = o->nade[0] | o->nade[1] << 2 | o->nade[2] << 4 | o->nade[3] << 6;
}
static void walk_from(int i, Vector3 p, float now) { P[i].at = p, P[i].room = 2, P[i].moveT = P[i].airT = now, P[i].base = p.y; }
static int swing_hit(Vector3 a, Vector3 b) { // a wall between two places; a door does not count, it may stand a little differently over there
    float l = Vector3Distance(a, b);
    if (l < 1e-3f) return 0;
    RayCollision r = map_ray((Ray){a, Vector3Scale(Vector3Subtract(b, a), 1 / l)});
    return r.hit && r.distance < l && !(mapBlk >= 0 && (MAP[mapBlk].k == MB_DOOR || (MAP[mapBlk].k == MB_SLAB && slab[0].sw.x < 1e5f)));
}
static int doors_word(void) { return vdOpen[0] | vdOpen[1] << 1 | slab[0].shut << 2 | slab[1].shut << 3; }
static void doors_told(const Snap *p, float now) { // a guest: the doors and stones as the host has them
    for (int i = 0; i < nvd; i++) if ((p->doors >> i & 1) != vdOpen[i]) door_turn_v(i, now); // not within 1.4 s of your own push
    for (int i = 0; i < nslab; i++) {
        int hp = 2 * p->slab[i];
        if ((p->doors >> (2 + i) & 1) != slab[i].shut) slab_turn(i, now);
        if (!hp && slab[i].hp > 0) slab_dmg(i, 9999, now); else if (hp != slab[i].hp) slab[i].hitT = hp < slab[i].hp ? now : slab[i].hitT, slab[i].hp = hp;
    }
}
static void host_world(int i, Ev e, float now) { // a guest pushed a door or shot at one
    if (P[i].s.hp < 1) return;
    if (e.what == EV_HIT) { if (e.a < nslab) slab_dmg(e.a, e.b, now); return; }
    if (e.a < nvd && Vector2Distance((Vector2){P[i].at.x, P[i].at.z}, (Vector2){vdoor[e.a]->c.x, vdoor[e.a]->c.z}) < DOOR_R + 3) door_turn_v(e.a, now);
    if (e.a >= 2 && e.a < 2 + nslab && Vector2Distance((Vector2){P[i].at.x, P[i].at.z}, slab[e.a - 2].sw) < 3.5f) slab_turn(e.a - 2, now);
}
static int walk_ok(int i, const PState *q, float now) { // can they have come here from where they were? Speed over the last half second, height over what they last stood on, walls
    Vector3 a = P[i].at, b = {q->x / QS, q->y / QS, q->z / QS};
    float d = hypotf(b.x - a.x, b.z - a.z), top = (VAL ? 7.4f : 10) * WS, g = top_at(b.x, b.z, b.y + 0.5f, 0); // run with the knife 6.75 m/s, in the CS2 style strafe jumps are faster
    P[i].room = fminf(P[i].room + (now - P[i].moveT) * top, 0.5f * top + 0.5f), P[i].moveT = now;
    if (q->fix != P[i].fix) return 0; // has not heard yet that we put them back
    const short *o = MD->v ? MD->v->gate : 0;
    for (int k = 0; o && o[0] && k < 2; k++) {
        const short *e = MD->v->gout[0] ? MD->v->gout + 3 * k : o + 3 - 3 * k;
        if (Vector2Distance((Vector2){a.x, a.z}, vm_at(MD->v, o[3 * k], o[3 * k + 1])) < 3 && Vector2Distance((Vector2){b.x, b.z}, vm_at(MD->v, e[0], e[1])) < 3) { walk_from(i, b, now); return 1; }
    }
    if (b.y - g < 0.4f || on_line(b)) P[i].base = b.y, P[i].airT = now;
    int bad = d > P[i].room || b.y < -4 || b.y > P[i].base + 1.6f * WS || (now - P[i].airT > 1.3f && b.y > P[i].base + 0.2f - 6 * (now - P[i].airT - 1.3f));
    if (!bad && d > 0.01f) { // straight, or round a corner if packets got lost
        Vector3 u = {a.x, a.y + 1.3f, a.z}, w = {b.x, b.y + 1.3f, b.z}, c = {u.x, w.y, w.z}, e = {w.x, w.y, u.z};
        bad = swing_hit(u, w) && (swing_hit(u, c) || swing_hit(c, w)) && (swing_hit(u, e) || swing_hit(e, w));
    }
    if (!bad && netWins && now < tac.live - 0.5f && VAL) { Vector3 p = b; if (bar_stop(&p, TEAM(BI(i)) != tac.atk) && Vector3Distance(p, b) > 0.4f) bad = 1; }
    if (bad) return 0;
    P[i].room -= d, P[i].at = b;
    return 1;
}
#include "tacnet.h"
// ---------- the match ----------
static void pack_drop(Vector3 p, float now) {
    int k = 0;
    for (int i = 1; i < NA(packs); i++) if (packs[i].t < packs[k].t) k = i;
    p.y = MD->v ? floor_h(p.x, p.z) : 0, packs[k].p = p, packs[k].t = now;
}
static void packs_tick(float now) { // the first one there gets it: full health, armor and magazines. On a server the host decides, the others only see it go and load their guns
    for (int k = 0; k < NA(packs); k++) {
        if (!packs[k].t) continue;
        if (now - packs[k].t > 10 || now < packs[k].t) packs[k].t = 0;
        for (int i = 0; i < NBOT && now - packs[k].t > 0.5f; i++) if (bots[i].hp > 0 && Vector3Distance(bots[i].p, packs[k].p) < 1.2f) { packs[k].t = 0; if (HOST) P[PID(i)].s.hp = 100, P[PID(i)].kit.armor = ARMOR0; else if (!netOn) bots[i].hp = 100; break; }
        if (!packs[k].t || deadUntil || Vector3Distance(pos, packs[k].p) > 1.2f) continue;
        packs[k].t = 0, play(fxS[FX_EQUIP]);
        if (!GUEST) php = 100, parmor = ARMOR0;
        for (int i = 0; i < 5; i++) ammo[i] = mag(i);
    }
}
static void arena_spawn(void) { static unsigned char n; dm_respawn(), pitch = 0, protT = (float)GetTime() + CD + 1.5f, mine.life = n = n % 255 + 1; } // out of everybody's sight, safe for a moment
static void arena_side(int t) { // to the start of team t. The arena changes sides every round
    t ^= net.kind == K_ARENA && !(net.round & 1);
    Vector3 p = t ? MD->spawn2 : SITE_SPAWN, q = p;
    for (int k = 0; k < 20; k++) { q.x = p.x + (frand() - 0.5f) * 8, q.z = p.z + (frand() - 0.5f) * 3; if (!in_block(q.x, q.z, 0.5f)) { p = q; break; } }
    pos = (Vector3){p.x, MD->v ? floor_h(p.x, p.z) : 0, p.z}, vel = (Vector3){0}, yaw = t ? 180 : 0, pitch = 0;
}
static void arena_round(float now) { // everybody back on their feet, for the next round
    mine.life = net.round, tac.spec = -1, deadUntil = 0, php = 100, parmor = ARMOR0, scope = recN = 0, reloadT = boltT = 0, duck = 0, dmgT = -9;
    memset(nades, 0, sizeof nades), memset(areas, 0, sizeof areas);
    for (int i = 0; i < 5; i++) ammo[i] = mag(i);
    wep = PRIM, lastWep = SLOT2, drawT = t0 = now, inspT = swingT = -9, gun_reset(), doors_reset(), arena_side(P[net.id].i.team), protT = now + CD;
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
    arena_spawn(), tac.spec = -1, net.seen = 0;
    if (net.kind == K_ARENA) mine.life = 0; // from the next round on
    if (net.kind || net.max == 2) arena_side(net.kind ? P[net.id].i.team : net.id > 0); // the first time everybody starts on their side
}
static void arena_hit(int b, int dmg, int head, Vector3 at, float now) { // you hit bots[b]. As the host: done. As a guest: shown at once, and off to the host
    if (bots[b].hp <= 0 || net.phase != PH_PLAY || net_mates(ME, b)) return;
    if (netWins && GUEST) tac_mark(ME, b, (int)fminf(dmg, bots[b].hp + pl[b].armor), head), pl[b].hurt |= 1 << ME;
    if (GUEST && killGun <= 0) {
        Vector3 h = bot_head(&bots[b], now), m = body_mid(b, now);
        myHits[nMyHit++ % NHIT] = (Hit){{QP(aimed.eye.x), QP(aimed.eye.y), QP(aimed.eye.z)}, (short)(remainderf(aimed.yaw, 360) * 90), (short)(aimed.pitch * 90), {QP(h.x), QP(h.y), QP(h.z)}, (signed char)Clamp(m.x * QS, -127, 127), (signed char)Clamp(m.z * QS, -127, 127), PID(b), GID(wep), aimed.how, shotCnt};
    }
    if (HOST) host_hurt(PID(b), net.id, dmg, head, killGun > 0 ? killGun : GID(wep), now);
    lastPts = dmg, hitT = now, bots[b].hitT = now;
    play_hit();
    if (S.quality >= 2) burst(at, head == 1 ? WHITE : (Color){255, 90, 90, 255}, head ? 14 : 6, 4);
    if (head == 1) head_fx(at);
}
static void net_died(int v, float now) { // everybody hears of every death from the one who died
    PState *s = &P[v].s;
    int by = s->by < NPL && P[s->by].i.used ? s->by : v;
    if (!gun_ok(s->byGun) && s->byGun != 5 && s->byGun != 6 && s->byGun != 7) s->byGun = 0; // picks a picture: never out of the table
    memmove(feed + 1, feed, 3 * sizeof(Feed)), feed[0] = (Feed){now, 0, s->byHead, s->byGun, FID(by), FID(v)}, nfeed += nfeed < 4;
    if (VDM && by != v) pack_drop(v == net.id ? pos : bots[BI(v)].p, now);
    if (by == net.id && v != by) kill_fx(s->byHead, now), heads += s->byHead == 1, streak++, bestStreak = streak > bestStreak ? streak : bestStreak;
    if (!netHost || net.phase != PH_PLAY) return;
    P[v].i.deaths++;
    if (by != v) P[by].i.kills++, net.tk[P[by].i.team] += net.kind != K_ARENA;
}
static void you_died(int by, int head, int gun, float now) { // by: player number
    php = 0, deaths++, streak = 0, scope = 0, deadUntil = now + (net.kind == K_ARENA ? 1e6f : (net.kind == K_TAC ? 2.2f : 2.5f) + KILLCAM), tac.specT = now + 1.6f + KILLCAM, deathT = now, killerP = by == net.id ? up_eye(pos) : bot_head(&bots[BI(by)], now);
    mine.by = by, mine.byHead = head, mine.byGun = gun, P[net.id].s = mine;
    if (netWins) tac_dead(ME, FID(by), gun, head == 1, now); else net_died(net.id, now);
}
static void you_hurt(float now) { deathT = now - 0.3f, tag = 1, dmgT = now, play(fxS[FX_MEAT]); }
static void host_hurt(int j, int by, int dmg, int head, int gun, float now) { // the host: player number j is hit by number `by`
    if (dmg < 1 || net.phase != PH_PLAY || !P[j].i.used) return;
    if (netWins) { tac_hurt(FID(j), dmg, head == 1, FID(by), gun, up_eye(tac_feet(FID(j))), now); return; }
    PState *h = by ? &P[by].s : &mine, *s = &P[j].s;
    if (j ? s->hp < 1 || now < P[j].protT : php < 1 || deadUntil || !net.in || now < protT) return;
    if (j != by) h->dealt[j] += dmg;
    h->hitHead = head, h->hitGun = gun, dmg = soak(j ? &P[j].kit.armor : &parmor, dmg);
    if (j) {
        if (s->hp > dmg) { s->hp -= dmg; return; }
        s->hp = 0, s->deaths++, s->by = by, s->byHead = head, s->byGun = gun, P[j].deadT = now; // net_player tells everybody
        return;
    }
    if (by) dmgFrom = bots[BI(by)].p; else dmgFrom = pos;
    you_hurt(now);
    if ((php -= dmg) < 1) mine.deaths++, you_died(by, head, gun, now);
}
static void told_use(float now) { // a guest: the host's word on your health, your things and where you are
    if (!mine.life || told.life != mine.life) return; // it has not heard of this life yet
    if (told.fix != mine.fix) mine.fix = told.fix, pos = (Vector3){told.x / QS, told.y / QS, told.z / QS}, vel = (Vector3){0}, stepLag = ropeOn = 0;
    if (deadUntil) return;
    if (told.hp < php) you_hurt(now);
    php = told.hp, parmor = told.armor;
    if (!told.hp) { mine.deaths = told.deaths, you_died(told.by < NPL && P[told.by].i.used ? told.by : net.id, told.byHead, told.byGun, now); return; }
    if (!netWins || told.ack != nEv || told.nade != (unsigned char)throwCnt) return; // bought or thrown something it has not seen yet
    int had = ownGun, g = told.own;
    Kit k = {told.cash, (g & 7) == 1 ? -1 : g, told.pist, told.armor ? ownArmor ? ownArmor : told.armor : 0, {told.grens & 3, told.grens >> 2 & 3, told.grens >> 4 & 3, told.grens >> 6}, told.armor, bought};
    kit_use(&k);
    if (had >= 0 && ownGun < 0 && wep == (had & 7)) wep = lastWep = 1;
}
static void look_put(int i, float t);
static void look_add(int i, float now) { // keeps where player i was
    PState *s = &P[i].s;
    Look *l = &P[i].h[(P[i].hn + NLOOK - 1) % NLOOK];
    float dt = P[i].hn ? (unsigned short)(s->ms - P[i].was.ms) / 1000.0f : 0, t = P[i].hn ? l->t + dt : 0, off = now - t;
    if (P[i].hn && (!dt || dt > 30)) return; // the same packet again, or one that came late
    if (!P[i].hn || fabsf(off - P[i].off) > 0.4f) P[i].hn = 0, P[i].off = off; // new here, or was away
    else P[i].off = off < P[i].off ? off : Lerp(P[i].off, off, 0.003f); // the fastest packet sets the clock
    look_put(i, t);
}
static void look_put(int i, float t) {
    const PState *s = &P[i].s;
    P[i].h[P[i].hn++ % NLOOK] = (Look){t, {s->x / QS, s->y / QS, s->z / QS}, s->yaw / 90.0f, Clamp(s->pitch / 90.0f, -89, 89), s->duck / 255.0f};
}
static Vector3 look_v(int i, int k) { // their speed at moment k, from the ones around it
    int n = P[i].hn, a = k > 0 && k > n - NLOOK + 1 ? k - 1 : k, b = k < n - 1 ? k + 1 : k;
    Look p = P[i].h[a % NLOOK], q = P[i].h[b % NLOOK];
    return a == b || Vector3Distance(p.p, q.p) > 3 ? (Vector3){0} : Vector3Scale(Vector3Subtract(q.p, p.p), 1 / (q.t - p.t));
}
static Look look_at(int i, float now, Vector3 *v) { // where to show player i: on a curve through their packets, up to 60 ms further on if the next one is late
    float t = now - P[i].off - LAG;
    *v = (Vector3){0};
    for (int n = P[i].hn, k = n - 1; k > 0 && k > n - NLOOK + 1; k--) {
        Look a = P[i].h[(k - 1) % NLOOK], b = P[i].h[k % NLOOK];
        if (t < a.t) continue;
        float d = b.t - a.t, u = fminf((t - a.t) / d, 1), u2 = u * u, u3 = u2 * u;
        if (Vector3Distance(a.p, b.p) > 3) return b; // came back somewhere else
        Vector3 va = look_v(i, k - 1), vb = look_v(i, k), s = Vector3Subtract(b.p, a.p);
        Vector3 p = Vector3Add(Vector3Add(a.p, Vector3Scale(s, 3 * u2 - 2 * u3)), Vector3Scale(Vector3Add(Vector3Scale(va, u3 - 2 * u2 + u), Vector3Scale(vb, u3 - u2)), d));
        if (t < b.t + 0.15f) *v = Vector3Add(Vector3Scale(s, 6 * (u - u2) / d), Vector3Add(Vector3Scale(va, 3 * u2 - 4 * u + 1), Vector3Scale(vb, 3 * u2 - 2 * u)));
        if (t > b.t) p = Vector3Add(p, Vector3Scale(vb, fminf(t - b.t, 0.06f)));
        return (Look){t, p, a.yaw + wrap180(b.yaw - a.yaw) * u, Lerp(a.pitch, b.pitch, u), Lerp(a.duck, b.duck, u)};
    }
    return P[i].h[P[i].hn > NLOOK - 1 ? (P[i].hn + 2) % NLOOK : 0];
}
static void net_player(int i, float now, float dt) { // what changed about player i since the last look
    int k = BI(i);
    Bot *b = &bots[k];
    Opp *o = &opp[k];
    PState *s = &P[i].s, *w = &P[i].was;
    if (netWins && netHost && (!pl[k].hum || s->life != net.round)) { P[i].shown = 0; return; } // a bot, or not yet in this round
    if (!P[i].i.used || !(s->hp | s->x | s->z)) { if (P[i].shown) b->hp = 0, b->deadT = 0; P[i].shown = P[i].hn = 0; return; }
    look_add(i, now);
    Vector3 v0;
    Look l = look_at(i, now, &v0);
    if (!P[i].shown) P[i].shown = 1, *w = *s, P[i].hurt = s->dealt[net.id], b->hp = 0, b->deadT = 0;
    o->yaw = l.yaw, o->pitch = l.pitch, o->duck = l.duck, o->ads = !!s->ads, o->wep = gun_ok(s->gun) || ((s->gun & 7) == 5 && s->gun < 45) ? s->gun : 0, o->skin = s->skin % NSKIN, o->pos = l.p;
    if (s->hp) { // the dead lie where they fell
        float dy = l.p.y - b->p.y - o->lag, fl = MD->v ? floor_h(l.p.x, l.p.z) : 0;
        o->lag = l.p.y - fl < 0.3f && fabsf(dy) > 9 * dt && fabsf(dy) < 1 ? o->lag + dy : o->lag, o->lag *= expf(-dt * 14); // a stair comes at once: shown as a climb
        b->p = l.p, b->p.y -= o->lag;
    }
    if (s->act && !w->act) play_at((s->gun == 9 || s->gun == 41 || s->gun == 19) && VAL ? fxS[FX_RVOPEN] : sRl[(s->gun & 7) != 1][0], b->p);
    o->rel = s->act ? (s->act - 1) / 254.0f + 1e-3f : 0;
    unsigned short d = s->dealt[net.id] - P[i].hurt;
    P[i].hurt = s->dealt[net.id];
    if (d && d <= 1000 && GUEST && !net_mates(ME, k)) { dmgFrom = b->p; if (netWins) tac_mark(k, ME, d, s->hitHead == 1); } // the damage itself: told_use
    if (netWins) {
        pl[k].gun = gun_ok(s->own) ? s->own : 1, pl[k].armor = s->armor, pl[k].money = s->cash, pl[k].use = s->use;
        if (!pl[k].given || !s->ask) pl[k].ask = s->ask && gun_ok(s->ask - 1) ? s->ask : 0;
    }
    if (s->deaths != w->deaths) net_died(i, now);
    if (s->nade != w->nade) { // flies here too: for its flash, smoke and fire, and on the host for its damage
        Vector3 v = {s->vx / QS, s->vy / QS, s->vz / QS};
        if (Vector3Length(v) > 40) v = Vector3Scale(Vector3Normalize(v), 40);
        if (netHost && (now - o->throwT < 0.4f || Vector3Distance((Vector3){s->nx / QS, s->ny / QS, s->nz / QS}, l.p) > 5)) goto thrown; // not from the other end of the map
        if (netWins && netHost) { // out of their pocket
            int *left = &P[i].kit.nade[NSLOT(s->nadeType % 5)];
            if (*left < 1 || now < tac.live) goto thrown;
            --*left;
        }
        nades[nadeIdx++ % NNADE] = (Nade){{s->nx / QS, s->ny / QS, s->nz / QS}, v, now, s->nadeType % 5, 1, 1, 0, k};
        play_at(sWhoosh, nades[(nadeIdx - 1) % NNADE].p), o->throwT = now;
    }
thrown:
    if (s->shot != w->shot && s->hp) { // sound, and a tracer along their view
        Vector3 h = bot_head(b, now), f = forward_dir(o->yaw, o->pitch);
        b->shotT = now;
        if (netWins && netHost && o->wep != 2) tac_noise(k, 22 * WS, now);
        if (o->wep == 2) { play_at(sWhoosh2, h); goto done; } // a knife
        foe_shot(k, o->wep, h, Vector3Add(h, Vector3Scale(f, fminf(map_hit((Ray){h, f}), 60))), now);
    }
done:
    if (!s->hp && b->hp > 0) b->deadT = now;
    if (s->hp) b->deadT = 0;
    b->hp = s->hp, *w = *s;
    if (b->hp <= 0) return;
    o->vel = Vector3Lerp(o->vel, v0, 1 - expf(-dt * 40)), o->spd = hypotf(o->vel.x, o->vel.z);
    int ground = b->p.y - (MD->v ? floor_h(b->p.x, b->p.z) : 0) < 0.3f;
    if (step_due(&o->stepT, BID_BOT(k), dt * o->spd / 2.2f / WS, now) && ground && o->spd > 2.5f * WS) { step_at(b->p); if (netWins && netHost) tac_noise(k, 9 * WS, now); } // you hear them run
}
static void match_go(void) { // into the running match
    if (S.style != net.style) set_style(net.style);
    S.siteMap = net.map, S.mode = net.kind == K_TAC ? TAC : ARENA, warm = -1, net.in = 1, mine.life = 0, typeId = dragId = bindWait = -1;
    if (net.kind == K_TAC) tac_begin();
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
        if (s->life == net.round) came[t]++, up[t] += s->hp > 0, hp[t] += s->hp;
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
    for (int i = 0; i < NPL; i++) P[i].i.kills = P[i].i.deaths = 0, P[i].s.hp = 0, P[i].deadT = -9;
    net.tk[0] = net.tk[1] = net.round = 0, net.style = S.style, net.left = MATCH_T, net.win = 255, net.match++, net.phase = PH_PLAY;
    if (net.kind == K_ARENA) next_round((float)GetTime());
}
static int lead(int t) { int b = -1; for (int i = 0; i < NPL; i++) if (P[i].i.used && i != t && (b < 0 || P[i].i.kills > P[b].i.kills)) b = i; return b; } // most kills, t left out
static float gun_gap(int g, int how) { // the least time from one hit of a gun to the next
    if (how > 1) return how == 3 ? 0.9f : 0.4f;
    if (VAL) { const ValGun *v = &VG[vg_of(g)]; return v == &VG[17] ? 0.06f : 1 / fmaxf(v->rate, v->ads * (v->burst ? v->burst : 1)); }
    return (g & 7) == 3 ? 1.455f : (g & 7) == 4 ? 1 : (g & 7) == 1 ? 0.15f : 0.09f;
}
static int judge(int k, const Hit *q, float now) { // the host: did player k hit them? The damage, 0 no
    int j = q->who, g = q->gun, kn = q->how > 1, pump, r = -1, saw = 0, heads_ = 0;
    if (j >= NPL || j == k || !P[j].i.used || q->how > 3 || net.phase != PH_PLAY || net_mates(FID(k), FID(j)) || (net.kind == K_TAC && now < tac.live) || (net.kind == K_ARENA && net.rst != R_LIVE)) return 0;
    if (!gun_ok(g) || kn != (g == 2) || (g != P[k].gun && g != P[k].gunWas) || now - P[k].upT > 0.4f) return 0; // what they hold or have just put away; two can shoot each other
    const ValGun *v = VAL ? &VG[vg_of(g)] : 0;
    pump = !kn && ((g & 7) == 4 || (v && v->pel));
    if (q->how == 1 && (!v || g != 4)) return 0;
    if (q->shot == P[k].shot && P[k].hitT) { if (!pump || P[k].met >> j & 1) return 0; } // the same shot again
    else {
        float due = g == P[k].s.hitGun ? P[k].dueT : fminf(P[k].dueT, P[k].hitT + 0.6f);
        if (now + 0.35f < due) return 0; // faster than the gun; packets can come in a bunch
        P[k].dueT = fmaxf(due, now) + 0.95f * gun_gap(g, q->how), P[k].hitT = now, P[k].shot = q->shot, P[k].met = 0;
    }
    P[k].met |= 1 << j;
    Vector3 eye = {q->eye[0] / QS, q->eye[1] / QS, q->eye[2] / QS}, h = {q->head[0] / QS, q->head[1] / QS, q->head[2] / QS}, at = {P[k].s.x / QS, P[k].s.y / QS, P[k].s.z / QS}, m = Vector3Add(h, (Vector3){Clamp(q->mx / QS, -0.4f, 0.4f), 0, Clamp(q->mz / QS, -0.4f, 0.4f)});
    if (hypotf(eye.x - at.x, eye.z - at.z) > 1.5f || eye.y < at.y || eye.y > at.y + EYE + 1) return 0; // not their eye
    for (int i = P[j].hn - 1; i >= 0 && i > P[j].hn - NLOOK && !saw; i--) { // were they there?
        const Look *l = &P[j].h[i % NLOOK];
        if (now - P[j].off - l->t > HIT_OLD) break;
        saw = hypotf(h.x - l->p.x, h.z - l->p.z) < 0.5f && fabsf(h.y - l->p.y - EYE_AT(l->duck)) < 0.6f;
    }
    if (!saw) return 0;
    if (kn) { Vector3 c = Vector3Subtract(h, (Vector3){0, 0.6f, 0}); return Vector3Distance(eye, c) < 2.3f && clear_line(eye, c) ? q->how == 3 ? 200 : 55 : 0; }
    float yw = q->yaw / 90.0f, pt = q->pitch / 90.0f, sum = 0, legs = h.y - EYE + EYE * 0.42f;
    Vector3 from = eye;
#define PART(ray, d) (r ? 0 : from.y + (ray).direction.y * (d) < legs ? 2 : 1)
    if (!pump) {
        Ray ray = {eye, forward_dir(yw, pt)};
        RayCollision w = map_pass(ray, v ? v->pen : -1);
        float d = w.hit ? w.distance : 1e9f;
        r = body_ray(ray, h, m, 0.03f, &d); // a finger more than on their screen: the numbers in the packet are rounded
        return r < 0 ? 0 : (P[k].s.hitHead = r, (int)(gun_dmg(g, PART(ray, d), d) * pass_left(d)));
    }
    int burst = 0;
    if (q->how) { // the slug, still in one piece
        Ray ray = {eye, forward_dir(yw, pt)};
        float d = fminf(map_ray(ray).distance, SLUG_R);
        burst = d >= SLUG_R && body_ray(ray, h, m, 0.03f, &d) < 0;
        if (burst) from = Vector3Add(eye, Vector3Scale(ray.direction, SLUG_R));
    }
    for (int i = 0; i < (q->how ? 5 : v ? v->pel : 10); i++) {
        Vector2 o = q->how ? Vector2Scale(slug_bit(i), burst) : pellet(v, i);
        Ray ray = {from, forward_dir(yw + o.x, pt + o.y)};
        RayCollision w = map_pass(ray, v ? v->pen : -1);
        float d = w.hit ? w.distance : 1e9f;
        if ((r = body_ray(ray, h, m, 0.03f, &d)) >= 0) sum += pellet_dmg(v, PART(ray, d), d) * pass_left(d), heads_ += r;
    }
#undef PART
    return P[k].s.hitHead = heads_ >= 5, (int)sum;
}
static void host_packet(const CPkt *p, unsigned ip, int port, float now) {
    int k = 1, free = -1, t5 = net.kind == K_TAC;
    for (; k < NPL && !(P[k].i.used == 1 && P[k].ip == ip && P[k].port == port); k++) if (!P[k].i.used && free < 0 && k < net.max) free = k;
    if (k == NPL) { // somebody new
        for (int i = 1; i < NPL && netWins; i++) if (P[i].i.used == 2 && (free < 0 || (P[free].i.team != P[0].i.team && P[i].i.team == P[0].i.team))) free = i; // for a bot, in the host's team first
        int no = net_count() >= net.max || free < 0 ? 1 : net.pass && p->pass != net.pass ? 2 : 0, t[2] = {0};
        for (int i = 0; i < net.nban && i < 8; i++) if (net.ban[i] == ip) no = 3;
        if (no) { Note n = {MAGIC, 'N', no}; net_send(&n, sizeof n, ip, port); return; }
        for (int i = 0; i < NPL; i++) if (P[i].i.used) t[P[i].i.team]++;
        int more = net.kind ? net.size[1] - t[1] - net.size[0] + t[0] : 0; // the team with more empty places, else the smaller one
        int side = netWins ? P[free].i.team : t5 ? P[0].i.team ^ !team_room(P[0].i.team) : more ? more > 0 : t[1] < t[0]; // 5v5: friends play together
        k = free, memset(&P[k], 0, sizeof P[k]), P[k].ip = ip, P[k].port = port, P[k].i.team = side, P[k].i.used = 1, P[k].nHit = p->nHit, P[k].ack = p->nEv, P[k].deadT = -9;
        play(fxS[FX_JOIN]);
    }
    PInfo *i = &P[k].i;
    memcpy(i->name, p->name, sizeof i->name), clean(i->name, sizeof i->name), i->level = p->level, i->ping = p->ping, i->card = p->card, i->rank = p->rank % 19;
    if (p->team < 2 && p->team != i->team && net.phase == PH_LOBBY && team_room(p->team)) i->team = p->team;
    PState *s = &P[k].s;
    const PState *q = &p->s;
    if (!netWins && q->life && q->life != s->life && net.phase == PH_PLAY && (net.kind == K_ARENA ? q->life == net.round && (net.rst == R_WAIT || (net.rst == R_LIVE && now - net.rT < 1)) : s->hp < 1 && now - P[k].deadT > 0.9f)) // back in the game. shortcut: at a place of their own choice, check it against the map's spots before you play with strangers for more than fun
        s->life = q->life, s->hp = 100, P[k].kit.armor = ARMOR0, P[k].protT = now + CD + (net.kind == K_ARENA ? 0 : 1.5f), P[k].fix = q->fix, walk_from(k, (Vector3){q->x / QS, q->y / QS, q->z / QS}, now);
    if (!q->life && !netWins) s->hp = s->life = 0;
    if (s->life && q->life == s->life && (!netWins || (pl[BI(k)].hum && q->life == net.round))) {
        PState was = *s;
        *s = *q, memcpy(s->dealt, was.dealt, sizeof s->dealt); // what they say about themselves, but for what we keep for them
        s->hitHead = was.hitHead, s->hitGun = was.hitGun, s->hp = was.hp, s->armor = was.armor, s->deaths = was.deaths, s->by = was.by, s->byHead = was.byHead, s->byGun = was.byGun, s->own = was.own, s->pist = was.pist, s->grens = was.grens, s->cash = was.cash;
        if ((signed char)(p->nEv - P[k].ack) > NEV) P[k].ack = p->nEv - NEV;
        while ((signed char)(p->nEv - P[k].ack) > 0) host_event(k, p->ev[P[k].ack++ % NEV], now);
        if (netWins && s->gun != 2 && (s->gun & 7) != 5 && s->gun != P[k].kit.gun && s->gun != 1 + 8 * P[k].kit.pist) s->gun = 2; // not theirs
        if (s->hp) {
            P[k].upT = now;
            if (!walk_ok(k, q, now)) {
                if (q->fix == P[k].fix) P[k].fix++;
                s->x = QP(P[k].at.x), s->y = QP(P[k].at.y), s->z = QP(P[k].at.z);
            }
        }
        if (s->gun != P[k].gun) P[k].gunWas = P[k].gun, P[k].gun = s->gun;
        if ((signed char)(p->nHit - P[k].nHit) > NHIT) P[k].nHit = p->nHit - NHIT;
        while ((signed char)(p->nHit - P[k].nHit) > 0) { // a packet that came late has none
            const Hit *h = &p->hit[P[k].nHit++ % NHIT];
            int d = judge(k, h, now);
            if (d) host_hurt(h->who, k, d, h->how > 1 ? 2 : s->hitHead, h->gun, now);
        }
    } else P[k].nHit = p->nHit, P[k].ack = p->nEv;
    P[k].t = now, P[k].echo = p->t;
}
static void client_snap(const Snap *p, int size, float now) {
    int n = (size - (int)offsetof(Snap, p)) / (int)sizeof p->p[0];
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
        if (i < n) *(i == net.id ? &told : &P[i].s) = p->p[i].s;
    }
    if (net.kind == K_TAC && size == (int)sizeof *p) tn.t = p->t, tn.me = p->p[p->id].s, tn.at = now;
    else if (net.kind == K_TAC) go = 0; // the picture of the round comes with the next one
    if (go) match_go();
    if (net.in && vdMap == S.siteMap) doors_told(p, now);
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
        else if (ty == 'L' && netOn && netHost) { for (int i = 1; i < NPL; i++) if (P[i].i.used == 1 && P[i].ip == ip && P[i].port == port) P[i].i.used = 0; }
        else if (ty == 'A' && host && n >= (int)offsetof(Snap, p) && isfinite(u.s.echo)) client_snap(&u.s, n, now);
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
        for (int i = 1; i < NPL; i++) if (P[i].i.used == 1 && now - P[i].t > SRV_LOST) P[i].i.used = 0;
        net.map = S.siteMap, net.style = S.style;
        if (net.phase == PH_PLAY && !net.in) match_go();
        if (net.phase == PH_PLAY && net.kind != K_TAC) {
            int b = lead(-1), c = lead(b);
            if (net.kind == K_ARENA) round_tick(now, dt); else net.left -= dt;
            int last = net.kind == K_ARENA && net.rst == R_OVER && now - net.rT < 4; // the last kill still plays
            if (!last && ((net.kind != K_ARENA && net.left <= 0) || (net.kind ? net.tk[0] >= net.limit || net.tk[1] >= net.limit : P[b].i.kills >= net.limit)))
                net.phase = PH_OVER, net.overT = now + 8, net.win = net.kind ? net.tk[0] == net.tk[1] ? 255 : net.tk[1] > net.tk[0] : c >= 0 && P[c].i.kills == P[b].i.kills ? 255 : b;
        } else if (net.phase == PH_OVER && now > net.overT) net.phase = PH_LOBBY, net_home();
    }
    if (net.in && net.kind == K_TAC) {
        tac_ids();
        if (!netHost) guest_tick(now);
        for (int i = 0; i < NPL; i++) if (i != net.id) net_player(i, now, dt);
        if (netHost) host_tick(now); else told_use(now);
        if (state != PLAY && state != COUNTDOWN) { Vector3 e = {pos.x, eye_y(), pos.z}; tac_tick(now, dt, &e), bots_tick(now, dt, e), nades_tick(now, e); } // the others do not wait while you pause
    } else if (net.in) {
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
        if (!netHost) told_use(now);
        if (VDM) packs_tick(now);
        if (deadUntil && net.kind != K_ARENA && (now >= deadUntil || (now - deathT > 1.2f && state == PLAY && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))) deadUntil = 0, clickHold = 1, arena_spawn(), php = 100;
    } else mine.hp = mine.life = 0;
    mine.x = QP(pos.x), mine.y = QP(pos.y), mine.z = QP(pos.z), mine.yaw = (short)(remainderf(yaw, 360) * 90), mine.pitch = (short)(pitch * 90), mine.duck = (unsigned char)(255 * Clamp(duck, 0, 1)), mine.ads = ADS || SCOPED, mine.hp = net.in && !deadUntil ? php : 0, mine.ms = (unsigned short)(int)fmod(now * 1000.0, 65536), mine.act = net.in && reloadT ? 1 + (int)(254 * Clamp(1 - (reloadT - now) / RELOAD(wep), 0, 1)) : 0, mine.gun = GID(wep), mine.skin = skin_of(wp_of(GID(wep), S.knife));
    mine.shot = shotCnt, mine.nade = throwCnt, mine.nadeType = throwT, mine.nx = QP(throwP.x), mine.ny = QP(throwP.y), mine.nz = QP(throwP.z), mine.vx = QP(throwV.x), mine.vy = QP(throwV.y), mine.vz = QP(throwV.z);
    mine.own = MY_GUN, mine.armor = (unsigned char)Clamp(parmor, 0, 255), mine.cash = (unsigned short)money, mine.use = netWins && pl[ME].use, mine.ask = netWins ? tac.ask : 0;
    P[net.id].s = mine;
    if (now < net.sendT) return;
    net.sendT = now + (net.in ? 1 / 60.0f : 0.1f);
    if (!netHost && !net.ip) return;
    if (!netHost) {
        CPkt c = {MAGIC, 'S', net.wish, S.card, my_rank(), my_level(), (unsigned short)Clamp(P[net.id].echo, 0, 999), net.pass, now, "", mine, .nHit = nMyHit, .nEv = nEv};
        memcpy(c.hit, myHits, sizeof c.hit), memcpy(c.ev, evs, sizeof c.ev);
        memcpy(c.name, myName, sizeof c.name), net_send(&c, sizeof c, net.ip, net.port);
        return;
    }
    for (int i = 0; i < NPL; i++) if (i == net.id || P[i].i.used == 2) { // you and the bots: remembered as they are sent
        if (P[i].off) P[i].off = 0, P[i].hn = 0;
        look_put(i, now);
    }
    for (int i = 1; i < NPL; i++) if (P[i].i.used == 1) kit_show(i);
    Snap *o = &u.s;
    memset(o, 0, sizeof *o), memcpy(o->magic, MAGIC, 4), o->type = 'A', o->phase = net.phase, o->map = S.siteMap, o->style = S.style, o->kind = net.kind, o->max = net.max, o->limit = net.limit, o->match = net.match, o->win = net.win, o->round = net.round, o->rst = net.rst, o->rwin = net.rwin, o->doors = doors_word(), o->slab[0] = (slab[0].hp + 1) / 2, o->slab[1] = (slab[1].hp + 1) / 2, o->size[0] = net.size[0], o->size[1] = net.size[1], o->left = (unsigned short)fmaxf(net.left, 0), o->tk[0] = net.tk[0], o->tk[1] = net.tk[1], memcpy(o->name, net.name, sizeof o->name);
    for (int i = n = 0; i < NPL; i++) if (P[i].i.used) o->p[i].i = P[i].i, o->p[i].s = P[i].s, n = i + 1;
    if (netWins) tac_pack(&o->t, now);
    for (int i = 1; i < NPL; i++) if (P[i].i.used == 1) o->id = i, o->echo = P[i].echo, net_send(o, netWins ? (int)sizeof *o : (int)offsetof(Snap, p) + n * (int)sizeof o->p[0], P[i].ip, P[i].port);
}
static void host_kick(int i) { // and not back in until the server closes
    for (int k = 0; k < 3; k++) net_note(i, 'N', 3);
    net.ban[net.nban++ % 8] = P[i].ip, P[i].i.used = 0;
}
static int judge_test(void) { // a guest shoots at another one, the host judges it
    int ok = 1;
    static CPkt c;
#define OKJ(x) (ok &= (x) ? 1 : (printf("hit test failed, line %d: %s\n", __LINE__, #x), 0))
    S.mode = ARENA, S.siteMap = 0;
    for (int st = 0; st < 2; st++) {
        S.style = st, netOn = netHost = 1, memset(&net, 0, sizeof net), memset(P, 0, sizeof P), memset(bots, 0, sizeof bots), memset(opp, 0, sizeof opp);
        net.kind = K_DM, net.phase = PH_PLAY, net.max = 4, P[0].i.used = P[1].i.used = P[2].i.used = 1, killGun = -1;
        Vector3 p = {SITE_SPAWN.x, floor_h(SITE_SPAWN.x, SITE_SPAWN.z), SITE_SPAWN.z}, e = up_eye(p);
        float far = 0, open = 0, shut = 0, sd = 99;
        for (float a = 0; a < 360; a += 5) { float d = map_hit((Ray){e, forward_dir(a, 0)}); if (d > far) far = d, open = a; if (d < sd) sd = d, shut = a; }
        OKJ(far > 9 && sd < 20);
        float now = 100, side = open + 90;
        Vector3 at = Vector3Add(p, Vector3Scale(forward_dir(open, 0), 7)), go = Vector3Scale(forward_dir(side, 0), 6);
        for (int i = 0; i < 60; i++, now += 1 / 60.0f) { // two walks to the side for a second; where they are at `now`: at
            Vector3 q = Vector3Add(at, Vector3Scale(go, now - 101));
            P[2].s = (PState){.x = QP(q.x), .y = QP(q.y), .z = QP(q.z), .hp = 100, .gun = 0}, look_put(2, now);
        }
        c = (CPkt){MAGIC, 'S', 255, .t = 1, .name = "Ann"}, c.s = (PState){.x = QP(p.x), .y = QP(p.y), .z = QP(p.z), .life = 1, .gun = 0}, P[1].ip = 11, P[1].port = 1;
        c.nHit = P[1].nHit = nMyHit, host_packet(&c, 11, 1, now);
#define SHOOT(g, ago, yw, h_, headshot) (killGun = -1, netHost = 0, net.id = 1, wep = (g) & 7, gk[wep] = (g) >> 3, bots[BI(2)].hp = 100, bots[BI(2)].p = Vector3Add(at, Vector3Scale(go, -(ago))), aimed.eye = e, aimed.how = (h_), aimed.yaw = (yw) - atan2f(6 * (ago), 7) * RAD2DEG, aimed.pitch = (headshot) ? 0 : -8, shotCnt++, \
        arena_hit(BI(2), 1, 0, at, now), netHost = 1, net.id = 0, P[2].s.hp = 100, c.s.gun = (g), c.nHit = nMyHit, memcpy(c.hit, myHits, sizeof c.hit), was = P[1].s.dealt[2], host_packet(&c, 11, 1, now), host_packet(&c, 11, 1, now), P[1].s.dealt[2] - was)
        int was, d;
        float sgn = 1; // which way is right: the yaw that leads to somebody at the side
        { Vector3 f = forward_dir(open - 10, 0); if (Vector3DotProduct(f, go) > 0) sgn = -1; }
        OKJ(sgn == 1);
        d = SHOOT(0, 0, open, 0, 1), OKJ(d == gun_dmg(0, 0, 6.7f) && P[1].s.hitHead == 1); // the head, now; and only once
        now += 0.2f, d = SHOOT(0, 0.2f, open, 0, 1), OKJ(d == gun_dmg(0, 0, 6.7f)); // where they were when it was shot
        now += 0.2f, d = SHOOT(0, 0.05f, open, 0, 0), OKJ(d == gun_dmg(0, 1, 6.7f) && !P[1].s.hitHead);
        now += 0.05f, d = SHOOT(0, 0.95f, open, 0, 1), OKJ(!d); // too long ago
        now += 0.05f, d = SHOOT(0, 0.5f, open + 20, 0, 1), OKJ(!d); // beside them
        look_put(2, now), now += 0.1f, e.x += 4, d = SHOOT(0, 0, open, 0, 1), e.x -= 4, OKJ(!d); // from somewhere else
        now += 0.1f, d = SHOOT(3, 0, open, 0, 1), OKJ(d > 100), now += 0.4f, look_put(2, now), d = SHOOT(3, 0, open, 0, 1), OKJ(!d); // a sniper does not fire that fast
        now += 3, look_put(2, now), d = SHOOT(4, 0, open, 0, 1), OKJ(d > 60 && d < 400); // pellets
        now += 3, look_put(2, now), d = SHOOT(2, 0, open, 3, 1), OKJ(!d); // a knife from seven metres
        Vector3 b = Vector3Add(p, Vector3Scale(forward_dir(shut, 0), sd + 0.6f));
        at = b, P[2].s.x = QP(b.x), P[2].s.y = QP(b.y), P[2].s.z = QP(b.z), now += 3, look_put(2, now), map_pass((Ray){e, forward_dir(shut, 0)}, st ? 0 : -1);
        int bang = pass_left(sd + 0.6f) < 1;
        d = SHOOT(st ? 1 : 0, 0, shut, 0, 1), OKJ(bang ? d < 160 : !d); // behind a wall
        // a grenade of theirs hurts on the host; a dead one does not shoot
        at = Vector3Add(p, Vector3Scale(forward_dir(open, 0), 7)), was = P[1].s.dealt[2], net.id = 0, P[2].s.hp = 100, nade_hurt(BI(2), 57, BI(1), 5, at, e, now), OKJ(P[1].s.dealt[2] - was == 57 && P[1].s.hitGun == 5 && P[2].s.hp == 43);
        was = mine.dealt[2], bots[BI(2)].hp = P[2].s.hp = 100, bot_hit(&bots[BI(2)], 40, 0, at, e, now), OKJ(mine.dealt[2] - was == 40); // the way of the pellets
        P[1].s.hp = 0, c.s.life = 1, P[2].s.x = QP(at.x), P[2].s.y = QP(at.y), P[2].s.z = QP(at.z), now += 1, look_put(2, now), d = SHOOT(0, 0, open, 0, 1), OKJ(!d);
        // back too early; back; then a guest who jumps through the map, flies and says how healthy they are
        P[1].deadT = now - 0.2f, c.s.life = 2, c.s.hp = 200, host_packet(&c, 11, 1, now), OKJ(!P[1].s.hp), now += 1, host_packet(&c, 11, 1, now), OKJ(P[1].s.hp == 100 && P[1].s.life == 2 && P[1].kit.armor == ARMOR0);
        host_hurt(1, 2, 90, 0, 0, now), OKJ(P[1].s.hp == 100); // safe for a moment
        Vector3 fw = forward_dir(open, 0);
#define STEP(dx, dy, dt_) (now += (dt_), c.s.x = QP(P[1].at.x + fw.x * (dx)), c.s.y = QP(P[1].at.y + (dy)), c.s.z = QP(P[1].at.z + fw.z * (dx)), host_packet(&c, 11, 1, now), Vector3Distance(P[1].at, (Vector3){c.s.x / QS, c.s.y / QS, c.s.z / QS}) < 0.02f)
        for (int i = 0; i < 30; i++) OKJ(STEP(0.08f, 0, 1 / 60.0f));
        OKJ(!P[1].fix && !STEP(9, 0, 0.1f) && P[1].fix == 1 && !STEP(0.05f, 0, 0.1f) && P[1].fix == 1), c.s.fix = 1, OKJ(STEP(0.05f, 0, 0.1f)); // put back, and it goes on once they know
        for (int i = 0; i < 100; i++) STEP(0, 0.05f, 1 / 60.0f), c.s.fix = P[1].fix;
        OKJ(P[1].at.y < P[1].base + 1.6f * WS + 0.06f && P[1].fix > 1);
        walk_from(1, P[1].at, now), P[1].at = Vector3Add(p, Vector3Scale(forward_dir(shut, 0), sd - 0.4f)), fw = forward_dir(shut, 0), OKJ(!STEP(1.2f, 0, 0.3f)); // through a wall
        now += 9, P[1].kit.armor = 0, host_hurt(1, 2, 300, 1, 0, now), OKJ(!P[1].s.hp && P[1].s.deaths == 1 && P[1].s.by == 2 && P[1].s.byHead == 1);
        // what a guest makes of it
        netHost = 0, net.id = 1, php = 100, deadUntil = 0, mine.life = 3, told = (PState){.life = 2, .hp = 0}, told_use(now), OKJ(php == 100), told.life = 3, told.hp = 40, told.armor = 7, told_use(now), OKJ(php == 40 && parmor == 7 && !deadUntil);
        told.hp = 0, told.by = 2, told_use(now), OKJ(deadUntil > now && !php && mine.by == 2), deadUntil = 0, php = 100;
    }
    memset(gk, 0, sizeof gk), memset(bots, 0, sizeof bots), S.style = S.siteMap = S.mode = wep = 0, netOn = netHost = 0, memset(&net, 0, sizeof net), memset(P, 0, sizeof P), memset(&mine, 0, sizeof mine);
    return ok;
}
static int arena_mate_hit(void) { // a shot at your own team: 1 if it counted
    int was = mine.dealt[2];
    bots[BI(2)].hp = 100, arena_hit(BI(2), 50, 0, (Vector3){0}, 0), bots[BI(2)].hp = 0;
    return mine.dealt[2] != was;
}
static int tacnet_test(void) { // --selftest: a host with one friend, then the same round as the friend sees it
    int ok = 1, st = S.style, md = S.mode, mp = S.siteMap;
#define OK5(x) (ok &= (x) ? 1 : (printf("5v5 online test failed, line %d: %s\n", __LINE__, #x), 0))
    float now = 50;
    S.style = 1, S.mode = TAC, S.siteMap = M_SPLIT, netOn = netHost = 1, memset(&net, 0, sizeof net), memset(P, 0, sizeof P), memset(&mine, 0, sizeof mine), memset(&mt, 0, sizeof mt), memset(opp, 0, sizeof opp);
    net.kind = K_TAC, net.limit = 13, net.size[0] = net.size[1] = 5, net.max = NPL, net.phase = PH_LOBBY, P[0].i.used = 1, P[0].i.team = 1;
    CPkt c = {MAGIC, 'S', 255, .t = 1, .name = "Ann"};
    host_packet(&c, 11, 1, now), OK5(P[1].i.used == 1 && P[1].i.team == 1); // friends play together
    net.phase = PH_PLAY, net.in = 1, tac_begin(), money = 800, php = 100, deadUntil = 0, tac_next(now);
    int n[2] = {0}, k = BI(1), foe = 0;
    for (int i = 0; i < NPL; i++) n[P[i].i.team]++, OK5(P[i].i.used && FID(i) == (i ? BI(i) : ME) && (!i || PID(BI(i)) == i) && TEAM(FID(i)) == (P[i].i.team != 1));
    OK5(n[0] == 5 && n[1] == 5 && net_count() == 2 && pl[k].hum && k < 4 && net.round == 1);
    host_tick(now);
    // the shop: the host keeps the purse
    Kit *o = &P[1].kit;
    c.s = P[1].s, c.s.life = 1, OK5(o->money == 800 && o->gun == -1 && P[1].s.life == 1 && P[1].s.hp == 100);
#define EV(w_, a_, b_) (c.ev[c.nEv++ % NEV] = (Ev){w_, a_, b_}, host_packet(&c, 11, 1, now), host_packet(&c, 11, 1, now), kit_show(1))
    roundT = now, tac.live = now + 30, EV(EV_BUY, 14, 0), OK5(o->money == 800 && o->gun == -1 && P[1].ack == c.nEv); // too dear
    c.s.gun = 9, host_packet(&c, 11, 1, now), OK5(P[1].s.gun == 2 && P[1].s.cash == 800), c.s.gun = 0;
    o->money = 5000, EV(EV_BUY, 13, 0), OK5(o->gun == 0 && o->money == 2100 && P[1].s.own == 0), EV(EV_BUY, 23, 0), OK5(o->nade[1] == 1 && P[1].s.grens == 4), EV(EV_SELL, 13, 0), OK5(o->gun == -1 && o->money > 4700);
    EV(EV_BUY, 13, 0), EV(EV_LAY, 0, 0), OK5(o->gun == -1 && drops[(dropN + 11) % 12].t && !drops[(dropN + 11) % 12].gun), EV(EV_LAY, 0, 0), EV(EV_TAKE, (dropN + 11) % 12, 0), OK5(!o->gun);
    drops[3] = (typeof(drops[0])){{pos.x + 40, 0, 0}, 3, now}, EV(EV_TAKE, 3, 3), OK5(!o->gun && drops[3].t), drops[3].t = 0; // out of reach
    o->money = 3000, EV(EV_TREAT, 0, 0), OK5(o->money == 100 && drops[(dropN + 11) % 12].t), roundT = now - 99, EV(EV_BUY, 14, 0), OK5(!o->gun); // too late to buy
    tac.live = now - 1, c.s.nade++, c.s.nadeType = 1, c.s.nx = c.s.x, c.s.ny = c.s.y, c.s.nz = c.s.z, net_player(1, now, 0.01f), P[1].was.nade = c.s.nade - 1, host_packet(&c, 11, 1, now), net_player(1, now + 1, 0.01f), OK5(!o->nade[1]);
    int thr = nadeIdx;
    c.s.nade++, host_packet(&c, 11, 1, now), net_player(1, now + 2, 0.01f), OK5(nadeIdx == thr); // none left
    foe = PID(4), pl[4].armor = 0, host_hurt(foe, 1, 60, 0, 0, now), OK5(bots[4].hp == 40); // they hit a bot
    int purse = o->money;
    host_hurt(foe, 1, 60, 0, 0, now), OK5(bots[4].hp <= 0 && pl[k].k == 1 && pl[4].d == 1 && o->money == purse + 200);
    o->armor = 25, kit_show(1), tac_hurt(k, 30, 0, 5, 0, bots[k].p, now), kit_show(1), OK5(P[PID(5)].s.dealt[1] == 30 && P[1].s.hp == 90 && P[1].s.armor == 5); // a bot hits them
    PState f = P[1].s;
    tac.carry = k, bombT = 0;
    TacS t;
    tac_pack(&t, now), OK5(t.carry == 1 && t.atk == (tac.atk ^ 1) && t.hum == 3 && t.bomb == 65535);
    tac_hurt(k, 200, 1, 5, 0, bots[k].p, now), net_player(1, now + 3, 0.01f), OK5(P[1].s.deaths == 1 && P[1].s.by == PID(5) && o->gun == -1 && !pl[k].up && pl[5].k == 1 && tac.carry < 0 && bots[k].hp <= 0);
    // the same round over there
    int me = P[1].i.team, st0 = tac.atk;
    netHost = 0, net.id = 1, tn.t = t, tn.me = f, tn.at = now, tac_begin(), money = 800, memset(&mt, 0, sizeof mt), tac_next(now);
    OK5(me == 1 && TEAM(FID(0)) == 0 && FID(0) < 4 && FID(1) == ME && tn.in && !deadUntil && Vector3Distance(pos, (Vector3){f.x / QS, f.y / QS, f.z / QS}) < 0.01f);
    guest_tick(now), OK5(tac.atk == st0 && tac.carry == ME && !bombT);
    told = f, told.ack = nEv, told.nade = (unsigned char)throwCnt, told_use(now), OK5(money == f.cash && ownGun == 0 && php == 90 && parmor == 5), told.cash += 300, ev_add(EV_BUY, 13, 0), told_use(now), OK5(money == f.cash), told.ack = nEv, told_use(now), OK5(money == f.cash + 300);
    t.bomb = 200, t.at[0] = QP(5), tn.t = t, guest_tick(now), OK5(fabsf(now - bombT - 2) < 0.1f && fabsf(bombP.x - 5) < 0.02f);
    t.over = 1, t.why = 1, t.won = 0, net.tk[0] = 1, tn.t = t, guest_tick(now), OK5(mt.over && !mt.won && !strcmp(mt.why, WHY[1]) && mt.them == 1 && !mt.you);
    // the host again: the friend leaves, a bot goes on in that seat; somebody else gets it back
    netHost = 1, net.id = 0, P[1].i.used = 0, tac_ids(), pl[k].hum = 1, mt.over = 0, host_tick(now), OK5(P[1].i.used == 2 && P[1].i.team == 1 && !pl[k].hum && net_count() == 1);
    c.name[0] = 'B', host_packet(&c, 12, 1, now);
    int in = 0;
    for (int i = 1; i < NPL; i++) in += P[i].i.used == 1 && P[i].i.team == 1 && !pl[BI(i)].hum;
    OK5(in == 1 && net_count() == 2); // in our team, but from the next round on
    netOn = netHost = nfeed = netWins = 0, S.style = st, S.mode = md, S.siteMap = mp, memset(&net, 0, sizeof net), memset(P, 0, sizeof P), memset(&mine, 0, sizeof mine), memset(&mt, 0, sizeof mt), memset(pl, 0, sizeof pl), memset(bots, 0, sizeof bots), memset(&tn, 0, sizeof tn), bombT = deadUntil = 0, php = 100;
    return ok;
}
static int world_test(void) { // --selftest: the doors of Ascent, the stone of Lotus, the line of Icebox, and a guest at them
    int ok = 1, seen = 0;
#define OKW(x) (ok &= (x) ? 1 : (printf("doors test failed, line %d: %s\n", __LINE__, #x), 0))
    S.mode = DM, S.style = 1, deadUntil = 1;
    for (S.siteMap = 0; S.siteMap < NMAPS; S.siteMap++) {
        doors_reset(), pos = SITE_SPAWN;
        for (int i = 0; i < nslab; i++) {
            Vector3 m = Vector3Lerp(slab[i].c[0], slab[i].c[1], 0.5f), n = slab[i].b[0]->s.x > slab[i].b[0]->s.z ? (Vector3){0, 0, 2} : (Vector3){2, 0, 0}, a = Vector3Add(m, n), b = Vector3Subtract(m, n);
            int sw = slab[i].sw.x < 1e5f;
            nav_to(0, a.x, a.z), OKW(clear_line(a, b) == sw), OKW(sw == (navD[0][nav_cell(b.x, b.z)] < 12)), seen++;
            if (sw) slab_turn(i, 5), doors_set(9), OKW(!clear_line(a, b) && !in_block(slab[i].sw.x, slab[i].sw.y, 0.3f)), OKW(fabsf(floor_h(slab[i].sw.x, slab[i].sw.y) - floor_h(m.x, m.z)) < 1.5f);
            map_pass((Ray){a, Vector3Scale(n, -0.5f)}, 2), slab_shot(mapBlk, 100, 9), OKW(slab[i].hp == slab[i].full - 100);
            netOn = netHost = 1, P[1].s.hp = 100, host_world(1, (Ev){EV_HIT, i, 255}, 9), host_world(1, (Ev){EV_HIT, i, 255}, 9), netOn = netHost = 0;
            OKW(!slab[i].hp && clear_line(a, b)), nav_to(0, a.x, a.z), OKW(navD[0][nav_cell(b.x, b.z)] < 12), doors_reset(), OKW(slab[i].hp == slab[i].full && clear_line(a, b) == sw);
        }
        Vector3 a, b;
        if (!zip_ends(&a, &b)) continue;
        seen++, pos = (Vector3){a.x, a.y - 0.35f, a.z}, vel = (Vector3){0}, yaw = atan2f(b.x - a.x, -(b.z - a.z)) * RAD2DEG;
        for (int k = 0; k < 128 * 8 && (!k || zipOn); k++) zip_move(1 / 128.0f, 1, !k, 0), OKW(on_line(pos) && k < 128 * 5);
        for (int k = 0; k < 64; k++) move_player(1 / 128.0f);
        OKW(hypotf(pos.x - b.x, pos.z - b.z) < 3 && fabsf(pos.y - b.y + 0.35f) < 0.2f);
    }
    S.siteMap = S.mode = S.style = 0, deadUntil = 0, pos = vel = (Vector3){0}, memset(P, 0, sizeof P);
    return OKW(seen == 4), ok;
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
    int mv0 = S.movement;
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
    mine.life = P[1].s.life = P[2].s.life = 1, mine.hp = P[1].s.hp = P[2].s.hp = 100, round_tick(6, 1), ok &= net.rst == R_LIVE && net.left == ROUND_L - 1;
    P[1].s.hp = 0, round_tick(7, 1), ok &= net.rst == R_LIVE, mine.hp = 0, round_tick(8, 1), ok &= net.rst == R_OVER && net.rwin == 1 && net.tk[1] == 1 && !net.tk[0];
    round_tick(14, 0), ok &= net.round == 2 && net.rst == R_WAIT, round_tick(18, 0), mine.life = P[1].s.life = 2, mine.hp = 100, round_tick(20, 1), ok &= net.tk[0] == 1 && net.rwin == 0;
    round_tick(26, 0), round_tick(30, 0), mine.life = 3, round_tick(32, 1), ok &= net.round == 4 && net.tk[0] == 1; // team B never came: again, without a point
    round_tick(36, 0), mine.life = P[1].s.life = P[2].s.life = 4, mine.hp = 60, P[1].s.hp = 100, P[2].s.hp = 0, round_tick(38, ROUND_L), ok &= net.rst == R_OVER && net.rwin == 1; // time is up: more health left
    ok &= !team_room(0) && !team_room(1), S.srvKind = K_ARENA, S.srvA = 2, S.srvB = 1, srv_rules(), ok &= net.max == 3 && P[2].i.team == 0 && P[1].i.team == 1 && net.limit == LIMITS[1][S.srvLimit];
    memset(&mine, 0, sizeof mine), S.mode = S.srvKind = 0, S.srvA = S.srvB = 5;
    host_kick(1), host_packet(&c, 11, 1, 0), ok &= net_count() == 2;
    S.mode = DM, S.style = 1, php = 30, parmor = 0, deadUntil = 0, pos = (Vector3){0, floor_h(0, 0), 0}, pack_drop(pos, 100), ok &= VDM && RLEN == 540, packs_tick(100.6f), ok &= php == 100 && parmor == ARMOR0 && !packs[0].t; // a health pack
    pos.x += 3, pack_drop((Vector3){0}, 100), packs_tick(101), ok &= packs[0].t == 100, packs_tick(111), ok &= !packs[0].t;
    for (S.mode = TAC, S.siteMap = 0; S.siteMap < NMAPS; S.siteMap++) { // on the maps of the real game, 30 % bigger, you run 30 % faster and the damage falls off 30 % later
        float k = MD->v->real ? VS_ : 1;
        S.movement = 1;
        ok &= val_dmg(vg_of(9), 29.9f * k, 0) == 160 && val_dmg(vg_of(9), 30.1f * k, 0) == 145 && fabsf(TOPV - MOVES[MV].maxSpeed * k) < 0.01f;
    }
    S.mode = S.style = S.siteMap = wep = 0, S.movement = mv0;
    netOn = netHost = nfeed = 0, memset(&net, 0, sizeof net), memset(P, 0, sizeof P);
    ok &= judge_test(), ok &= tacnet_test(), ok &= world_test();
    if (!ok) printf("server test failed\n");
    return ok;
}
