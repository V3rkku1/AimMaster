// 5v5 in the Valorant style: faces of the ten, team calls, ping, damage report, round calls, match intro, end screen. Own drawings; only the layout follows the game
static RenderTexture faceT[10];
static void faces_render(int camLoc) { // head and shoulders of everyone, drawn once
    float zero = 0, f4[4] = {0};
    real_frame(REAL);
    SetShaderValue(sh, siteLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, shOnLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, headLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, flashLoc, f4, SHADER_UNIFORM_VEC4);
    Camera3D c = {{0, EYE - 0.42f, 1.9f}, {0, EYE - 0.16f, 0}, {0, 1, 0}, 17, CAMERA_PERSPECTIVE};
    SetShaderValue(sh, camLoc, &c.position, SHADER_UNIFORM_VEC3);
    for (int i = 0; i < 10; i++) {
        if (!faceT[i].id) faceT[i] = LoadRenderTexture(256, 256), SetTextureFilter(faceT[i].texture, TEXTURE_FILTER_TRILINEAR);
        BeginTextureMode(faceT[i]), ClearBackground(BLANK), BeginMode3D(c);
        float y = TEAM(i) ? 205 : 155; // the teams look at each other
        Body b = {{0}, {0}, {0, EYE, 0}, y, 0, 0, i, 2, 0, -1, {92, 98, 112, 255}, tac_col(TEAM(i))};
        fitI = i == ME ? 4 : netOn ? i % 5 + 5 * TEAM(i) : bot_fit(i, TEAM(i)), draw_body(&b, 0.4f * i, 2), fitI = 0;
        EndMode3D(), EndTextureMode(), GenTextureMipmaps(&faceT[i].texture);
    }
}
static void face(int i, float x, float y, float s, float a, int up) { // up 0: dead, grey and dim
    Color t = TEAM(i) ? (Color){150, 52, 62, 255} : (Color){40, 128, 112, 255};
    DrawRectangleGradientV((int)x, (int)y, (int)s, (int)s, Fade(up ? t : (Color){60, 66, 74, 255}, 0.95f * a), Fade(up ? ColorBrightness(t, -0.45f) : V_NAVY, 0.95f * a));
    DrawTexturePro(faceT[i].texture, (Rectangle){0, 0, 256, -256}, (Rectangle){x, y, s, s}, (Vector2){0}, 0, up ? Fade(WHITE, a) : (Color){90, 96, 104, (unsigned char)(170 * a)});
    if (!up) DrawLineEx((Vector2){x + 0.2f * s, y + 0.2f * s}, (Vector2){x + 0.8f * s, y + 0.8f * s}, 0.07f * s, Fade(C_RED, 0.8f * a)), DrawLineEx((Vector2){x + 0.8f * s, y + 0.2f * s}, (Vector2){x + 0.2f * s, y + 0.8f * s}, 0.07f * s, Fade(C_RED, 0.8f * a));
}
static int acs(int i) { return pl[i].sc / (mt.you + mt.them > 1 ? mt.you + mt.them : 1); } // combat score: damage and kills a round
static void hud_faces(int W) { // both teams beside the clock, your mates with their health
    for (int i = 0; i < 10; i++) {
        int t = TEAM(i), k = t ? i - 4 : i == ME ? 0 : i + 1;
        float s = 46 * U, x = W / 2.0f + (t ? 1 : -1) * (252 + 50 * k) * U - (t ? 0 : s), y = 24 * U, hp = Clamp((i == ME ? SPEC ? 0 : php : bots[i].hp) / 100.0f, 0, 1);
        face(i, x, y, s, 1, pl[i].up);
        if (!t && pl[i].up) DrawRectangleRec((Rectangle){x, y + s + 2 * U, s, 4 * U}, Fade(BLACK, 0.5f)), DrawRectangleRec((Rectangle){x, y + s + 2 * U, s * hp, 4 * U}, hp < 0.35f ? C_RED : WHITE);
        if (tac.carry == i && !t) DrawRectangleRec((Rectangle){x + s - 13 * U, y + s - 11 * U, 11 * U, 8 * U}, C_GOLD);
    }
}
static void hud_said(int H, float now) { // team calls, the newest at the bottom
    for (int i = 0; i < 5; i++) {
        float a = Clamp(8 - (now - said[i].t), 0, 1), y = H - (190 + 30 * i) * U;
        if (a <= 0 || !said[i].s[0]) continue;
        const char *n = tac_name(said[i].by);
        float w = tw(n, 20) + tw(said[i].s, 20) + 58 * U;
        DrawRectangleRec((Rectangle){24 * U, y, w, 27 * U}, Fade(V_NAVY, 0.55f * a)), face(said[i].by, 24 * U, y, 27 * U, a, 1);
        txt(n, 58 * U, y + 4 * U, 20, Fade(tac_col(0), a)), txt(said[i].s, 58 * U + tw(n, 20) + 10 * U, y + 4 * U, 20, Fade(V_CREAM, a));
    }
}
static void hud_ping(int W, int H, float now, Camera3D cam) {
    float a = ping.t > 0 ? Clamp(6 - (now - ping.t), 0, 1) : 0;
    if (a <= 0 || Vector3DotProduct(Vector3Subtract(ping.p, cam.position), Vector3Subtract(cam.target, cam.position)) <= 0) return;
    Vector2 q = GetWorldToScreenEx(ping.p, cam, W, H);
    Color c = Fade(ping.foe ? C_RED : C_ACCENT, a);
    float pop = 1 + 0.8f * Clamp(1 - (now - ping.t) * 5, 0, 1);
    DrawPolyLinesEx(q, 4, 13 * U * pop, 0, 3 * U, c), DrawPoly(q, 4, 5 * U, 0, c);
    ctxt(TextFormat("%.0f m", Vector3Distance(ping.p, cam.position)), q.x, q.y + 16 * U, 17, Fade(V_CREAM, a));
}
static void hud_report(int W, int H) { // after your death: what you did to whom this round, and they to you
    int n = 0, i;
    for (i = 4; i < ME; i++) n += hurtT[ME][i].hits || hurtT[i][ME].hits;
    if (!n) return;
    float w = 330 * U, x = W - w - 24 * U, y = H * 0.36f;
    DrawRectangleRec((Rectangle){x, y, w, (44 + 58 * n) * U}, Fade(V_NAVY, 0.72f)), DrawRectangleRec((Rectangle){x, y, 4 * U, (44 + 58 * n) * U}, C_RED);
    txt("COMBAT REPORT", x + 16 * U, y + 10 * U, 22, V_CREAM);
    y += 42 * U;
    for (i = 4; i < ME; i++) if (hurtT[ME][i].hits || hurtT[i][ME].hits) {
        face(i, x + 14 * U, y, 50 * U, 1, 1), txt(tac_name(i), x + 74 * U, y + 1 * U, 21, tac.by == i ? C_RED : V_CREAM);
        for (int r = 0; r < 2; r++) { // given, taken
            typeof(hurtT[0][0]) d = r ? hurtT[i][ME] : hurtT[ME][i];
            const char *s = d.heads ? TextFormat("%d in %d, %d head", d.dmg, d.hits, d.heads) : TextFormat("%d in %d", d.dmg, d.hits);
            DrawPoly((Vector2){x + 80 * U + r * 128 * U, y + 37 * U}, 3, 6 * U, r ? 90 : -90, r ? C_RED : C_ACCENT), txt(d.hits ? s : "-", x + 92 * U + r * 128 * U, y + 28 * U, 17, r ? C_RED : C_ACCENT);
        }
        y += 58 * U;
    }
}
static void hud_round(int W, int H, float now) { // the end of a round, a change of sides, the start of the match
    float cx = W / 2.0f, e = now - roundT, y = H * 0.2f;
    int rd = mt.you + mt.them;
    if (mt.over) {
        Color c = mt.won ? (Color){34, 132, 116, 255} : (Color){170, 44, 54, 255};
        strip(cx, y - 8 * U, 900 * U, 92 * U, Fade(c, 0.62f)), ctxt(mt.won ? "ROUND WON" : "ROUND LOST", cx, y, 72, V_CREAM);
        ctxt(TextFormat("%s     %d : %d", mt.why, mt.you, mt.them), cx, y + 88 * U, 26, V_CREAM);
        if (tac.call) { // the special ones with the face of who did it
            float w = tw(tac.call, 40) + (tac.callBy >= 0 ? 66 : 0) * U + 60 * U, x = cx - w / 2, yy = y + 128 * U;
            plate(x, x + w, yy, yy + 54 * U, Fade(V_NAVY, 0.85f));
            if (tac.callBy >= 0) face(tac.callBy, x + 34 * U, yy + 3 * U, 48 * U, 1, 1);
            txt(tac.call, x + (tac.callBy >= 0 ? 96 : 30) * U, yy + 7 * U, 40, C_GOLD);
        }
    } else if (!rd && e < 5 && now < tac.live) { // who plays, where, on which side
        float a = Clamp(5 - e, 0, 1) * Clamp(e * 3, 0, 1), s = 150 * U;
        DrawRectangle(0, 0, W, H, Fade(V_NAVY, 0.78f * a));
        ctxt(TextToUpper(MAP_NAMES[S.siteMap]), cx, H * 0.16f, 120, Fade(V_CREAM, a)), ctxt(WINS == 5 ? "5V5   FIRST TO 5" : "5V5   FIRST TO 13", cx, H * 0.16f + 122 * U, 28, Fade(C_MUTED, a));
        for (int k = 0; k < 5; k++) { // they slide in one after the other
            int i = k == 2 ? ME : k > 2 ? k - 1 : k;
            float in = Clamp((e - 0.3f - 0.12f * k) * 3, 0, 1), x = cx + (k - 2.5f) * (s + 14 * U) + 7 * U, yy = H * 0.42f + (1 - in) * 60 * U;
            face(i, x, yy, s, a * in, 1), ctxt(TextToUpper(tac_name(i)), x + s / 2, yy + s + 8 * U, 24, Fade(i == ME ? C_GOLD : V_CREAM, a * in));
        }
        strip(cx, H * 0.7f, 700 * U, 64 * U, Fade(tac.atk ? (Color){34, 132, 116, 255} : (Color){170, 44, 54, 255}, 0.75f * a)), ctxt(tac.atk ? "DEFENDERS" : "ATTACKERS", cx, H * 0.7f + 8 * U, 46, Fade(V_CREAM, a));
    } else if (rd && e < 4.5f && now < tac.live && !buyOpen) {
        const char *s = rd == HALF || rd >= 2 * HALF ? tac.atk ? "SWITCHING SIDES: DEFEND" : "SWITCHING SIDES: ATTACK" : mt.you == WINS - 1 || mt.them == WINS - 1 ? "MATCH POINT" : rd == HALF - 1 ? "LAST ROUND BEFORE THE SWITCH" : 0;
        float a = Clamp((4.5f - e) * 2, 0, 1);
        if (s) strip(cx, H * 0.36f, 900 * U, 74 * U, Fade(V_NAVY, 0.7f * a)), ctxt(s, cx, H * 0.36f + 10 * U, 52, Fade(C_GOLD, a));
    }
}
static void val_rows(float x, float y, float w, float rh, int all) { // the ten, best first, the teams one under the other. all: the match is over, nothing to hide
    static const char *HD[7] = {"ACS", "K", "D", "A", "LOADOUT", "", "CREDS"};
    float X[7] = {x + 0.36f * w, x + 0.47f * w, x + 0.54f * w, x + 0.61f * w, x + 0.7f * w, 0, x + 0.88f * w};
    if (all) X[0] = x + 0.45f * w, X[1] = x + 0.62f * w, X[2] = x + 0.74f * w, X[3] = x + 0.86f * w;
    for (int k = 0; k < 7 && (k < 4 || !all); k++) txt(HD[k], X[k], y - 24 * U, 17, C_MUTED);
    for (int t = 0; t < 2; t++) {
        int o[5], n = 0;
        for (int i = 0; i < 10; i++) if (TEAM(i) == t) { int j = n++; for (; j > 0 && pl[o[j - 1]].sc < pl[i].sc; j--) o[j] = o[j - 1]; o[j] = i; }
        for (int k = 0; k < 5; k++, y += rh) {
            int i = o[k], up = pl[i].up || all;
            float f = up ? 1 : 0.45f, ty = y + rh / 2 - 13 * U;
            DrawRectangleGradientH((int)x, (int)y, (int)w, (int)(rh - 3 * U), Fade(tac_col(t), i == ME ? 0.5f : 0.3f), Fade(tac_col(t), i == ME ? 0.22f : 0.08f));
            if (i == ME) DrawRectangleLinesEx((Rectangle){x, y, w, rh - 3 * U}, 2 * U, Fade(C_GOLD, 0.8f));
            face(i, x, y, rh - 3 * U, 1, up), txt(tac_name(i), x + rh + 10 * U, ty, 25, Fade(V_CREAM, f));
            int v[4] = {acs(i), pl[i].k, pl[i].d, pl[i].a};
            for (int q = 0; q < 4; q++) txt(TextFormat("%d", v[q]), X[q], ty, 25, Fade(q ? V_CREAM : C_GOLD, f));
            if (all || t) continue; // what the others carry and own is theirs to know
            if (up) gun_icon(i == ME ? MY_GUN : pl[i].gun, X[4] + 118 * U, ty - 1 * U, 27 * U, WHITE);
            if (up && (i == ME ? parmor : pl[i].armor) > 0) shield_icon(X[4] + 136 * U, ty + 11 * U, 8 * U, C_MUTED);
            if (tac.carry == i) DrawRectangleRec((Rectangle){X[4] + 150 * U, ty + 5 * U, 18 * U, 13 * U}, C_GOLD);
            txt(TextFormat(CASH, i == ME ? money : pl[i].money), X[6], ty, 25, Fade((Color){130, 220, 120, 255}, f));
        }
        y += 14 * U;
    }
}
static void val_board(int W, int H) { // while you hold the scoreboard key
    float w = 980 * U, x = (W - w) / 2, y = H * 0.16f;
    DrawRectangleRec((Rectangle){x - 24 * U, y - 24 * U, w + 48 * U, 640 * U}, Fade(V_NAVY, 0.88f));
    ctxt(TextFormat("%d   :   %d", mt.you, mt.them), W / 2.0f, y - 16 * U, 48, V_CREAM);
    txt(TextToUpper(MAP_NAMES[S.siteMap]), x, y - 8 * U, 22, C_MUTED);
    val_rows(x, y + 62 * U, w, 52 * U, 0);
}
static void val_end(int W, int H, float t) { // the match is over: the word, the best player, the table
    int won = mt.you > mt.them, m = -1;
    for (int i = 0; i < 10; i++) if (TEAM(i) == !won && (m < 0 || pl[i].sc > pl[m].sc)) m = i;
    float a = Clamp(t * 2, 0, 1), cx = W / 2.0f, s = 230 * U, x = W * 0.09f, y = H * 0.27f;
    Color c = won ? (Color){34, 132, 116, 255} : (Color){170, 44, 54, 255};
    strip(cx, H * 0.05f, W * 0.9f * a, 128 * U, Fade(c, 0.6f)), ctxt(won ? "VICTORY" : "DEFEAT", cx, H * 0.05f + 2 * U, 118 + 60 * (1 - a), Fade(V_CREAM, a));
    ctxt(TextFormat("%d : %d      %s", mt.you, mt.them, MAP_NAMES[S.siteMap]), cx, H * 0.05f + 134 * U, 30, Fade(C_MUTED, a));
    face(m, x, y, s, a, 1), DrawRectangleLinesEx((Rectangle){x, y, s, s}, 3 * U, C_GOLD);
    txt("MATCH MVP", x, y + s + 12 * U, 24, C_GOLD), txt(TextToUpper(tac_name(m)), x, y + s + 38 * U, 46, V_CREAM);
    txt(TextFormat("%d ACS     %d / %d / %d", acs(m), pl[m].k, pl[m].d, pl[m].a), x, y + s + 92 * U, 22, C_MUTED);
    val_rows(x + s + 60 * U, y + 8 * U, W * 0.82f - s - 60 * U, 46 * U, 1);
}
