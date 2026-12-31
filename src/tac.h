// 5v5: you and four bots against five. Attack and defend, money, grenades, a bomb that one of them carries.
// Included by main.c after the bots' legs (bots_tick) and the grenades. Players: 0-3 your team, 4-8 the others (the bots[] of that number), 9 you
static const char *net_name(int b);
static int gun_ok(int g), idOf[10];
static void net_tell(int v, int by, int dmg, int head, int gun), net_down(int v, int by, int gun, int head), net_seats(int fresh);
static Kit *net_kit(int i);
static const char *tac_name(int i) { return netWins ? net_name(i) : i == ME ? "You" : bot_name(i); }
#define FREEZE (VAL ? 30.0f : 8.0f) // seconds to buy before the round goes live
#define BLOW_R 16.0f // the bomb hurts this far
#define NAV_S(s) (10 + (s)) // steps to a site, to the attackers' start, to the defenders' start, to the bomb: kept in the grids no bot uses
#define NAV_ATK 13
#define NAV_DEF 14
#define NAV_BOMB 15
static struct { Vector2 out[3], in[3]; int n; } way[3]; // the ways into each site from the attackers' start. out: the last step out of its guards' sight, in: the first one they see
static struct { Vector3 p; int gun; float t; } drops[12]; // weapons on the ground
static int dropN;
static struct { int who, type, k, site; Vector3 to; float best, by, bp, bs; } lob[2] = {{-1}, {-1}}; // a throw each team is working out, who: -1 none

static Vector3 on_floor(Vector2 q) { return (Vector3){q.x, floor_h(q.x, q.y), q.y}; }
static float steps_m(int f, Vector3 p) { int d = navD[f][nav_cell(p.x, p.z)]; return d == 65535 ? 1e6f : d * NVC; } // metres to walk
static Vector2 tac_open(float x, float z) { // the nearest place to it that can be walked to
    int c = nav_cell(x, z), g = c;
    for (int r = 1; r < 9 && navD[NAV_ATK][c] == 65535; r++) for (int k = 0; k < (2 * r + 1) * (2 * r + 1) && navD[NAV_ATK][c] == 65535; k++) { int t = g + k % (2 * r + 1) - r + (k / (2 * r + 1) - r) * NVN; if (t >= 0 && t < NVN * NVN && navD[NAV_ATK][t] != 65535) c = t; }
    return nav_at(c);
}
static Vector3 tac_spawn(int atk) { // the layouts all have the attackers' start in the south, the defenders' in the north
    int b = 0;
    for (int i = 1; i < NSPOTS; i++) if (atk ? BOT_SPOTS[i][1] > BOT_SPOTS[b][1] : BOT_SPOTS[i][1] < BOT_SPOTS[b][1]) b = i;
    return spot_at(b);
}
static int guarded(int s, Vector3 p) { // somebody on site s could see a head there
    const SiteDef *d = &MD->v->st[s];
    for (int k = 0; k < d->n; k++) { Vector3 g = spot_at(d->a + k); if (Vector3Distance(g, p) < 30 && clear_line(up_eye(g), up_eye(p))) return 1; }
    return 0;
}
static int wayMap = -1;
static void ways_find(void) { // walk to the site, remember where its guards come into view for the last time, close that place, walk again
    static float keep[NVN * NVN];
    wayMap = S.siteMap;
    Vector3 a = tac_spawn(1), d = tac_spawn(0);
    nav_to(NAV_ATK, a.x, a.z), nav_to(NAV_DEF, d.x, d.z);
    memcpy(keep, navH, sizeof navH);
    for (int s = 0; s < NSITE; s++) {
        Rectangle z = site_rc(s);
        Vector2 c = tac_open(z.x + z.width / 2, z.y + z.height / 2);
        float first = 0;
        for (way[s].n = 0; way[s].n < 3; way[s].n++) {
            nav_to(NAV_S(s), c.x, c.y);
            float len = steps_m(NAV_S(s), a);
            if (len > (first ? first * 1.7f : 1e5f)) break;
            if (!first) first = len;
            Vector2 p = {a.x, a.z}, out = p, in = c;
            for (int k = 0, hid = 1; k < 600 && navD[NAV_S(s)][nav_cell(p.x, p.y)] > 5; k++) {
                int h = !guarded(s, on_floor(p));
                if (h) out = p; else if (hid) in = p;
                hid = h, p = nav_next(NAV_S(s), p.x, p.y);
            }
            way[s].out[way[s].n] = out, way[s].in[way[s].n] = in;
            for (int k = 0; k < NVN * NVN; k++) { Vector2 q = nav_at(k); if (Vector2Distance(q, in) < 6 && Vector2Distance(q, c) > 4) navH[k] = -1; }
        }
        memcpy(navH, keep, sizeof navH);
        nav_to(NAV_S(s), c.x, c.y);
    }
}
// ---------- barriers: the Valorant buy phase is played inside your own part of the map ----------
static struct { Vector2 a, b, n, w[2]; float y; int def; } bars[24]; // wall to wall, w: on from a and b to something tall; n: across it, out of the area it closes; def: the defenders' side
static int nbar, barMap = -1;
static float bar_len(Vector2 p, float an, Vector2 *a, Vector2 *b) { // the straight line through p between two walls
    Vector2 d = {cosf(an), sinf(an)}, e[2] = {p, p};
    for (int s = 0; s < 2; s++) for (int k = 0; k < 40 && navH[nav_cell(e[s].x, e[s].y)] >= 0; k++) e[s] = Vector2Add(e[s], Vector2Scale(d, s ? 0.4f : -0.4f));
    *a = e[0], *b = e[1];
    return Vector2Distance(e[0], e[1]);
}
static float bar_at(Vector2 p) { int c = nav_cell(p.x, p.y), a = navD[NAV_ATK][c], d = navD[NAV_DEF][c]; return (float)a / (a + d + 1); } // 0 at the attackers' start, 1 at the defenders'
static int bar_shut(Vector3 from, Vector2 to, float lo, float hi, int def) { // closes every way between the two at its narrowest place in the band lo..hi of bar_at. 1: shut
    for (;;) {
        static Vector2 way[900];
        Vector2 p = {from.x, from.z}, a, b;
        int n = 0;
        nav_to(NAV_BOMB, to.x, to.y);
        if (navD[NAV_BOMB][nav_cell(p.x, p.y)] == 65535) return 1;
        while (n < 900 && navD[NAV_BOMB][nav_cell(p.x, p.y)]) way[n++] = p, p = nav_next(NAV_BOMB, p.x, p.y);
        float best = 1e9f, y = 1e9f;
        if (nbar == 24) return 0;
        for (int k = 3; k < n - 3; k++) if (bar_at(way[k]) >= lo && bar_at(way[k]) <= hi) for (int q = 0; q < 16; q++) {
            Vector2 go = Vector2Subtract(way[k + 3], way[k - 3]);
            float l = bar_len(way[k], q * PI / 16, &a, &b);
            if (l < best && fabsf(Vector2DotProduct(go, Vector2Subtract(b, a))) < 0.5f * l * Vector2Length(go)) best = l, bars[nbar].a = a, bars[nbar].b = b, bars[nbar].n = go; // across the way, not along it
        }
        if (best > 40) return 0;
        a = bars[nbar].a, b = bars[nbar].b;
        Vector2 d = Vector2Normalize(Vector2Subtract(b, a)), m = {-d.y, d.x};
        bars[nbar].n = Vector2DotProduct(m, bars[nbar].n) * (def ? -1 : 1) < 0 ? Vector2Negate(m) : m, bars[nbar].def = def;
        for (int k = 0; k < NVN * NVN; k++) { // walking stops here
            Vector2 c = Vector2Subtract(nav_at(k), a);
            float u = Vector2DotProduct(c, d);
            if (fabsf(Vector2DotProduct(c, m)) < 0.72f * NVC && u > -NVC && u < best + NVC) { if (navH[k] >= 0) y = fminf(y, navH[k]); navH[k] = -1; }
        }
        bars[nbar++].y = y;
    }
}
static void bars_find(void) { // once a map. No barriers where that leaves a site cut off from its defenders: there everybody waits at the start
    static float keep[NVN * NVN];
    Vector3 a = tac_spawn(1), d = tac_spawn(0);
    Vector2 c[4];
    float hi = 1;
    int ok = 1;
    memcpy(keep, navH, sizeof navH), nbar = 0, barMap = S.siteMap;
    for (int k = NVN; k < NVN * (NVN - 1); k++) if (navH[k] == -1) { // the lines go from wall to wall, not from crate to crate: open floor where something small stands
        static int q[NVN * NVN];
        int n = 0;
        q[n++] = k, navH[k] = -2;
        for (int j = 0; j < n; j++) for (int e = 0; e < 9; e++) { int t = q[j] + e % 3 - 1 + (e / 3 - 1) * NVN; if (t >= 0 && t < NVN * NVN && navH[t] == -1) navH[t] = -2, q[n++] = t; }
        int low = 1; // a fountain is wider than a crate but one sees over it
        for (int j = 0; j < n && low; j++) { Vector2 p = nav_at(q[j]); low = open_at((Vector3){p.x, navH[k - 1] + 3, p.y}); }
        for (int j = 0; j < n && (n < 45 || low); j++) navH[q[j]] = navH[k - 1];
    }
    static float open[NVN * NVN];
    memcpy(open, navH, sizeof navH);
    for (int s = 0; s < NSITE; s++) { Rectangle z = site_rc(s); c[s] = tac_open(z.x + z.width / 2, z.y + z.height / 2), hi = fminf(hi, bar_at(c[s]) - 0.05f); }
    for (int def = 0; def < 2; def++) {
        float h = def ? hi : hi - 0.13f;
        ok &= bar_shut(a, (Vector2){d.x, d.z}, h - 0.11f, h, def);
        for (int s = 0; s < NSITE; s++) ok &= bar_shut(a, c[s], h - 0.11f, h, def);
        nav_to(NAV_BOMB, d.x, d.z);
        for (int s = 0; s < NSITE; s++) ok &= navD[NAV_BOMB][nav_cell(c[s].x, c[s].y)] != 65535;
        memcpy(navH, open, sizeof navH);
    }
    memcpy(navH, keep, sizeof navH);
    if (!ok) nbar = 0;
    for (int i = 0; i < nbar; i++) for (int e = 0; e < 2; e++) { // over crates and round corners to the nearest tall wall: no looking past the end
        Vector2 p = e ? bars[i].b : bars[i].a, d = Vector2Normalize(Vector2Subtract(p, e ? bars[i].a : bars[i].b));
        float best = 1e9f;
        for (int q = -6; q <= 6; q++) {
            Vector2 g = Vector2Rotate(d, q * PI / 12);
            float l = map_hit((Ray){{p.x, bars[i].y + 3, p.y}, {g.x, 0, g.y}});
            if (l * (1 + 0.1f * abs(q)) < best) best = l * (1 + 0.1f * abs(q)), bars[i].w[e] = Vector2Add(p, Vector2Scale(g, l + 0.2f));
        }
    }
}
#define PREP (VAL && now < tac.live) // the buy phase with barriers up
#define HIDDEN(i) (S.mode == TAC && PREP && TEAM(i)) // behind a barrier: neither the enemy nor its shadow is drawn, not even over the top
static int bar_stop(Vector3 *p, int def) { // nobody leaves the own part of the map
    int hit = 0;
    for (int i = 0; i < nbar; i++) if (bars[i].def == def) {
        Vector2 d = Vector2Subtract(bars[i].b, bars[i].a), c = {p->x - bars[i].a.x, p->z - bars[i].a.y};
        float l = Vector2Length(d), u = Vector2DotProduct(c, d) / l, s = Vector2DotProduct(c, bars[i].n) + 0.45f;
        if (u > -0.6f && u < l + 0.6f && s > 0 && s < 2) p->x -= bars[i].n.x * s, p->z -= bars[i].n.y * s, hit = 1;
    }
    return hit;
}
static Vector3 tac_watch(Vector3 p, int f) { // the furthest point in view from p along the way to f: where they will come from
    Vector3 e = up_eye(p), best = Vector3Add(e, forward_dir(f == NAV_ATK ? 180 : 0, 0));
    Vector2 q = {p.x, p.z};
    for (int k = 0; k < 60 && navD[f][nav_cell(q.x, q.y)] && navD[f][nav_cell(q.x, q.y)] != 65535; k++) { q = nav_next(f, q.x, q.y); Vector3 t = up_eye(on_floor(q)); if (Vector3Distance(e, t) > 2 && clear_line(e, t)) best = t; }
    return best;
}
static void tac_send(int i, Vector3 to, int quiet) {
    Bot *b = &bots[i];
    Vector2 g = tac_open(to.x, to.z);
    b->walk = b->nwp = 1, b->iwp = 0, b->plan = quiet, pl[i].post = 0, b->wp[0] = g, nav_to(i, g.x, g.y);
}
#define THERE(i) (bots[i].iwp >= bots[i].nwp)
static void tac_pay(int i, int n) { int *m = i == ME ? &money : pl[i].hum ? &net_kit(i)->money : &pl[i].money; *m = (int)fminf(VAL ? 9000 : 16000, *m + n); }
static Vector3 tac_feet(int i) { return i == ME ? pos : bots[i].p; }
// ---------- what the Valorant HUD tells about a round, drawn in tacui.h ----------
static struct { char s[64]; int by; float t; } said[5]; // team calls, the newest first
static struct { Vector3 p; float t; int foe; } ping;
static struct { short dmg, hits, heads; } hurtT[10][10]; // this round: who, whom
static int tac_alive(int t) { int n = 0; for (int i = 0; i < 10; i++) n += TEAM(i) == t && pl[i].up; return n; }
static const char *place(Vector3 p) { // a name for every spot, from the ways to the sites
    static char b[4][16];
    static int n;
    int a = 0;
    float d[4], near = 1e9f;
    for (int i = 0; i < NSITE; i++) { Rectangle z = site_rc(i); if (p.x > z.x - 4 && p.x < z.x + z.width + 4 && p.z > z.y - 4 && p.z < z.y + z.height + 4) return snprintf(b[++n & 3], 16, "%c Site", 'A' + i), b[n & 3]; } // also up on its boxes, where no way is counted to
    for (int i = 0; i < NSITE; i++) if ((d[i] = steps_m(NAV_S(i), p)) < d[a]) a = i;
    for (int i = 0; i < NSITE; i++) if (i != a) near = fminf(near, d[i]);
    Rectangle z = site_rc(a);
    float t = bar_at((Vector2){p.x, p.z});
    if (steps_m(NAV_ATK, p) < 28) return "Attacker Side";
    else if (steps_m(NAV_DEF, p) < 28) return "Defender Side";
    else if (d[a] > 0.72f * near) return "Mid";
    return snprintf(b[++n & 3], 16, "%c %s", 'A' + a, t < 0.3f ? "Lobby" : t < bar_at((Vector2){z.x + z.width / 2, z.y + z.height / 2}) ? "Main" : "Back"), b[n & 3];
}
static void tac_say(int by, const char *s, float now) { // shortcut: online only the host hears its mates; send them along once somebody misses them
    if (!VAL) return;
    memmove(said + 1, said, 4 * sizeof *said), snprintf(said[0].s, sizeof said[0].s, "%s", s), said[0].by = by, said[0].t = now;
}
static void tac_mark(int by, int v, int lost, int head) { // damage done, for the report and the combat score
    if (by != v && lost > 0) hurtT[by][v].dmg += lost, hurtT[by][v].hits++, hurtT[by][v].heads += head == 1, pl[by].sc += lost;
}
static void tac_ping(Vector3 eye, float now) { // mark what you aim at. Mates with nothing in view look there
    Vector3 f = forward_dir(yaw, pitch);
    float l = map_hit((Ray){eye, f});
    if (now - ping.t < 0.4f || l > 200) return;
    ping.p = Vector3Add(eye, Vector3Scale(f, l - 0.1f)), ping.t = now, ping.foe = 0;
    for (int i = 4; i < ME; i++) if (pl[i].up && tac.los[ME][i] && ang_to(eye, pl[i].eye) < 2.5f) ping.p = pl[i].eye, ping.foe = 1;
    tac_say(ME, TextFormat(ping.foe ? "Enemy at %s" : "Watch %s", place(ping.p)), now), play(fxS[FX_TICK]);
    for (int i = 0; i < 4; i++) if (pl[i].up && !bots[i].seen && Vector3Distance(pl[i].eye, ping.p) < 40) pl[i].look = ping.p, pl[i].lookT = now + 2;
}
static void tac_call(int w) { // the word for a special round. w: who won it
    int n = 0;
    tac.call = 0, tac.callBy = -1;
    for (int i = 0; i < 10; i++) if (TEAM(i) == w) { n += pl[i].rk > 0; if (pl[i].rk > 4) tac.call = "ACE", tac.callBy = i; }
    if (tac.call) return;
    if (tac.clutch[w] && pl[tac.clutch[w] - 1].up) tac.call = "CLUTCH", tac.callBy = tac.clutch[w] - 1;
    else if (tac_alive(w) == 5) tac.call = "FLAWLESS";
    else if (n == 5) tac.call = "TEAM ACE";
    else if (tac.worth[w] + 7500 < tac.worth[!w]) tac.call = "THRIFTY";
}
static float tac_fire(Vector3 p, float now) { // how deep in a fire it stands, 0 outside
    for (int i = 0; i < NNADE; i++) if (FIRE(areas[i].type) && area_on(&areas[i], now) && fabsf(areas[i].p.y - p.y) < 2) { float d = areas[i].r + 0.3f - hypotf(areas[i].p.x - p.x, areas[i].p.z - p.z); if (d > 0) return d; }
    return 0;
}
static void tac_ready(float now) { // no need for more time: live in three seconds
    float d = tac.live - 3 - now;
    if (d > 0) tac.live -= d, roundT -= d, side[0].go -= d, side[1].go -= d, side[0].util -= d, side[1].util -= d, play(fxS[FX_TICK]);
}
static void tac_shift(float d) { // the clock was stopped for d seconds
    tac.live += d, tac.beep += d, tac.specT += d;
    for (int t = 0; t < 2; t++) side[t].go += d, side[t].think += d, side[t].util += d;
    for (int i = 0; i < 10; i++) pl[i].seenT += d, pl[i].lookT += d, pl[i].fireT += d, pl[i].goT += d, pl[i].loadT += d, pl[i].tossT += pl[i].tossT ? d : 0;
    for (int i = 0; i < 12; i++) drops[i].t += d;
    for (int i = 0; i < 5; i++) said[i].t += d;
    ping.t += ping.t > 0 ? d : 0;
}

