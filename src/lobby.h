// The front of the game: a bar with the pages, the lobby, the servers, and what you see online during a match. Included by main.c after server.h.
// Valorant style: banners of the party and START, ten seats as two rows of names. CS2 style: the party stands on the map, GO in the corner. Own drawings, only the layout follows the games.
enum { PG_HOME, PG_MODES, PG_SRV, PG_LOAD, PG_INV, PG_STATS, PG_DL };
static int navQuit, invPg; // invPg: 0 loadout, 1 every item (CS2 style)
#define NAVH (72 * U)
#define V_RED ((Color){255, 70, 85, 255})
#define GO_GREEN ((Color){76, 160, 54, 255})
static const char *STYLE_NAMES[2] = {"CS2", "VALORANT"};

static void page_go(int pg) {
    ui(FX_TICK), typeId = dragId = -1;
    if (pg <= PG_SRV) { homePg = pg, uiEat = 1; if (state != MENU) save_settings(), fix_prim(), go(MENU); }
    else if (pg == PG_LOAD || pg == PG_INV) invReturn = MENU, invPg = pg == PG_INV, go(INVENTORY);
    else if (pg == PG_STATS) load_hist(), go(PROGRESS);
    else go(DOWNLOADS);
}
static int icon_nav(int id, int k, float x) { // 0 home, 1 downloads, 2 settings, 3 quit
    Rectangle r = {x - 22 * U, NAVH / 2 - 22 * U, 44 * U, 44 * U};
    int over = hover_track(HLOB + id, r);
    Vector2 c = {x, NAVH / 2};
    Color w = Fade(WHITE, 0.6f + 0.4f * hov[HLOB + id]);
    if (k == 0) DrawTriangle((Vector2){c.x, c.y - 13 * U}, (Vector2){c.x - 14 * U, c.y}, (Vector2){c.x + 14 * U, c.y}, w), DrawRectangleRec((Rectangle){c.x - 9 * U, c.y, 18 * U, 11 * U}, w);
    else if (k == 1) DrawRectangleRec((Rectangle){c.x - 2.5f * U, c.y - 13 * U, 5 * U, 13 * U}, w), DrawTriangle((Vector2){c.x - 9 * U, c.y - 3 * U}, (Vector2){c.x, c.y + 7 * U}, (Vector2){c.x + 9 * U, c.y - 3 * U}, w), DrawRectangleRec((Rectangle){c.x - 12 * U, c.y + 10 * U, 24 * U, 3 * U}, w);
    else if (k == 2) { DrawRing(c, 5 * U, 10 * U, 0, 360, 32, w); for (int i = 0; i < 8; i++) DrawRectanglePro((Rectangle){c.x, c.y, 5 * U, 14 * U}, (Vector2){2.5f * U, 14 * U}, i * 45, i & 1 ? Fade(w, 0) : w), DrawRectanglePro((Rectangle){c.x, c.y, 5 * U, 4.5f * U}, (Vector2){2.5f * U, 14 * U}, i * 45, w); DrawCircleV(c, 4.5f * U, (Color){14, 20, 28, 255}); }
    else DrawRing(c, 9 * U, 12 * U, -60, 240, 32, w), DrawRectangleRec((Rectangle){c.x - 1.5f * U, c.y - 14 * U, 3 * U, 13 * U}, w);
    return over && LPRESS;
}
static int nav_tab(int id, const char *s, float x, float size, int on, int off) { // centred on x
    float w = tw(s, size);
    Rectangle r = {x - w / 2 - 14 * U, 0, w + 28 * U, NAVH};
    int over = hover_track(HLOB + id, r) && !off;
    ctxt(s, x, NAVH / 2 - size * 0.5f * U, size, on ? WHITE : Fade(C_TEXT, off ? 0.2f : 0.55f + 0.45f * hov[HLOB + id]));
    if (on || hov[HLOB + id] > 0.02f) DrawRectangleRec((Rectangle){r.x + 14 * U, NAVH - 6 * U, w, 3 * U}, Fade(VAL ? V_RED : WHITE, off ? 0 : on ? 1 : 0.4f * hov[HLOB + id]));
    return over && LPRESS;
}
static void nav_bar(int W, int H, int pg) {
    int to = -1, busy = netOn; // on a server: its lobby is where you play
    (void)H;
    if (uiEat) return; // this click has just opened another page
    DrawRectangleRec((Rectangle){0, 0, W, NAVH}, VAL ? (Color){9, 18, 27, 235} : (Color){14, 15, 18, 225});
    DrawRectangleRec((Rectangle){0, NAVH - 1, W, 1}, Fade(WHITE, 0.1f));
    float cx = W / 2.0f;
    if (VAL) {
        int over = hover_track(HLOB + 1, (Rectangle){cx - 140 * U, 0, 280 * U, NAVH});
        Color c = pg == PG_HOME ? (Color){34, 52, 66, 255} : ColorBrightness(V_RED, 0.12f * hov[HLOB + 1]);
        quad((Vector2){cx - 150 * U, 0}, (Vector2){cx + 150 * U, 0}, (Vector2){cx + 112 * U, NAVH}, (Vector2){cx - 112 * U, NAVH}, c);
        ctxt("PLAY", cx, 13 * U, 46, V_CREAM);
        if (over && LPRESS) to = PG_HOME;
        if (nav_tab(2, "MODES", cx - 340 * U, 21, pg == PG_MODES, busy)) to = PG_MODES;
        if (nav_tab(3, "SERVERS", cx - 218 * U, 21, pg == PG_SRV, 0)) to = PG_SRV;
        if (nav_tab(4, "COLLECTION", cx + 226 * U, 21, pg == PG_LOAD || pg == PG_INV, 0)) to = PG_LOAD;
        if (nav_tab(5, "CAREER", cx + 362 * U, 21, pg == PG_STATS, 0)) to = PG_STATS;
        static const char *T[7] = {"", "MODES", "SERVERS", "COLLECTION", "COLLECTION", "CAREER", "DOWNLOADS"};
        if (pg == PG_HOME) txt("AIM", 32 * U, 20 * U, 32, V_CREAM), txt("MASTER", 32 * U + tw("AIM", 32) + 3 * U, 20 * U, 32, V_RED);
        else {
            Rectangle b = {20 * U, 0, 250 * U, NAVH};
            int o = hover_track(HLOB + 6, b);
            Color w = Fade(V_CREAM, 0.6f + 0.4f * hov[HLOB + 6]);
            DrawLineEx((Vector2){44 * U, NAVH / 2 - 11 * U}, (Vector2){33 * U, NAVH / 2}, 3 * U, w), DrawLineEx((Vector2){33 * U, NAVH / 2}, (Vector2){44 * U, NAVH / 2 + 11 * U}, 3 * U, w);
            txt("BACK  //", 58 * U, 26 * U, 20, Fade(V_CREAM, 0.55f)), txt(T[pg], 64 * U + tw("BACK  //", 20), 26 * U, 20, V_CREAM);
            if (o && LPRESS) to = PG_HOME;
        }
    } else {
        if (icon_nav(1, 0, 48 * U)) to = PG_HOME;
        static const char *T[5] = {"INVENTORY", "LOADOUT", "PLAY", "SERVERS", "STATS"};
        static const int P2[5] = {PG_INV, PG_LOAD, PG_MODES, PG_SRV, PG_STATS};
        float x = cx - 300 * U;
        for (int i = 0; i < 5; i++) {
            float w = tw(T[i], i == 2 ? 32 : 23);
            if (nav_tab(2 + i, T[i], x + w / 2, i == 2 ? 32 : 23, pg == P2[i], i == 2 && busy)) to = P2[i];
            x += w + 38 * U;
        }
    }
    float rx = VAL ? W - 122 * U : 98 * U;
    if (icon_nav(7, 1, rx)) to = PG_DL;
    if (icon_nav(8, 2, rx + 46 * U)) ui(FX_TICK), open_settings(MENU);
    if (icon_nav(9, 3, rx + 92 * U)) navQuit = 1;
    if (!busy || (netHost && !net.in)) { // whose look, guns and movement
        float w0 = 48 * U, w1 = 104 * U, x = (VAL ? rx - 34 * U : W - 24 * U) - w0 - w1;
        for (int i = 0; i < 2; i++) {
            Rectangle r = {x + i * w0, NAVH / 2 - 17 * U, i ? w1 : w0, 34 * U};
            int over = hover_track(HLOB + 10 + i, r), on = S.style == i;
            DrawRectangleRec(r, on ? Fade(C_ACCENT, 0.9f) : Fade(WHITE, 0.07f + 0.1f * hov[HLOB + 10 + i]));
            ctxt(STYLE_NAMES[i], r.x + r.width / 2, r.y + 9 * U, 17, on && VAL ? (Color){8, 20, 24, 255} : C_TEXT);
            if (over && LPRESS && !on) ui(FX_TICK), set_style(i), uiEat = 1;
        }
    }
    if (to >= 0 && to != pg) page_go(to);
}

