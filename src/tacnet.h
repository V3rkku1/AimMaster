// 5v5 on a server. The host's game is the real one: bots, bomb, rounds and money run there (tac.h). Ten seats, bots on the empty ones; to everybody else a bot is one more player.
// Every game sees itself as player 9 with its team on 0-3, so the numbers are turned round on the way (atOf, idOf). Included by server.h.
static struct { TacS t; PState me; float at; int rd, in; unsigned short paid; } tn; // what the host said last, when, and what this game has made of it: the round, whether you play in it, the money that has come in
static const char *WHY[5] = {"Bomb defused", "The bomb went off", "Out of time", "Your team is down", "They are all down"}, *CALLS[6] = {0, "ACE", "CLUTCH", "FLAWLESS", "TEAM ACE", "THRIFTY"};
static int word_no(const char *const *w, int n, const char *s) { for (int i = 0; i < n; i++) if (w[i] == s || (w[i] && s && !strcmp(w[i], s))) return i; return 0; }
static void tac_ids(void) {
    int n[2] = {0, 4};
    for (int i = 0; i < NPL; i++) {
        int t = P[i].i.team != P[net.id].i.team;
        if (i == net.id) { atOf[i] = ME, idOf[ME] = i; continue; }
        if (n[t] >= (t ? ME : 4)) t = !t; // more than five in a team: only in a broken packet
        atOf[i] = n[t], idOf[n[t]++] = i;
    }
}
static void fill_seats(void) { // the host: a bot for every empty seat
    static const char *BOTN[NPL] = {"", "Mika", "Juno", "Taro", "Nils", "Ivar", "Lena", "Bruno", "Kato", "Dara"};
    int n[2] = {0};
    for (int i = 0; i < NPL; i++) if (P[i].i.used) n[P[i].i.team]++;
    for (int i = 1; i < NPL; i++) if (!P[i].i.used) {
        int t = netWins ? P[i].i.team : n[1] >= 5 ? 0 : n[0] >= 5 ? 1 : i & 1; // in the middle of a match the seat stays in its team
        memset(&P[i].i, 0, sizeof P[i].i), P[i].ip = 0, P[i].i.used = 2, P[i].i.team = t, P[i].i.card = i & 7, n[t]++, snprintf(P[i].i.name, sizeof P[i].i.name, "%s (bot)", BOTN[i]);
    }
}
static void tac_begin(void) { // a match starts, or you come into one
    for (int i = 0; i < NPL; i++) P[i].shown = P[i].hn = 0;
    if (netHost) fill_seats();
    netWins = net.limit, tac_ids(), tn.rd = tn.t.rd, tn.in = tn.paid = 0;
}
static void net_seats(int fresh) { // from tac_round. fresh: a new round begins; then: everybody has a place
    if (!netWins) return;
    int rd = mt.you + mt.them;
    if (fresh && netHost) {
        net.round = net.round % 255 + 1, mine.rnd = net.round, tac_ids();
        for (int i = 1; i < NPL; i++) {
            Plr *p = &pl[BI(i)];
            int hum = P[i].i.used == 1;
            if (hum && !p->hum && rd) p->paid = p->money + gun_price(p->gun); // takes over what the bot had
            p->hum = hum;
        }
    } else if (netHost) for (int i = 1; i < NPL; i++) { // where to start
        int k = BI(i);
        PState *s = &P[i].s;
        if (pl[k].hum) s->x = QP(bots[k].p.x), s->y = QP(bots[k].p.y), s->z = QP(bots[k].p.z), s->yaw = (short)(remainderf(pl[k].yaw, 360) * 90), s->hp = 100;
    } else {
        int was = tn.in;
        tn.in = tn.t.hum >> net.id & 1, mine.rnd = tn.in ? tn.rd : 0;
        if (!rd || rd == HALF || rd >= 2 * HALF) tn.paid = tn.t.p[net.id].paid; // everybody starts with the same money again
        else if (tn.in && !was) own_none(), parmor = 0, wep = 1, money = 0, tn.paid = 0;
        if (tn.in) deadUntil = 0, php = 100, pos = (Vector3){tn.me.x / QS, tn.me.y / QS, tn.me.z / QS}, vel = (Vector3){0}, yaw = tn.me.yaw / 90.0f, pitch = 0;
        else php = 0, deadUntil = (float)GetTime() + 99, deathT = (float)GetTime() - 9, tac.specT = 0; // came too late for this one: watches
    }
}
static void net_deal(int v, int by, int dmg, int head, int gun) { // the host: a bot or its own player hit somebody who sits elsewhere
    if (GUEST || by == v || pl[by].hum || dmg <= 0) return;
    PState *s = by == ME ? &mine : &P[PID(by)].s;
    s->dealt[PID(v)] += dmg, s->hitHead = head, s->hitGun = gun, pl[v].hurt |= 1 << by, tac_mark(by, v, dmg, head), bots[v].hitT = (float)GetTime();
}
static void net_down(int by, int gun, int head) { // you are dead: tell them
    if (netWins) mine.deaths++, mine.by = by == ME ? net.id : PID(by), mine.byHead = head, mine.byGun = gun;
}
static void host_tick(float now) {
    int me = P[0].i.team;
    for (int i = 1; i < NPL; i++) if (P[i].i.used != 1 && pl[BI(i)].hum) { // somebody left: a bot goes on with what they had
        int k = BI(i), t = TEAM(k), s = side[t].site;
        pl[k].hum = pl[k].use = pl[k].job = pl[k].shots = 0, memset(pl[k].nade, 0, sizeof pl[k].nade), bots[k].react = bot_rt();
        if (t == tac.atk && !bombT && side[t].st < 2) tac_send(k, on_floor(way[s].out[0]), 0); else tac_guard(k, s, 0, 0);
    }
    fill_seats();
    if (mt.done) mt.done = 0, mt.over = now + 1e6f, net.phase = PH_OVER, net.overT = now + 8, net.win = mt.you > mt.them ? me : !me;
    net.tk[me] = mt.you, net.tk[!me] = mt.them, net.left = 0;
    for (int i = 0; i < NPL; i++) {
        int k = FID(i);
        P[i].i.kills = pl[k].k, P[i].i.deaths = pl[k].d;
        if (k == ME || pl[k].hum) continue;
        PState *s = &P[i].s;
        const Bot *b = &bots[k];
        const Plr *p = &pl[k];
        Body o = tac_body(k, now);
        s->x = QP(b->p.x), s->y = QP(b->p.y), s->z = QP(b->p.z), s->yaw = (short)(remainderf(p->yaw, 360) * 90), s->pitch = (short)(p->pitch * 90), s->duck = o.duck > 0 ? 255 : 0, s->hp = b->hp > 0 ? b->hp : 0;
        s->gun = o.wep, s->act = o.rel > 0 ? 1 + (int)(254 * o.rel) : 0, s->shot = p->nShot, s->deaths = p->d, s->by = p->killBy == ME ? 0 : PID(p->killBy), s->byHead = p->killHead, s->byGun = p->killGun, s->own = p->gun, s->armor = p->armor, s->cash = p->money, s->ask = p->ask, s->rnd = net.round;
        s->nade = p->nThrow, s->nadeType = p->thr.type, s->nx = QP(p->thr.p.x), s->ny = QP(p->thr.p.y), s->nz = QP(p->thr.p.z), s->vx = QP(p->thr.v.x), s->vy = QP(p->thr.v.y), s->vz = QP(p->thr.v.z);
        s->ms = (unsigned short)(int)fmod(now * 1000.0, 65536);
    }
}
static void tac_pack(TacS *t, float now) {
    int me = P[0].i.team;
    *t = (TacS){.rd = net.round, .atk = tac.atk ^ me, .carry = tac.carry < 0 ? 255 : idOf[tac.carry], .who = tac.who < 0 ? 255 : idOf[tac.who], .half = tac.half, .prog = (unsigned char)(255 * Clamp(tac.prog, 0, 1)), .over = mt.over > 0, .won = mt.won ? me : !me, .why = word_no(WHY, 5, mt.why), .call = word_no(CALLS, 6, tac.call),
        .callBy = tac.callBy < 0 ? 255 : idOf[tac.callBy], .since = (unsigned short)Clamp((now - roundT) * 100, 0, 60000), .bomb = bombT ? (unsigned short)Clamp((now - bombT) * 100, 0, 60000) : 65535, .live = (short)Clamp((tac.live - now) * 100, -32000, 32000), .at = {QP(bombP.x), QP(bombP.y), QP(bombP.z)}};
    for (int k = 0; k < 2; k++) t->lost[k ^ me] = tac.lost[k];
    for (int i = 0; i < NPL; i++) { const Plr *p = &pl[FID(i)]; t->hum |= (unsigned short)((i == 0 || p->hum) << i), t->p[i].a = p->a, t->p[i].sc = p->sc, t->p[i].paid = (unsigned short)p->paid, t->p[i].armor = p->armor; }
    for (int i = 0; i < 12; i++) if (drops[i].t) t->drop[i].p[0] = QP(drops[i].p.x), t->drop[i].p[1] = QP(drops[i].p.y), t->drop[i].p[2] = QP(drops[i].p.z), t->drop[i].gun = drops[i].gun, t->drop[i].on = 1;
}
static void clock_to(float *v, float x) { if (fabsf(*v - x) > 0.08f) *v = x; } // clocks: a late packet does not make them jump
static void guest_tick(float now) { // the host's round into ours
    const TacS *t = &tn.t;
    int me = P[net.id].i.team, carry = tac.carry, down = bombT > 0;
    if (tn.rd == t->rd) money = (int)Clamp(money + (short)(t->p[net.id].paid - tn.paid), 0, VAL ? 9000 : 16000), tn.paid = t->p[net.id].paid;
    mt.you = net.tk[me], mt.them = net.tk[!me];
    int fresh = tn.rd != t->rd;
    if (fresh) tn.rd = t->rd, mt.over = 0, site_reset();
    tac.atk = (t->atk & 1) ^ me, tac.carry = t->carry < NPL ? FID(t->carry) : -1, tac.who = t->who < NPL ? FID(t->who) : -1, tac.half = t->half, tac.prog = t->prog / 255.0f, tac.on = tac.who >= 0, tac.lost[0] = t->lost[me], tac.lost[1] = t->lost[!me];
    clock_to(&roundT, tn.at - t->since / 100.0f), clock_to(&tac.live, tn.at + t->live / 100.0f);
    if (tac.live > now) tac.bars = VAL && nbar;
    if (t->bomb != 65535 || tac.carry < 0) bombP = (Vector3){t->at[0] / QS, t->at[1] / QS, t->at[2] / QS};
    if (t->bomb != 65535) {
        clock_to(&bombT, tn.at - t->bomb / 100.0f);
        if (!down) tac.beep = now, msg = "Bomb planted", msgT = now;
    } else if (down) { bombT = 0; if (t->over && t->why == 1) tac_boom(now); }
    if (fresh) tac_hello(now, -1);
    else if (carry != tac.carry && !bombT && !tac.atk) { if (tac.carry == ME) msg = "You have the bomb", msgT = now; else if (tac.carry < 0) msg = "The bomb is on the ground", msgT = now; }
    if (t->over && !mt.over) {
        int why = t->why % 5, same = me == P[0].i.team;
        mt.won = t->won == me, mt.why = WHY[why > 2 && !same ? 7 - why : why], tac.call = CALLS[t->call % 6], tac.callBy = t->callBy < NPL ? FID(t->callBy) : -1;
        mt.over = now + 1e6f, buyOpen = 0, msgT = -9, play(fxS[mt.won ? FX_WIN : FX_LOSE]);
    }
    for (int i = 0; i < NPL; i++) { Plr *p = &pl[FID(i)]; p->a = t->p[i].a, p->sc = t->p[i].sc, p->k = P[i].i.kills, p->d = P[i].i.deaths, p->armor = t->p[i].armor; }
    for (int i = 0; i < 12; i++) drops[i].t = t->drop[i].on ? drops[i].t ? drops[i].t : now : 0, drops[i].gun = gun_ok(t->drop[i].gun) ? t->drop[i].gun : 1, drops[i].p = (Vector3){t->drop[i].p[0] / QS, t->drop[i].p[1] / QS, t->drop[i].p[2] / QS};
}