// ---------- hits, deaths, money ----------
static void tac_dead(int v, int by, int gun, int head, float now) { // gun: weapon number, 5 HE, 6 fire, 7 the bomb
    int g = v != ME ? pl[v].gun : MY_GUN;
    if (v == ME) own_none(), tac.specT = now + (by == ME ? 1.6f : 1.6f + KILLCAM), tac.by = by, tac.gun = gun;
    if (!GUEST) net_down(v, by, gun, head);
    if (GUEST) { memmove(feed + 1, feed, 3 * sizeof(Feed)), feed[0] = (Feed){now, 0, head, gun, by, v}, nfeed += nfeed < 4; return; } // the rest is up to the host
    Plr *p = &pl[v];
    Vector3 at = tac_feet(v);
    if (by == ME && v != ME && p->hum) kill_fx(head, now), kills++, heads += head == 1, streak++, tac_pay(ME, VAL ? 200 : 300); // a bot's death pays in bot_hit
    p->killBy = by, p->killGun = gun, p->killHead = head;
    int foes = tac_alive(TEAM(v));
    p->up = 0, p->d++;
    if (by != v) { pl[by].sc += 50 + 20 * foes; if (++pl[by].rk == 5 && VAL) ace_fx(by == ME, now); } // the first kill of a round counts most. All five: an ace
    if (by != v && !TEAM(v) && v != ME && hurtT[v][by].dmg) tac_say(v, TextFormat("%s hit for %d", tac_name(by), hurtT[v][by].dmg), now);
    for (int t = 0; t < 2; t++) if (tac_alive(t) == 1 && tac_alive(!t) > 1 && !tac.clutch[t]) for (int k = 0; k < 10; k++) if (TEAM(k) == t && pl[k].up) { tac.clutch[t] = k + 1; if (k == ME && VAL) msg = "You are the last one standing", msgT = now, play(fxS[FX_ALONE]); }
    for (int k = 0; k < 10; k++) if (k != by && p->hurt >> k & 1) pl[k].a++;
    for (int k = 0; k < ME; k++) if (by != v && gun < 5 && k != v && TEAM(k) == TEAM(v) && !bots[k].seen && Vector3Distance(tac_feet(k), at) < 25) pl[k].look = pl[by].eye, pl[k].lookT = now + 2; // the mates turn to the one who did it
    if (by != v) { pl[by].k++, pl[v].seenT = -99; if (by != ME) tac_pay(by, VAL ? 200 : 300); pl[by].at = tac_feet(by), pl[by].seenT = now; }
    if (g != 1) drops[dropN++ % 12] = (typeof(drops[0])){at, g, now};
    p->gun = 1, p->armor = p->shots = 0, p->loadT = 0, memset(p->nade, 0, sizeof p->nade), p->hurt = 0;
    if (tac.carry == v) { tac.carry = -1, tac.dropT = now, bombP = (Vector3){at.x, at.y + 0.05f, at.z}, nav_to(NAV_BOMB, at.x, at.z); if (!tac.atk) msg = "The bomb is on the ground", msgT = now; }
    memmove(feed + 1, feed, 3 * sizeof(Feed)), feed[0] = (Feed){now, 0, head, gun, by, v}, nfeed += nfeed < 4;
}
static void tac_hurt(int v, int dmg, int head, int by, int gun, Vector3 at, float now) { // every hit that is not one of your own bullets
    Plr *p = &pl[v];
    if (!p->up) return;
    if (v != ME && GUEST) return;
    if (TEAM(v) != TEAM(by)) p->hurt |= 1 << by, p->look = pl[by].eye, p->lookT = now + 1.5f;
    if (v == ME) {
        int had = php + parmor, dead = player_hurt(dmg, by == ME ? at : pl[by].eye, now);
        tac_mark(by, v, had - (php > 0 ? php : 0) - parmor, head);
        if (dead) tac_dead(v, by, gun, head, now);
        return;
    }
    Bot *b = &bots[v];
    int had = b->hp + p->armor;
    if (p->hum) { Kit *k = net_kit(v); dmg = soak(&k->armor, dmg), p->armor = (int)ceilf(k->armor); } else dmg = tac_soak(p, dmg, head);
    b->hitT = now, b->hp -= dmg, tac_mark(by, v, had - (b->hp > 0 ? b->hp : 0) - p->armor, head);
    if (p->hum) net_tell(v, by, had - (b->hp > 0 ? b->hp : 0) - p->armor, head, gun);
    if (S.quality >= 2) burst(at, head ? WHITE : (Color){255, 90, 90, 255}, 4, 3);
    if (b->hp <= 0) b->hp = 0, b->deadT = now, tac_dead(v, by, gun, head, now);
}
static void tac_over(int atk, const char *why, int bomb, float now) { // the attackers won or lost. bomb: it went off or was defused
    if (mt.over) return;
    int won = atk != tac.atk, w = !won; // w: the team that won
    tac_call(w);
    play(fxS[won ? FX_WIN : FX_LOSE]), mt.you += won, mt.them += !won, mt.won = won, mt.why = why, mt.over = fmaxf(now + 4.5f, deadUntil ? deathT + 1.6f + KILLCAM : 0), score += won ? 500 : 0, buyOpen = 0, msgT = -9;
    for (int i = 0; i < 10; i++) {
        int t = TEAM(i), l = tac.lost[t] > 4 ? 4 : tac.lost[t];
        if (VAL && t != w && pl[i].up && (t == tac.atk ? !bombT : bombT > 0)) { tac_pay(i, 1000); continue; } // lost and kept the guns: attackers who did not plant, defenders who let it go off
        tac_pay(i, t == w ? VAL ? 3000 : bomb ? 3500 : 3250 : VAL ? 1900 + 500 * (l > 2 ? 2 : l) : 1400 + 500 * l);
        if (t == tac.atk && bombT) tac_pay(i, VAL ? 300 : t == w ? 0 : 800);
        if (!VAL && t != w && t == tac.atk && !bombT && pl[i].up) tac_pay(i, -1400 - 500 * l); // ran out of time and kept the guns: nothing
    }
    tac.lost[w] = 0, tac.lost[!w]++;
}
static void tac_buy(int t) { // the bots of a team buy together: rifles, armor and grenades, or they save for the next round
    int n = 0, sum = 0, full = PRICE[0] + PRICE[2], rd = mt.you + mt.them, last = rd == HALF - 1 || (t ? mt.you : mt.them) >= WINS - 1 || rd >= 2 * HALF - 1, awp = 0;
    for (int i = 0; i < ME; i++) if (TEAM(i) == t && !pl[i].hum) n++, sum += pl[i].money + (VAL ? gun_price(pl[i].gun) : (pl[i].gun & 7) != 1 ? PRICE[0] : 0) + (pl[i].armor ? PRICE[2] : 0), awp |= pl[i].gun == 3;
    if (!n) return;
    int save = rd % HALF && !last && sum / n < full;
    for (int i = 0; i < ME; i++) {
        Plr *p = &pl[i];
        if (TEAM(i) != t || p->hum) continue;
#define GET(c, what) if (p->money >= (c)) p->money -= (c), what
        if (VAL) { // first round: a pistol or a light shield. Saving: only what still leaves a full buy after a lost round
            int want = bot_gun(i), left = save ? p->money + 1900 - full : p->money, r = GetRandomValue(0, 2);
            static const unsigned char MID[4] = {24, 40, 12, 48}, LOW[4] = {4, 11, 11, 40}, PIS[3] = {9, 17, 25}; // for what is left
            int full = GetRandomValue(0, 8), m = MID[GetRandomValue(0, 3)], lo = LOW[GetRandomValue(0, 3)];
            if (save ? left >= 2650 : rd % HALF && !awp && r == 0 && p->money >= PRICE[1] + 1500) { int k = save ? r ? 16 : 32 : 3; p->money -= gun_price(k), p->gun = k, awp |= !save; }
            else if (!save && gun_price(p->gun) < 2000 && rd % HALF && p->money >= 2900) p->money -= 2900, p->gun = full > 7 ? 64 : full & 1 ? 8 : 0;
            else if (gun_price(p->gun) < 800 && left >= 2000) p->money -= gun_price(m), p->gun = m;
            else if (gun_price(p->gun) < 800 && left >= 1100 && r) p->money -= gun_price(lo), p->gun = lo;
            else if (p->gun == 1 && left >= gun_price(PIS[r])) p->money -= gun_price(PIS[r]), p->gun = PIS[r];
            if (want >= 0 && want != p->gun && gun_price(p->gun) > 800 && gun_price(want) <= p->money + gun_price(p->gun)) p->money += gun_price(p->gun) - gun_price(want), p->gun = want; // its own choice, when it buys at all
            if (rd % HALF && gun_price(p->gun) < 2000) p->ask = 1 + (full & 1 ? 8 : 0); // a mate with money to spare can buy it
            if (p->armor < 35 && !save && rd % HALF) GET(1000, p->armor = 50);
            if (p->armor < 25 && (save ? left >= 2000 : 1)) GET(400, p->armor = 25);
        } else if (save) { if (p->gun == 1 && p->money >= 2000 && frand() < 0.35f) p->money -= 700, p->gun = 9; } // a Deagle now and then
        else {
            if (!awp && (p->gun & 7) == 1 && frand() < 0.25f && p->money >= PRICE[1] + PRICE[2] + 500) GET(PRICE[1], p->gun = 3), awp = 1;
            if ((p->gun & 7) == 1) GET(PRICE[0], p->gun = 0);
            if (!p->armor && ((p->gun & 7) != 1 || last)) GET(PRICE[2], p->armor = 100);
        }
        for (int k = 0, o = GetRandomValue(0, 3); k < 4; k++) if (!p->nade[(o + k) % 4] && (save ? p->money > full + 600 : (p->gun & 7) != 1 || rd % HALF == 0)) GET(PRICE[3 + (o + k) % 4] + 100 * ((o + k) % 4 == 3 && t != tac.atk), p->nade[(o + k) % 4] = 1);
#undef GET
    }
}