// ---------- small parts ----------
static int field(int id, Rectangle r, char *s, int cap, const char *hint, int hide) { // one line of text. 1: Enter
    int me = HLOB + id, on = typeId == me, over = hover_track(me, r), n = (int)strlen(s), done = 0;
    if (over && LPRESS && !on) typeId = me, on = 1, ui(FX_TICK);
    else if (LPRESS && !over && on) typeId = -1, on = 0;
    if (on) {
        int c;
        const char *clip = (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) && IsKeyPressed(KEY_V) ? GetClipboardText() : NULL;
        while ((c = GetCharPressed())) if (c >= 32 && c < 127 && n < cap - 1) s[n++] = (char)c, s[n] = 0;
        for (; clip && *clip && n < cap - 1; clip++) if (*clip >= 32 && *clip < 127) s[n++] = *clip, s[n] = 0;
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && n) s[--n] = 0;
        done = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
        if (done || IsKeyPressed(KEY_ESCAPE)) typeId = -1;
    }
    DrawRectangleRec(r, Fade(WHITE, on ? 0.16f : 0.08f + 0.05f * hov[me])), DrawRectangleLinesEx(r, fmaxf(1, 1.5f * U), on ? C_ACCENT : Fade(WHITE, 0.16f));
    char v[72];
    snprintf(v, sizeof v, "%s", s);
    if (hide) memset(v, '*', strlen(v));
    float sz = fminf(24, r.height / U * 0.52f), ty = r.y + (r.height - sz * U) / 2;
    const char *p = v;
    while (*p && tw(p, sz) > r.width - 30 * U) p++; // the end of a long text
    if (*v || on) txt(TextFormat("%s%s", p, on && (int)(GetTime() * 2) % 2 ? "|" : ""), r.x + 12 * U, ty, sz, C_TEXT);
    else txt(hint, r.x + 12 * U, ty, sz, C_MUTED);
    return done;
}
static int plain(int id, Rectangle r, const char *s, float size, Color c, int off) { // flat button, sharp corners
    int over = hover_track(HLOB + id, r) && !off;
    float h = off ? 0 : hov[HLOB + id];
    DrawRectangleRec(r, off ? Fade(WHITE, 0.07f) : ColorBrightness(c, 0.14f * h));
    DrawRectangleLinesEx(r, fmaxf(1, 1.5f * U), Fade(WHITE, off ? 0.06f : 0.18f + 0.3f * h));
    ctxt(s, r.x + r.width / 2, r.y + (r.height - size * U) / 2, size, off ? Fade(C_TEXT, 0.35f) : WHITE);
    return over && LPRESS ? ui(FX_TICK), 1 : 0;
}
static int pick_row(int id, float x, float y, float w, const char *label, const char *val, int can) { // label over a value with arrows; -1, 1: turned, 2: the value itself was clicked
    Vector2 m = GetMousePosition();
    Rectangle r = {x, y, w, 58 * U};
    int over = hover_track(HLOB + id, r) && can, d = 0;
    txt(label, x, y, 17, C_MUTED);
    txt(val, x, y + 19 * U, fminf(30, 30 * (w - 78 * U) / fmaxf(tw(val, 30), 1)), C_TEXT);
    for (int s = 0; can && s < 2; s++) {
        float ax = x + w - (s ? 14 : 48) * U, ay = y + 34 * U;
        int o = over && fabsf(m.x - ax) < 17 * U;
        DrawTriangle((Vector2){ax + (s ? 7 : -7) * U, ay}, (Vector2){ax + (s ? -5 : 5) * U, ay - (s ? 9 : -9) * U}, (Vector2){ax + (s ? -5 : 5) * U, ay + (s ? 9 : -9) * U}, o ? C_ACCENT : Fade(WHITE, 0.45f));
        if (o && LPRESS) d = s ? 1 : -1;
    }
    DrawRectangleRec((Rectangle){x, y + 57 * U, w, 1}, Fade(WHITE, 0.1f));
    if (!d && over && LPRESS && m.x < x + w - 66 * U) d = 2;
    return d ? ui(FX_TICK), d : 0;
}
static const struct { const char *name; Color a, b, line; } CARDS[8] = {
    {"Reactor", {16, 74, 92, 255}, {8, 24, 38, 255}, {80, 226, 214, 255}}, {"Heat", {186, 52, 44, 255}, {58, 14, 30, 255}, {255, 176, 92, 255}}, {"Violet", {92, 54, 176, 255}, {24, 14, 60, 255}, {220, 160, 255, 255}}, {"Harvest", {206, 146, 44, 255}, {82, 44, 18, 255}, {255, 232, 150, 255}},
    {"Moss", {60, 120, 66, 255}, {16, 40, 30, 255}, {184, 240, 140, 255}}, {"Signal", {40, 86, 190, 255}, {12, 20, 62, 255}, {130, 200, 255, 255}}, {"Rosette", {200, 70, 140, 255}, {62, 16, 56, 255}, {255, 190, 220, 255}}, {"Ash", {112, 118, 130, 255}, {30, 33, 42, 255}, {236, 232, 225, 255}}};
static void card_art(Rectangle r, int c, float a) { // a player card: two colours and a pattern
    Color l = CARDS[c &= 7].line;
    float cx = r.x + r.width / 2, cy = r.y + r.height * 0.42f, k = fmaxf(r.width, r.height);
    DrawRectangleGradientV((int)r.x, (int)r.y, (int)ceilf(r.width), (int)ceilf(r.height), Fade(CARDS[c].a, a), Fade(CARDS[c].b, a));
    BeginScissorMode((int)r.x, (int)r.y, (int)ceilf(r.width), (int)ceilf(r.height));
    for (int i = 0; i < 9; i++) {
        float t = (i + 0.5f) / 9, an = i * 40 * DEG2RAD, f = 0.1f * a;
        Vector2 o = {cx, cy};
        if (c == 0) DrawRing(o, k * 0.06f * i, k * 0.06f * i + k * 0.012f, i * 37, i * 37 + 250, 48, Fade(l, 2.2f * f));
        else if (c == 1) DrawLineEx((Vector2){r.x + k * (t * 1.6f - 0.6f), r.y + r.height}, (Vector2){r.x + k * (t * 1.6f - 0.2f), r.y}, k * 0.035f, Fade(l, (i & 1 ? 0.8f : 1.8f) * f));
        else if (c == 2) DrawPolyLinesEx(o, 3, k * 0.07f * (i + 1), i * 11, k * 0.008f, Fade(l, 2.4f * f));
        else if (c == 3) DrawTriangle(o, (Vector2){cx + cosf(an + 0.2f) * k, cy + sinf(an + 0.2f) * k}, (Vector2){cx + cosf(an) * k, cy + sinf(an) * k}, Fade(l, 1.6f * f)), DrawCircleV(o, k * 0.02f * i, Fade(l, 0.5f * f));
        else if (c == 4) DrawPoly((Vector2){r.x + fmodf(i * 0.37f, 1) * r.width, r.y + t * r.height}, 6, k * (0.05f + 0.02f * (i % 3)), 15 * i, Fade(l, 1.2f * f));
        else if (c == 5) for (int j = 0; j < 9; j++) DrawCircleV((Vector2){r.x + r.width * t, r.y + r.height * (j + 0.5f) / 9}, k * 0.004f * (1 + (i * j) % 4), Fade(l, 3 * f));
        else if (c == 6) DrawEllipse((int)(cx + cosf(an) * k * 0.13f), (int)(cy + sinf(an) * k * 0.13f), k * 0.12f, k * 0.12f, Fade(l, 1.1f * f));
        else DrawLineEx((Vector2){r.x, r.y + r.height * t}, (Vector2){cx, r.y + r.height * t - r.width * 0.3f}, k * 0.014f, Fade(l, 1.8f * f)), DrawLineEx((Vector2){cx, r.y + r.height * t - r.width * 0.3f}, (Vector2){r.x + r.width, r.y + r.height * t}, k * 0.014f, Fade(l, 1.8f * f));
    }
    EndScissorMode();
}
static void ping_bars(float x, float y, int ms, float a) { // four bars growing to the right, their right foot at x, y
    for (int i = 0; i < 4; i++) DrawRectangleRec((Rectangle){x - (4 - i) * 6 * U, y - (5 + 3.5f * i) * U, 4 * U, (5 + 3.5f * i) * U}, Fade(i < (ms < 50 ? 4 : ms < 100 ? 3 : ms < 180 ? 2 : 1) ? ms < 100 ? C_ACCENT : C_GOLD : WHITE, i < (ms < 50 ? 4 : ms < 100 ? 3 : ms < 180 ? 2 : 1) ? a : 0.2f * a));
}

