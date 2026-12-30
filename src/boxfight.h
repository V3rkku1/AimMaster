// ---------- Fortnite: Box Fight and Edit and Shoot ----------
static Piece cell_wall(int cx, int cz, int d) { return (Piece){P_WALL, 0, d & 1, cx + (d == 0), cz + (d == 1), .foe = 1}; } // the wall on side d of a cell: 0 +x, 1 +z, 2 -x, 3 -z
static void fix(int type, int dir, int cx, int cz, int lv) { pcs[npc++] = (Piece){type, 2, dir, cx, cz, lv, .t = -99}, nfix = npc; }
static void edsh_spawn(float now) { // a target somewhere behind the wall, always where some opening shows it
    float d = 0.7f + 2.2f * frand();
    bots[0] = (Bot){{BW / 2 + (frand() * 2 - 1) * 0.55f * (0.5f + d) * BW, 0, -d * BW}, 100, 0, 0, frand() * 6};
    bots[0].seen = now, bots[0].err = 0, opp[0].yaw = 180, opp[0].pitch = opp[0].duck = 0, opp[0].wep = 0;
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
    bots[0] = (Bot){{(foe.cx + 0.5f) * BW, 0, (foe.cz + 0.5f) * BW}, 200}, opp[0].vel = (Vector3){0}, opp[0].spd = opp[0].duck = opp[0].pitch = 0, opp[0].yaw = 180, opp[0].wep = 0;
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
        Vector3 ta = Vector3Add(h, Vector3Scale(r.direction, 0.5f)), tb = Vector3Add(h, Vector3Scale(r.direction, hit ? b.distance : m.hit ? m.distance : 40));
        if (i) tracers[tracerIdx++ % 8] = (Tracer){ta, tb, now};
        else foe_shot(pump ? 4 : 0, h, ta, tb, now);
        if (hit) dm += pump ? 13 : 19;
        else if (k >= 0) pc_damage(k, pump ? 8 : 26, m.point, now);
    }
    opp[0].wep = pump ? 4 : 0, foe.pumped = 1, foe.shot = now + (pump ? 0.7f : 0.15f), bots[0].shotT = now;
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
        if (b->hp > 0) b->p.x += dt * 1.1f * sinf(now * 1.3f + b->phase), opp[0].yaw = atan2f(eye.x - h.x, h.z - eye.z) * RAD2DEG;
        else if (!w->edit && editI < 0) { // hit and closed: the time from one to the other is worth as much as the hit
            float t = now - b->deadT, all = now - b->seen;
            drillBest = drillC ? fminf(drillBest, all) : all, drillC++, closeSum += t;
            score += lastPts = 50 + (int)(150 * fmaxf(0, 1 - t / 1.5f)), hitT = now, build_sound(grid_pt(w, 0.5f, 0.5f)), edsh_spawn(now);
        }
        opp[0].vel = Vector3Scale(Vector3Subtract(b->p, was), 1 / fmaxf(dt, 1e-4f)), opp[0].spd = fabsf(opp[0].vel.x), opp[0].ph += dt * opp[0].spd * 1.5f;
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
    opp[0].yaw += remainderf(ty - opp[0].yaw, 360) * Clamp(dt * 10, 0, 1), opp[0].pitch += (tp2 - opp[0].pitch) * Clamp(dt * 10, 0, 1);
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
    opp[0].vel = Vector3Lerp(opp[0].vel, Vector3Scale(Vector3Subtract(b->p, was), 1 / fmaxf(dt, 1e-4f)), Clamp(dt * 12, 0, 1)), opp[0].spd = Vector3Length(opp[0].vel), opp[0].ph += dt * opp[0].spd * 1.5f;
    if (step_due(&opp[0].stepT, BID_BOT(0), dt * opp[0].spd / 2.2f, now) && opp[0].spd > 2.5f) step_at(b->p);
    if (now >= foe.shot && now >= b->blindT && (sees ? now - b->seen > REACT[L] : foe.st == 1 && now >= foe.react)) foe_shoot(bot_head(b, now), now);
}