// ---------- a round ----------
static void tac_guard(int i, int s, int w, int quiet) { // a place on site s with way w in view, that no mate has taken
    const SiteDef *d = &MD->v->st[s];
    Vector3 in = up_eye(on_floor(way[s].in[w])), best = spot_at(d->a);
    float bs = -1e9f;
    int see = 0;
    for (int k = 0; k < d->n; k++) {
        Vector3 p = spot_at(d->a + k);
        float l = Vector3Distance(up_eye(p), in), v = clear_line(up_eye(p), in), sc = 10 * v + 5 * frand() - (l < 6 ? 12 : l > 26 ? 6 : 0);
        for (int j = 0; j < ME; j++) if (j != i && TEAM(j) == TEAM(i) && bots[j].hp > 0 && hypotf(bots[j].wp[0].x - p.x, bots[j].wp[0].y - p.z) < 3) sc -= 20;
        if (sc > bs) bs = sc, best = p, see = v;
    }
    pl[i].job = s, pl[i].goT = 0, tac_send(i, best, quiet), pl[i].post = 1, pl[i].hold = see ? in : tac_watch(on_floor(bots[i].wp[0]), NAV_ATK);
}
static void tac_hello(float now, int site);
static void tac_round(float now) { // both teams at their start, everyone buys
    int rd = mt.you + mt.them;
    if (!rd || wayMap != S.siteMap) ways_find(); // the settings can change the map in the middle of a match
    if (VAL && barMap != S.siteMap) bars_find();
    if (!rd) memset(pl, 0, sizeof pl), memset(&tac, 0, sizeof tac), tac.atk = GetRandomValue(0, 1);
    net_seats(1); // who of the ten is a person, from this round on
    if (!rd || rd == HALF || rd >= 2 * HALF) { // sides change at half time, then every round of overtime
        if (rd) tac.atk = !tac.atk;
        for (int i = 0; i < 10; i++) if (!pl[i].hum) pl[i].money = 0, tac_pay(i, i == ME ? -money : 0), tac_pay(i, rd >= 2 * HALF ? VAL ? 5000 : 6000 : 800), pl[i].gun = 1, pl[i].armor = 0, memset(pl[i].nade, 0, sizeof pl[i].nade);
        for (int i = 0; i < ME; i++) if (pl[i].hum) { Kit *k = net_kit(i); k->money = 0, kit_none(k), tac_pay(i, rd >= 2 * HALF ? VAL ? 5000 : 6000 : 800); }
        own_none(), memset(tac.lost, 0, sizeof tac.lost);
        parmor = 0, wep = 1;
    }
    memset(bots, 0, sizeof bots), memset(drops, 0, sizeof drops), memset(tac.los, 0, sizeof tac.los);
    for (int i = 0; i < 5; i++) ammo[i] = mag(i);
    jumpH = airborne = stepLag = duck = reloadT = scope = 0;
    memset(hurtT, 0, sizeof hurtT), memset(tac.clutch, 0, sizeof tac.clutch), memset(tac.worth, 0, sizeof tac.worth), ping.t = -99;
    for (int i = 0; i < 10; i++) pl[i].rk = pl[i].ask = pl[i].given = 0;
    tac.ask = 0;
    if (!rd) memset(said, 0, sizeof said);
    if (VAL && !(mt.you + mt.them) && state != MENU) play(fxS[FX_LINEUP]);
    roundT = now, tac.live = now + FREEZE, tac.bars = VAL && nbar, bombT = plantP = tac.prog = 0, tac.who = tac.spec = tac.pick = lob[0].who = lob[1].who = -1;
    if (GUEST) return;
    for (int t = 0; t < 2; t++) {
        int atk = t == tac.atk, n = 0, f = atk ? NAV_ATK : NAV_DEF;
        Vector3 c = tac_spawn(atk);
        Vector2 at[5] = {{c.x, c.z}, {c.x, c.z}, {c.x, c.z}, {c.x, c.z}, {c.x, c.z}};
        for (int j = 0; j < 12 && n < 5; j++) for (int r = j % 6, k = 0; k < (2 * r + 1) * (2 * r + 1) && n < 5; k++) { // rings round the start, 2.4 m apart; first the places the other start does not see
            int x = k % (2 * r + 1) - r, z = k / (2 * r + 1) - r;
            Vector2 q = {c.x + 2.4f * x, c.z + 2.4f * z};
            if ((abs(x) == r || abs(z) == r) && steps_m(f, on_floor(q)) < 14 && !in_block(q.x, q.y, 0.6f) && j / 6 == clear_line(up_eye(on_floor(q)), up_eye(tac_spawn(!atk)))) at[n++] = q;
        }
        for (int k = 0; k < 4 && !t; k++) if (steps_m(atk ? NAV_DEF : NAV_ATK, on_floor(at[k])) < steps_m(atk ? NAV_DEF : NAV_ATK, on_floor(at[4]))) { Vector2 q = at[k]; at[k] = at[4], at[4] = q; } // you stand in front, nobody in your view
        for (int k = 0; k < 5; k++) {
            int i = t ? 4 + k : k < 4 ? k : ME;
            Vector3 p = on_floor(at[k]), w = tac_watch(p, NAV_S(GetRandomValue(0, NSITE - 1)));
            pl[i].up = 1, pl[i].hurt = pl[i].miss = pl[i].shots = 0, pl[i].loadT = 0, pl[i].seenT = pl[i].lookT = pl[i].goT = -99, pl[i].fireT = 0, pl[i].v = pl[i].push = (Vector3){0}, pl[i].eye = up_eye(p), pl[i].pitch = 0;
            pl[i].yaw = atan2f(w.x - p.x, p.z - w.z) * RAD2DEG, pl[i].hold = w;
            if (i == ME) pos = p, yaw = pl[i].yaw, vel = (Vector3){0}, pitch = 0;
            else bots[i] = (Bot){p, 100, 0, bot_rt(i), frand() * 6};
        }
        tac_buy(t);
        side[t] = (typeof(side[0])){.site = GetRandomValue(0, NSITE - 1), .go = tac.live + (VAL && nbar ? 26 : 38), .util = tac.live};
        int s = side[t].site, nw = way[s].n, w = GetRandomValue(0, nw - 1), w2 = (w + (nw > 1 && frand() < 0.75f)) % nw, q[2] = {0, 0}; // one way in, or three and two
        for (int i = 0, k = 0; i < ME; i++) {
            if (TEAM(i) != t || pl[i].hum) continue;
            int two = k >= 3 - (t == 0), o = (s + k) % NSITE;
            if (atk) { // wait one behind the other, out of sight of the site
                Vector2 g = way[s].out[two ? w2 : w];
                for (int e = 0; e < 2 + 2 * q[two && w2 != w]; e++) g = nav_next(NAV_ATK, g.x, g.y);
                q[two && w2 != w]++, pl[i].job = two ? w2 : w, pl[i].hold = up_eye(on_floor(way[s].in[pl[i].job])), tac_send(i, on_floor(g), 0);
            } else tac_guard(i, o, k / NSITE % way[o].n, 0);
            k++;
        }
    }
    tac.carry = tac.atk ? GetRandomValue(4, 8) : GetRandomValue(0, 4), tac.carry = !tac.atk && tac.carry == 4 ? ME : tac.carry;
    tac_hello(now, side[0].site);
    net_seats(0);
}
static void tac_hello(float now, int site) { // what this round is about
    static char m[96];
    int rd = mt.you + mt.them;
    snprintf(m, sizeof m, "%s%s", rd == HALF || rd >= 2 * HALF ? "Sides change.  " : mt.you == WINS - 1 || mt.them == WINS - 1 ? "Match point.  " : "", tac.atk ? "You defend" : tac.carry == ME ? "You attack and carry the bomb" : "You attack");
    if (!tac.atk && site >= 0) snprintf(m + strlen(m), sizeof m - strlen(m), ".  The team goes %c", 'A' + site);
    msg = m, msgT = now + 3;
}