// ---------- the party ----------
static int seat_n, seat[NPL]; // who is here, you first
static void seats(void) {
    if (!netOn) memset(&P[0].i, 0, sizeof P[0].i), P[0].i.used = 1, P[0].i.level = my_level(), P[0].i.rank = my_rank(), P[0].i.card = S.card, snprintf(P[0].i.name, sizeof P[0].i.name, "%s", myName), net.id = 0;
    seat_n = 0;
    for (int k = 0; k < NPL; k++) { int i = (net.id + k) % NPL; if (P[i].i.used && (!netOn || netLink)) seat[seat_n++] = i; }
}
static int own_gid(void) { return S.gun == 1 ? 3 + 8 * (VAL && S.sniperModel > 1 ? S.sniperModel - 1 : 0) : VAL ? 8 * S.recoilPat : 0; } // the primary of your loadout
static int seat_fit(int i) { return i % 5 + 5 * (netOn && net.kind && P[i].i.team != P[net.id].i.team); }
static Body seat_body(int i, Vector3 p, float yw) {
    int me = i == net.id, g = me ? own_gid() : gun_ok(P[i].s.gun) && (P[i].s.gun & 7) != 2 ? P[i].s.gun : 0;
    Color suit = seat_fit(i) > 4 ? (Color){150, 118, 78, 255} : (Color){84, 98, 122, 255};
    if (VAL) suit = ColorLerp(suit, CARDS[P[i].i.card & 7].a, 0.5f); // Realistic quality has its own outfits
    else g &= 7;
    return (Body){p, {0}, {p.x, p.y + EYE, p.z}, yw, -24, 0, i * 1.7f, g, 0, me ? S.knife : -1, suit, {58, 64, 76, 255}, 1 + (me ? skin_of(wp_of(g, 0)) : P[i].s.skin % NSKIN)};
}
#define LOBBY3D (state == MENU && homePg == PG_HOME && !VAL)
static Camera3D lobCam;
static Vector3 seatAt[NPL];
static Vector3 lobby_spot(Vector3 eye, float yw, int k) { // place k in the line, on the floor
    Vector3 f = forward_dir(yw, 0), rt = {-f.z, 0, f.x};
    int row = k >= 5, q = k % 5;
    Vector3 p = Vector3Add(eye, Vector3Add(Vector3Scale(f, 7 + row * 1.5f + (q + 1) / 2 * 0.3f), Vector3Scale(rt, (q + 1) / 2 * (q & 1 ? 1 : -1) * 1.12f + row * 0.56f)));
    return p.y = ONMAP && !FNITE && MD->v ? floor_h(p.x, p.z) : 0, p;
}
static Vector3 lobby_eye(Vector3 e, float *yw) { // turns to where the whole line has room
    static float turn;
    static int was = -1;
    int key = S.siteMap * 64 + siteI * 2 + S.mode * 4096;
    if (FNITE) return (Vector3){10, EYE - 0.35f, 4};
    if (ONMAP && key != was) {
        was = key;
        float ground = e.y - EYE;
        for (int j = 0, best = -1; j < 16; j++) {
            float t = (j + 1) / 2 * (j & 1 ? 22.5f : -22.5f);
            int ok = 0;
            for (int k = 0; k < 10; k++) { Vector3 p = lobby_spot(e, *yw + t, k); ok += fabsf(p.y - ground) < 0.4f && !in_block(p.x, p.z, 0.6f) && clear_line(e, Vector3Add(p, (Vector3){0, 1.4f, 0})); }
            if (ok > best) best = ok, turn = t;
        }
    }
    if (ONMAP) *yw += turn;
    return e.y -= 0.35f, e;
}
static void lobby_line(Vector3 eye, float yw, float now, int mode) { // CS2: the party in a line before you, you in the middle, five in front
    seats();
    for (int k = 0; k < seat_n; k++) {
        int i = seat[k];
        Vector3 p = lobby_spot(eye, yw, k);
        Body b = seat_body(i, p, atan2f(eye.x - p.x, p.z - eye.z) * RAD2DEG);
        seatAt[k] = Vector3Add(p, (Vector3){0, EYE + 0.24f, 0});
        fitI = seat_fit(i), draw_body(&b, now + i * 0.7f, mode), fitI = 0;
    }
}
static RenderTexture seatRT[NPL], agentRT;
static int botsPg, botSel; // the page of the bots is open, the one under the mouse
static int seatKey[NPL], agentOn; // agentOn: the CS2 loadout shows you
static void body_shot(RenderTexture *rt, int w, int h, const Body *b, float now, int camLoc, Camera3D c) { // one soldier into a picture
    if (rt->texture.width != w || rt->texture.height != h) {
        if (rt->id) UnloadRenderTexture(*rt);
        *rt = LoadRenderTexture(w, h), SetTextureFilter(rt->texture, TEXTURE_FILTER_BILINEAR);
    }
    float zero = 0, f4[4] = {0};
    real_frame(REAL);
    SetShaderValue(sh, siteLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, shOnLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, headLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, flashLoc, f4, SHADER_UNIFORM_VEC4), SetShaderValue(sh, camLoc, &c.position, SHADER_UNIFORM_VEC3);
    BeginTextureMode(*rt), ClearBackground(BLANK), BeginMode3D(c), draw_body(b, now, 2), EndMode3D(), EndTextureMode();
}
static void lobby_render(int camLoc, float now) { // before the frame: pictures of the soldiers
    if (state == MENU && botsPg) { // the bot under the mouse
        int g = bot_gun(botSel), foe = botSel > 3;
        Body b = {{0}, {0}, {0, EYE, 0}, 168 + 14 * sinf(now * 0.6f), -24, 0, botSel * 1.7f, g < 0 ? 0 : g, 0, -1, foe ? (Color){150, 46, 52, 255} : (Color){44, 92, 132, 255}, {58, 64, 76, 255}, 1};
        fitI = bot_fit(botSel, foe), body_shot(&agentRT, (int)(300 * fmaxf(U, 1)), (int)(520 * fmaxf(U, 1)), &b, now, camLoc, (Camera3D){{0, 0.62f * EYE, 3.3f * EYE}, {0, 0.545f * EYE, 0}, {0, 1, 0}, 20.5f, CAMERA_PERSPECTIVE}), fitI = 0;
    }
    if (state == INVENTORY && agentOn) {
        Body b = seat_body(net.id, (Vector3){0}, 172);
        body_shot(&agentRT, (int)(520 * fmaxf(U, 1)), (int)(860 * fmaxf(U, 1)), &b, now, camLoc, (Camera3D){{0, 0.62f * EYE, 3.3f * EYE}, {0, 0.545f * EYE, 0}, {0, 1, 0}, 20.5f, CAMERA_PERSPECTIVE});
        agentOn = 0;
    }
    static int second; // the first frame of the program: the light is not set yet
    if (state != MENU || homePg != PG_HOME || !VAL || !second++) return;
    seats();
    for (int k = 0; k < seat_n; k++) {
        int i = seat[k];
        Body b = seat_body(i, (Vector3){0}, 160 + 40 * (i % 2));
        int key = 1 + b.wep + 64 * b.skin + 2048 * seat_fit(i) + 32768 * S.quality + 262144 * P[i].i.card;
        if (key == seatKey[k]) continue;
        fitI = seat_fit(i), body_shot(&seatRT[k], 440, 760, &b, 0.9f * i, camLoc, (Camera3D){{0, 0.78f * EYE, 3 * EYE}, {0, 0.72f * EYE, 0}, {0, 1, 0}, 17, CAMERA_PERSPECTIVE}), fitI = 0, seatKey[k] = key;
        SetTextureFilter(seatRT[k].texture, (GenTextureMipmaps(&seatRT[k].texture), TEXTURE_FILTER_TRILINEAR));
        break; // one a frame
    }
}
static void draw_rt(RenderTexture *t, Rectangle r, Color c) { // the whole picture, centred in r
    if (!t->id) return;
    float s = fminf(r.width / t->texture.width, r.height / t->texture.height), w = t->texture.width * s, h = t->texture.height * s;
    DrawTexturePro(t->texture, (Rectangle){0, 0, (float)t->texture.width, (float)-t->texture.height}, (Rectangle){r.x + (r.width - w) / 2, r.y + (r.height - h) / 2, w, h}, (Vector2){0}, 0, c);
}
static const char *rank_str(int r) { return r > 0 && r < 19 ? RANKS[r - 1] : "Unranked"; }
static void name_fit(const char *s, float cx, float y, float size, float w, Color c) { size = fminf(size, size * w / fmaxf(tw(s, size), 1)), ctxt(s, cx, y, size, c); }
static void copy_code(void) { SetClipboardText(TextFormat("Join me in AimMaster. Code: %s", my_code())); }
static void lobby_open(void) { if (!netOn && srv_open()) msg = "Your party is open. Send the code to your friends", msgT = (float)GetTime(); }
static void quick_host(int a, int b) { // an arena of a against b on a map that fits, five against five with the bomb, or everybody against everybody (a 0)
    if (netOn && !netHost) return;
    S.srvKind = a == 5 ? K_TAC : a ? K_ARENA : K_DM;
    if (a && a < 5) S.srvA = a, S.srvB = b;
    if (!netOn && !srv_open()) return;
    srv_rules(), S.siteMap = a && a + b < 6 ? DUEL : 0, homePg = PG_HOME, uiEat = 1, msg = "Your server is open. Send the code to your friends", msgT = (float)GetTime();
}
static const char *rules_str(int kind, int a, int b) { return kind == K_DM || kind == K_TAC ? KINDS[kind] : TextFormat("%s   %dv%d", KINDS[kind], a, b); }
static int kick_btn(int k, int i, float x, float y) { // the host's x on a player
    if (!netHost || !netOn || i == net.id) return 0;
    Rectangle r = {x, y, 28 * U, 28 * U};
    int over = hover_track(HLOB + 20 + k, r);
    DrawRectangleRec(r, Fade(V_RED, 0.25f + 0.7f * hov[HLOB + 20 + k])), ctxt("x", x + 14 * U, y + 1 * U, 24, WHITE);
    if (over && LPRESS) return host_kick(i), ui(FX_TICK), 1;
    return 0;
}
static void banner(int k, Rectangle r) { // Valorant: seat k as a hanging banner
    float tip = r.width * 0.34f, x1 = r.x + r.width, y1 = r.y + r.height - tip, cx = r.x + r.width / 2;
    Vector2 e[5] = {{r.x, r.y}, {r.x, y1}, {cx, r.y + r.height}, {x1, y1}, {x1, r.y}};
    if (k >= seat_n) { // empty: a click opens the party, or copies its code
        r = (Rectangle){r.x + r.width * 0.08f, r.y, r.width * 0.84f, r.height * 0.36f};
        int over = hover_track(HLOB + 30 + k, r);
        float h = hov[HLOB + 30 + k], m = r.y + r.height / 2;
        DrawRectangleRec(r, Fade((Color){70, 130, 140, 255}, 0.1f + 0.14f * h)), DrawRectangleLinesEx(r, 1.5f * U, Fade(WHITE, 0.16f + 0.4f * h));
        DrawRectangleRec((Rectangle){cx - 14 * U, m - 24 * U, 28 * U, 3 * U}, Fade(WHITE, 0.6f + 0.4f * h)), DrawRectangleRec((Rectangle){cx - 1.5f * U, m - 36.5f * U, 3 * U, 28 * U}, Fade(WHITE, 0.6f + 0.4f * h));
        ctxt(!netOn ? "INVITE" : netHost ? "COPY CODE" : "OPEN SEAT", cx, m + 12 * U, 19, Fade(C_TEXT, 0.6f + 0.4f * h));
        if (over && LPRESS) { ui(FX_TICK); if (!netOn) lobby_open(); else if (netHost) copy_code(), msg = "Code copied", msgT = (float)GetTime(); }
        return;
    }
    int i = seat[k], own = i == net.id;
    const PInfo *p = &P[i].i;
    Color l = CARDS[p->card & 7].line, b = CARDS[p->card & 7].b;
    card_art((Rectangle){r.x, r.y, r.width, y1 - r.y}, p->card, 1);
    DrawTriangle(e[1], e[2], e[3], b), DrawTriangle((Vector2){r.x + tip * 0.5f, y1}, (Vector2){cx, r.y + r.height - tip * 0.5f}, (Vector2){x1 - tip * 0.5f, y1}, Fade(l, 0.16f));
    float ny = r.y + r.height * 0.62f;
    BeginScissorMode((int)r.x, (int)r.y, (int)ceilf(r.width), (int)(ny - r.y + 4 * U));
    if (seatKey[k]) draw_rt(&seatRT[k], (Rectangle){r.x - r.width * 0.2f, r.y + r.height * 0.07f, r.width * 1.4f, r.height * 0.72f}, WHITE);
    EndScissorMode();
    DrawRectangleGradientV((int)r.x, (int)(ny - 70 * U), (int)ceilf(r.width), (int)(70 * U) + 1, Fade(b, 0), Fade(b, 0.9f));
    DrawSplineLinear(e, 5, 2.5f * U, l), DrawRectangleRec((Rectangle){r.x - 4 * U, r.y - 3 * U, r.width + 8 * U, 4 * U}, own ? C_GOLD : V_CREAM);
    const char *lv = TextFormat("%d", p->level);
    float lw = fmaxf(tw(lv, 18) + 22 * U, 46 * U);
    DrawRectangleRec((Rectangle){cx - lw / 2, r.y - 15 * U, lw, 26 * U}, (Color){12, 22, 32, 255}), DrawRectangleLinesEx((Rectangle){cx - lw / 2, r.y - 15 * U, lw, 26 * U}, 1.5f * U, own ? C_GOLD : V_CREAM), ctxt(lv, cx, r.y - 11 * U, 18, V_CREAM);
    if (netOn) ping_bars(x1 - 8 * U, r.y - 8 * U, p->ping, 0.9f);
    ctxt(netOn && i == 0 ? "HOST" : "READY", cx, ny - 26 * U, 17, V_CREAM);
    DrawRectangleRec((Rectangle){r.x - 4 * U, ny, r.width + 8 * U, 38 * U}, own ? (Color){240, 204, 122, 255} : V_CREAM);
    name_fit(p->name, cx, ny + 7 * U, 25, r.width - 12 * U, (Color){16, 24, 34, 255});
    ctxt(rank_str(p->rank), cx, ny + 50 * U, 19, Fade(V_CREAM, 0.85f));
    float g = 15 * U * r.width / (220 * U);
    DrawPoly((Vector2){cx, r.y + r.height - tip * 0.34f}, 4, g, 0, l), DrawPoly((Vector2){cx, r.y + r.height - tip * 0.34f}, 4, g * 0.55f, 0, b);
    kick_btn(k, i, x1 - 34 * U, r.y + 14 * U);
}
static void seat_strip(int k, int i, Rectangle r) { // one line of the ten-player lobby. k -1: empty
    if (k < 0) { // free: the host's click copies the code
        int id = HLOB + 170 + i, over = hover_track(id, r) && netHost;
        DrawRectangleRec(r, Fade(WHITE, 0.035f + 0.05f * hov[id] * netHost)), DrawRectangleLinesEx(r, 1, Fade(WHITE, 0.1f)), ctxt(over ? "Copy the code" : net.kind == K_TAC ? "Bot" : "Free seat", r.x + r.width / 2, r.y + r.height / 2 - 12 * U, 22, Fade(WHITE, over ? 0.9f : 0.3f));
        if (over && LPRESS) ui(FX_TICK), copy_code(), msg = "Code copied", msgT = (float)GetTime();
        return;
    }
    const PInfo *p = &P[i].i;
    int own = i == net.id;
    float m = r.y + r.height / 2;
    card_art(r, p->card, 0.95f), DrawRectangleGradientH((int)r.x, (int)r.y, (int)r.width, (int)r.height, Fade(BLACK, 0.55f), Fade(BLACK, 0.1f));
    BeginScissorMode((int)r.x, (int)r.y, (int)r.width, (int)r.height);
    if (seatKey[k]) draw_rt(&seatRT[k], (Rectangle){r.x + r.width - 230 * U, r.y - 82 * U, 190 * U, r.height * 3.6f}, WHITE);
    EndScissorMode();
    DrawRectangleRec((Rectangle){r.x, r.y, 5 * U, r.height}, own ? C_GOLD : CARDS[p->card & 7].line);
    txt(p->name, r.x + 22 * U, m - 27 * U, fminf(28, 28 * (r.width - 250 * U) / fmaxf(tw(p->name, 28), 1)), own ? C_GOLD : V_CREAM);
    txt(TextFormat("LEVEL %d     %s%s", p->level, rank_str(p->rank), i == 0 ? "     HOST" : ""), r.x + 22 * U, m + 6 * U, 17, Fade(V_CREAM, 0.7f));
    if (i) ping_bars(r.x + r.width - 14 * U, r.y + r.height - 10 * U, p->ping, 0.9f);
    if (own) DrawRectangleLinesEx(r, 2 * U, Fade(C_GOLD, 0.8f));
    kick_btn(k, i, r.x + r.width - 36 * U, r.y + 8 * U);
}
static void map_turn(int d) { // the next map of this style. A server also has the small arena
    int all = NMAPS + (netOn && net.kind != K_TAC);
    S.siteMap = (S.siteMap + d + all) % all;
    if (!netOn) save_settings();
}
static int clip_code(char *out, int cap) { // a party code in the clipboard: looked for once a second
    static char c[16];
    static float t = -9;
    char k[8];
    unsigned ip;
    if ((float)GetTime() - t > 1) {
        const char *s = GetClipboardText();
        t = (float)GetTime(), *c = 0;
        if (s && strlen(s) < 200) { if (ONHUB && room_code(s, k)) strcpy(c, k); else for (const char *w = s; *w; w += strcspn(w, " \n"), w += strspn(w, " \n")) { char x[16]; snprintf(x, sizeof x, "%.*s", (int)strcspn(w, " \r\n"), w); if (strlen(x) == 8 && x[4] == '-' && code_ip(x, &ip)) strcpy(c, x); } }
        if (netOn && netHost && !strcmp(c, my_code())) *c = 0;
    }
    return snprintf(out, cap, "%s", c), *c != 0;
}
static float sec_head(float x, float y, float w, const char *s) { // a heading in the lobby's panels; returns where its rows start
    txt(s, x, y, 18, Fade(C_TEXT, 0.6f)), DrawRectangleRec((Rectangle){x + tw(s, 18) + 12 * U, y + 9 * U, w - tw(s, 18) - 12 * U, 1}, Fade(WHITE, 0.14f));
    return y + 32 * U;
}
static float quick_starts(float x, float y, float w) { // one click and you train: the warm-up, today's challenge, what you are worst at
    int wk = weakest(skill, NSK), m[3] = {WARM[0], DAILY, SK_DRILL[wk < 0 ? 0 : wk]};
    const char *t[3] = {"Warm-up", "Daily challenge", MODES[m[2]].name};
    y = sec_head(x, y, w, "QUICK START");
    for (int i = 0; i < 3; i++, y += 66 * U) {
        const Mode *M = &MODES[m[i]];
        Rectangle r = {x, y, w, 60 * U};
        int over = hover_track(HLOB + 182 + i, r);
        float h = hov[HLOB + 182 + i];
        DrawRectangleRec(r, Fade(WHITE, 0.05f + 0.07f * h)), DrawRectangleGradientH((int)r.x, (int)r.y, (int)(r.width * 0.6f), (int)r.height, Fade(M->a, 0.5f + 0.4f * h), Fade(M->a, 0));
        tri((Vector2){x + 28 * U, y + 30 * U}, (22 + 4 * h) * U, 1, WHITE);
        txt(t[i], x + 58 * U, y + 9 * U, 25, C_TEXT);
        txt(!i ? "Six drills, a level for every skill" : i == 1 ? S.dailyDay == today() ? TextFormat("Best today %d", S.dailyBest) : "Everybody gets the same targets" : wk < 0 ? "New here? Start with this one" : TextFormat("Your weakest skill: %s, %.0f", SK_NAMES[wk], skill[wk]), x + 58 * U, y + 36 * U, 16, C_MUTED);
        if (over && LPRESS) { ui(FX_TICK); if (!i) warm_go(0); else select_mode(m[i]), start_round(); }
    }
    return y;
}
static void lobby_controls(float x, float y, float w, int quick) { // what is played, the map, the code of the party, joining another one
    static char joinTo[64];
    static float copyT = -9, tall; // tall: of the panel behind, from the last frame
    float now = (float)GetTime(), y0 = y;
    int host = netOn && netHost, d;
    panel((Rectangle){x - 16 * U, y - 16 * U, w + 32 * U, tall + 32 * U}, 0.72f);
    if (netOn) {
        if ((d = pick_row(40, x, y, w, "MODE", KINDS[net.kind], host))) S.srvKind = (S.srvKind + (d == -1 ? NKIND - 1 : 1)) % NKIND, srv_rules();
        y += 66 * U;
    } else { // the mode as its card: a click shows them all, the arrows go through its tab
        Rectangle c = {x, y, w, 172 * U};
        int over = hover_track(HLOB + 40, c);
        card(S.mode, c, hov[HLOB + 40] * 0.5f, 0);
        d = 0;
        for (int i = 0; i < 2; i++) if (plain(180 + i, (Rectangle){x + w - (i ? 50 : 90) * U, y + 122 * U, 36 * U, 36 * U}, i ? ">" : "<", 22, Fade(BLACK, 0.45f), 0)) d = i ? 1 : -1;
        txt("CHANGE MODE", x + 18 * U, y + 14 * U, 17, Fade(WHITE, 0.55f + 0.45f * hov[HLOB + 40]));
        if (d) {
            int m = S.mode;
            do m = (m + d + NM) % NM; while (m == ARENA || menu_tab(m) != menu_tab(S.mode));
            select_mode(m);
        } else if (over && LPRESS) page_go(PG_MODES);
        y += 182 * U;
    }
    if (ONMAP && !FNITE) { if ((d = pick_row(41, x, y, w, "MAP", MAP_NAMES[S.siteMap], !netOn || host))) map_turn(d == -1 ? -1 : 1); y += 66 * U; }
    if (!netOn && BOTTED) { if ((d = pick_row(115, x, y, w, "BOTS", LEVELS[S.botLevel], 1))) S.botLevel = (S.botLevel + (d == -1 ? 2 : 1)) % 3, save_settings(); y += 62 * U; if (S.mode == TAC || S.mode == DM) { if (plain(BOTID + 75, (Rectangle){x, y, w, 40 * U}, "CUSTOMIZE BOTS", 20, Fade(C_ACCENT, 0.3f), 0)) botsPg = 1, uiEat = 1; y += 50 * U; } }
    if (netOn) {
        if ((d = pick_row(42, x, y, w, net.kind >= K_ARENA ? "ROUNDS TO WIN" : net.kind ? "TEAM KILLS TO WIN" : "KILLS TO WIN", TextFormat("%d", net.limit), host))) S.srvLimit = (S.srvLimit + (d == -1 ? 3 : 1)) % 4, srv_rules();
        y += 66 * U;
        if (net.kind == K_TAC) { if (host && (d = pick_row(115, x, y, w, "BOTS", LEVELS[S.botLevel], 1))) S.botLevel = (S.botLevel + (d == -1 ? 2 : 1)) % 3; if (!host) y -= 66 * U; } // the teams are always five
        else if (net.kind) for (int t = 0; t < 2; t++) { // 1v1, 1v2 .. 5v5
            int *z = t ? &S.srvB : &S.srvA;
            float hw = w / 2 - 8 * U;
            if ((d = pick_row(93 + t, x + t * (w - hw), y, hw, t ? "TEAM B" : "TEAM A", TextFormat("%d", net.size[t]), host))) {
                int was = *z;
                *z = (*z - 1 + (d == -1 ? 4 : 1)) % 5 + 1;
                if (S.srvA + S.srvB < net_count()) *z = was; // nobody loses the seat
                srv_rules();
            }
        }
        else if ((d = pick_row(43, x, y, w, "SEATS", TextFormat("%d of %d taken", net_count(), net.max), host))) {
            int m = net.max + (d == -1 ? -1 : 1), top = 1;
            for (int i = 0; i < NPL; i++) if (P[i].i.used) top = i + 1; // never below somebody's seat
            net.max = S.srvMax = m > NPL ? (top > 2 ? top : 2) : m < 2 || m < top ? NPL : m;
        }
        y += 66 * U;
    }
    if (netOn && net.kind && net.phase == PH_LOBBY) { if (plain(48, (Rectangle){x, y + 4 * U, w, 42 * U}, "SWITCH TEAM", 20, Fade(WHITE, 0.12f), !team_room(!P[net.id].i.team))) net.wish = !P[net.id].i.team; y += 58 * U; }
    if (quick && !netOn) y = quick_starts(x, y + 10 * U, w);
    y = sec_head(x, y + 10 * U, w, netOn ? host ? "SEND THIS CODE TO FRIENDS" : "YOU ARE ON" : "PLAY WITH FRIENDS");
    if (host) {
        const char *c = my_code();
        Rectangle r = {x, y, w, 58 * U};
        int over = hover_track(HLOB + 44, r);
        DrawRectangleRec(r, Fade(C_GOLD, 0.14f + 0.14f * hov[HLOB + 44])), DrawRectangleLinesEx(r, 1.5f * U, Fade(C_GOLD, 0.7f));
        txt(*c ? c : "No network", x + 16 * U, y + 11 * U, 36, C_GOLD), txt(now - copyT < 2 ? "COPIED" : "COPY", x + w - 16 * U - tw(now - copyT < 2 ? "COPIED" : "COPY", 20), y + 19 * U, 20, C_TEXT);
        if (over && LPRESS) copy_code(), copyT = now, ui(FX_TICK);
        char m[160];
        snprintf(m, sizeof m, "%s", *hub.code ? "Works from anywhere" : upnp_msg());
        char *l2 = strstr(m, ". "); // two lines
        if (l2 && l2[2]) *l2 = 0, txt(l2 + 2, x, y + 80 * U, 15, C_MUTED);
        txt(m, x, y + 62 * U, 15, C_MUTED), y += 106 * U;
    } else if (netOn) pick_row(44, x, y, w, "SERVER", *net.name ? net.name : "...", 0), y += 66 * U;
    else {
        if (plain(45, (Rectangle){x, y, w, 50 * U}, "OPEN A PARTY", 24, Fade(C_ACCENT, 0.55f), 0)) lobby_open();
        y += 60 * U;
        if (!*joinTo && typeId != HLOB + 46) { char c[16]; if (clip_code(c, sizeof c) && plain(47, (Rectangle){x, y, w, 46 * U}, TextFormat("JOIN  %s", c), 24, Fade(C_GOLD, 0.55f), 0)) *joinPass = 0, srv_join(c); else if (*c) { y += 62 * U; goto named; } } // copied from a chat: one click
        int go2 = field(46, (Rectangle){x, y, w - 92 * U, 46 * U}, joinTo, sizeof joinTo, "Code of a friend", 0);
        if ((plain(47, (Rectangle){x + w - 84 * U, y, 84 * U, 46 * U}, "JOIN", 21, Fade(WHITE, 0.14f), !*joinTo) || go2) && *joinTo) *joinPass = 0, srv_join(joinTo);
        y += 62 * U;
    }
named:
    txt("YOUR NAME", x, y, 17, C_MUTED);
    static int typing;
    field(49, (Rectangle){x, y + 22 * U, w, 42 * U}, myName, sizeof myName, "Player", 0);
    if (typing && typeId != HLOB + 49) { if (!*myName) strcpy(myName, "Player"); profile_save(); }
    typing = typeId == HLOB + 49, tall = y + 64 * U - y0;
}
static const char *match_line(void) { // the map, the bots and the length of what START starts
    static char s[96];
    if (netOn) return snprintf(s, sizeof s, "%s   |   first to %d", MAP_NAMES[S.siteMap], net.limit), s;
    snprintf(s, sizeof s, "%s%s%s%s%s", ONMAP && !FNITE ? MAP_NAMES[S.siteMap] : "", ONMAP && !FNITE ? "   |   " : "", BOTTED ? LEVELS[S.botLevel] : "", BOTTED ? " bots   |   " : "", UNTIMED(S.mode) ? "no time limit" : S.mode == MATCH || S.mode == TAC ? TextFormat("first to %d", WINS) : VDM ? TextFormat("first to %d, 9 minutes", VDM_KILLS) : TextFormat("%.0f seconds", RLEN));
    return s;
}
static int start_state(void) { return !netOn ? 1 : netHost ? net.phase == PH_LOBBY : 0; }
static const char *start_label(int cs) { return !netOn || netHost ? cs ? "GO" : "START" : netLink ? "WAITING FOR HOST" : "CONNECTING"; }
static void start_go(void) { if (netOn) host_start(); else start_round(); }
static void lobby_leave(void) { net_leave(NULL); }
static void lobby_val(int W, int H) {
    float wide = W / U, x0 = 40 * U, lw = 326 * U, gap = 16 * U, now = (float)GetTime();
    float ax = x0 + lw + 40 * U, aw = (wide > 1750 ? W - 400 * U : W - 24 * U) - ax;
    seats();
    int ten = netOn && netLink && (net.max > 5 || net.kind);
    if (!ten) { // five banners, yours in the middle and larger
        float k = fminf(1, aw / (1096 * U)), cw = 200 * U * k, mw = 236 * U * k, x = ax + (aw - 4 * cw - mw - 4 * gap) / 2, y = 204 * U, h = 640 * U * fminf(1, k + 0.12f);
        int seatsN = netOn && netLink ? net.max : 5;
        for (int c = 0; c < 5; c++) {
            int s = (int[]){3, 1, 0, 2, 4}[c]; // seat numbers from left to right
            float w = c == 2 ? mw : cw, dy = c == 2 ? 0 : c == 1 || c == 3 ? 34 * U : 68 * U;
            if (s < seatsN) banner(s, (Rectangle){x, y + dy, w, h - 1.6f * dy});
            x += w + gap;
        }
    } else { // the custom game lobby: five and five
        float cw = (aw - 64 * U) / 2, rh = 96 * U, y = 226 * U;
        int n[2] = {0};
        for (int t = 0; t < 2; t++) {
            float x = ax + t * (cw + 64 * U);
            Color c = t ? V_RED : (Color){70, 200, 180, 255};
            const char *h = net.kind ? t ? "TEAM B" : "TEAM A" : t ? "" : "PLAYERS";
            int in = 0;
            for (int k = 0; k < seat_n; k++) in += !net.kind || P[seat[k]].i.team == t;
            const char *of = net.kind ? TextFormat("%d / %d", in, net.size[t]) : t ? "" : TextFormat("%d / %d", in, net.max);
            txt(h, x, y - 42 * U, 28, net.kind ? c : V_CREAM), txt(of, x + cw - tw(of, 24), y - 40 * U, 24, Fade(V_CREAM, 0.7f)), DrawRectangleRec((Rectangle){x, y - 8 * U, cw, 3 * U}, net.kind ? c : Fade(V_CREAM, 0.5f));
        }
        for (int i = 0, m = 0; i < NPL; i++) for (int k = 0; k < seat_n; k++) if (seat[k] == i) {
            int t = net.kind ? P[i].i.team : m++ >= 5;
            if (n[t] < 5) seat_strip(k, i, (Rectangle){ax + t * (cw + 64 * U), y + n[t]++ * (rh + 8 * U), cw, rh}); // shortcut: a team of more than five shows five names here; everybody plays all the same
        }
        for (int t = 0, left = net.max - seat_n; t < 2; t++) for (; n[t] < (net.kind ? net.size[t] : 5) && left > 0; left--) seat_strip(-1, t * 5 + n[t], (Rectangle){ax + t * (cw + 64 * U), y + n[t]++ * (rh + 8 * U), cw, rh});
        if (net.kind) ctxt("VS", ax + aw / 2, y + 0.5f * (net.size[0] > net.size[1] ? net.size[0] : net.size[1]) * (rh + 8 * U) - 26 * U, 40, V_CREAM);
    }
    lobby_controls(x0, 112 * U, lw, wide <= 1750);
    if (wide > 1750) {
        float qx = W - 380 * U;
        media_player(qx, 96 * U, 356 * U);
        if (!netOn) panel((Rectangle){qx, 216 * U, 356 * U, 260 * U}, 0.72f), quick_starts(qx + 16 * U, 232 * U, 324 * U);
    } else media_player(x0 - 16 * U, H - 130 * U, lw + 32 * U);
    float by = H - 154 * U, cx = ax + aw / 2, bw = 360 * U;
    ctxt(netOn ? rules_str(net.kind, net.size[0], net.size[1]) : MODES[S.mode].name, cx, 88 * U, 46, V_CREAM), ctxt(match_line(), cx, 138 * U, 21, Fade(V_CREAM, 0.65f));
    int can = start_state();
    if (plain(50, (Rectangle){cx - bw / 2, by, bw, 76 * U}, start_label(0), can ? 50 : 26, V_RED, !can) || (can && typeId < 0 && state == MENU && IsKeyPressed(KEY_ENTER))) start_go();
    if (plain(52, (Rectangle){cx - bw / 2, by + 86 * U, bw, 42 * U}, netOn ? netHost ? "CLOSE PARTY" : "LEAVE PARTY" : "FIND A SERVER", 20, (Color){52, 78, 92, 255}, 0)) { if (netOn) lobby_leave(); else page_go(PG_SRV); }
    if (now - msgT < 5) ctxt(msg, cx, by - 38 * U, 22, C_GOLD);
}
static void lobby_cs(int W, int H) {
    float now = (float)GetTime(), lw = 340 * U, rw = 340 * U, rx = W - rw - 24 * U, cx = W / 2.0f, top = 0;
    DrawRectangleGradientH(0, 0, (int)(W * 0.32f), H, Fade(BLACK, 0.5f), Fade(BLACK, 0)), DrawRectangleGradientH((int)(W * 0.7f), 0, (int)(W * 0.3f) + 1, H, Fade(BLACK, 0), Fade(BLACK, 0.66f));
    for (int k = 0; k < seat_n; k++) { // names over their heads
        Vector2 q = GetWorldToScreenEx(seatAt[k], lobCam, W, H);
        if (k == 0) top = q.y;
        const PInfo *p = &P[seat[k]].i;
        float w = fmaxf(tw(p->name, 20), 60 * U) + 48 * U;
        q.y = top - (k >= 5) * 38 * U;
        DrawRectangleRec((Rectangle){q.x - w / 2, q.y - 34 * U, w, 32 * U}, Fade(BLACK, 0.55f)), card_art((Rectangle){q.x - w / 2, q.y - 34 * U, 32 * U, 32 * U}, p->card, 1);
        txt(p->name, q.x - w / 2 + 40 * U, q.y - 28 * U, 20, seat[k] == net.id ? C_GOLD : WHITE);
    }
    lobby_controls(36 * U, 112 * U, lw - 14 * U, 1);
    float y = 112 * U; // the party
    txt(netOn ? *net.name ? net.name : "Connecting..." : "YOUR PARTY", rx, y, 22, C_TEXT), y += 36 * U;
    for (int t = 0; t < 2; t++) {
        if (t && !net.kind) break;
        if (netOn && net.kind) {
            Color tc = t ? (Color){232, 200, 110, 255} : (Color){130, 186, 255, 255};
            int n = 0;
            for (int k = 0; k < seat_n; k++) n += P[seat[k]].i.team == t;
            const char *c = TextFormat("%d / %d", n, net.size[t]);
            DrawRectangleRec((Rectangle){rx, y, rw, 28 * U}, Fade(BLACK, 0.6f)), DrawRectangleRec((Rectangle){rx, y, 3 * U, 28 * U}, tc), txt(t ? "TEAM B" : "TEAM A", rx + 12 * U, y + 5 * U, 18, tc), txt(c, rx + rw - 12 * U - tw(c, 18), y + 5 * U, 18, C_MUTED), y += 32 * U;
        }
        for (int k = 0; k < seat_n; k++) {
            int i = seat[k];
            const PInfo *p = &P[i].i;
            if (netOn && net.kind && p->team != t) continue;
            Rectangle r = {rx, y, rw, 46 * U};
            DrawRectangleRec(r, Fade(BLACK, 0.45f)), card_art((Rectangle){rx, y, 46 * U, 46 * U}, p->card, 1);
            if (i == net.id) DrawRectangleRec((Rectangle){rx, y, 3 * U, 46 * U}, C_GOLD);
            txt(p->name, rx + 58 * U, y + 5 * U, 21, C_TEXT), txt(TextFormat("Level %d   %s%s", p->level, rank_str(p->rank), netOn && !i ? "   Host" : ""), rx + 58 * U, y + 27 * U, 14, C_MUTED);
            if (netOn && i) ping_bars(rx + rw - (netHost ? 44 : 12) * U, y + 32 * U, p->ping, 0.9f);
            kick_btn(k, i, rx + rw - 36 * U, y + 9 * U);
            y += 50 * U;
        }
    }
    if (!netOn && plain(53, (Rectangle){rx, y + 4 * U, rw, 42 * U}, "+  INVITE", 20, Fade(WHITE, 0.1f), 0)) lobby_open();
    if (netOn && plain(53, (Rectangle){rx, y + 4 * U, rw, 38 * U}, netHost ? "CLOSE THE SERVER" : "LEAVE", 18, Fade(WHITE, 0.1f), 0)) lobby_leave();
    int can = start_state();
    if (plain(50, (Rectangle){rx, H - 118 * U, rw, 88 * U}, start_label(1), can ? 58 : 28, GO_GREEN, !can) || (can && typeId < 0 && state == MENU && IsKeyPressed(KEY_ENTER))) start_go();
    Rectangle go = {rx, H - 214 * U, rw, 88 * U}; // what GO starts
    DrawRectangleRec(go, Fade(BLACK, 0.55f)), DrawRectangleRec((Rectangle){rx, go.y, 3 * U, go.height}, GO_GREEN);
    txt(netOn ? rules_str(net.kind, net.size[0], net.size[1]) : MODES[S.mode].name, rx + 18 * U, go.y + 12 * U, 34, C_TEXT), txt(match_line(), rx + 18 * U, go.y + 54 * U, 18 * fminf(1, (rw - 34 * U) / tw(match_line(), 18)), C_TEXT);
    media_player(20 * U, H - 134 * U, lw + 18 * U);
    if (now - msgT < 5) { float w = tw(msg, 22) + 36 * U; rrect((Rectangle){cx - w / 2, H - 126 * U, w, 38 * U}, 5 * U, Fade(BLACK, 0.7f)), ctxt(msg, cx, H - 118 * U, 22, C_GOLD); }
}

