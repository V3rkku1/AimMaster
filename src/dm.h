// Deathmatch: every bot for itself. They run to where shooting was heard, look round the next corner on the way, step from side to side in a fight and stop for the shot, and leave to reload
#define DM_ME NBOT // you, in the table and the feed
#define DM_RUN (4.9f * WS)
static struct Dm { float yaw, pitch, duck, seenT, react, fireT, sideT, lookT, loadT, safeT, stuckT, walkT; Vector3 eye, look, at; int tgt, gun, shots, burst, side, stop, crouch, k, d; } dm[NBOT + 1];
static Vector3 dmHot; // the last shots were heard here
static float dmHotT;
static int dm_up(int i) { return i == DM_ME ? !deadUntil && php > 0 : bots[i].hp > 0; }
static int dm_sees(int i, int j, float now) {
    if (j == i || !dm_up(j) || now < (j == DM_ME ? protT : dm[j].safeT) || now < bots[i].blindT) return 0;
    Vector3 d = Vector3Subtract(dm[j].eye, dm[i].eye);
    float l = Vector3Length(d);
    return (l < 3 * WS || dm[i].tgt == j || Vector3DotProduct(forward_dir(dm[i].yaw, 0), d) > 0.35f * l) && bot_sees(dm[i].eye, dm[j].eye);
}
static int dm_order(const void *a, const void *b) { const struct Dm *x = &dm[*(const int *)a], *y = &dm[*(const int *)b]; return x->k != y->k ? y->k - x->k : x->d - y->d; }
static int dm_table(int *o) { // everybody, the best first
    int n = 0;
    dm[DM_ME].k = kills, dm[DM_ME].d = deaths;
    for (int i = 0; i <= NBOT; i++) if (i == DM_ME || bots[i].hp > 0 || bots[i].deadT) o[n++] = i;
    return qsort(o, n, sizeof *o, dm_order), n;
}
static int dm_best(void) { int b = 0; for (int i = 0; i < NBOT; i++) if (dm[i].k > dm[b].k) b = i; return b; }
static void dm_goal(int i, float now) { // where somebody is, rather toward the noise, not where it stands already; hurt: to a health pack
    Bot *b = &bots[i];
    Vector3 to = b->p;
    float best = 1e9f;
    for (int k = 0; k < 6; k++) {
        Vector3 p = spot_rnd();
        float c = (Vector3Distance(p, b->p) < 12 * WS ? 60 : 0) + (now - dmHotT < 8 ? 0.3f * Vector3Distance(p, dmHot) : 0) + frand() * 20, near = 60 * WS;
        for (int j = 0; j <= NBOT; j++) if (j != i && dm_up(j)) near = fminf(near, Vector3Distance(p, j == DM_ME ? pos : bots[j].p));
        c += 1.2f * near;
        if (c < best) best = c, to = p;
    }
    for (int k = 0; VDM && b->hp < 60 && k < NA(packs); k++) if (packs[k].t && Vector3Distance(packs[k].p, b->p) < 22 * WS) to = packs[k].p;
    b->wp[0] = (Vector2){to.x, to.z}, b->nwp = 1, b->iwp = 0, nav_to(i, to.x, to.z), dm[i].stuckT = now, dm[i].at = b->p;
    dm[i].walkT = frand() < (bot_style(i) == 2 ? 0.6f : 0.12f) ? now + 1.5f + 2 * frand() : 0; // quiet for a while
}
static void dm_spawn(int i, float now) {
    float yw;
    Vector3 p = dm_place(i, &yw);
    static const unsigned char ANY[2][8] = {{0, 0, 0, 0, 0, 3, 9, 4}, {0, 8, 0, 8, 0, 8, 9, 3}};
    int want = bot_gun(i), k = dm[i].k, d = dm[i].d;
    bots[i] = (Bot){p, 100, 0, bot_rt(i), frand() * 6, .walk = 1};
    dm[i] = (struct Dm){.yaw = yw, .eye = up_eye(p), .at = p, .tgt = -1, .side = 1, .gun = want >= 0 ? want : ANY[VAL][GetRandomValue(0, 7)], .k = k, .d = d, .safeT = now + 1.5f};
    dm_goal(i, now);
}
static void dm_start(void) { memset(dm, 0, sizeof dm), memset(bots, 0, sizeof bots), dmHotT = -99; for (int i = 0; i < S.dmBots; i++) dm_spawn(i, (float)GetTime()); }
static void dm_feed(int by, int who, int gun, int head, float now) { memmove(feed + 1, feed, 3 * sizeof(Feed)), feed[0] = (Feed){now, 0, head, gun, by, who}, nfeed += nfeed < 4; }
static void dm_fell(int v, int by, int gun, int head, float now) { // a bot is dead. by you: bot_hit has the rest
    Bot *b = &bots[v];
    b->hp = 0, b->deadT = now, b->seen = 0, dm[v].d++;
    if (by == DM_ME) return;
    dm[by].k++, dm_feed(by, v, gun, head, now);
    if (VDM) pack_drop(b->p, now);
}
static void dm_shoot(int i, int j, float now) {
    static const float LV[3] = {0.55f, 0.85f, 1.25f};
    struct Dm *p = &dm[i];
    int g = p->gun, w = g & 7, me = j == DM_ME;
    float d = Vector3Distance(p->eye, dm[j].eye), top = 5 * WS, run = fminf((me ? hspeed() : Vector2Length(bots[j].v)) / top, 1), own = fminf(Vector2Length(bots[i].v) / top, 1);
    int hit = frand() < BG[g].hit * LV[bot_lv(i)] * (1 - 0.3f * run) * (1 - 0.65f * own) * (1 - 0.07f * p->burst) / (1 + d * d / (WS * WS) / BG[g].far), head = hit && w < 3 && frand() < 0.12f + 0.08f * bot_lv(i);
    p->burst++, bots[i].shotT = now, p->fireT = now + BG[g].gap + BG[g].rnd * frand();
    if (p->burst > 3 + 4 * (d < 14 * WS) + GetRandomValue(0, 2)) p->burst = 0, p->fireT += 0.18f + 0.2f * frand();
    if (++p->shots >= BG[g].mag) p->shots = p->burst = 0, p->loadT = p->fireT = now + BG[g].load;
    Vector3 to = Vector3Add(dm[j].eye, hit ? (Vector3){0, head ? 0 : -0.6f, 0} : (Vector3){(frand() - 0.5f) * 1.4f, frand() * 1.2f - 0.8f, (frand() - 0.5f) * 1.4f});
    foe_shot(i, g, p->eye, to, now), dmHot = p->eye, dmHotT = now;
    for (int k = 0; k < NBOT; k++) if (k != i && bots[k].hp > 0 && dm[k].tgt < 0 && now > dm[k].lookT && Vector3Distance(dm[k].eye, p->eye) < 26 * WS) dm[k].look = p->eye, dm[k].lookT = now + 0.9f; // they turn to it
    if (!hit) return;
    int pel = w == 4 || (VAL && VG[vg_of(g)].pel) ? (int)((VAL ? 0.73f * VG[vg_of(g)].pel : 11) * Clamp(1.35f - d / (14 * WS), 0.2f, 1)) : 1;
    int dmg = VAL ? pel * val_dmg(vg_of(g), d, head ? 0 : 1 + (w < 3 && frand() < 0.15f)) : pel * gun_dmg(g, !head, d);
    if (me) { if (player_hurt(dmg, p->eye, now)) p->k++, dm[DM_ME].tgt = i, dm[DM_ME].seenT = now, dm_feed(i, DM_ME, g, head, now); return; }
    bots[j].hitT = now, bots[j].hp -= VAL ? (dmg * 2 + 2) / 3 : dmg; // 150 with the shield, on a scale of 100
    if (dm[j].tgt < 0) dm[j].look = p->eye, dm[j].lookT = now + 1.2f;
    if (bots[j].hp <= 0) dm_fell(j, i, g, head, now);
}
static void dm_tick(float now, float dt, Vector3 eye) {
    static const float TURN[3] = {420, 620, 900};
    static int scan, led, near_;
    scan++, dm[DM_ME].eye = eye;
    if (lastShotT > protT - 2) protT = 0; // your first shot ends the protection
    int top = dm[dm_best()].k, lead = kills > top;
    if (VDM && warm < 0 && now - t0 > 1) { // who is ahead, and the last stretch
        if (lead != led && kills + top > 3) msg = lead ? "You take the lead" : "You lost the lead", msgT = now, play(fxS[lead ? FX_JOIN : FX_NO]);
        if (near_ != (fmaxf(kills, top) >= VDM_KILLS - 5) && !near_) msg = "Five kills to go", msgT = now, play(fxS[FX_GO]);
    }
    led = lead, near_ = fmaxf(kills, top) >= VDM_KILLS - 5;
    for (int i = 0; i < NBOT; i++) if (bots[i].hp > 0) dm[i].eye = (Vector3){bots[i].p.x, bots[i].p.y + EYE_AT(dm[i].duck), bots[i].p.z};
    for (int i = 0; i < NBOT; i++) {
        Bot *b = &bots[i];
        struct Dm *p = &dm[i];
        b->moving = 0;
        if (b->hp <= 0) { if (b->deadT && now - b->deadT > 2.5f) dm_spawn(i, now); continue; }
        int style = bot_style(i), j = p->tgt, k = (scan + i) % (NBOT + 1); // one more pair of eyes a frame: everybody within a quarter of a second
        if (j >= 0 && !dm_sees(i, j, now)) { // gone: look there a moment, and most go after them
            if (dm_up(j) && style != 2 && now > p->loadT && b->hp > 40) { b->wp[0] = (Vector2){dm[j].eye.x, dm[j].eye.z}, b->nwp = 1, b->iwp = 0, nav_to(i, b->wp[0].x, b->wp[0].y), p->stuckT = now, p->at = b->p; }
            p->look = dm[j].eye, p->lookT = now + (dm_up(j) ? 1.6f : 0.25f), p->tgt = j = -1;
        }
        if (k != j && dm_sees(i, k, now) && (j < 0 || Vector3Distance(dm[k].eye, p->eye) < 0.5f * Vector3Distance(dm[j].eye, p->eye))) {
            p->react = bot_rt(i) * (j < 0 ? 0.8f : 0.5f), p->tgt = j = k, p->seenT = now, p->burst = 0;
            if (k == DM_ME) b->err = ang_to(eye, p->eye), b->react = p->react;
        }
        b->seen = j == DM_ME ? b->seen ? b->seen : now : 0;
        int load = now < p->loadT, flee = j >= 0 && (load || (b->hp < 35 && style != 1)), sn = (p->gun & 7) == 3;
        Vector2 want = {0};
        float far = j < 0 ? 0 : Vector3Distance(dm[j].eye, p->eye) / WS;
        if (j >= 0 && !flee && now - p->seenT > 0.4f * p->react) { // the fight: a step to the side, stop, shoot
            if (now >= p->sideT) {
                p->stop = !p->stop, p->sideT = now + (p->stop ? 0.22f + 0.2f * frand() + (sn || far > 25 ? 0.3f : 0) : 0.2f + 0.3f * frand());
                if (!p->stop && frand() < 0.7f) p->side = -p->side;
                p->crouch = p->stop && far < 22 && frand() < 0.2f;
            }
            Vector3 f = forward_dir(p->yaw, 0);
            float on = (p->gun & 7) == 4 ? 0.8f : style == 1 ? 0.5f : style == 2 ? -0.3f : 0.1f; // toward them
            if (!p->stop) want = Vector2Scale(Vector2Normalize((Vector2){-f.z * p->side + f.x * on, f.x * p->side + f.z * on}), 0.9f * DM_RUN);
        } else {
            if (b->iwp >= b->nwp) dm_goal(i, now);
            Vector2 g = b->wp[0], d = {g.x - b->p.x, g.y - b->p.z};
            float l = Vector2Length(d);
            p->crouch = 0;
            if (l < 0.9f) dm_goal(i, now);
            else {
                if (NAV && l > 1.5f * NVC) g = nav_ahead(i, b->p.x, b->p.z), d = (Vector2){g.x - b->p.x, g.y - b->p.z};
                want = Vector2Scale(Vector2Normalize(d), now < p->walkT && j < 0 ? 0.5f * DM_RUN : DM_RUN);
            }
            if (now - p->stuckT > 1.2f) { if (Vector3Distance(p->at, b->p) < 1) dm_goal(i, now); p->stuckT = now, p->at = b->p; }
        }
        if (nslab && slab_way(i, Vector2Normalize(want), now)) want = (Vector2){0};
        if (bot_go(b, want, dt) || (j >= 0 && !p->stop && Vector2Length(want) > 0 && now < p->sideT - 0.1f && Vector2Length(b->v) < 0.5f)) p->side = -p->side; // a wall: the other way
        p->duck = Lerp(p->duck, p->crouch, 1 - expf(-dt * 12));
        float sp = Vector2Length(b->v);
        b->moving = sp > 0.4f, b->face = b->moving ? atan2f(b->v.x, b->v.y) : b->face;
        if (sp > 0.6f * DM_RUN && step_due(&b->stepT, BID_BOT(i), dt * sp / 2.2f / WS, now)) step_at(b->p); // walking is silent
        // where it looks: at them, at a noise, else some way ahead on its path, so round the next corner
        Vector3 to = j >= 0 ? dm[j].eye : p->look;
        if (j < 0 && now > p->lookT) { Vector2 q = {b->p.x, b->p.z}; for (int s = 0; s < 9; s++) q = nav_next(i, q.x, q.y); to = Vector2Distance(q, (Vector2){b->p.x, b->p.z}) > 1.5f ? (Vector3){q.x, floor_h(q.x, q.y) + EYE, q.y} : Vector3Add(p->eye, forward_dir(p->yaw, 0)); }
        Vector3 d = Vector3Subtract(to, p->eye);
        float L = Vector3Length(d), r = (j >= 0 ? TURN[bot_lv(i)] : 320) * dt, r1 = fminf(1, (j >= 0 ? 22 : 9) * dt), ey = remainderf(atan2f(d.x, -d.z) * RAD2DEG - p->yaw, 360), ep = atan2f(d.y, hypotf(d.x, d.z)) * RAD2DEG - p->pitch;
        p->yaw += Clamp(ey * r1, -r, r), p->pitch += Clamp(ep * r1, -r, r);
        if (j >= 0 && !load && now >= p->fireT && now - p->seenT > p->react + 0.01f * L && fabsf(ey) < 3 + r && fabsf(ep) < 4 + r && (sp < 1.6f * WS || far < 8 || (!bot_lv(i) && !sn))) dm_shoot(i, j, now); // the better ones only shoot when they stand, or right in front of them
        if (j < 0 && !load && p->shots * 3 > BG[p->gun].mag && now - b->shotT > 1.2f) p->shots = p->burst = 0, p->loadT = p->fireT = now + BG[p->gun].load;
    }
}
static float dm_duck(int i) { return dm[i].duck; }
static Body dm_body(int i, float now) {
    Bot *b = &bots[i];
    struct Dm *p = &dm[i];
    float u = 1 - (p->loadT - now) / BG[p->gun].load;
    return (Body){b->p, {b->v.x, 0, b->v.y}, bot_head(b, now), p->yaw, p->pitch, p->duck, b->moving ? b->ph : now * 2 + b->phase, p->gun, 0, -1, WHITE, WHITE, .rel = u > 0 && u < 1 ? u : 0};
}
static void dm_shift(float d) { for (int i = 0; i <= NBOT; i++) { struct Dm *p = &dm[i]; p->seenT += d, p->fireT += d, p->sideT += d, p->lookT += d, p->loadT += d, p->safeT += d, p->stuckT += d, p->walkT += d; } dmHotT += d; }
static int dm_test(void) { // a minute on every map with you dead: nobody stands about, they kill each other, nobody is stuck in a wall
    int ok = 1, lv = S.dmBots;
    S.mode = DM, S.style = 1, S.dmBots = 10, deadUntil = 1e6f, php = 0;
    for (S.siteMap = 0; S.siteMap < NMAPS; S.siteMap++) {
        float now = 100, dt = 1 / 60.0f, gone = 0, alive = 0, idle = 0;
        int k = 0, in = 0;
        doors_reset(), dm_start();
        for (int f = 0; f < 60 * 60; f++, now += dt) {
            dm_tick(now, dt, (Vector3){0, -50, 0});
            for (int i = 0; i < S.dmBots; i++) if (bots[i].hp > 0) { float v = Vector2Length(bots[i].v); alive += dt, gone += v * dt, idle += v < 0.3f && dm[i].tgt < 0 ? dt : 0, in += navH[nav_cell(bots[i].p.x, bots[i].p.z)] < 0; }
        }
        for (int i = 0; i < S.dmBots; i++) k += dm[i].k;
        if (gone / alive < 2.5f * WS || idle > 0.12f * alive || k < 15 || in > 60) ok = 0, printf("deathmatch on %s: %.1f m/s, idle %.0f%%, %d kills, %d frames in a wall\n", MAP_NAMES[S.siteMap], gone / alive, 100 * idle / alive, k, in);
    }
    S.siteMap = 0, deadUntil = 0, doors_reset(), dm_start(), php = 0;
    int far = 0;
    for (int t = 0; t < 40; t++) { // you come back loaded, unseen, not on top of anybody, and with the gun you took
        ammo[0] = 0, reloadT = 1, wep = 2, own_gun(8), dm_respawn();
        for (int i = 0; i < S.dmBots; i++) far += Vector3Distance(bots[i].p, pos) < 10 * WS || clear_line(up_eye(bots[i].p), up_eye(pos));
        if (ammo[0] != mag(0) || reloadT || wep || MY_GUN != 8 || php != 100) ok = 0;
    }
    buy_item(3, 1), buy_item(20, 1); // the Moth is free, shields are not for sale
    if (far > 4 || MY_GUN != 8 || ownPist != 2 || wep != 1 || !ok) printf("deathmatch respawn: %d near or in sight, gun %d %d\n", far, MY_GUN, ownPist), ok = 0;
    own_none();
    S.mode = S.style = S.siteMap = 0, S.dmBots = lv, deadUntil = 0, php = 100, nfeed = 0, memset(bots, 0, sizeof bots), memset(packs, 0, sizeof packs);
    return ok;
}