// ---------- one bot ----------
#define SWING_RT 0.75f // Valorant style: who comes round the corner sees first. Keeps the sides even: the defenders have 30 s to get ready
static int tac_spots(int i, int j, float now) { // i sees j: nothing between them, in front of it or right beside it, not blind
    if (!tac.los[i][j] || !pl[j].up || !pl[i].up) return 0;
    if (i == ME) return 1;
    Vector3 d = Vector3Subtract(pl[j].eye, pl[i].eye);
    float l = Vector3Length(d);
    return now >= bots[i].blindT && (l < 4 || Vector3DotProduct(forward_dir(pl[i].yaw, 0), d) > 0.45f * l);
}
static void tac_noise(int by, float r, float now) { // the others within r turn to it
    for (int k = 0; k < ME; k++) if (TEAM(k) != TEAM(by) && bots[k].hp > 0 && !pl[k].hum && !bots[k].seen && now > pl[k].lookT && Vector3Distance(pl[k].eye, pl[by].eye) < r) pl[k].look = pl[by].eye, pl[k].lookT = now + 1.2f;
}
static void tac_run(int by, float now) { // running steps, for the bots of the other team: they turn to it within 30 m, within 15 they know the place. Walking and crouching is silent. shortcut: only people make noise, the bots do not hear each other
    tac_noise(by, 30 * WS, now);
    for (int k = 0; k < ME; k++) if (TEAM(k) != TEAM(by) && bots[k].hp > 0 && !pl[k].hum && Vector3Distance(pl[k].eye, pl[by].eye) < 15 * WS) { pl[by].at = tac_feet(by), pl[by].seenT = now; return; }
}
static const struct { float hit, far, gap, rnd; int mag; float load; } BG[NGUN] = { // a bot's shooting by gun number: chance to hit, the distance (squared) that halves it, seconds between shots; rounds, seconds to reload
    [0] = {0.3f, 1600, 0.1f, 0, 28, 2.5f}, [8] = {0.3f, 1600, 0.09f, 0, 30, 2.7f}, [16] = {0.42f, 1600, 0.3f, 0.15f, 12, 2.5f}, [24] = {0.3f, 500, 0.075f, 0, 30, 2.25f}, [1] = {0.38f, 500, 0.24f, 0.12f, 12, 1.9f}, [9] = {0.34f, 900, 0.42f, 0.2f, 7, 2.2f}, [3] = {0.6f, 1e9f, 1.6f, 0, 5, 3.7f}, [11] = {0.5f, 1e9f, 0.9f, 0, 5, 2.5f}, [4] = {0.9f, 150, 0.95f, 0, 5, 2.5f},
    [17] = {0.38f, 500, 0.24f, 0.12f, 13, 1.5f}, [25] = {0.27f, 250, 0.1f, 0, 15, 1.5f}, [33] = {0.34f, 700, 0.3f, 0.15f, 8, 1.5f}, [41] = {0.85f, 90, 0.4f, 0, 2, 1.75f}, [32] = {0.29f, 1600, 0.11f, 0, 24, 2.5f}, [40] = {0.26f, 300, 0.07f, 0, 20, 2.25f}, [48] = {0.26f, 900, 0.08f, 0, 50, 3.25f}, [56] = {0.26f, 1200, 0.08f, 0, 100, 5}, [64] = {0.3f, 2000, 0.15f, 0, 18, 2.5f}, [19] = {0.52f, 1e9f, 0.55f, 0, 2, 3.8f}, [12] = {0.75f, 120, 0.32f, 0, 5, 2.2f}};
static void tac_reload(int i, float now) { pl[i].shots = 0, pl[i].burst = 0, pl[i].fireT = pl[i].loadT = now + BG[pl[i].gun].load; }
static signed char HAND[NMAPS + 1][2] = {{8, 15}, {8, 6}, {2, 5}, {-2, 10}, {28, 10}, {0, 7}, {12, 10}}; // a hand for one side, so that both win about half of the rounds on every map: percent off the defenders' reaction time and onto the attackers', half as much for how often they hit; CS2 and Valorant style. Found by playing bots against bots
static void tac_shoot(int i, int j, float now) {
    static const float LV[3] = {0.65f, 1, 1.35f};
    Plr *p = &pl[i];
    int g = p->gun, w = g & 7;
    float d = Vector3Distance(p->eye, pl[j].eye), run = fminf(Vector3Length(pl[j].v) / (5 * WS), 1), own = fminf(Vector3Length(p->v) / (5 * WS), 1), h = BG[g].hit * LV[bot_lv(i)] * (1 + (TEAM(i) == tac.atk ? -0.005f : 0.005f) * HAND[S.siteMap][VAL]) * (1 - 0.25f * run) * (1 - 0.6f * own) * (1 - 0.08f * p->burst) * (j != ME && pl[j].post && THERE(j) && d > 6 ? 0.5f : 1) / (1 + d * d / (WS * WS) / BG[g].far); // worse from afar, on a runner, on the run, late in a burst, at one behind the cover of its post
    int hit = frand() < h, head = hit && w < 3 && frand() < 0.2f;
    p->burst++, p->nShot++, bots[i].shotT = now;
    p->fireT = now + (BG[g].gap > 0.2f || p->burst < 3 + (d < 14) * 2 + GetRandomValue(0, 1) ? BG[g].gap + (BG[g].rnd > 0 ? BG[g].rnd * frand() : 0) : 0.3f + 0.3f * frand());
    if (p->fireT > now + 0.2f) p->burst = 0;
    if (++p->shots >= BG[g].mag) tac_reload(i, now);
    Vector3 to = Vector3Add(pl[j].eye, hit ? (Vector3){0, head ? 0 : -0.6f, 0} : (Vector3){(frand() - 0.5f) * 1.4f, frand() * 1.2f - 0.8f, (frand() - 0.5f) * 1.4f});
    foe_shot(i, g, p->eye, to, now);
    if (i == tac.spec) kick = 1, vmKV += 9, lastShotT = now;
    tac_noise(i, 22 * WS, now);
    int pel = w == 4 || (VAL && VG[vg_of(g)].pel) ? (int)((VAL ? 0.73f * VG[vg_of(g)].pel : 11) * Clamp(1.35f - d / (14 * WS), 0.2f, 1)) : 1; // shotgun: how many of its pellets
    if (hit) tac_hurt(j, VAL ? pel * val_dmg(vg_of(g), d, head ? 0 : 1 + (w < 3 && frand() < 0.15f)) : g == 3 ? 130 : g == 1 ? head ? 90 : 28 : head ? 150 : 34, head, i, g, to, now);
}
static void tac_bot(int i, float now, float dt) {
    static const float TURN[3] = {380, 560, 820}; // degrees a second onto a target
    Bot *b = &bots[i];
    Plr *p = &pl[i];
    int j = -1, t = TEAM(i);
    float bd = 1e9f;
    for (int k = 0; k < 10; k++) { // the nearest in view, but it stays with the one it has
        if (PREP || TEAM(k) == t || !tac_spots(i, k, now)) continue;
        float d = Vector3Distance(p->eye, pl[k].eye) - (b->seen && k == p->tgt ? 1000 : 0);
        pl[k].at = tac_feet(k), pl[k].seenT = now;
        if (d < bd) bd = d, j = k;
    }
    float held = 1; // an angle it was already aiming at. Not in the Valorant style: there the defenders all stand ready when the barriers fall, and won 6 rounds in 10 with it
    if (j >= 0 && !VAL) { Vector3 v = Vector3Subtract(pl[j].eye, p->eye); held = !b->moving && fabsf(remainderf(atan2f(v.x, -v.z) * RAD2DEG - p->yaw, 360)) < 12 ? 0.6f : 1; }
    if (j < 0) { if (b->seen) p->look = up_eye(pl[p->tgt].at), p->lookT = now + 2.5f; b->seen = 0; }
    else if (!b->seen || j != p->tgt) { if (!t && !b->seen && now - tac.sayT > 4) tac.sayT = now, tac_say(i, TextFormat("%s at %s", tac_name(j), place(pl[j].eye)), now); b->react = bot_rt(i) * (b->seen ? 0.6f : held) * (VAL && t == tac.atk && !bombT ? SWING_RT : 1) * (1 + (t == tac.atk ? 0.01f : -0.01f) * HAND[S.siteMap][VAL]), b->seen = now, p->tgt = j, p->burst = 0; if (tac.los[i][ME]) b->err = ang_to(pl[ME].eye, p->eye); }
    p->stand = b->seen && Vector3Distance(p->eye, pl[p->tgt].eye) < (BG[p->gun].far < 600 ? 20 : 45) * WS && now - b->seen < 3.5f; // stops to fight; a duel that goes nowhere is fought on the move
    int walks = b->walk && !THERE(i) && !p->stand;
    int foe = -1; // on its way: the last place somebody near was seen at
    for (int k = 0; walks && k < 10; k++) if (TEAM(k) != t && pl[k].up && now - pl[k].seenT < 4 && Vector3Distance(pl[k].at, b->p) < (foe < 0 ? 40 : Vector3Distance(pl[foe].at, b->p))) foe = k;
    Vector3 to = b->seen ? pl[j].eye : now < p->lookT ? p->look : foe >= 0 ? up_eye(pl[foe].at) : walks ? Vector3Add(p->eye, (Vector3){sinf(b->face), 0, cosf(b->face)}) : p->hold, d = Vector3Subtract(to, p->eye);
    float r = (b->seen ? TURN[bot_lv(i)] : 280) * dt, ey = remainderf(atan2f(d.x, -d.z) * RAD2DEG - p->yaw, 360), ep = atan2f(d.y, hypotf(d.x, d.z)) * RAD2DEG - p->pitch;
    float r1 = fminf(1, (b->seen ? 24 : 9) * dt); // slows down before it is there
    if (now >= b->blindT) p->yaw += Clamp(ey * r1, -r, r), p->pitch += Clamp(ep * r1, -r, r);
    if (b->seen && now >= tac.live && now - b->seen > b->react + 0.012f * Vector3Length(d) && now >= p->fireT && fabsf(ey) < r + 3 && fabsf(ep) < r + 3) tac_shoot(i, j, now);
    if (!b->seen && p->shots > BG[p->gun].mag / 3 && now > p->lookT && now > p->fireT + 1) tac_reload(i, now); // nobody about: a full magazine for the next one
    // side steps between the bursts, a step out of a fire, a step away from a mate
    Vector3 m = {0};
    float in = tac_fire(b->p, now);
    if (b->seen && (p->gun & 7) != 3 && p->fireT - now > 0.12f) m = Vector3Scale(forward_dir(p->yaw + 90, 0), sinf(now * 2.3f + b->phase * 9) > 0 ? 3 : -3);
    for (int k = 0; in > 0 && k < NNADE; k++) if (FIRE(areas[k].type) && area_on(&areas[k], now) && hypotf(areas[k].p.x - b->p.x, areas[k].p.z - b->p.z) < areas[k].r + 0.3f) m = Vector3Scale(Vector3Normalize((Vector3){b->p.x - areas[k].p.x + 0.01f, 0, b->p.z - areas[k].p.z}), 4.5f);
    for (int k = 0; k < 10; k++) { Vector3 o = tac_feet(k); float l = hypotf(o.x - b->p.x, o.z - b->p.z), far = k == ME ? 1.3f : 0.9f; if (k != i && pl[k].up && l < far) m = Vector3Add(m, Vector3Scale((Vector3){b->p.x - o.x + 0.01f * (i - k), 0, b->p.z - o.z}, 1.5f / fmaxf(l, 0.1f))); }
    p->push = Vector3Lerp(p->push, m, 1 - expf(-dt * 12));
    Vector3 q = Vector3Add(b->p, Vector3Scale(p->push, dt));
    if (navD[NAV_ATK][nav_cell(q.x, q.z)] != 65535 && nav_link(nav_cell(b->p.x, b->p.z), nav_cell(q.x, q.z))) bot_step(b, q.x, q.z, dt);
}