// ---------- BOTS: a name, how good, a look, a gun and a temper for each ----------
static void bots_page(int W, int H) {
    static const char *HD[5] = {"NAME", "SKILL", "LOOK", "GUN", "STYLE"};
    static const int AT[4] = {1, 10, 100, 1000}, N[4] = {4, 6, NGUNB, 3};
    float x0 = fmaxf(40 * U, W / 2.0f - 800 * U), y = 172 * U, rh = 50 * U, pw = 330 * U, w = fminf(1600 * U, W - 2 * x0) - pw - 24 * U, k = (w - 330 * U) / 4, X[5] = {x0 + 60 * U, x0 + 330 * U, x0 + 330 * U + k, x0 + 330 * U + 2 * k, x0 + 330 * U + 3 * k};
    txt("Your bots", x0, 88 * U, 56, C_TEXT);
    panel((Rectangle){x0, y - 14 * U, w, H - y - 26 * U}, 0.78f), panel((Rectangle){x0 + w + 24 * U, y - 14 * U, pw, H - y - 26 * U}, 0.78f);
    for (int i = 0; i < 5; i++) txt(HD[i], X[i] + 4 * U, y, 17, C_MUTED);
    y += 26 * U;
    for (int i = 0; i < NPROF; i++, y += rh) {
        if (i == 0 || i == 4 || i == 9) txt(i ? i == 4 ? "ENEMIES IN 5V5" : "ONLY IN DEATHMATCH" : "YOUR TEAM IN 5V5", x0 + 18 * U, y + 4 * U, 15, i == 4 ? C_RED : i ? C_GOLD : C_ACCENT), y += 24 * U;
        Rectangle r = {x0 + 10 * U, y, w - 20 * U, rh - 6 * U};
        if (CheckCollisionPointRec(GetMousePosition(), r)) botSel = i;
        DrawRectangleRec(r, Fade(WHITE, botSel == i ? 0.1f : 0.03f)), DrawRectangleRec((Rectangle){r.x, r.y, 3 * U, r.height}, i < 4 ? C_ACCENT : i < 9 ? C_RED : C_GOLD), txt(TextFormat("%d", i + 1), x0 + 26 * U, y + 11 * U, 22, C_MUTED);
        const char *was = bot_name(i);
        field(BOTID + i, (Rectangle){X[0], y + 3 * U, 250 * U, rh - 12 * U}, botName[i], sizeof botName[0], was, 0);
        for (int c = 0; c < 4; c++) {
            Rectangle q = {X[c + 1], y + 3 * U, k - 10 * U, rh - 12 * U};
            int v = bot_opt(i, AT[c]), g = c == 2 ? bot_gun(i) : 0, d = 0, over = hover_track(HLOB + BOTID + NPROF + 4 * i + c, q);
            const char *s = c == 0 ? SKILLS[v] : c == 1 ? LOOKSB[v] : c == 2 ? g < 0 ? "Any" : gun_name(g) : STYLESB[v];
            DrawRectangleRec(q, Fade(v ? C_ACCENT : WHITE, (v ? 0.16f : 0.06f) + 0.08f * hov[HLOB + BOTID + NPROF + 4 * i + c]));
            name_fit(s, q.x + q.width / 2, q.y + 9 * U, 22, q.width - 44 * U, v ? C_TEXT : C_MUTED), ctxt("<", q.x + 14 * U, q.y + 9 * U, 20, Fade(WHITE, 0.4f)), ctxt(">", q.x + q.width - 14 * U, q.y + 9 * U, 20, Fade(WHITE, 0.4f));
            if (over && LPRESS) d = GetMouseX() < q.x + q.width * 0.35f ? N[c] - 1 : 1;
            if (d) { do S.bot[i] += ((v + d) % N[c] - v) * AT[c], v = (v + d) % N[c]; while (c == 2 && v && bot_gun(i) < 0); ui(FX_TICK), save_settings(); } // past the guns this style does not have
        }
    }
    float x = x0 + w + 40 * U, bw = pw - 32 * U, by = H - 238 * U;
    draw_rt(&agentRT, (Rectangle){x, 200 * U, bw, H - 560 * U}, WHITE), ctxt(TextToUpper(bot_name(botSel)), x + bw / 2, H - 352 * U, 34, C_TEXT);
    int d;
    if ((d = pick_row(BOTID + 70, x, H - 306 * U, bw / 2 - 8 * U, "ALL BOTS", LEVELS[S.botLevel], 1))) S.botLevel = (S.botLevel + (d == -1 ? 2 : 1)) % 3, save_settings();
    if ((d = pick_row(BOTID + 71, x + bw / 2 + 8 * U, H - 306 * U, bw / 2 - 8 * U, "IN DEATHMATCH", TextFormat("%d", S.dmBots), 1))) S.dmBots = (S.dmBots - 3 + (d == -1 ? 12 : 1)) % 13 + 3, save_settings();
    if (plain(BOTID + 72, (Rectangle){x, by, bw, 48 * U}, "SHUFFLE", 22, Fade(WHITE, 0.14f), 0)) { for (int i = 0; i < NPROF; i++) S.bot[i] = GetRandomValue(1, 3) + 10 * GetRandomValue(1, 5) + 100 * GetRandomValue(1, NGUNB - 1) + 1000 * GetRandomValue(0, 2); save_settings(); }
    if (plain(BOTID + 73, (Rectangle){x, by + 56 * U, bw, 48 * U}, "RESET", 22, Fade(WHITE, 0.14f), 0)) memset(S.bot, 0, sizeof S.bot), memset(botName, 0, sizeof botName), bots_save(), save_settings();
    if (plain(BOTID + 74, (Rectangle){x, by + 112 * U, bw, 62 * U}, "DONE", 30, VAL ? V_RED : GO_GREEN, 0) || (typeId < 0 && IsKeyPressed(KEY_ESCAPE))) botsPg = 0, uiEat = 1, typeId = -1, bots_save();
}

