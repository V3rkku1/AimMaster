// ---------- in-game HUD, one layout per game style ----------
static void hud_ads(int W, int H) { // Valorant: the rifles throw a frame of light around the crosshair from their front sight. Sizes from Riot's own clips, the shape is ours
    static const float R[9][2] = {{0.108f, 0.09f}, {0.102f, 0.075f}, {0.096f, 0.076f}, {0.118f, 0.092f}, {0.104f, 0.08f}, {0.118f, 0.092f}, {0.114f, 0.094f}, {0.118f, 0.098f}, {0.09f, 0.072f}}; // Vandal, Hush, Stag, Wasp, then guesses: half its size in screen heights
    if (adsK <= 0 || S.gun == 2 || (thirdP && ONMAP)) return;
    int g = gkind(0);
    float k = 0.7f + 0.3f * adsK, w = R[g][0] * H * k, h = R[g][1] * H * k, q = 0.36f * w, cx = W / 2.0f + sway.x * H, cy = H / 2.0f - sway.y * H;
    Color c = SKINS[skin_of(wp_of(GID(0), 0))].c;
    DrawCircleGradient((int)cx, (int)(cy + 0.12f * H), 0.07f * H, Fade(c, 0.3f * adsK), Fade(c, 0)); // the light at the front sight
    for (int s = -1; s < 2; s += 2) for (int v = -1; v < 2; v += 2) { // a quarter: from the side round the cut corner to the top
        Vector2 p[4] = {{cx + s * w, cy + v * 0.12f * h}, {cx + s * w, cy + v * (h - 0.7f * q)}, {cx + s * (w - q), cy + v * h}, {cx + s * 0.2f * w, cy + v * h}};
        DrawSplineLinear(p, 4, 5 * U, Fade(c, 0.16f * adsK)), DrawSplineLinear(p, 4, 1.8f * U, Fade(c, 0.9f * adsK));
        DrawLineEx(p[1], p[2], 3.2f * U, Fade(c, adsK));
    }
    float f = kick - 0.4f;
    if (!g && f > 0) for (int s = 0; s < 2; s++) for (int i = 0; i < 2; i++) { // the Vandal's brake blows out to the sides
        float l = (0.6f - 0.2f * i) * f * H, t = (0.024f - 0.016f * i) * H;
        Color hot = i ? (Color){255, 220, 170, 235} : (Color){255, 90, 40, 170};
        DrawRectangleGradientH((int)(cx - !s * l), (int)(cy + 0.165f * H - t / 2), (int)l, (int)t, s ? hot : Fade(hot, 0), s ? Fade(hot, 0) : hot);
    }
}
static RenderTexture iconT[NGUN]; // white side silhouettes, by gun number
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
        int net10 = S.mode == ARENA, tm5 = S.mode == TAC || net10, by = feed[i].by, who = feed[i].who, own = tm5 && by == who, dmf = S.mode == DM, ta = net10 ? by != ME && !net_mates(ME, by) : dmf ? by != DM_ME : tm5 && TEAM(by), tb5 = net10 ? who != ME && !net_mates(ME, who) : dmf ? who != DM_ME : !tm5 || TEAM(who); // own: its own grenade, or the bomb
        const char *us = dmf ? by == DM_ME ? "You" : bot_name(by) : !tm5 ? "You" : own ? "" : net10 ? net_name(by) : tac_name(by), *them = net10 ? net_name(who) : dmf ? who == DM_ME ? "You" : bot_name(who) : tm5 ? tac_name(who) : "Bot", *deg = tm5 || dmf ? "" : TextFormat("%.1f deg", feed[i].err); // deg: how far off you aimed when it came into view
        int g = feed[i].head == 2 ? 2 : feed[i].gun, hs = feed[i].head == 1;
        Color teal = {70, 160, 140, 255}, red = {200, 70, 78, 255}, blue = {150, 195, 245, 255}, sand = {232, 200, 110, 255};
        float ih = 26 * U, iw = ih * 4 * ((g & 7) > 4 ? 0.3f : (g & 7) == 1 || g == 2 ? 0.5f : 1), mid = iw + (hs ? 40 : 0) * U + 24 * U, fc = VHUD && S.mode == TAC ? 34 * U : 0, l = tw(us, 22) + 28 * U + (own ? 0 : fc), r = tw(them, 22) + tw(deg, 18) + (*deg ? 40 : 28) * U + fc, x = W - 24 * U - l - mid - r;
        int mine = dmf ? by == DM_ME || who == DM_ME : !tm5 || by == ME || who == ME;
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
static void dm_rows(float x, float y, float w, const int *o, int from, int to) { // deathmatch: places from .. to, a line each
    float X[4] = {x + 0.09f * w, x + 0.49f * w, x + 0.61f * w, x + 0.74f * w};
    txt("KILLS", X[1], y - 26 * U, 16, C_MUTED), txt("DEATHS", X[2], y - 26 * U, 16, C_MUTED), txt("K/D", X[3], y - 26 * U, 16, C_MUTED);
    for (int i = from; i < to; i++, y += 38 * U) {
        const struct Dm *p = &dm[o[i]];
        int me = o[i] == DM_ME;
        DrawRectangleRec((Rectangle){x, y, w, 34 * U}, Fade(me ? C_GOLD : C_RED, me ? 0.3f : 0.1f)), txt(TextFormat("%d", i + 1), x + 18 * U, y + 6 * U, 21, C_MUTED);
        txt(me ? "You" : bot_name(o[i]), X[0], y + 5 * U, 23, me ? C_GOLD : C_TEXT), txt(TextFormat("%d", p->k), X[1], y + 5 * U, 23, C_TEXT), txt(TextFormat("%d", p->d), X[2], y + 5 * U, 23, C_TEXT), txt(TextFormat("%.1f", (float)p->k / (p->d ? p->d : 1)), X[3], y + 5 * U, 23, C_TEXT);
        gun_icon(me ? MY_GUN : p->gun, x + w - 14 * U, y + 5 * U, 22 * U, WHITE);
    }
}
static void dm_board(int W, int H) { // everybody, the best on top
    int o[NBOT + 1], n = dm_table(o);
    Rectangle b = {W / 2.0f - 360 * U, H * 0.16f, 720 * U, (104 + 38 * n) * U};
    panel(b, 0.92f), txt(VDM ? TextFormat("DEATHMATCH   first to %d", VDM_KILLS) : "DEATHMATCH", b.x + 28 * U, b.y + 18 * U, 28, C_TEXT), txt(MAP_NAMES[S.siteMap], b.x + b.width - 28 * U - tw(MAP_NAMES[S.siteMap], 22), b.y + 22 * U, 22, C_MUTED);
    dm_rows(b.x + 16 * U, b.y + 92 * U, b.width - 32 * U, o, 0, n);
}
static void dm_final(Rectangle b) { // under the results: the same in two columns
    int o[NBOT + 1], n = dm_table(o), h = (n + 1) / 2;
    float w = b.width / 2 - 24 * U;
    b.height = (54 + 38 * h) * U, panel(b, 0.7f);
    dm_rows(b.x + 16 * U, b.y + 40 * U, w, o, 0, h), dm_rows(b.x + b.width - 16 * U - w, b.y + 40 * U, w, o, h, n);
}
static const char *dm_rank(void) { // your place
    int o[NBOT + 1], n = dm_table(o), i = 0;
    while (o[i] != DM_ME) i++;
    return TextFormat("%d%s OF %d", i + 1, i / 10 == 1 ? "TH" : i % 10 == 0 ? "ST" : i % 10 == 1 ? "ND" : i % 10 == 2 ? "RD" : "TH", n);
}
static void spd_tick(float now) { // 64 times a second
    static float next;
    if (now < next && next - now < 0.1f) return;
    next = now + 1 / 64.0f, spd.n++;
    float f = MV ? hspeed() / (TOPV * wep_speed(SCOPED || ADS)) : 0;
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
    txt(VAL ? TextFormat("%.2f m/s", hspeed() / WS) : TextFormat("%.0f u/s", hspeed() / 0.0254f), b.x + 12 * U, b.y + 6 * U, 20, C_TEXT);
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
    int pw = wep == 3 || wep == 4 ? wep : PRIM, v = VHUD, n = 0, row[3];
    float wa = 0.5f + 0.5f * Clamp(2 - (now - drawT), 0, 1), x = W - (v ? 82 : 58) * U, rh = (v ? 84 : 54) * U, y = H - (v ? 170 : FNITE ? 232 : ONMAP ? 158 : 40) * U;
    for (int k = 0; k < 3; k++) { int i = v ? 2 - k : k; if (i || pw >= 0) row[n++] = i; } // Bomb Plant: no primary bought. Valorant: the knife on top
    if (v) DrawRectangleRec((Rectangle){W - 53 * U, y - n * rh, 1.5f * U, n * rh}, Fade(WHITE, 0.35f));
    for (int j = 0; j < n; j++) {
        int i = row[j], w = i == 1 ? SLOT2 : i ? i : pw, on = wep == w;
        float ry = y - (n - j) * rh, a = on ? 1 : 0.55f * wa, ih = (on ? 52 : 40) * U;
        const char *nm = i == 2 && S.ownKnife && ownName[3] ? "CUSTOM KNIFE" : w == 1 && S.ownPistol && ownName[2] ? "CUSTOM PISTOL" : i == 2 ? TextToUpper(KNIFE_NAMES[S.knife]) : w == 3 && S.sniperModel == 1 && ownName[1] && !gkind(3) ? "CUSTOM SNIPER" : w == 0 && S.rifleModel == 2 && ownName[0] && gkind(0) < 2 ? "CUSTOM" : gun_name(GID(w));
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
    int v = VHUD, gun = S.gun != 2 && AMMO && !BARE && !BUILDING; // Creative keeps the corner layout: ammo sits on top of its build bar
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
            int on = NSLOT(nadeType) == i, has = !BUYS || nadeCnt[i], out = on && wep == 5; // out: in your hand
            if (i) DrawRectangleRec((Rectangle){x - 68 * U, H - 78 * U, 23 * U, 1.5f * U}, ln);
            nade_glyph(i, (Vector2){x + 1.5f * U, H - 75.5f * U}, (out ? 1.4f : on ? 1.15f : 0.95f) * U, Fade(BLACK, 0.4f)), nade_glyph(i, (Vector2){x, H - 77 * U}, (out ? 1.4f : on ? 1.15f : 0.95f) * U, !has ? (Color){98, 104, 112, 255} : on ? WHITE : (Color){176, 182, 188, 255});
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
            int on = NSLOT(nadeType) == i, has = !BUYS || nadeCnt[i], out = on && wep == 5;
            float gx = W - 40 * U - (3 - i) * 46 * U, gy = H - 128 * U;
            if (on) DrawRectangleRec((Rectangle){gx - 20 * U, gy + 24 * U, 40 * U, 3 * U}, tc), txt(key_name(S.bind[B_NADE]), gx - 5 * U, gy - 44 * U + 4 * U, 18, Fade(tc, 0.8f));
            buy_icon(3 + i, (Vector2){gx, gy}, (out ? 0.52f : 0.42f) * U);
            if (BUYS && nadeCnt[i] > 1) txt(TextFormat("%d", nadeCnt[i]), gx + 10 * U, gy + 2 * U, 18, WHITE);
            if (out && now - drawT < 2) txt(gun_name(GID(5)), W - 28 * U - tw(gun_name(GID(5)), 22), H - 84 * U, 22, Fade(WHITE, Clamp(2 - (now - drawT), 0, 1)));
            if (!has || !on) DrawRectangleRec((Rectangle){gx - 20 * U, gy - 20 * U, 40 * U, 42 * U}, Fade(BLACK, has ? 0.25f : 0.6f));
        }
    }
    if (gun && ru < 0 && ammo[wep] * 4 <= mag(wep)) ctxt(TextFormat("%s RELOAD", key_name(S.bind[B_RELOAD])), W / 2.0f, H * 0.6f, 22, C_RED);
    if (BUYS) {
        const char *mt = TextFormat(CASH, money), *bh = TextFormat("%s  BUY  %.0fs", key_name(S.bind[B_BUY]), BUY_T - (now - roundT));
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
    float kt = now - killFxT, at = now - aceT - 0.42f; // the word lands with the chord of its sound
    const Color red = {255, 70, 85, 255};
    if (VHUD && at > 0 && at < 2.2f) { // ace: a band opens, the word drops onto it, a line of light runs through
        float a = Clamp((2.2f - at) / 0.4f, 0, 1), in = sstep(0, 0.12f, at), y = H * 0.24f, w = 460 * U * in * (1 + 0.04f * at);
        for (int i = 0, m = W / 2, k = (int)w; i < 2; i++) DrawRectangleGradientH(i ? m : m - k, (int)y, k, (int)(112 * U), Fade(red, i ? 0.8f * a : 0), Fade(red, i ? 0 : 0.8f * a));
        for (int i = 0; i < 2; i++) DrawRectangleGradientH((int)(W / 2.0f - w), (int)(y + (i ? 110 : 0) * U), (int)(2 * w), (int)fmaxf(1, 2 * U), Fade(C_GOLD, a), Fade(V_CREAM, a));
        ctxt("ACE", W / 2.0f, y + (4 - 40 * (1 - in)) * U, 104 + 90 * (1 - in), Fade(V_CREAM, a * in));
        float x = W / 2.0f - w + 2 * w * fmodf(at * 1.1f, 1);
        DrawRectanglePro((Rectangle){x, y + 56 * U, 10 * U, 112 * U}, (Vector2){5 * U, 56 * U}, 14, Fade(WHITE, 0.35f * a));
    }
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