// ---------- grenades ----------
static float lob_worth(int t, const Nade *g) { // how good it is for it to go off there. Over a site: what it does to the places that guard the way in
    if (lob[t].site < 0) { float d = Vector3Distance(g->p, lob[t].to); return (g->type == 1 ? 9 : 4.5f) - d - (g->type == 1 && !clear_line(g->p, lob[t].to) ? 20 : 0); }
    const SiteDef *d = &MD->v->st[lob[t].site];
    Vector3 in = lob[t].to, at = {g->p.x, in.y, g->p.z};
    float n = 0;
    for (int k = 0; k < d->n; k++) {
        Vector3 s = up_eye(spot_at(d->a + k)), v = Vector3Subtract(s, in);
        float u = Clamp(Vector3DotProduct(Vector3Subtract(at, in), v) / fmaxf(Vector3DotProduct(v, v), 1), 0, 1);
        if (Vector3Distance(s, in) > 32 || (g->type != 1 && !clear_line(s, in))) continue;
        if (g->type == 1) n += Vector3Distance(s, g->p) < 26 && clear_line(g->p, s); // a flash they look at
        else if (g->type == 2) n += u > 0.1f && u < 0.95f && Vector3Distance(at, Vector3Add(in, Vector3Scale(v, u))) < 2.6f; // smoke on their line
        else n += Vector3Distance(s, at) < (g->type ? 2.2f : 3.5f);
    }
    return n - 0.5f;
}
static int lob_ask(int i, int type, Vector3 to, int site) { // one throw at a time for each team. site -1: at that point, else over the site, to is the way in
    int t = TEAM(i);
    if (lob[t].who >= 0 || pl[i].hum || !pl[i].nade[type] || pl[i].miss >> type & 1 || bots[i].hp <= 0 || bots[i].seen || (site < 0 && Vector3Distance(pl[i].eye, to) > 20)) return 0;
    lob[t].who = i, lob[t].type = type, lob[t].to = to, lob[t].site = site, lob[t].k = 0, lob[t].best = 0;
    return 1;
}
static void lob_tick(int t, float now) { // two tries a frame out of 70, half of them soft ones, then the best one flies
    int i = lob[t].who;
    if (i < 0) return;
    if (bots[i].hp <= 0 || bots[i].seen) { lob[t].who = -1; return; }
    Vector3 h = pl[i].eye, to = lob[t].to;
    if (lob[t].site >= 0) { Rectangle z = site_rc(lob[t].site); to = (Vector3){z.x + z.width / 2, 0, z.y + z.height / 2}; }
    float yw = atan2f(to.x - h.x, h.z - to.z) * RAD2DEG;
    int go = lob[t].k >= 70;
    for (int n = 0; n < (go ? 1 : 2); n++, lob[t].k++) {
        float y = go ? lob[t].by : yw + (lob[t].k % 7 - 3) * (lob[t].site < 0 ? 8 : 15), p = go ? lob[t].bp : lob[t].k / 7 % 5 * 16 - 12, s = go ? lob[t].bs : lob[t].k < 35 ? 1 : 0.5f;
        Nade g = nade_from(h, (Vector3){0}, y, p, s, nade_kind(lob[t].type, t), now);
        g.by = i;
        if (go) {
            if (lob[t].best > 0) nades[nadeIdx++ % NNADE] = g, pl[i].thr = g, pl[i].nThrow++, pl[i].nade[lob[t].type] = 0, pl[i].yaw = y, pl[i].tossT = now, pl[i].toss = g.type, play_at(sWhoosh, h);
            else pl[i].miss |= 1 << lob[t].type; // no good throw from here
            lob[t].who = -1;
            return;
        }
        while (!nade_step(&g)) {}
        float w = lob_worth(t, &g);
        if (w > lob[t].best) lob[t].best = w, lob[t].by = y, lob[t].bp = p, lob[t].bs = s;
    }
}