// ---------- SERVERS ----------
static void servers_page(int W, int H) {
    static char joinTo[64];
    static int typing;
    float now = (float)GetTime(), x0 = fmaxf(40 * U, W * 0.04f), rw = 460 * U, lw = W - 2 * x0 - rw - 28 * U, rx = x0 + lw + 28 * U, y0 = 172 * U;
    txt("Play online", x0, 88 * U, 56, C_TEXT);
    int look = quickT > 0;
    if (!netOn && plain(95, (Rectangle){x0 + lw - 300 * U, 92 * U, 300 * U, 62 * U}, look ? "LOOKING FOR A GAME..." : "QUICK PLAY", look ? 22 : 34, VAL ? V_RED : GO_GREEN, look)) quick_play();
    Rectangle b = {x0, y0, lw, H - y0 - 40 * U};
    float X[5] = {x0 + 24 * U, x0 + lw * 0.46f, x0 + lw * 0.7f, x0 + lw * 0.84f, x0 + lw - 110 * U};
    static const char *HD[4] = {"NAME", "MODE", "PLAYERS", "PING"};
    panel(b, 0.72f);
    for (int i = 0; nsrv && i < 4; i++) txt(HD[i], X[i], y0 + 18 * U, 17, C_MUTED);
    int rows = (int)((b.height - 60 * U) / (58 * U));
    static int top;
    if (CheckCollisionPointRec(GetMousePosition(), b)) top -= (int)GetMouseWheelMove();
    top = top > nsrv - rows ? nsrv - rows : top, top = top < 0 ? 0 : top;
    for (int i = top; i < nsrv && i < top + rows; i++) {
        Rectangle r = {x0 + 10 * U, y0 + (48 + 58 * (i - top)) * U, lw - 20 * U, 52 * U};
        int id = 60 + i, over = hover_track(HLOB + id, r), live = now - srvs[i].seen < 7;
        const Info *s = &srvs[i].i;
        DrawRectangleRec(r, Fade(WHITE, 0.04f + 0.08f * hov[HLOB + id])), DrawRectangleRec((Rectangle){r.x, r.y, 3 * U, r.height}, live ? C_ACCENT : Fade(WHITE, 0.15f));
        txt(s->name, X[0], r.y + 13 * U, 25, live ? C_TEXT : C_MUTED);
        if (!live) { txt("No answer", X[1], r.y + 15 * U, 20, C_MUTED); continue; }
        if (s->lock) { float lx = X[0] + tw(s->name, 25) + 20 * U, ly = r.y + 24 * U; DrawRing((Vector2){lx, ly - 2 * U}, 4 * U, 6 * U, 180, 360, 20, C_GOLD), DrawRectangleRec((Rectangle){lx - 8 * U, ly - 2 * U, 16 * U, 12 * U}, C_GOLD); }
        txt(TextFormat("%s   %s", rules_str(s->kind, s->size[0], s->size[1]), MAP_NAMES[s->map]), X[1], r.y + 5 * U, 20, C_TEXT), txt(TextFormat("%s   %s", STYLE_NAMES[s->style], s->phase ? "in a match" : "in the lobby"), X[1], r.y + 28 * U, 16, C_MUTED);
        txt(TextFormat("%d / %d", s->n, s->max), X[2], r.y + 13 * U, 24, s->n >= s->max ? C_RED : C_TEXT), txt(*srvs[i].code ? "-" : TextFormat("%d", srvs[i].ping), X[3], r.y + 13 * U, 24, C_TEXT);
        ctxt("JOIN", X[4] + 44 * U, r.y + 15 * U, 22, over ? C_ACCENT : C_MUTED);
        if (over && LPRESS && !(netOn && netHost)) {
            const unsigned char *a = (const unsigned char *)&srvs[i].ip;
            char to[32];
            snprintf(to, sizeof to, *srvs[i].code ? srvs[i].code : "%d.%d.%d.%d:%d", a[0], a[1], a[2], a[3], srvs[i].port);
            net_shutdown(), ui(FX_TICK);
            if (srv_join(to)) homePg = PG_HOME;
        }
    }
    if (!nsrv) {
        float cx = b.x + b.width / 2, cy = b.y + b.height * 0.4f;
        ctxt(ONHUB ? "Nobody is waiting right now" : "No servers in your network yet", cx, cy, 40, C_TEXT);
        ctxt(ONHUB ? "QUICK PLAY opens a server, and the next player lands in it" : "Pick a size on the right to open one, or type a friend's code", cx, cy + 54 * U, 24, C_MUTED);
    }
    Rectangle h = {rx, y0, rw, 452 * U}, j = {rx, y0 + 470 * U, rw, 214 * U};
    float in = rx + 22 * U, iw = rw - 44 * U, y = h.y + 58 * U;
    if (netOn) { // already on one
        panel((Rectangle){rx, y0, rw, 220 * U}, 0.72f), txt("You are on", in, y0 + 18 * U, 20, C_MUTED), txt(*net.name ? net.name : "...", in, y0 + 44 * U, 32, C_TEXT);
        if (plain(54, (Rectangle){in, y0 + 100 * U, iw, 46 * U}, "TO THE LOBBY", 22, Fade(C_ACCENT, 0.6f), 0)) homePg = PG_HOME, uiEat = 1;
        if (plain(55, (Rectangle){in, y0 + 156 * U, iw, 42 * U}, netHost ? "CLOSE THE SERVER" : "LEAVE", 20, Fade(WHITE, 0.12f), 0)) lobby_leave(), homePg = PG_SRV;
        return;
    }
    panel(h, 0.72f), txt("Play with friends", in, h.y + 14 * U, 30, C_TEXT);
    float hw = iw / 2 - 6 * U;
    static const struct { int a, b; const char *n; } Q[6] = {{1, 1, "1 V 1"}, {1, 2, "1 V 2"}, {2, 2, "2 V 2"}, {3, 3, "3 V 3"}, {5, 5, "5 V 5 BOMB"}, {0, 0, "DEATHMATCH"}};
    for (int i = 0; i < 6; i++) if (plain(96 + (i > 2 ? i - 3 : i) + 3 * (i > 2), (Rectangle){in + (i & 1) * (hw + 12 * U), y + i / 2 * 66 * U, hw, 58 * U}, Q[i].n, i > 3 ? 24 : 32, i ? Fade(WHITE, 0.14f) : VAL ? V_RED : GO_GREEN, 0)) quick_host(Q[i].a, Q[i].b);
    y += 204 * U;
    txt("One click opens your server and gives you a code to send.", in, y, 15, C_MUTED), txt("Change team sizes (1 to 5), map and rules in the lobby.", in, y + 19 * U, 15, C_MUTED), y += 50 * U;
    field(56, (Rectangle){in, y, hw, 42 * U}, srvName, sizeof srvName, TextFormat("%.13s's server", myName), 0);
    field(57, (Rectangle){in + hw + 12 * U, y, hw, 42 * U}, srvPass, sizeof srvPass, "Password, or none", 0), y += 52 * U;
    if (typing && typeId != HLOB + 56) profile_save();
    typing = typeId == HLOB + 56;
    if (ONHUB && pick_row(43, in, y, iw, "WHO CAN COME", S.srvOpen ? "Everybody" : "Friends with the code", 1)) S.srvOpen = !S.srvOpen, save_settings();
    if (!ONHUB) txt(TextFormat("UDP port %d, opened on your router by UPnP", NET_PORT), in, y + 8 * U, 15, C_MUTED);
    panel(j, 0.72f), txt("Join a friend", in, j.y + 14 * U, 30, C_TEXT);
    static char seen[16]; // a code copied from a chat types itself in
    char cc[16];
    if (clip_code(cc, sizeof cc) && strcmp(cc, seen) && typeId < 0) strcpy(seen, cc), strcpy(joinTo, cc);
    int go2 = field(58, (Rectangle){in, j.y + 58 * U, iw, 42 * U}, joinTo, sizeof joinTo, "Code or address", 0);
    go2 |= field(59, (Rectangle){in, j.y + 108 * U, iw * 0.6f, 42 * U}, joinPass, sizeof joinPass, "Password", 0);
    if ((plain(55, (Rectangle){in + iw * 0.6f + 10 * U, j.y + 108 * U, iw * 0.4f - 10 * U, 42 * U}, "JOIN", 24, Fade(C_ACCENT, 0.6f), !*joinTo) || go2) && *joinTo && srv_join(joinTo)) homePg = PG_HOME, uiEat = 1;
    if (now - msgT < 5) txt(msg, in, j.y + 166 * U, 21, C_RED);
}
static void home_screen(int W, int H) { // state MENU
    static float ask;
    float now = (float)GetTime();
    if (netOn && homePg == PG_MODES) homePg = PG_HOME;
    if (typeId == HLOB + FIND_ID) typeId = -1; // a server closed while you were in the settings
    if (homePg == PG_SRV && now > ask) { // look around
        ask = now + 2;
        if (netOn || !net_open(0)) srv_search(now);
    }
    quick_tick(now);
    if (homePg != PG_HOME || netOn) botsPg = 0;
    if (homePg != PG_HOME && typeId < 0 && IsKeyPressed(KEY_ESCAPE)) page_go(PG_HOME);
    if (homePg == PG_MODES) menu_screen(W, H);
    else {
        if (VAL) DrawRectangleGradientV(0, 0, W, H, (Color){9, 34, 48, 196}, (Color){8, 20, 32, 236}), DrawCircleGradient(W / 2, (int)(H * 0.42f), H * 0.62f, Fade((Color){40, 120, 134, 255}, 0.3f), Fade((Color){40, 120, 134, 255}, 0));
        else if (homePg == PG_SRV || botsPg) DrawRectangle(0, 0, W, H, Fade((Color){12, 14, 18, 255}, 0.82f));
        if (homePg == PG_SRV) servers_page(W, H);
        else if (botsPg) bots_page(W, H);
        else if (VAL) lobby_val(W, H);
        else lobby_cs(W, H);
    }
    if (state == MENU) nav_bar(W, H, homePg);
}

