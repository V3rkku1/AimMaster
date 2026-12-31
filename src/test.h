// ./AimMaster --selftest, --feel. Included by main.c after the menus
// Creative tests: every edit shape with bullets and on foot, drags, blueprints, 90s, random building and breaking
static void mine_name(char *out, int cap, const char *dir, const char *game, const char *name); // import.h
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
    still(0), testKeys = R, mv_run(0.1f), NEAR(vel.x / 5.4f, 0.51f, 0.02f), mv_run(0.1f), NEAR(vel.x / 5.4f, 0.8f, 0.02f), mv_run(0.15f), NEAR(vel.x, 5.4f, 0.01f); // speeding up, from footage
    for (int s = -1; s < 2; s += 2) { // the hands 0.4 s into a run are the same to both sides, and home when you stand
        still(2), hands_move(1000, 1), vel.x = s * 6.75f;
        for (int i = 1; i <= 24; i++) hands_move(1000 + i / 60.0f, 1 / 60.0f);
        NEAR(hands[1][0], 39, 1), NEAR(hands[1][1], -3, 1), NEAR(hands[1][2], -24, 1), NEAR(hands[1][3], 34, 1), vel.x = 0, hands_move(1002, 1), NEAR(hands[1][0], 0, 0.1f), NEAR(hands[1][3], 0, 0.1f);
        for (int g = 0; g < 2; g++) { // a gun: closer and lower while you run, leaning to that side, dead still 0.07 s after a wall stops you
            still(g), hands_move(1000, 1), vel.x = s * TOPV * wep_speed(0), vmTilt = s * wep_speed(0), hands_move(1000.3f, 1);
            NEAR(hands[0][1], g ? -4.4f : -16.7f, 0.1f), NEAR(hands[0][2], g ? 17 : 37, 4), NEAR(hands[0][5], -2.3f * s, 0.01f), vel.x = vmTilt = 0, hands_move(1000.33f, 0.03f), NEAR(hands[0][1] < -1, 1, 0), hands_move(1000.4f, 0.07f);
            for (int i = 0; i < 6; i++) NEAR(hands[0][i], 0, 0.01f);
        }
    }
    still(0), NEAR(cone(), 0.25f, 0.001f), vel.x = 0.27f * 5.4f, NEAR(cone(), 0.25f, 0.001f), vel.x = 0.5f * 5.4f, NEAR(cone(), 3.25f, 0.001f), vel.x = 5.4f, NEAR(cone(), 6.25f, 0.001f), airborne = 1, NEAR(cone(), 13.25f, 0.001f);
    static const float CLIMB_V[9] = {0, 0.4f, 0.9f, 2.13f, 3.36f, 4.59f, 5.82f, 7.05f, 7.5f}; // UpForge: middle of 124,256 recorded shots, 0 .4 .9 2.1 3.4 4.6 5.9 6.8 7.2
    const Vector2 *q = spray_path(&n);
    for (int i = 0; i < 7; i++) NEAR(q[i].y, CLIMB_V[i], 0.12f);
    for (int i = 0; i < 25; i++) { gun_kick(); for (int j = 0; j < 8; j++) gun_tick(SHOT_GAP / 8, -1); CK(fabsf(rc.x) < 2.2f && rc.y < 8.4f); }
    gun_tick(0.01f, 0.19f), CK(rc.y > 1 && rc.y < 3), gun_tick(0.01f, 0.38f), CK(rc.y == 0 && stab == 0 && !sprayN);
    for (int w = 0; w < 4; w++) wep = w, CK(VLW->back < SHOT_GAP); // the view jolt of the recordings: home before the next bullet, nothing left after one shot
    still(0), val_jolt(0), NEAR(vpun.y, 0.74f, 0.01f), gun_tick(0.01f, 0.044f - SHOT_GAP), NEAR(vpun.y, 0.555f, 0.01f), gun_tick(0.01f, 0), NEAR(vpun.y, 0, 1e-6f), NEAR(rview(0.4f), 0, 1e-6f), NEAR(rview(3), 0.6f, 1e-6f);
    { // the snipers' jolt as in Riot's clips: how high, which frame, where after 0.15 s, and home
        int sm = S.sniperModel;
        for (int m = 0; m < 2; m++) {
            float top = 0, at = 0;
            wep = 3, S.sniperModel = m * 2;
            for (int i = 0; i < 30; i++) { val_jolt(i / 60.0f); if (vpun.y > top) top = vpun.y, at = i; }
            CK(fabsf(top - (m ? 2.95f : 3.2f)) < 0.1f && (m ? at == 0 : at == 3)), val_jolt(0.15f), NEAR(vpun.y, m ? 1.84f : 1.9f, 0.1f), val_jolt(VLW->back), CK(vpun.y == 0 && VLW->back < SHOT_GAP);
        }
        wep = 0, S.sniperModel = sm, vpun = (Vector2){0};
    }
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
    for (S.siteMap = 0; S.siteMap < NMAPS; S.siteMap++) {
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
static float hand_for(float t, float secs, int l, int r) { // buttons held that long
    for (float e = t + secs; t < e; t += 1 / 128.0f) nade_hand(l, r, (Vector3){0, 50, 0}, t, 1 / 128.0f);
    return t;
}
static int hand_test(void) { // the grenade in your hand: when it leaves, how hard, how a jump throw comes out, what is in your hand afterwards
    int ok = 1, style = S.style;
    float t = 100, dt = 1 / 128.0f;
    Vector3 eye = {0, 50, 0};
#define HOLD(secs, l, r) t = hand_for(t, secs, l, r)
    S.style = 0, S.mode = BOMB, S.siteMap = 0, deadUntil = jumpT = 0, latT = -9, nadeT = -9, yaw = pitch = 0, vel = (Vector3){0}, wep = 0, lastWep = 1, memset(nadeCnt, 0, sizeof nadeCnt), nadeCnt[1] = 2, nadeCnt[2] = 1, nadeType = 0;
    CK(nade_sel(0) == 1 && nade_sel(1) == 1), nadeType = 1, CK(nade_sel(1) == 2);
    for (int i = 0; i < 4; i++) { // flash right, flash both, smoke left, and a short press goes as hard as a long one
        nade_take(i < 2 ? 1 : 2, t), nadeCnt[2] = 1;
        HOLD(0.9f, 1, 0), CK(!pinT); // still coming out
        HOLD(0.2f, 0, 0), HOLD(i == 3 ? 0.02f : 0.7f, i > 0, i < 2);
        float up0 = t;
        HOLD(0.09f, 0, 0), CK(relT && !THROWN), HOLD(0.03f, 0, 0), CK(THROWN && nadeT - up0 > 0.099f && nadeT - up0 < 0.12f);
        CK(fabsf(Vector3Length(throwV) / UNIT - (float[]){202.5f, 438.75f, 675, 675}[i]) < 0.2f && nadeCnt[i < 2 ? 1 : 2] == (i ? 0 : 1));
        HOLD(0.6f, 0, 0), CK(i ? wep == 0 && !pinT && !relT : wep == 5 && nadeType == 1 && !pinT && !relT); // the second flash, else the rifle
        if (i == 0) lastWep = 0;
    }
    nadeCnt[2] = 1, nade_take(2, t), HOLD(1.1f, 0, 0), HOLD(0.5f, 1, 0), HOLD(1, 1, 1), CK(fabsf(aimS - 0.5f) < 0.01f); // the other button as well: eases to half
    HOLD(0.2f, 1, 0), CK(aimS > 0.7f && aimS < 0.8f), nade_take(2, t), CK(!pinT); // put away: the pin stays in
    for (int k = 0; k < 3; k++) { // jump throws, let go 0.05 s before, with and 0.15 s after the jump: all the same
        nadeCnt[2] = 1, nade_take(2, t), HOLD(1.1f, 0, 0), HOLD(0.7f, 1, 0);
        float j = t + 0.1f, up = j + (float[]){-0.05f, 0, 0.15f}[k];
        for (int in = 0; t < j + 0.5f && !THROWN; t += dt) {
            if (!in && t >= j) in = 1, jumpT = j;
            float g = fmaxf(0, t - j), v0 = MOVES[1].jump;
            vel.y = in ? v0 - MOVES[1].gravity * g : 0, eye.y = 50 + v0 * g - MOVES[1].gravity * g * g / 2, nade_hand(t < up, 0, eye, t, dt);
        }
        CK(THROWN && fabsf((throwV.y - nade_from(eye, (Vector3){0}, 0, 0, 1, 2, 0).v.y) / 1.25f / UNIT - 218.87f) < 0.5f), HOLD(0.6f, 0, 0), vel = (Vector3){0}, eye.y = 50, jumpT = 0, latT = -9;
    }
#undef HOLD
    memset(nades, 0, sizeof nades), memset(nadeCnt, 0, sizeof nadeCnt), wep = nadeType = nadeIdx = throwCnt = 0, lastWep = 1, nadeT = drawT = swapT = -9, S.mode = 0, S.style = style;
    return ok;
}
static int lineup_test(void) { // Grenade Practice: the path shown is the path flown at any frame rate, a saved throw comes back exactly, broken lines in the file are skipped
    int ok = 1;
    S.mode = LINEUP, S.siteMap = 1, doors_reset(), pos = site_start(&yaw), vel = (Vector3){0}, pitch = 20, yaw += 0.123f;
    for (int ty = 0; ty < 5; ty++) for (int fps = 30; fps < 300; fps += 110) {
        Vector3 eye = {pos.x, pos.y + EYE, pos.z}, end = {0};
        nadeType = ty, luN = 0, lu_path(eye), CK(luN > 20 && luN <= 328), end = luPath[luN - 1];
        memset(nades, 0, sizeof nades), nadeIdx = 0, throw_nade(eye, 0);
        for (int i = 1; i < 11 * fps && nades[0].live; i++) nades_tick(i / (float)fps, eye);
        CK(!nades[0].live && Vector3Distance(nades[0].p, end) < 1e-3f);
    }
    luFile = "lineups.test", nlu = 0;
    for (int i = 0; i < 3; i++) lus[nlu++] = (Lineup){1 + i, i, 1.5f + i, 0, -2, 30, 10, {4, 0, 5}};
    lus_save();
    FILE *f = fopen(data_path(luFile), "a");
    fprintf(f, "Ascent,9,1,2,3,4,5,6,7,8\nNowhere,1,1,2,3,4,5,6,7,8\nAscent,1,nan,2,3,4,5,6,7,8\nAscent,1,1\nAscent,1,1,2,3,4,5,6,7,8\n"), fclose(f);
    lus_load(), CK(nlu == 4 && lus[2].map == 3 && lus[2].type == 2 && lus[2].x == 3.5f && lus[3].map == 0);
    lu_go(&lus[1]), CK(pos.x == 2.5f && yaw == 30 && nadeType == 1);
    remove(data_path(luFile)), luFile = "lineups.csv", nlu = luN = 0, luSel = -1, luBackOn = nadeType = nadeIdx = kills = hits = throwCnt = 0, nadeT = msgT = flashT = -9, S.siteMap = S.mode = 0, yaw = pitch = 0, pos = (Vector3){0}, memset(areas, 0, sizeof areas), memset(nades, 0, sizeof nades), boomT = -9;
    return ok;
}
static void buy_item(int i, float now), sell_item(int i);
static int nade_test(void) { // the numbers of CS2
    int ok = 1, n = 0, burn = 0, sum = 0;
    float u = 1 / UNIT, a, b;
    S.siteMap = S.mode = 0;
    Vector3 e = {0, 50, 0};
    for (int i = 0; i < 3; i++) { Nade g = nade_from(e, (Vector3){2, 0, 0}, 0, 0, i * 0.5f, 0, 0); CK(fabsf(Vector3Length(Vector3Subtract(g.v, (Vector3){2.5f, 0, 0})) * u - (float[]){202.5f, 438.75f, 675}[i]) < 0.1f && fabsf(atan2f(g.v.y, -g.v.z) * RAD2DEG - 10) < 0.01f); } // underhand, middle, full, 10 degrees up, a quarter more than your own speed
    Nade g = {{0, 40, 0}, {0}, 0, 0, 1};
    while (!nade_step(&g)) n++;
    CK(n == 204 && fabsf(g.v.y * u + 512.5f) < 1 && fabsf((40 - g.p.y) * u - 0.5f * 320 * 1.6f * 1.6f) < 3); // off after 1.6 s, 320 units a second squared
    for (g = (Nade){{0, 1, 0}, {0, -4, 0}, 0, 2, 1}; g.v.y < 0;) b = g.v.y, nade_step(&g);
    CK(fabsf(g.v.y / b + 0.45f) < 0.01f);
    for (n = 1; !nade_step(&g);) n++;
    CK(g.age >= 1.5f && g.age < 3 && Vector3Length(g.v) == 0); // smoke waits until it lies still
    CK(he_dmg((Vector3){0, 40, 0}, (Vector3){0, 40 - EYE / 2, 0}) == 99 && he_dmg((Vector3){175 * UNIT, 40, 0}, (Vector3){0, 40 - EYE / 2, 0}) == 32 && !he_dmg((Vector3){351 * UNIT, 40, 0}, (Vector3){0, 40 - EYE / 2, 0}));
    flash_len(0, 0, &a, &b), CK(a == 1.88f && b == 4.87f), flash_len(180, 1500 * UNIT, &a, &b), CK(fabsf(b - 0.475f) < 1e-3f);
    flashT = 10, flashFull = 1.88f, flashAll = 4.87f, CK(flashed(11.8f) == 1 && flashed(13.4f) < 0.55f && flashed(14.9f) == 0), flashT = -9;
    // what they leave: on a real map, beside a wall
    S.siteMap = M_CORRODE, doors_reset();
    Vector3 p = site_start(&a);
    for (int i = 0; i < 2; i++) { // in the open and wherever the bots stand: smoke has the same volume, and none of it is behind a wall that closes it off
        if (i) p = spot_at(SP0);
        areas[0] = (Area){{p.x, floor_h(p.x, p.z), p.z}, 49 + i, 0, 50, 2}, smoke_fill(0, 53);
        CK(smk[0].n > SFULL / 2);
        for (int k = 0; k < smk[0].n; k++) for (int j = 0; j < NMAP; j++) { Vector3 q = smoke_at(&areas[0], smk[0].q[k]); Vector2 l = blk_loc(&MAP[j], q.x, q.z); CK(fabsf(l.x) >= MAP[j].s.x / 2 || fabsf(l.y) >= MAP[j].s.z / 2 || fabsf(q.y - MAP[j].c.y) >= MAP[j].s.y / 2); }
    }
    CK(smoke_den(0, Vector3Add(areas[0].p, (Vector3){0, 1, 0}), 53) == 1 && smoke_den(0, Vector3Add(areas[0].p, (Vector3){0, 1, 0}), 69) == 0), smk[0].hole = areas[0].p, smk[0].holeT = 53;
    CK(smoke_den(0, Vector3Add(areas[0].p, (Vector3){0, 1, 0}), 53.4f) < 0.03f && smoke_den(0, Vector3Add(areas[0].p, (Vector3){0, 1, 0}), 58) == 1); // an HE opens it for a while
    for (int k = 3; k < 5; k++) { // fire: at most 16 flames within reach, 40 a second once it is up, gone after 7 and 5.5 s, out at once under smoke
        memset(areas, 0, sizeof areas), php = 100, parmor = 100, pos = p, jumpH = 0, S.mode = BOMB, memset(bots, 0, sizeof bots), sum = 0, deadUntil = 0;
        Area *f = &areas[1];
        *f = (Area){{p.x, floor_h(p.x, p.z), p.z}, 50, 0, 50, k, 0, ME}, fire_lay(f), CK(f->nf > 7 && f->nf <= 16 && f->r <= (k == 3 ? 197 : 157) * UNIT);
        for (float t = 50; t < 52.05f; t += 1 / 60.0f) burn = php, nades_tick(t, up_eye(pos)), sum += burn - php;
        CK(sum == 1 + 2 + 3 + 4 + 5 + 6 + 7 + 8 + 8 + 8 && parmor == 100 && area_on(f, 55) && area_on(f, 56) == (k == 3) && !area_on(f, 57.1f));
        areas[0] = (Area){f->p, 52, 0, 52, 2}, nades_tick(53, up_eye(pos)), nades_tick(53.1f, up_eye(pos)), CK(!area_on(f, 53.1f));
    }
    memset(areas, 0, sizeof areas), memset(nades, 0, sizeof nades), php = 100, S.siteMap = S.mode = 0, pos = (Vector3){0}, dmgT = deathT = -9, tag = 0, doors_reset();
    return ok;
}
static int tac_soak(Plr *p, int dmg, int head), dm_test(void);
static int selftest(void) {
    Vector3 eye = {0, EYE, 0}, t = grid_pos(2); // top right target
    float y = atan2f(t.x, -t.z) * RAD2DEG, p = atan2f(t.y - EYE, sqrtf(t.x * t.x + t.z * t.z)) * RAD2DEG;
    int hit = GetRayCollisionSphere((Ray){eye, forward_dir(y, p)}, t, RADIUS).hit;
    int miss = GetRayCollisionSphere((Ray){eye, forward_dir(0, 0)}, t, RADIUS).hit;
    int ok = hit && !miss && (int)roundf(360 / (YAW_PER_COUNT * 0.4f)) == 12857 && // sens 0.4: 12857 counts per 360
             fabsf(cm360(0.4f, 800) - 40.8f) < 0.1f && font_ttf_end - font_ttf > 1000 && !memcmp(md_hands, "glTF", 4) && !memcmp(wp_pistol, "glTF", 4) && !memcmp(wp_ak47, "glTF", 4) && !memcmp(wp_m4, "glTF", 4) && !memcmp(wp_vandal, "glTF", 4) && !memcmp(wp_awp, "glTF", 4) && !memcmp(wp_hush, "glTF", 4) && !memcmp(wp_moth, "glTF", 4) && !memcmp(wp_heron, "glTF", 4) && !memcmp(wp_breaker, "glTF", 4) && !memcmp(wp_karambit, "glTF", 4) && !memcmp(wp_butterfly, "glTF", 4) && !memcmp(wp_bayonet, "glTF", 4) && !memcmp(wp_dagger, "glTF", 4) && !memcmp(wp_kukri, "glTF", 4) && !memcmp(md_bot, "glTF", 4) && tx_wall[0] == 0xFF && tx_floor[0] == 0xFF && mt_sandblk[0] == 0xFF && mt_cont[0] == 0xFF && !memcmp(md_barrel, "glTF", 4) && !memcmp(sf_slash1, "OggS", 4) && !memcmp(sf_hit, "OggS", 4) && !memcmp(sf_fx, "OggS", 4) && !memcmp(sf_gak, "OggS", 4) && !memcmp(sf_gmoth, "OggS", 4) && !memcmp(sf_step3, "OggS", 4) && !memcmp(sf_step5, "OggS", 4) && !memcmp(sf_impstone, "OggS", 4) && !memcmp(sf_impwood, "OggS", 4) && !memcmp(sf_impbody, "OggS", 4) && !memcmp(sf_akreload, "OggS", 4) &&
             kill_points(0.2f, 1) > kill_points(0.8f, 1) && kill_points(0.8f, 1) > kill_points(0.8f, 0.5f);
    { // Valorant's zoom, against Riot's own clips: the picture grows 1.436, 1.841, 1.267, 3.345 and 4.78 times. And the turn per count
        int st = S.style, m = S.mode, g = S.recoilPat, w = wep, sc = scope, sn = S.sniperModel;
        float a = S.sensA, b = S.sensS, want[6] = {1.436f, 1.436f, 1.841f, 1.267f, 3.345f, 4.787f}, z[6] = {1.25f, 1.25f, 1.5f, 1.15f, 2.5f, 3.5f};
        S.style = 1, S.mode = 0, wep = 0, scope = 1, S.sensA = S.sensS = 1;
        for (int i = 0; i < 6; i++) {
            if (i < 4) S.recoilPat = i;
            else wep = 3, S.sniperModel = i == 5 ? 2 : 0;
            float k = tanf(51.5f * DEG2RAD) / tanf(scope_fov() * DEG2RAD / 2);
            if (fabsf(k - want[i]) > 0.004f || fabsf(turn_k() - 1 / z[i]) > 1e-4f) printf("zoom of gun %d: %.3f, turn %.3f\n", i, k, turn_k()), ok = 0;
        }
        S.sensA = 0.87f, S.recoilPat = 0, wep = 0;
        if (fabsf(turn_k() - 0.87f / 1.25f) > 1e-4f) printf("ADS multiplier\n"), ok = 0;
        scope = 0;
        if (turn_k() != 1) printf("hip turn\n"), ok = 0;
        S.style = st, S.mode = m, S.recoilPat = g, S.sniperModel = sn, wep = w, scope = sc, S.sensA = a, S.sensS = b;
    }
    { // viewmodel: every reload and inspect starts and ends at rest, the support hand comes home, a held magazine carries the hand
        const Key *tr[] = {INSPECT, PI_INSPECT, RL_AK.gun, RL_BOX.gun, RL_VANDAL.gun, RL_AWP.gun, RL_PISTOL.gun, RL_PUMP.gun, RL_REV.gun, RL_AK.mag, RL_AWP.mag, RL_PUMP.mag, RL_BOX.mag, RL_VANDAL.mag, RL_PISTOL.mag, RL_REV.mag}; // the last four: a new magazine or the speedloader comes from out of view
        for (int i = 0; i < (int)(sizeof tr / sizeof *tr); i++) {
            float o[6];
            for (int k = 1; tr[i][k - 1].t < 1; k++) ok &= tr[i][k].t > tr[i][k - 1].t;
            for (int e = i > 11; e < 2 - (i > 14); e++) { track(tr[i], e, o); for (int c = 0; c < 6; c++) ok &= fabsf(o[c]) < 1e-5f; }
        }
        for (int i = 0; i < 16; i++) { // knives: every move ends at rest (whole turns of the knife count), a look and the first slash start there, a draw starts below the screen, no joint goes further than a real one, the butterfly folds between open and shut
            const Trick *m = i < 5 ? &KDRAW[i] : i < 10 ? &KLOOK[i - 5] : &KSWING[(i - 10) / 3][(i - 10) % 3];
            float h[6], k[6];
            for (int e = 1; m->hand[e - 1].t < 1; e++) ok &= m->hand[e].t > m->hand[e - 1].t;
            for (int e = 1; m->kn[e - 1].t < 1; e++) ok &= m->kn[e].t > m->kn[e - 1].t;
            for (int e = i < 5 || i == 11 || i == 14; e < 2; e++) {
                track(m->hand, e, h), track(m->kn, e, k);
                for (int c = 0; c < 6; c++) ok &= fabsf(h[c]) < 1e-3f && fabsf(c ? k[c] : remainderf(k[c], 360)) < 1e-3f;
            }
            if (i < 5) track(m->hand, 0, h), ok &= h[1] < -0.17f;
            for (float u = 0; u <= 1; u += 0.01f) {
                const float *r = KHOLD[i == 0 || i == 5 || i > 12];
                track(m->kn, u, k), track(m->hand, u, h), ok &= k[1] >= 0 && k[1] <= 180 && k[2] >= 0 && k[2] <= 180;
                if (fabsf(r[3] + h[3]) > 55 || r[4] + h[4] < -31 || r[4] + h[4] > 20 || fabsf(r[5] + h[5]) > 90) printf("arm move %d at %.2f: %.0f %.0f %.0f\n", i, u, r[3] + h[3], r[4] + h[4], r[5] + h[5]), ok = 0;
            }
        }
        for (int m = 0; m < WP_KNIFE; m++) {
            const Reload *r = reload_mi(m);
            for (const Hold *h = r->left; h->t1 > 0; h++) ok &= h->t1 > h->t0 && (h->g == AWAY || QuaternionLength(GRIPS[m][h->g].q) > 0.99f);
            for (const Hold *h = r->right; h->t1 > 0; h++) ok &= h->t1 > h->t0 && QuaternionLength(GRIPS[m][h->g].q) > 0.99f;
            ok &= Vector3Distance(hand_at(m, r->left, 1, 1).p, GRIPS[m][L_FORE].p) < 1e-4f && Vector3Distance(hand_at(m, r->right, 1, 0).p, GRIPS[m][R_GRIP].p) < 1e-4f;
            ok &= r->ev[0] < r->ev[1] && r->ev[1] < r->ev[2] && (!r->drop || (r->drop > 0.05f && r->drop <= r->ev[0] + 0.02f));
        }
        for (int i = 0; i < NSKIN; i++) ok &= INV_FINISH[i].name && SKINS[i].c.a == 255 && (i < 5 || SKINS[i].rest.a == 255); // no finish without its name and colours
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
        ok &= mag(0) == 25 && mag(1) == VG[vg_of(GID(1))].mag;
        int md = S.mode, pt = S.recoilPat, rm = S.rifleModel;
        S.recoilPat = 2, val_rifle(), ok &= S.rifleModel == 3 && wp_of(GID(0), 0) == WP_STAG && mag(0) == 12, S.recoilPat = pt, S.rifleModel = rm;
        S.mode = MATCH, own_none(), money = 3000, bought = 0; // the shop: the second gun of a round pays the first one back, a sale returns the price
        buy_item(7, 0), ok &= ownGun == 24 && wep == 0 && mag(0) == 30 && money == 1400, buy_item(13, 0), ok &= ownGun == 0 && money == 100 && mag(0) == 25;
        buy_item(5, 0), ok &= !ownPist && money == 100, sell_item(13), ok &= ownGun < 0 && wep == 1 && money == 3000;
        buy_item(20, 0), ok &= parmor == 25 && money == 2600, buy_item(21, 0), ok &= parmor == 50 && money == 2000, buy_item(23, 0), buy_item(23, 0), ok &= nadeCnt[1] == 2 && buy_ok(23) == 1, sell_item(23), ok &= nadeCnt[1] == 1 && money == 1800;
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
    { // names of imports: safe as a file, and two long ones that differ at the end do not become one
        char x[400], y[400];
        mine_name(x, 400, "d", "../G", "SK: a/b"), ok &= !strcmp(x, "d/___G - SK_ a_b");
        mine_name(x, 400, "d", "G", TextFormat("%0120d", 1)), mine_name(y, 400, "d", "G", TextFormat("%0120d", 2)), ok &= strcmp(x, y) != 0;
    }
    { char cu[128]; ok &= cover_url("{\"x\":1,\"cover_medium\":\"https:\\/\\/cdn.x\\/a\\/250.jpg\"}", cu, 128) && !strcmp(cu, "https://cdn.x/a/250.jpg") && !cover_url("{}", cu, 128); } // Deezer reply
    char mt[128], ma[32]; // music card: window titles of players
    ok &= media_parse("Spotify.exe", "Artist - Song", mt, 128, ma, 32) && !strcmp(mt, "Artist - Song") && !strcmp(ma, "Spotify");
    ok &= !media_parse("Spotify.exe", "Spotify Premium", mt, 128, ma, 32);
    ok &= media_parse("chrome.exe", "(3) Lofi Beats - YouTube - Google Chrome", mt, 128, ma, 32) && !strcmp(mt, "Lofi Beats") && !strcmp(ma, "YouTube");
    ok &= media_parse("msedge.exe", "Song - YouTube Music - Microsoft Edge", mt, 128, ma, 32) && !strcmp(ma, "YouTube Music");
    ok &= media_parse("vlc.exe", "song.mp3 - VLC media player", mt, 128, ma, 32) && !strcmp(mt, "song.mp3");
    ok &= !media_parse("firefox.exe", "Inbox - Mozilla Firefox", mt, 128, ma, 32) && !media_parse("notepad.exe", "a - YouTube", mt, 128, ma, 32);
    tag = 0, S.mode = SITE, S.siteMap = DUEL, pos = (Vector3){0, 0, 4.95f}, vel = (Vector3){3, 0, 3}, move_player(1 / 128.0f); // diagonal into a wall of the Pit (z 5.3): stopped at it, still sliding along it
    ok &= fabsf(pos.z - 4.9f) < 0.01f && vel.z == 0 && vel.x > 2.5f, S.siteMap = 0;
    wep = 3, ok &= wep_speed(1) < 0.5f && wep_speed(0) > 0.9f, wep = 1, ok &= wep_speed(0) > 1.1f, wep = 0, pos = vel = (Vector3){0};
    ok &= creative_test();
    demo_build(); // home: nothing in the build behind the Fortnite tab floats or doubles; every mode has a card; 1 Valorant = 12.6 % Fortnite
    for (int i = 0; i < npc; i++) { Piece g = pcs[i]; pcs[i] = pcs[--npc]; if (pc_find(&g) >= 0 || !pc_supported(&g)) printf("demo piece %d floats or doubles\n", i), ok = 0; demo_build(); }
    for (int i = 0, n[3] = {0}; i < NM; i++) if (++n[menu_tab(i)] > 14) printf("too many cards on a home tab\n"), ok = 0;
    for (int st = 0; st < 2; st++) for (int t = 0; t < NTAB; t++) { // settings: every tab fits a 16:9 screen, every row is found by its own name
        float y = 0;
        int at[24];
        char seen[O_BIND + NB] = {0};
        S.style = st, tab = t, *findS = 0;
        for (int i = 0, n; i < NOPT; i = n) { n = opt_sec(i, at, seen); int k = 0; while (at[k] >= 0) k++; if (k) y += SET_HD + SET_RH * (OPTS[i].o >= O_BIND ? (k + 1) / 2 : k); }
        if (!y || y > 1080 * 0.86f - 182) printf("settings tab %s is %.0f high\n", TAB_NAMES[t], y), ok = 0;
    }
    for (int i = 0; i < NOPT; i++) if (!opt_find(i, OPTS[i].name) || !opt_find(i, TextToUpper(OPTS[i].name)) || opt_find(i, "qqq")) printf("setting %s is not found\n", OPTS[i].name), ok = 0;
    if (!opt_find(1, "sens") || !opt_find(1, "mouse sp") || opt_find(1, "ens")) printf("settings search\n"), ok = 0;
    S.style = tab = 0;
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
    ok &= drill_test(), ok &= box_test(), ok &= feel_test(0), ok &= aim_drill_test(), ok &= range_test(), ok &= lineup_test(), ok &= nade_test(), ok &= hand_test(), ok &= match_test(), ok &= tac_test(), ok &= dm_test();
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
    for (S.siteMap = 0; S.siteMap < NMAPS; S.siteMap++) if (MD->v && MD->v->real) for (int i = 0; i < NMAP; i++) { // boxes are one crate or half of one, and stand on the ground or on another box
        const Blk *b = &MAP[i];
        if (b->k != MB_CRATE || b->sh || b->yaw || b->s.y > 4 || fminf(b->s.x, b->s.z) < 1.2f) continue;
        float y = b->c.y - b->s.y / 2, under = -9; // a box on a slope starts at its lowest corner
        for (int q = 0; q < 5; q++) under = fmaxf(under, top_at(b->c.x + (q & 1 ? 0.45f : -0.45f) * b->s.x * (q < 4), b->c.z + (q & 2 ? 0.45f : -0.45f) * b->s.z * (q < 4), y + 1.1f, 0));
        if (b->s.y < BXS - 0.01f || b->s.y > BX + 1 || (y > 0.01f && y - under > 0.05f)) ok = 0, printf("map %d box %d (%.1f, %.1f): %.2f high, %.2f over the ground\n", S.siteMap, i, b->c.x, b->c.z, b->s.y, y - under);
    }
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
                nav_to(1, g.x, g.z), nvd > 0 ? vdoor[0]->yaw = PI / 2 : 0, nvd > 1 ? vdoor[1]->yaw = PI / 2 : 0, pos = st, vel = (Vector3){0};
                for (int k = 0; k < 64 * 60 && hypotf(g.x - pos.x, g.z - pos.z) > 1; k++) {
                    Vector2 t = nav_next(1, pos.x, pos.z), d = Vector2Normalize((Vector2){t.x - pos.x, t.y - pos.z});
                    if (floor_h(t.x, t.y) > pos.y + 1.2f && rope_move(1 / 64.0f, 1, 1, 0, 0)) continue;
                    vel.x = d.x * 5, vel.z = d.y * 5, move_player(1 / 64.0f);
                }
                if (hypotf(g.x - pos.x, g.z - pos.z) > 1 || fabsf(pos.y - g.y) > 0.5f) ok = 0, printf("map %d: walk to spot %d stuck at %.1f %.1f %.1f\n", S.siteMap, i, pos.x, pos.y, pos.z);
            }
        }
        siteI = 0;
        if (in_block(SITE_SPAWN.x, SITE_SPAWN.z, 0.4f) || in_block(MD->spawn2.x, MD->spawn2.z, 0.4f)) ok = 0, printf("map %d: spawn in a block\n", S.siteMap);
    }
    for (S.siteMap = DUEL, siteI = 0; S.siteMap == DUEL; S.siteMap = 0) for (int a = 0; a < 21; a++) for (int b = 0; b < 21; b++) { // the small arena: wherever the teams start, they do not see each other
        Vector3 p = {SITE_SPAWN.x - 4 + a * 0.4f, EYE, SITE_SPAWN.z + (a % 3 - 1) * 1.5f}, q = {MD->spawn2.x - 4 + b * 0.4f, EYE, MD->spawn2.z + (b % 3 - 1) * 1.5f};
        if (!in_block(p.x, p.z, 0.5f) && !in_block(q.x, q.z, 0.5f) && clear_line(p, q)) ok = 0, printf("duel starts %d and %d see each other\n", a, b);
    }
    for (S.siteMap = 0; S.siteMap < NMAPS; S.siteMap++) { // gates take you to the other side once, a shut door stops you, an open one doesn't
        S.mode = SITE, doors_reset(), php = 100, deadUntil = 0;
        for (int k = 0; k < 500; k++) { // the short list of blocks finds the same floor as all of them; a body that is not drawn has no head in view
            float x = 170 * frand() - 85, z = 170 * frand() - 85, y = 0;
            for (int i = 0; i < NMAP; i++) { Vector2 q = blk_loc(&MAP[i], x, z); float t = MAP[i].c.y + MAP[i].s.y / 2; if (MAP[i].k == MB_FLOOR && t > y && fabsf(q.x) <= MAP[i].s.x / 2 && fabsf(q.y) <= MAP[i].s.z / 2) y = t; }
            Vector3 p = spot_at(GetRandomValue(0, NSPOTS - 1)), e = up_eye(spot_at(GetRandomValue(0, NSPOTS - 1)));
            if (y != floor_h(x, z) || (walled(e, p) && clear_line(e, up_eye(p)))) ok = 0, printf("%s: floor %.2f, not %.2f at %.1f %.1f, or a hidden head at %.1f %.1f\n", MAP_NAMES[S.siteMap], floor_h(x, z), y, x, z, p.x, p.z);
        }
        const short *g = MD->v->gate;
        for (int i = 0; i < NROPE && MD->v->rope[i][2]; i++) { // up the rope, over the edge onto the ledge, and off half way
            Vector2 q = vm_at(MD->v, MD->v->rope[i][0], MD->v->rope[i][1] - MD->v->rope[i][3]);
            float y0 = floor_h(q.x, q.y);
            for (int off = 0; off < 2; off++) {
                pos = (Vector3){q.x, y0, q.y}, vel = (Vector3){0}, ropeOn = airborne = 0;
                int hung = 0;
                for (int k = 0; k < 128 * 3; k++) {
                    if (rope_move(1 / 128.0f, 1, !k, off && pos.y > y0 + 2, 0)) hung++;
                    else move_player(1 / 128.0f);
                }
                if (hung < 40 || ropeOn || fabsf(pos.y - floor_h(pos.x, pos.z)) > 0.1f || (off ? pos.y > y0 + 1.5f : pos.y < MD->v->rope[i][2] / 100.0f - 0.7f) || in_block(pos.x, pos.z, 0.3f)) ok = 0, printf("map %d: rope %d ends at %.1f %.1f %.1f, hung %d\n", S.siteMap, i, pos.x, pos.y, pos.z, hung);
            }
        }
        for (int i = 0; i < 2 && g[0]; i++) {
            Vector2 p = vm_at(MD->v, g[3 * i], g[3 * i + 1]), q = MD->v->gout[0] ? vm_at(MD->v, MD->v->gout[3 * i], MD->v->gout[3 * i + 1]) : vm_at(MD->v, g[3 - 3 * i], g[4 - 3 * i]);
            pos = (Vector3){p.x, 0, p.y}, gateIn = 0, gates_doors(1), gates_doors(1);
            if (Vector2Distance((Vector2){pos.x, pos.z}, q) > 0.1f || in_block(pos.x, pos.z, 0.4f)) ok = 0, printf("map %d: gate %d\n", S.siteMap, i);
        }
        for (int i = 0; i < 2 * nvd; i++) {
            Vector3 c = vdoor[i / 2]->c;
            int a = vdoor[i / 2]->s.x > vdoor[i / 2]->s.z; // it closes a way that goes along x or along z
            c.y = floor_h(c.x, c.z);
            vdOpen[i / 2] = i % 2, vdT[i / 2] = -9, doors_set(1), pos = a ? (Vector3){c.x + 1, c.y, c.z - 5} : (Vector3){c.x - 5, c.y, c.z + 1}, vel = (Vector3){0};
            for (int k = 0; k < 128 * 2; k++) *(a ? &vel.z : &vel.x) = 5, move_player(1 / 128.0f);
            if ((a ? pos.z > c.z : pos.x > c.x) != i % 2) ok = 0, printf("map %d: door %d %s, walked to %.1f\n", S.siteMap, i / 2, i % 2 ? "open" : "shut", a ? pos.z - c.z : pos.x - c.x);
        }
        doors_reset(), memset(bots, 0, sizeof bots);
    }
    S.siteMap = 0;
    areas[0] = (Area){{0, 0, 0}, 1, 0, 0, 2}, nadeNow = 5; // smoke blocks a line through it, not one beside it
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
    S.siteMap = DUEL;
    Blk bl[NMAP + 1];
    memcpy(bl, MAP, NMAP * sizeof(Blk)), bl[NMAP] = (Blk){{0, -0.05f, -2}, {21, 0.1f, 27}}; // + floor
    build_grid(box_tris(bl, NMAP + 1), (NMAP + 1) * 12);
    S.mode = SITE, S.customMap = 0;
    int graze = 0; // along an edge the two may differ, about one ray in millions
    for (int i = 0; i < 100000; i++) {
        Ray r = {{(frand() * 2 - 1) * 14, 0.2f + frand() * 5, -21 + frand() * 38}, Vector3Normalize((Vector3){frand() * 2 - 1, frand() * 0.3f, frand() * 2 - 1})}; // level or up: the box test has no floor
        if (in_block(r.position.x, r.position.z, 0.01f)) continue;
        RayCollision g = grid_ray(r, 400);
        float bx = map_hit(r);
        graze += !(g.hit ? fabsf(g.distance - bx) < 0.01f : bx > 399);
    }
    ok &= graze < 3;
    build_spots(6);
    int nearSpawn = 0, high = 0;
    for (int i = 0; i < nspots; i++) nearSpawn |= fabsf(spots[i].x - SITE_SPAWN.x) < 1.3f && fabsf(spots[i].z - SITE_SPAWN.z) < 1.3f, high |= spots[i].y > 0.5f;
    ok &= nearSpawn && !high && nspots > 200;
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
    cmapOk = S.customMap = S.siteMap = 0, S.mode = BOMB;
    for (int m = 0; m < 15 * NMAPS; m++) { // after a plant (site center and 4 inner corners) on every map, all 3 rotators walk from spawn to the bomb within 30 s
        S.siteMap = m % NMAPS, S.style = MD->v->real, memset(bots, 0, sizeof bots), bombT = 0;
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
    int q0 = S.quality, st0 = S.style = 0;
    S.mode = SITE, S.quality = 4;
    for (S.style = 0; S.style < 2; S.style++) for (S.siteMap = 0; S.siteMap < NMAPS; S.siteMap++) { // Realistic: windows on every map, each one in the open and none beside a wall it should be on
        for (int i = 0; i < NA(vgs); i++) vgs[i].n = 0;
        { // a letter for every site, no broken face, roof tiles look up; plants and eaves everywhere only in the Valorant style
            int sg = 0, wrong = 0;
            for (int i = 0; i < NT; i++) vt[i].n = 0;
            dress(), vgs[G_GLASS].n = vgs[G_LIT].n = 0; // those of the skyline are not on the map
            for (int i = 0; i < NMAP; i++) for (int k = 4; k < 8; k++) sg += dtTaken[i] >> k & 1;
            for (int k = 0; k < NT; k++) for (int i = 0; i < vt[k].n; i += 6) { const float *v = &vt[k].v[i]; wrong += !(fabsf(v[3] * v[3] + v[4] * v[4] + v[5] * v[5] - 1) < 0.01f && v[1] > -5 && v[1] < 140) || (k == T_ROOF && v[4] < 0.3f); }
            if (wrong || sg != (MD->v ? NSITE : 0) || NMAP > NA(dtTaken) || (VHUD && (!vt[T_LEAF1].n || !vt[T_ROOF].n))) printf("painted map %d: %d letters, %d bad corners\n", S.siteMap, sg, wrong), ok = 0;
        }
        for (int i = 0; i < NMAP; i++) if (MAP[i].k == MB_CRATE && MAP[i].s.y >= 4) dt_wall(&MAP[i], i);
        int gl = 0, bad = !open_at((Vector3){SITE_SPAWN.x, SITE_SPAWN.y + 1, SITE_SPAWN.z}) || open_at(MAP[0].c);
        for (int g = G_GLASS; g <= G_LIT; g++) for (int i = 0; i < vgs[g].n; i++) gl++, bad += !open_at(vgs[g].b[i].c);
        if (bad || gl < (S.style ? 1 : 10)) printf("windows map %d: %d, %d bad\n", S.siteMap, gl, bad), ok = 0;
    }
    S.siteMap = 0, S.mode = 0, S.quality = q0, S.style = st0, bombT = 0;
    ok &= !memcmp(md_soldier, "glTF", 4) && NA(SKIES) == NA(SKY_WET) && fabsf(Vector3Length((Vector3){SKIES[5].dir[0], SKIES[5].dir[1], SKIES[5].dir[2]}) - 1) < 1e-3f;
    float a = 1, av = 0, b = 1, bv = 0; // the spring under every movement: the same at any frame rate, never past its end
    for (int i = 0; i < 20; i++) a = spring(a, 0, &av, 20, 1 / 60.0f);
    for (int i = 0; i < 100; i++) b = spring(b, 0, &bv, 20, 1 / 300.0f), ok &= b > 0;
    ok &= fabsf(a - b) < 1e-3f && a < 0.02f;
    hzV = 100, a = b = 0;
    for (int i = 0; i < 200; i++) { float t = i % 2 ? 0.012f : 0.008f, e = even_time(t); a += t, b += e, ok &= fabsf(e - 0.01f) < 2.5e-4f; } // uneven frame times come out even, and no time is lost
    ok &= fabsf(a - b) < 0.004f, hzV = 0;
    { // the box of a body that bends forward goes where the body is drawn; nobody sees the tracer of a silenced gun
        Anim was = anims[BID_BOT(0)];
        memset(bots, 0, sizeof bots), bots[0].hp = 100, bots[0].p = (Vector3){0, 0, -20}, anims[BID_BOT(0)].t = 1, anims[BID_BOT(0)].hip = (Vector3){0.6f, 0, 0};
        Vector3 h = {0};
        int hd, n = tracerIdx, st = S.style, lean = 0;
        for (int i = 0; i < 4; i++) { // drawn just now, then not for a second: a shot at the side it leans to, one at the other side
            float best = 1e9f, t = i < 2 ? 1 : 2;
            h = bot_head(&bots[0], t), lean |= (bot_ray((Ray){{h.x + (i % 2 ? -0.3f : 0.6f), h.y - 1.5f, h.z + 10}, {0, 0, -1}}, t, &best, &hd) == 0) << i;
        }
        S.style = 1, foe_trace(0, 0, h, (Vector3){0}, 1), foe_trace(0, 8, h, (Vector3){0}, 1), S.style = st;
        if (lean != 9 || tracerIdx != n + 1 || tracers[n % 8].fin != -1) printf("bodies: %d, %d tracers\n", lean, tracerIdx - n), ok = 0;
        memset(bots, 0, sizeof bots), memset(tracers, 0, sizeof tracers), anims[BID_BOT(0)] = was;
    }
    ok &= net_test(), ok &= snd_test();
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
    if (S.mode == ARENA || (S.mode == TAC && AFAR(b - bots))) { arena_hit((int)(b - bots), dmg, kind, at, now); return; } // whoever keeps its health takes it off
    hitT = now;
    play_hit();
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
    if (VAL && S.mode == DM) pack_drop(b->p, now);
    kills++, heads += kind == 1, streak++, bestStreak = streak > bestStreak ? streak : bestStreak, ttkSum += ttk;
    if (S.mode == DM) dm_fell((int)(b - bots), NBOT, 0, 0, now);
    lastPts = kill_points(ttk, shotsFired ? (float)hits / shotsFired : 1) + 50 * kind, score += lastPts; // knife kill +100
    pops[popIdx++ % 8] = (Pop){bot_head(b, now), now, 0.3f};
    float e = b->seen ? b->err : ang_to(eye, at);
    errSum += e, errN++;
    if (S.mode == TAC) { tac_dead((int)(b - bots), ME, killGun >= 0 ? killGun : kind == 2 ? 2 : GID(wep), kind == 1, now); return; }
    memmove(feed + 1, feed, 3 * sizeof(Feed)), feed[0] = (Feed){now, e, kind, GID(wep), NBOT, (int)(b - bots)}, nfeed += nfeed < 4;
}
static int body_test(void) { // Valorant's holds: down the sights the muzzle is a hand higher, a new pistol points at the sky before it aims
    Body b = {{0}, {0}, {0, EYE, 0}, .id = 1, .knife = -1};
    float y[2], up[2];
    S.style = 1, S.mode = DM;
    for (int i = 0; i < 2; i++) { Anim a = {0}; b.ads = i, body_pose(&b, &a, 1), y[i] = a.muz.y; }
    Anim a = {0};
    b.ads = 0, body_pose(&b, &a, 1), b.wep = 1;
    for (int i = 1; i <= 60; i++) if (body_pose(&b, &a, 1 + i / 30.0f), i == 16 || i == 60) up[i == 60] = a.muz.y;
    int ok = !(y[1] - y[0] < 0.1f || up[0] - up[1] < 0.1f);
    printf("holds: %.2f %.2f, pistol %.2f %.2f\n", y[0], y[1], up[0], up[1]);
    return !ok;
}