// ---------- the teams ----------
static void tac_flee(int t) { // seconds left and nobody at it: out of its reach
    for (int i = 0; i < ME; i++) {
        if (!BOTUP(i, t) || tac.who == i || Vector3Distance(tac_feet(i), bombP) > BLOW_R + 1 || pl[i].goT == -bombT) continue;
        Vector3 best = bots[i].p;
        float bl = 1e9f;
        nav_to(i, best.x, best.z);
        for (int k = 0; k < NSPOTS; k++) { Vector3 p = spot_at(k); float l = steps_m(i, p); if (l < bl && Vector3Distance(p, bombP) > BLOW_R + 2) bl = l, best = p; }
        tac_send(i, best, 0), pl[i].goT = -bombT, pl[i].hold = up_eye(bombP);
    }
}
static int tac_heat(int t, int s, float now) { // how many of the others team t saw round site s in the last seconds
    int n = 0;
    for (int k = 0; k < 10; k++) n += TEAM(k) != t && pl[k].up && now - pl[k].seenT < 7 && steps_m(NAV_S(s), pl[k].at) < 32;
    return n;
}
static void tac_attack(int t, float now) { // st 0: walk up, 1: grenades, 2: in, plant, 3: hold the bomb
    typeof(side[0]) *a = &side[t];
    int up = 0, here = 0, near = -1;
    for (int i = 0; i < ME; i++) if (BOTUP(i, t)) {
        up++, here += THERE(i) && !bots[i].seen;
        if (tac.carry < 0 && !bombT && !bots[i].seen && (near < 0 || steps_m(NAV_BOMB, bots[i].p) < steps_m(NAV_BOMB, bots[near].p))) near = i;
    }
    if (near >= 0 && pl[near].goT != tac.dropT) pl[near].goT = tac.dropT, tac_send(near, bombP, 0); // somebody has to fetch it
    Rectangle z = site_rc(a->site);
    if (a->st == 0 && up && (here == up || now >= a->go || (here >= 2 && here >= up - 1 && now > tac.live + (VAL && nbar ? 14 : 25)))) a->st = 1, a->go = now + 4;
    else if (a->st == 1 && lob[t].who < 0) {
        for (int o = 0; o < 4 && now < a->go && now >= a->util; o++) for (int i = 0; i < ME; i++) if (TEAM(i) == t && lob_ask(i, (int[]){1, 2, 3, 0}[o], up_eye(on_floor(way[a->site].in[pl[i].job])), a->site)) { a->util = now + 0.35f; return; }
        if (now < a->util + 0.9f) return; // let them go off
        a->st = 2, a->go = now;
        for (int i = 0; i < ME && !t; i++) if (TEAM(i) == t && pl[i].up && i != tac.carry) { tac_say(i, TextFormat("Go %c, go!", 'A' + a->site), now); break; }
        for (int i = 0; i < ME; i++) if (BOTUP(i, t) && i != near) {
            Vector2 c = {z.x + z.width * (0.2f + 0.6f * frand()), z.y + z.height * (0.2f + 0.6f * frand())};
            if (i == tac.carry) tac_send(i, on_floor(c), 0); else tac_guard(i, a->site, pl[i].job, 0);
            pl[i].hold = tac_watch(on_floor(bots[i].wp[0]), NAV_DEF);
        }
    } else if (a->st == 2 && tac.carry >= 0 && tac.carry != ME && !pl[tac.carry].hum) { // the carrier: to the site, and again if it went for a dropped bomb first
        Bot *b = &bots[tac.carry];
        if (THERE(tac.carry) && !CheckCollisionPointRec((Vector2){b->p.x, b->p.z}, (Rectangle){z.x - 0.5f, z.y - 0.5f, z.width + 1, z.height + 1})) tac_send(tac.carry, on_floor((Vector2){z.x + z.width * (0.2f + 0.6f * frand()), z.y + z.height * (0.2f + 0.6f * frand())}), 0);
    }
    if (bombT && a->st < 3) { // spread round it, each with the bomb in view, looking to where they will come from
        a->st = 3;
        for (int i = 0; i < ME; i++) if (BOTUP(i, t)) {
            Vector3 best = bots[i].p, bomb = {bombP.x, bombP.y + 0.6f, bombP.z};
            float bs = -1e9f;
            for (int k = 0; k < NSPOTS; k++) {
                Vector3 p = spot_at(k);
                float l = steps_m(NAV_BOMB, p), sc = 6 * frand() - (l < 5 ? 8 : 0) + 8 * clear_line(up_eye(p), bomb);
                for (int j = 0; j < i; j++) if (TEAM(j) == t && bots[j].hp > 0 && hypotf(bots[j].wp[0].x - p.x, bots[j].wp[0].y - p.z) < 3) sc -= 12;
                if (l < 24 && sc > bs) bs = sc, best = p;
            }
            tac_send(i, best, 0), pl[i].post = 1, pl[i].hold = tac_watch(on_floor(bots[i].wp[0]), NAV_DEF), pl[i].goT = 0;
        }
    }
    if (bombT && BLAST - (now - bombT) < 5.5f && tac.who < 0) tac_flee(t);
    else if (a->st == 3 && tac.who >= 0 && TEAM(tac.who) != t) for (int i = 0; i < ME; i++) if (BOTUP(i, t) && !bots[i].seen) { // they hear the defuse
        pl[i].look = pl[tac.who].eye, pl[i].lookT = now + 1;
        if (!tac.los[i][tac.who] && pl[i].goT != bombT) pl[i].goT = bombT, tac_send(i, bombP, 0);
    }
}
static void tac_defend(int t, float now) { // st 0: hold the sites, help where they come. After the plant 1: walk up out of its sight, 2: grenades, 3: take it back
    typeof(side[0]) *a = &side[t];
    int up = 0, set = 0, foes = tac_alive(!t);
    float far = 0;
    for (int i = 0; i < ME; i++) if (BOTUP(i, t)) up++, set += pl[i].job < 0 || bots[i].seen, far = fmaxf(far, bombT ? steps_m(NAV_BOMB, bots[i].p) / (4.9f * WS) : 0);
    if (!up) return;
    if (!bombT) {
        int hot = a->site, n = 0;
        for (int s = 0; s < NSITE; s++) { int h = tac_heat(t, s, now) + 2 * (side[!t].st > 0 && side[!t].site == s) + 2 * (tac.carry >= 0 && now - pl[tac.carry].seenT < 7 && steps_m(NAV_S(s), pl[tac.carry].at) < 40); if (h > n) n = h, hot = s; } // seen there, heard (grenades and your running), or the bomb on somebody's back
        if (!n) return;
        a->site = hot;
        for (int i = 0; i < ME; i++) {
            Plr *p = &pl[i];
            if (!BOTUP(i, t) || bots[i].seen) continue;
            int foe = -1, w = 0, left = 0;
            for (int k = 0; k < 10; k++) if (TEAM(k) != t && pl[k].up && now - pl[k].seenT < 2 && (foe < 0 || Vector3Distance(pl[k].at, bots[i].p) < Vector3Distance(pl[foe].at, bots[i].p))) foe = k;
            for (int k = 1; k < way[hot].n && foe >= 0; k++) if (hypotf(way[hot].in[k].x - pl[foe].at.x, way[hot].in[k].y - pl[foe].at.z) < hypotf(way[hot].in[w].x - pl[foe].at.x, way[hot].in[w].y - pl[foe].at.z)) w = k;
            if (p->job == hot) { // fire and smoke into the way they take
                if (foe >= 0 && now >= a->util && THERE(i)) for (int k = 0; k < 4; k++) if (lob_ask(i, (int[]){3, 2, 0, 1}[k], k < 2 ? on_floor(way[hot].in[w]) : up_eye(pl[foe].at), -1)) { a->util = now + 3; break; }
                continue;
            }
            for (int k = 0; k < ME; k++) left += k != i && BOTUP(k, t) && pl[k].job == p->job;
            if (n < 2 || (!left && n < 3)) continue; // one stays, until it is clear where they all are
            if (p->goT <= 0) p->goT = now + 0.4f + 1.2f * frand();
            else if (now >= p->goT) tac_guard(i, hot, w, 0);
        }
        return;
    }
    float left = BLAST - (now - bombT), need = far + DEFUSE_T + 1.5f;
    if (left < DEFUSE_T && tac.who < 0) { tac_flee(t); return; }
    if (a->st == 0) {
        a->st = 1, a->go = now + 15;
        for (int i = 0; i < ME; i++) if (BOTUP(i, t)) pl[i].job = pl[i].miss = 0, tac_send(i, bombP, 0), pl[i].hold = up_eye(bombP);
    } else if (a->st == 1) {
        for (int i = 0; i < ME; i++) if (BOTUP(i, t) && pl[i].job >= 0 && !bots[i].seen) { // stops where one more step would show it
            Bot *b = &bots[i];
            Vector2 g = nav_next(i, b->p.x, b->p.z), d = Vector2Normalize((Vector2){g.x - b->p.x, g.y - b->p.z});
            if (THERE(i) || steps_m(NAV_BOMB, b->p) < 7 || (steps_m(NAV_BOMB, b->p) < 40 && clear_line((Vector3){b->p.x + 1.4f * d.x, b->p.y + EYE, b->p.z + 1.4f * d.y}, up_eye(bombP)))) b->walk = 0, pl[i].job = -1, pl[i].hold = up_eye(bombP);
        }
        if (!foes || set == up || now >= a->go || left < need) a->st = 2, a->go = now + (foes && left > need + 1.5f ? 1.6f : 0);
    } else if (a->st == 2) {
        for (int k = 0; k < 3 && now < a->go && lob[t].who < 0 && now >= a->util; k++) for (int i = 0; i < ME; i++) if (TEAM(i) == t && lob_ask(i, (int[]){1, 2, 0}[k], up_eye(bombP), -1)) { a->util = now + 0.5f; break; }
        if (now < a->go || lob[t].who >= 0) return;
        a->st = 3;
        for (int i = 0; i < ME; i++) if (BOTUP(i, t)) {
            pl[i].hold = tac_watch(bombP, NAV_ATK), pl[i].job = 0;
            bots[i].walk = 0;
        }
    } else for (int i = 0; i < ME; i++) { // one defuses, the others cover it; the next one takes over
        if (!BOTUP(i, t) || bots[i].seen || tac.who == i) continue;
        if (tac.who >= 0) { if (Vector3Distance(bots[i].p, bombP) < 6) bots[i].walk = 0; }
        else if (!bots[i].walk && steps_m(NAV_BOMB, bots[i].p) / (4.9f * WS) + DEFUSE_T < left) tac_send(i, bombP, 0); // too late: it stays away and keeps its gun
    }
}
static int tac_work(int who, float secs, float dt) { // planting or defusing; stopping loses it, in the Valorant style half a defuse stays done
    if (tac.who != who) tac.who = who, tac.prog = VAL && bombT && tac.half ? 0.5f : 0;
    tac.on = 1, tac.prog += dt / secs;
    if (VAL && bombT && tac.prog >= 0.5f) tac.half = 1;
    return tac.prog >= 1;
}
static void tac_beep(float now) {
    float left = BLAST - (now - bombT);
    if (now >= tac.beep) tac.beep = now + (left > 20 ? 1 : left > 10 ? 0.5f : left > 5 ? 0.25f : 0.12f), snd_put(fxS[FX_BEEP], &bombP, 1, 1, 16, 0.6f);
}
static void tac_boom(float now) {
    snd_put(fxS[FX_BOOM], &bombP, 1.8f, 0.7f, 45, 1), boomT = now, boomP = bombP;
    for (int k = 0; k < 3; k++) burst(Vector3Add(bombP, (Vector3){0, 1 + k, 0}), (Color){255, 160, 60, 255}, 40, 12);
    for (int i = 0; i < 10 && !GUEST; i++) { float r = Vector3Distance(tac_feet(i), bombP); if (r < BLOW_R) tac_hurt(i, (int)(400 * (1 - r / BLOW_R)), 0, i, 7, bombP, now); }
}
static void tac_bomb(float now, float dt) {
    pl[ME].use = pl[ME].up && BDOWN(B_USE) && hspeed() < 0.5f && !airborne;
    tac.on = 0;
    if (!bombT) {
        int c = tac.carry, done = 0;
        if (c < 0) for (int i = 0; i < 10; i++) if (TEAM(i) == tac.atk && pl[i].up && Vector3Distance(tac_feet(i), bombP) < 1.4f) { // walked over it
            tac.carry = i;
            if (i == ME) msg = "You have the bomb", msgT = now; else if (!pl[i].hum && side[tac.atk].st < 2) tac_send(i, up_eye(on_floor(way[side[tac.atk].site].out[pl[i].job])), 0);
            break;
        }
        if (c >= 0 && pl[c].use) { // a person: only on a site
            Vector3 f = tac_feet(c);
            for (int s = 0; s < NSITE; s++) if (CheckCollisionPointRec((Vector2){f.x, f.z}, site_rc(s))) { done = tac_work(c, PLANT_T, dt); break; }
        } else if (c >= 0 && c != ME && !pl[c].hum && side[tac.atk].st == 2 && THERE(c) && !bots[c].seen) {
            Rectangle z = site_rc(side[tac.atk].site);
            if (CheckCollisionPointRec((Vector2){bots[c].p.x, bots[c].p.z}, (Rectangle){z.x - 0.5f, z.y - 0.5f, z.width + 1, z.height + 1})) done = tac_work(c, PLANT_T, dt);
        }
        if (done) {
            Vector3 at = tac_feet(c);
            bombT = tac.beep = now, tac.carry = tac.who = -1, tac.prog = tac.half = 0, bombP = (Vector3){at.x, at.y + 0.05f, at.z}, nav_to(NAV_BOMB, at.x, at.z);
            if (!VAL) tac_pay(c, 300);
            msg = "Bomb planted", msgT = now;
            for (int i = 0; i < ME; i++) if (!TEAM(i) && pl[i].up) { tac_say(i, TextFormat("Bomb is down, %s", place(at)), now); break; }
        }
    } else {
        int d = -1;
        for (int i = 0; i < 10 && d < 0; i++) if (TEAM(i) != tac.atk && pl[i].use && pl[i].up && Vector3Distance(tac_feet(i), bombP) < 1.8f && (tac.who < 0 || tac.who == i)) d = i;
        for (int i = 0; i < ME && d < 0; i++) if (TEAM(i) != tac.atk && bots[i].hp > 0 && side[!tac.atk].st == 3 && !bots[i].seen && bots[i].walk && Vector3Distance(bots[i].p, bombP) < 1.8f && (tac.who < 0 || tac.who == i || !pl[tac.who].up)) bots[i].iwp = bots[i].nwp, d = i;
        if (d >= 0 && tac_work(d, DEFUSE_T, dt)) { tac_over(0, "Bomb defused", 1, now); if (d == ME) score += 500; return; }
        float left = BLAST - (now - bombT);
        tac_beep(now);
        if (left <= 0) {
            tac_boom(now), tac_over(1, "The bomb went off", 1, now), bombT = 0;
            return;
        }
    }
    if (!tac.on) tac.who = -1, tac.prog = 0;
}
static void tac_lay(int i, int g, float now) { // in front of player i. g: a gun, -1 the bomb
    Vector3 p = tac_feet(i), e = up_eye(p), f = forward_dir(i == ME ? yaw : pl[i].yaw, 0);
    p = Vector3Add(p, Vector3Scale(f, Clamp(map_hit((Ray){e, f}) - 0.5f, 0, 2.4f)));
    p.y = top_at(p.x, p.z, p.y + 0.5f, 1);
    if (g >= 0) drops[dropN++ % 12] = (typeof(drops[0])){p, g, now};
    else if (tac.carry == i) tac.carry = -1, tac.dropT = now, bombP = (Vector3){p.x, p.y + 0.05f, p.z}, nav_to(NAV_BOMB, p.x, p.z);
}
static void tac_drop(float now) { // the gun in your hand; with the knife out the bomb
    if (!pl[ME].up || tac.who == ME || mt.over) return;
    int g = wep == 2 && tac.carry == ME ? -1 : wep == 1 && ownPist ? 1 + 8 * ownPist : wep == PRIM ? ownGun : -2;
    if (g < -1) { play(fxS[FX_NO]); return; }
    ev_add(EV_LAY, g < 0 ? 255 : g, 0);
    if (!GUEST) tac_lay(ME, g, now);
    play(fxS[FX_EQUIP]);
    if (g < 0) return;
    Kit k = my_kit();
    kit_lose(&k, g), kit_use(&k), wep = 1;
    drawT = now, reloadT = scope = 0, ammo[wep] = mag(wep);
}
static void tac_give(int i, int g, float now) { // somebody bought it for player i: a bot has it at once, a person finds it at their feet
    if (!pl[i].hum && i != ME) { pl[i].gun = g, pl[i].ask = 0, pl[i].shots = 0; return; }
    drops[dropN++ % 12] = (typeof(drops[0])){tac_feet(i), g, now};
}
static void tac_help(float now) { // buy phase: a bot with money buys for the people who ask
    for (int i = 0; i < 10; i++) {
        int g = (i == ME ? tac.ask : pl[i].ask) - 1;
        if ((i != ME && !pl[i].hum) || !pl[i].up || g < 0 || pl[i].given || !gun_ok(g)) continue;
        for (int k = 0; k < ME && !pl[i].given; k++) if (BOTUP(k, TEAM(i)) && pl[k].money >= gun_price(g)) pl[k].money -= gun_price(g), pl[i].given = 1, tac_give(i, g, now), i == ME ? tac_say(k, TextFormat("%s for you", gun_name(g)), now) : (void)0;
    }
}
static void tac_treat(int i, float now) { // you buy the gun mate i asks for
    int g = pl[i].ask - 1;
    if (g < 0 || money < gun_price(g)) { play(fxS[FX_NO]); return; }
    money -= gun_price(g), pl[i].ask = 0, pl[i].given = 1, play(fxS[FX_TICK]);
    ev_add(EV_TREAT, idOf[i], g);
    if (!GUEST) tac_give(i, g, now);
}
static void tac_guns(float now) { // weapons on the ground: Use swaps, a bot with only a pistol takes one it walks over
    tac.pick = -1;
    for (int k = 0; k < 12; k++) {
        if (!drops[k].t) continue;
        if (pl[ME].up && Vector3Distance(pos, drops[k].p) < 1.6f && ((drops[k].gun & 7) == 1 ? drops[k].gun >> 3 != ownPist : drops[k].gun != ownGun)) tac.pick = k;
        for (int i = 0; i < ME && drops[k].t && !GUEST; i++) if (bots[i].hp > 0 && !pl[i].hum && Vector3Distance(bots[i].p, drops[k].p) < 1.2f && (pl[i].gun == 1 || (!VAL && pl[i].gun == 9 && (drops[k].gun & 7) != 1) || (VAL && (drops[k].gun & 7) != 3 && gun_price(drops[k].gun) > gun_price(pl[i].gun) + 600))) { int had = pl[i].gun; pl[i].gun = drops[k].gun, pl[i].shots = 0, drops[k].gun = had, drops[k].t = had == 1 ? 0 : now; }
    }
    if (tac.pick < 0 || tac.who == ME || (!BPRESS(B_USE) && drops[tac.pick].gun != tac.ask - 1)) return; // what you asked for you take at once
    int g = drops[tac.pick].gun, had = (g & 7) == 1 ? ownPist ? 1 + 8 * ownPist : -1 : ownGun;
    if (g == tac.ask - 1) tac.ask = 0;
    drops[tac.pick] = (typeof(drops[0])){pos, had, had < 0 ? 0 : now}, own_gun(g), ev_add(EV_TAKE, tac.pick, g);
    lastWep = SLOT2, wep = g & 7, drawT = now, reloadT = scope = 0, ammo[wep] = mag(wep), play_me(fxS[FX_EQUIP], 1, 1);
}
static void tac_next(float now) { site_reset(), tac_shift(now - roundT), msgT += now - roundT, roundT = now; } // tests have their own clock
static Body tac_body(int i, float now);
static void tac_watch_mate(float now, Vector3 *eye) { // you are out: watch a mate until the round ends
    if (!deadUntil) { tac.spec = -1; return; }
    deadUntil = now + 99;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && now - deathT > 0.8f) { if (now < tac.specT) tac.specT = now; else tac.spec = (tac.spec + 1) % 4; }
    if (now >= tac.specT) for (int k = 0; k < 4; k++) { // the same one again if it still stands
        int i = ((tac.spec < 0 ? 0 : tac.spec) + k) % 4;
        if (bots[i].hp <= 0) { if (k == 3) tac.spec = -1, php = 0; continue; }
        int g = AFAR(i) ? opp[i].wep : tac_body(i, now).wep;
        tac.spec = i;
        pos = bots[i].p, vel = pl[i].v, yaw = pl[i].yaw, pitch = pl[i].pitch, wep = g & 7, gk[wep] = g >> 3, nadeType = wep == 5 ? NSLOT(g >> 3) : nadeType, ammo[wep] = mag(wep), php = bots[i].hp, parmor = pl[i].armor, duck = stepLag = scope = 0, *eye = pl[i].eye;
        break;
    }
}
static void tac_tick(float now, float dt, Vector3 *eye) {
    if (GUEST) mt.done = 0; // when it goes on is up to the host
    else if (mt.over && now >= mt.over) {
        mt.over = 0, deadUntil = 0;
        if ((mt.you >= WINS || mt.them >= WINS) && (WINS == 5 || abs(mt.you - mt.them) > 1)) mt.done = 1; else tac_next(now);
        *eye = up_eye(pos);
        return;
    }
    pl[ME].up = !deadUntil && php > 0;
    if (tac.bars && now >= tac.live) tac.bars = 0, play(fxS[FX_GO]); // the barriers fall
    if (!tac.worth[0] && now >= tac.live) for (int i = 0; i < 10; i++) tac.worth[TEAM(i)] += 800 + (VAL ? gun_price(i == ME ? MY_GUN : pl[i].gun) : 0) + 20 * (i == ME ? parmor : pl[i].armor);
    if (PREP && pl[ME].up && bar_stop(&pos, tac.atk)) eye->x = pos.x, eye->z = pos.z;
    if (pl[ME].up) pl[ME].eye = *eye, pl[ME].v = vel, pl[ME].yaw = yaw, tac.steps = moveFrac > 0.6f && !airborne ? tac.steps + dt : 0;
    if (tac.steps > 0.4f && !GUEST) tac.steps = 0, tac_run(ME, now);
    if (BPRESS(B_DROP) && !buyOpen) tac_drop(now);
    if (!GUEST && VAL && PREP) tac_help(now);
    if (shotCnt != tac.shots) tac.shots = shotCnt, tac_noise(ME, 22 * WS, now);
    static int turn;
    turn = (turn + 1) % 3;
    for (int k = 0; k < 25; k++) if (k % 3 == turn) { // a third of the lines a frame; nobody makes out a head beyond 75 m
        int a = k / 5 == 4 ? ME : k / 5, b = 4 + k % 5;
        tac.los[a][b] = tac.los[b][a] = pl[a].up && pl[b].up && Vector3Distance(pl[a].eye, pl[b].eye) < 75 && bot_sees(pl[a].eye, pl[b].eye);
        for (int q = 0; q < 2 && !PREP; q++) { int x = q ? b : a, y = q ? a : b; if ((x == ME || pl[x].hum || (GUEST && !q)) && tac_spots(x, y, now)) pl[y].at = tac_feet(y), pl[y].seenT = now; } // what people see, their team knows. Bots: tac_bot
    }
    for (int i = 0; i < ME; i++) {
        pl[i].up = bots[i].hp > 0;
        if (AFAR(i)) { Opp *o = &opp[i]; pl[i].eye = bot_head(&bots[i], now), pl[i].yaw = o->yaw, pl[i].pitch = o->pitch, pl[i].v = o->vel, pl[i].v.y = 0; if (!GUEST && pl[i].up && Vector3Length(pl[i].v) > 3.4f * WS && now - pl[i].fireT > 0.4f) pl[i].fireT = now, tac_run(i, now); continue; } // fireT: a person's last loud step
        if (!pl[i].up) continue;
        Vector3 was = pl[i].eye, e = up_eye(bots[i].p);
        if (dt > 0 && Vector3Distance(was, e) < 2) pl[i].v = Vector3Lerp(pl[i].v, Vector3Scale(Vector3Subtract(e, was), 1 / dt), Clamp(dt * 30, 0, 1)), pl[i].v.y = 0;
        pl[i].eye = e, tac_bot(i, now, dt);
    }
    if (GUEST) { tac_guns(now); if (bombT) tac_beep(now); pl[ME].use = pl[ME].up && BDOWN(B_USE) && hspeed() < 0.5f && !airborne; }
    else if (now < tac.live) tac_guns(now);
    else {
        for (int t = 0; t < 2; t++) {
            lob_tick(t, now);
            if (now >= side[t].think && !mt.over) side[t].think = now + 0.2f, t == tac.atk ? tac_attack(t, now) : tac_defend(t, now);
        }
        if (!mt.over) tac_bomb(now, dt);
        tac_guns(now);
        int a = tac_alive(tac.atk), d = tac_alive(!tac.atk);
        if (!d) tac_over(1, tac.atk ? "Your team is down" : "They are all down", 0, now);
        else if (!a && !bombT) tac_over(0, tac.atk ? "They are all down" : "Your team is down", 0, now);
        else if (!bombT && now - tac.live > ROUND_T) tac_over(0, "Out of time", 0, now);
    }
    tac_watch_mate(now, eye);
}
static void bars_draw(float now, Vector3 eye) { // solid walls of light, nobody to be seen through them, bands running up; they fade when the round starts
    float a = VAL ? Clamp(1 - (now - tac.live) / 0.7f, 0, 1) : 0;
    if (a <= 0) return;
    sprites(1, 0), rlSetTexture(0);
    for (int pass = 0; pass < 2; pass++) { // the walls write depth, so a farther one does not shine through; then the bands and the upper edge
        if (!pass) rlEnableDepthMask();
        rlBegin(RL_QUADS);
        for (int i = 0; i < nbar; i++) {
            float d = Vector2Distance(Vector2Scale(Vector2Add(bars[i].a, bars[i].b), 0.5f), (Vector2){eye.x, eye.z}), k = a * Clamp(1.25f - d / 90, 0, 1), h = 4.5f * (0.3f + 0.7f * a);
            Color c = bars[i].def == tac.atk ? C_ACCENT : C_RED;
            for (int e = 0; e < 3; e++) {
                Vector2 p = e ? e == 1 ? bars[i].a : bars[i].b : bars[i].w[0], q = e ? e == 1 ? bars[i].b : bars[i].w[1] : bars[i].a, o = Vector2Normalize(Vector2Subtract(q, p)), n = {-o.y, o.x};
                if (pass) n = Vector2Scale(n, (eye.x - p.x) * n.x + (eye.z - p.y) * n.y > 0 ? 0.03f : -0.03f), p = Vector2Add(p, n), q = Vector2Add(q, n); // just in front
                for (int b = pass ? 0 : -1; b < (pass ? 6 : 0); b++) {
                    float u = b < 0 || b == 5 ? 0 : fmodf(b * 0.2f + now * 0.06f, 1), y0 = bars[i].y + (b < 0 ? 0 : b == 5 ? h - 0.05f : u * h), y1 = b < 0 ? bars[i].y + h : y0 + 0.07f;
                    Color lo = b < 0 ? Fade(ColorLerp(c, (Color){22, 30, 48, 255}, 0.45f), a) : Fade(ColorLerp(c, WHITE, 0.35f), k * 0.6f * (1 - u)), hi = b < 0 ? Fade(ColorLerp(c, (Color){22, 30, 48, 255}, 0.75f), a) : lo;
                    rlColor4ub(lo.r, lo.g, lo.b, lo.a), rlVertex3f(p.x, y0, p.y), rlVertex3f(q.x, y0, q.y);
                    rlColor4ub(hi.r, hi.g, hi.b, hi.a), rlVertex3f(q.x, y1, q.y), rlVertex3f(p.x, y1, p.y);
                }
            }
        }
        rlEnd(), rlDrawRenderBatchActive(), rlDisableDepthMask();
    }
    sprites(0, 0);
}
static Body tac_body(int i, float now) {
    Bot *b = &bots[i];
    float u = 1 - (pl[i].loadT - now) / BG[pl[i].gun].load;
    int t = TEAM(i), aim = lob[t].who == i, toss = aim || (pl[i].tossT && now - pl[i].tossT < 0.5f && b->shotT < pl[i].tossT); // the grenade comes out while the throw is worked out
    return (Body){b->p, pl[i].v, pl[i].eye, pl[i].yaw, pl[i].pitch, tac.who == i ? 1 : 0, b->walk ? b->ph : now * 2 + b->phase, toss ? 5 + 8 * (aim ? nade_kind(lob[t].type, t) : pl[i].toss) : pl[i].gun, 0, -1, WHITE, WHITE, .rel = u > 0 && u < 1 ? u : 0, .throwT = pl[i].tossT};
}