// ---------- online, during a match ----------
static int by_kills(const void *a, const void *b) { const PInfo *x = &P[*(const int *)a].i, *y = &P[*(const int *)b].i; return x->kills != y->kills ? y->kills - x->kills : x->deaths - y->deaths; }
static float net_board(int W, float y) { // everybody, the best on top. Returns where it ends
    int o[NPL], n = 0, tm = net.kind > 0;
    for (int i = 0; i < NPL; i++) if (P[i].i.used) o[n++] = i;
    qsort(o, n, sizeof *o, by_kills);
    Rectangle b = {W / 2.0f - 400 * U, y, 800 * U, (96 + 46 * n + 60 * tm) * U};
    float X[4] = {b.x + 80 * U, b.x + 500 * U, b.x + 580 * U, b.x + 690 * U};
    panel(b, 0.92f), txt(net.name, b.x + 28 * U, y + 14 * U, 26, C_TEXT);
    const char *r = TextFormat("%s   %s   first to %d", rules_str(net.kind, net.size[0], net.size[1]), MAP_NAMES[S.siteMap], net.limit);
    txt(r, b.x + b.width - 28 * U - tw(r, 18), y + 20 * U, 18, C_MUTED), y += (tm ? 54 : 78) * U;
    for (int t = 0; t <= tm; t++) {
        int foe = tm && t; // your team first
        Color c = tm ? tac_col(foe) : C_ACCENT;
        if (tm) txt(TextFormat("%s   %d", foe ? "ENEMIES" : "YOUR TEAM", net.tk[foe ? !P[net.id].i.team : P[net.id].i.team]), b.x + 28 * U, y + 6 * U, 22, c), y += 40 * U;
        if (!t) txt("K", X[1], y - 22 * U, 17, C_MUTED), txt("D", X[2], y - 22 * U, 17, C_MUTED), txt("PING", X[3], y - 22 * U, 17, C_MUTED);
        for (int k = 0; k < n; k++) {
            const PInfo *p = &P[o[k]].i;
            int own = o[k] == net.id;
            if (tm && (p->team != P[net.id].i.team) != foe) continue;
            Rectangle q = {b.x + 20 * U, y, b.width - 40 * U, 42 * U};
            DrawRectangleRec(q, Fade(c, own ? 0.34f : 0.13f)), card_art((Rectangle){q.x, q.y, 42 * U, 42 * U}, p->card, 1);
            txt(p->name, X[0], y + 8 * U, 25, own ? C_GOLD : C_TEXT);
            txt(TextFormat("%d", p->kills), X[1], y + 8 * U, 25, C_TEXT), txt(TextFormat("%d", p->deaths), X[2], y + 8 * U, 25, C_TEXT), txt(p->used == 2 ? "bot" : o[k] ? TextFormat("%d", p->ping) : "host", X[3], y + 10 * U, 20, C_MUTED);
            y += 46 * U;
        }
    }
    return b.y + b.height;
}
static void net_top(int W) { // you or your team, the clock, the others
    char a[8], b[8], m[16];
    int t = P[net.id].i.team, o = lead(net.id), s = (int)net.left;
    snprintf(a, 8, "%d", net.kind ? net.tk[t] : P[net.id].i.kills), snprintf(b, 8, "%d", net.kind ? net.tk[!t] : o < 0 ? 0 : P[o].i.kills), snprintf(m, sizeof m, "%d:%02d", s / 60, s % 60);
    hud_top(W, net.kind ? "YOUR TEAM" : "YOU", a, m, net.kind ? "ENEMIES" : o < 0 ? "NOBODY" : P[o].i.name, b, net.left / (net.kind == K_ARENA ? ROUND_L : MATCH_T), net.left < (net.kind == K_ARENA ? 15 : 30));
    if (net.kind != K_ARENA) return;
    int n[2] = {0};
    for (int i = 0; i < NPL; i++) if (P[i].i.used) { // who is still up
        int foe = P[i].i.team != t, up = (i == net.id ? !deadUntil && php > 0 : P[i].s.hp > 0);
        Vector2 q = {W / 2.0f + (foe ? 1 : -1) * (24 + 26 * n[foe]++) * U, 116 * U};
        DrawPoly(q, 4, 10 * U, 0, up ? tac_col(foe) : Fade(BLACK, 0.45f)), DrawPolyLinesEx(q, 4, 10 * U, 0, 1.5f * U, Fade(WHITE, up ? 0.7f : 0.25f));
    }
}
static void net_tags(int W, int H, Camera3D cam) { // your mates' names, through walls
    for (int b = 0; b < ME; b++) {
        if (bots[b].hp <= 0 || !net_mates(ME, b)) continue;
        Vector3 p = Vector3Add(bot_head(&bots[b], 0), (Vector3){0, 0.42f, 0});
        if (Vector3DotProduct(Vector3Subtract(p, cam.position), Vector3Subtract(cam.target, cam.position)) <= 0) continue;
        Vector2 q = GetWorldToScreenEx(p, cam, W, H);
        DrawPoly(q, 4, 5 * U, 0, Fade(tac_col(0), 0.9f));
        if (Vector3Distance(p, cam.position) < 40) ctxt(net_name(b), q.x, q.y - 26 * U, 17, Fade(tac_col(0), 0.9f));
    }
    if (net.kind == K_ARENA && net.phase == PH_PLAY) { // the round
        if (net.rst == R_OVER && net.rwin != 255) { int won = net.rwin == P[net.id].i.team; strip(W / 2.0f, H * 0.2f - 8 * U, 900 * U, 92 * U, Fade(won ? (Color){34, 132, 116, 255} : (Color){170, 44, 54, 255}, 0.62f)), ctxt(won ? "ROUND WON" : "ROUND LOST", W / 2.0f, H * 0.2f, 72, V_CREAM); }
        else if (net.rst == R_OVER) ctxt("NOBODY WON", W / 2.0f, H * 0.2f, 60, V_CREAM);
        else if (net.rst == R_WAIT && state == COUNTDOWN) { int most = net.tk[0] > net.tk[1] ? net.tk[0] : net.tk[1]; ctxt(most == net.limit - 1 ? "MATCH POINT" : TextFormat("ROUND %d", net.round), W / 2.0f, H * 0.2f, 60, V_CREAM), ctxt(TextFormat("%d v %d", net.size[0], net.size[1]), W / 2.0f, H * 0.2f + 66 * U, 30, C_MUTED); }
        else if (deadUntil && !SPEC && (float)GetTime() - deathT > 5) ctxt("You are in from the next round", W / 2.0f, H * 0.62f, 26, C_TEXT);
        if (SPEC) ctxt(TextFormat("WATCHING  %s", TextToUpper(net_name(tac.spec))), W / 2.0f, H - 176 * U, 28, tac_col(0)), ctxt("Click: next", W / 2.0f, H - 142 * U, 18, C_MUTED);
    }
    if ((float)GetTime() < protT && !deadUntil && state == PLAY) ctxt("Spawn protection", W / 2.0f, H * 0.7f, 22, C_ACCENT);
    if (net_count() < 2 && net.phase == PH_PLAY) ctxt(netHost ? TextFormat("Nobody else is here yet. Your code: %s", my_code()) : "Nobody else is here yet", W / 2.0f, (net.kind == K_ARENA ? 142 : 118) * U, 22, C_TEXT);
}
static void net_over(int W, int H) { // the end of a match
    int won = net.kind ? net.win == P[net.id].i.team : net.win == net.id, draw = net.win == 255;
    const char *t = draw ? "DRAW" : won ? "VICTORY" : net.kind || net.win >= NPL ? "DEFEAT" : TextFormat("%s WINS", P[net.win].i.name);
    Color c = draw ? (Color){90, 100, 112, 255} : won ? (Color){34, 150, 124, 255} : (Color){176, 44, 56, 255};
    DrawRectangle(0, 0, W, H, Fade(BLACK, 0.45f)), strip(W / 2.0f, H * 0.12f - 10 * U, 1400 * U, 132 * U, Fade(c, 0.8f)), ctxt(t, W / 2.0f, H * 0.12f, 110, V_CREAM);
    ctxt(TextFormat("Back to the lobby in %.0f", fmaxf(0, net.overT - (float)GetTime())), W / 2.0f, net_board(W, H * 0.12f + 150 * U) + 12 * U, 24, C_TEXT);
}