static int tac_test(void) { // every big map: ways into the sites, room for ten. Three rounds played out, the last one with nobody seeing anybody: a plant and a defuse. Half time, money, a dropped bomb, watching a mate, the end
    int ok = 1, lv = S.botLevel, plants = 0, blocked = 0, thrown = nadeIdx;
    float now = 5, dt = 1 / 30.0f;
    Vector3 eye;
    S.mode = TAC, S.botLevel = 1, deadUntil = 0;
    for (S.siteMap = NMAPS - 1; S.siteMap >= 0; S.siteMap--) {
        memset(&mt, 0, sizeof mt), doors_reset(), money = 800, tac_next(now);
        for (int a = 0; a < 10; a++) for (int b = 0; b < a; b++) CK(TEAM(a) != TEAM(b) || Vector3Distance(tac_feet(a), tac_feet(b)) > 1.5f);
        for (int s = 0; s < NSITE; s++) CK(way[s].n && steps_m(NAV_S(s), tac_spawn(1)) < 250 && steps_m(NAV_S(s), tac_spawn(0)) < 250);
        bars_find(), CK(nbar >= 4); // the buy phase: every map can be closed, and nobody gets out
        for (int i = 0; i < nbar; i++) CK(Vector2Distance(bars[i].a, bars[i].w[0]) < 9 && Vector2Distance(bars[i].b, bars[i].w[1]) < 9); // and nobody looks past an end
        for (int i = 0; i < nbar; i++) {
            Vector2 m = Vector2Add(Vector2Scale(Vector2Add(bars[i].a, bars[i].b), 0.5f), Vector2Scale(bars[i].n, 0.5f));
            Vector3 p = {m.x, 0, m.y};
            CK(bar_stop(&p, bars[i].def) && Vector2DotProduct(Vector2Subtract((Vector2){p.x, p.z}, bars[i].a), bars[i].n) < -0.4f);
        }
    }
    S.siteMap = M_ASCENT, memset(&mt, 0, sizeof mt), doors_reset(), money = 800, php = 100, tac_next(now);
    int atk = tac.atk, c = atk ? 5 : 1, foe = atk ? 1 : 5, jumpy = 0, loads = 0;
    Vector3 p0[ME] = {0}, v0[ME] = {0};
    while (mt.you + mt.them < 3 && now < 900) { // you stand at your start all the time
        int was = bombT > 0;
        for (int i = 0; mt.you + mt.them == 2 && !mt.over && i < ME; i++) bots[i].blindT = now + 9, tac.carry = tac.carry == ME ? 0 : tac.carry;
        now += dt, eye = up_eye(pos), tac_tick(now, dt, &eye), bots_tick(now, dt, eye), nades_tick(now, eye), plants += bombT && !was;
        for (int i = 0; i < ME; i++) CK(isfinite(bots[i].p.x + bots[i].p.y + bots[i].p.z + pl[i].yaw)), loads += pl[i].loadT > now, CK(pl[i].shots < BG[pl[i].gun].mag), blocked += bots[i].hp > 0 && bots[i].iwp < bots[i].nwp && navH[nav_cell(bots[i].p.x, bots[i].p.z)] < 0;
        for (int i = 0; i < ME; i++) {
            Vector3 v = Vector3Scale(Vector3Subtract(bots[i].p, p0[i]), 1 / dt);
            v.y = 0, jumpy += bots[i].hp > 0 && Vector3Length(v) < 9 && Vector3Distance(v, v0[i]) > 2.5f, p0[i] = bots[i].p, v0[i] = v;
        }
    }
    CK(loads > 0); // they run dry and reload
    // blocked: stuck on the way. Standing right against a wall is fine. jumpy: at another speed from one step to the next, not sped up or slowed down
    if (mt.you + mt.them != 3 || !plants || strcmp(mt.why, "Bomb defused") || nadeIdx == thrown || blocked > 60 || jumpy > 150 || tac.atk != atk) printf("5v5: %d:%d %s, plants %d grenades %d blocked %d jumpy %d\n", mt.you, mt.them, mt.why, plants, nadeIdx - thrown, blocked, jumpy), ok = 0;
    deadUntil = 0, php = 100, mt.you = mt.them = HALF / 2, mt.over = now, money = 5000, tac_tick(now, dt, &eye);
    CK(tac.atk != atk && money == 800 && gun_price(pl[2].gun) <= 800 && pl[2].money <= 800 && ownGun < 0), tac.live = now;
    tac.carry = foe, tac_tick(now, dt, &eye), tac_hurt(foe, 500, 0, c, 0, eye, now), CK(tac.carry == -1 && !pl[foe].up && pl[c].k && Vector3Distance(bombP, bots[foe].p) < 0.1f && !pl[foe].armor);
    tac_hurt(ME, 500, 0, 6, 0, eye, now), CK(deadUntil && !pl[ME].up && tac.spec < 0), now += 1.7f + KILLCAM, tac_tick(now, dt, &eye), CK(tac.spec >= 0 && Vector3Distance(pos, bots[tac.spec].p) < 0.1f && php == bots[tac.spec].hp);
    for (int i = 4; i < ME; i++) tac_hurt(i, 500, 0, 0, 0, eye, now); // the others are all down
    tac_tick(now + dt, dt, &eye), CK(mt.you == 7 && mt.over > now && pl[0].k >= 4), tac_tick(mt.over, dt, &eye), CK(!deadUntil && php == 100 && !mt.over);
    mt.you = 13, mt.them = 12, mt.over = now, tac_tick(now, dt, &eye), CK(!mt.done && money == 6000), mt.you = 14, mt.over = now, tac_tick(now, dt, &eye), CK(mt.done);
    // Valorant rules: nobody passes a barrier in the buy phase, a short match ends at 5, damage, calls
    S.style = S.shortM = 1, memset(&mt, 0, sizeof mt), money = 800, php = 100, deadUntil = 0, tac_next(now), CK(tac.bars && WINS == 5);
    Rectangle z = site_rc(1);
    CK(!strcmp(place((Vector3){z.x + z.width / 2, 0, z.y + z.height / 2}), "B Site") && !strcmp(place(tac_spawn(1)), "Attacker Side") && !strcmp(place(tac_spawn(0)), "Defender Side"));
    for (float end = now + 300; !mt.over && now < end;) {
        now += dt, eye = up_eye(pos), tac_tick(now, dt, &eye), bots_tick(now, dt, eye), nades_tick(now, eye);
        for (int i = 0; i < ME && now < tac.live; i++) { Vector3 p = bots[i].p; bar_stop(&p, TEAM(i) != tac.atk), CK(Vector3Distance(p, bots[i].p) < 0.02f); }
        if (now < tac.live - 4 && now > tac.live - 4.1f) tac_ready(now), CK(tac.live - now < 3.01f);
    }
    CK(mt.over && tac.worth[0] >= 4000 && tac.worth[1] >= 4000);
    php = 100, deadUntil = 0, mt.over = now, mt.you = 1, mt.them = 0, tac_tick(now, dt, &eye), CK(!mt.done), tac.live = now;
    for (int i = 4; i < ME; i++) tac_hurt(i, 500, 1, ME, 0, eye, now);
    CK(hurtT[ME][4].dmg >= 100 && hurtT[ME][4].dmg <= 150 && hurtT[ME][4].heads == 1 && pl[ME].sc >= 5 * 100 + 550), tac_tick(now + dt, dt, &eye), CK(mt.you == 2 && !strcmp(tac.call, "ACE") && tac.callBy == ME);
    mt.you = 5, mt.them = 4, mt.over = now, tac_tick(now, dt, &eye), CK(mt.done);
    // the shop: every gun is in every table; dropping, buying for a mate, a mate buying for you, the thousand of a saved round
    for (int i = 0; i < NSHOP; i++) if (SHOP[i].gun >= 0) CK(gun_ok(SHOP[i].gun) && BG[SHOP[i].gun].mag > 0 && VG[vg_of(SHOP[i].gun)].mag > 0);
    memset(&mt, 0, sizeof mt), mt.you = 2, money = 5000, php = 100, deadUntil = 0, tac_next(now), bought = 0;
    buy_item(13, now), CK(ownGun == 0 && money == 2100), tac_drop(now), CK(ownGun < 0 && wep == 1 && !bought && drops[(dropN + 11) % 12].t && !drops[(dropN + 11) % 12].gun && Vector3Distance(drops[(dropN + 11) % 12].p, pos) < 2.6f);
    wep = 2, tac.carry = ME, tac_drop(now), CK(tac.carry < 0 && hypotf(bombP.x - pos.x, bombP.z - pos.z) < 2.6f);
    money = 3000, pl[1].ask = 9, tac_treat(1, now), CK(pl[1].gun == 8 && !pl[1].ask && money == 100);
    pl[2].money = 3500, pl[0].money = pl[1].money = pl[3].money = 0, tac.ask = 9, tac_help(now), CK(pl[2].money == 600 && pl[ME].given), tac.pick = -1, tac_guns(now), CK(ownGun == 8 && !tac.ask && wep == 0);
    for (int i = 0, was = 0; i < 4; i++) { // attackers alive without a plant, then with one; defenders alive after a defuse is no loss, after the bang it is
        int a = i < 2, boom = i & 1, los = a ? tac.atk : !tac.atk, k = los ? 5 : 1;
        if (!a && !boom) continue;
        mt.over = 0, bombT = boom ? now : 0, pl[k].up = 1, pl[k].money = 0, tac.lost[los] = 2, tac_over(!a, "Out of time", 0, now), CK(pl[k].money == (a && boom ? 2900 + 300 : 1000)), was++;
    }
    bombT = 0;
    S.style = S.shortM = 0, parmor = 0, own_none(), memset(said, 0, sizeof said), memset(hurtT, 0, sizeof hurtT), msgT = -9;
    S.botLevel = lv, S.mode = S.siteMap = kills = heads = score = streak = bestStreak = deaths = nfeed = shotsFired = hits = 0, ttkSum = errSum = 0, errN = 0, money = 800, bombT = deadUntil = 0, nadeIdx = 0, wep = 0;
    memset(&mt, 0, sizeof mt), memset(&tac, 0, sizeof tac), memset(pl, 0, sizeof pl), memset(bots, 0, sizeof bots), memset(nades, 0, sizeof nades), memset(areas, 0, sizeof areas), memset(drops, 0, sizeof drops);
    return ok;
}
