// Buttons, settings, music, downloads, progress, the Modes page. Included by main.c; the lobby is in lobby.h, the inventory in loadout.h
// ---------- UI ----------
static float U; // UI scale (1080p = 1)
static Font F;
static void ui(int fx) { if (S.uiSounds) play(fxS[fx]); }
// Custom sounds: first of these files found next to the exe
static const char *SHOT_FILES[] = {"shoot.wav", "shoot.ogg", "shoot.mp3", "shoot.flac"}, *KILL_FILES[] = {"kill.wav", "kill.ogg", "kill.mp3", "kill.flac"};
static Snd shotC, killC;
static FilePathList songs;
static const char *shotName, *killName;
static const char *load_user_sound(const char **files, Snd *out) {
    for (int i = 0; i < 4; i++) {
        if (!FileExists(files[i])) continue;
        *out = snd_of(LoadWave(files[i]), 0);
        if (out->n) return files[i];
    }
    return NULL;
}
static void load_custom_sounds(void) {
    if (!shotName && S.gunSound == 4) shotName = load_user_sound(SHOT_FILES, &shotC);
    if (!killName && S.hitSound == 4) killName = load_user_sound(KILL_FILES, &killC);
}
static void play_gun(int i) { // three takes in turn, so a spray is not one sample looping
    if (S.gunSound == 4 && shotName) play_me(shotC, 1, 1);
    else if (S.gunSound < 3) play_me(gunN[S.gunSound == 1 ? GS_PISTOL : S.gunSound ? GS_HUSH : gun_snd(wp_of(GID(wep), S.knife))][i % 3], 0.62f, 1);
}
static float killFxT = -9;
static int killN, killHead;
static void head_fx(Vector3 at) { // CS2 headshot: dink plus a spray of sparks off the helmet
    play(fxS[FX_DINK]);
    if (S.quality >= 2) burst(at, (Color){255, 230, 150, 255}, 10, 6);
}
static void kill_fx(int head, float now) { // Valorant-style kill banner; kills within 4 s chain up to 5
    killN = now - killFxT < 4 ? (killN < 5 ? killN + 1 : 5) : 1, killFxT = now, killHead = head;
    snd_put(fxS[FX_KILL1 + (VAL ? killN - 1 : 0)], NULL, VAL ? 1 : 0.6f, 1, 0, 0);
}
static void play_hit(void) {
    if (S.hitSound != 3) snd_put(S.hitSound < 3 ? hitS[S.hitSound] : killC, NULL, 1, 1 + fminf(streak, 12) * 0.025f, 0, 0); // rises with the streak
}
#define HSET 170 // hover slots: settings tabs and rows
#define HTABS 200 // home: tabs, cards
#define HCARDS 204
#define HMAP (HCARDS + NM) // map chips
#define HLOB (HMAP + NMAPS) // lobby, servers, inventory: see lobby.h, loadout.h
#define NHOV (HLOB + 200)
static float hov[NHOV];
static int wasOver[NHOV], dragId = -1, typeId = -1, bindWait = -1;
static const char *TG_NAMES[6] = {"Cyan", "Red", "Yellow", "Green", "Pink", "White"};
static char tbuf[16];
static const Color CH_COLORS[6] = {{0, 255, 140, 255}, {0, 230, 255, 255}, {255, 240, 0, 255}, {255, 70, 220, 255}, {255, 70, 70, 255}, {255, 255, 255, 255}};
static const char *CH_NAMES[7] = {"Green", "Cyan", "Yellow", "Pink", "Red", "White", "Custom"};
static Color ch_col(void) { return S.chColor < 6 ? CH_COLORS[S.chColor] : (Color){(unsigned char)S.chCol[0], (unsigned char)S.chCol[1], (unsigned char)S.chCol[2], 255}; }
static void ch_set(int r, int g, int b) { // one of the presets if it is exactly that
    S.chColor = 0;
    while (S.chColor < 6 && (CH_COLORS[S.chColor].r != r || CH_COLORS[S.chColor].g != g || CH_COLORS[S.chColor].b != b)) S.chColor++;
    if (S.chColor == 6) S.chCol[0] = r, S.chCol[1] = g, S.chCol[2] = b;
}
static const int RES[][2] = {{1024, 768}, {1280, 720}, {1280, 960}, {1280, 1024}, {1440, 1080}, {1600, 900}, {1680, 1050},
                             {1920, 1080}, {1920, 1440}, {2560, 1080}, {2560, 1440}, {3440, 1440}, {3840, 2160}};
#define NRES (int)(sizeof(RES) / sizeof(RES[0]))
static const int FPS_OPTS[8] = {0, 60, 75, 120, 144, 165, 240, 360};

static float fsz(float s) { return (s < 24 ? s + (24 - s) * 0.35f : s) * U; } // hints and labels stay readable from a chair away
static void txt(const char *s, float x, float y, float size, Color c) { DrawTextEx(F, s, (Vector2){x, y - (fsz(size) - size * U) / 2}, fsz(size), 1, c); }
static float tw(const char *s, float size) { return MeasureTextEx(F, s, fsz(size), 1).x; }
static void ctxt(const char *s, float cx, float y, float size, Color c) { txt(s, cx - tw(s, size) / 2, y, size, c); }
static int clicked(Rectangle r) { return LPRESS && CheckCollisionPointRec(GetMousePosition(), r); }

// Apple-style kit: radii in pixels, dark "material" panels, pill buttons, iOS switches, segmented controls.
static void quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col) { DrawTriangle(a, d, c, col), DrawTriangle(a, c, b, col); } // clockwise from top left
#define CUT(r, rad) (rad >= 12 * U && r.height >= 40 * U ? fminf(rad, 14 * U) : 0) // Valorant style: square corners, big plates lose their lower right one
static void rrect(Rectangle r, float rad, Color c) {
    float k = CUT(r, rad), x = r.x + r.width, y = r.y + r.height;
    if (VHUD) { DrawRectangleRec((Rectangle){r.x, r.y, r.width, r.height - k}, c); if (k) quad((Vector2){r.x, y - k}, (Vector2){x, y - k}, (Vector2){x - k, y}, (Vector2){r.x, y}, c); return; }
    DrawRectangleRounded(r, fminf(1, 2 * rad / fminf(r.width, r.height)), 16, c);
}
static void rline(Rectangle r, float rad, float th, Color c) {
    float k = CUT(r, rad), x = r.x + r.width, y = r.y + r.height;
    if (VHUD) { Vector2 p[6] = {{r.x, r.y}, {x, r.y}, {x, y - k}, {x - k, y}, {r.x, y}, {r.x, r.y}}; for (int i = 0; i < 5; i++) DrawLineEx(p[i], p[i + 1], th, c); return; }
    DrawRectangleRoundedLinesEx(r, fminf(1, 2 * rad / fminf(r.width, r.height)), 16, th, c);
}
#define C_GLASS (VHUD ? (Color){17, 29, 41, 255} : (Color){28, 28, 32, 255})
#define C_MAIN (VHUD ? (Color){255, 70, 85, 255} : C_ACCENT) // the button that starts something
static void panel(Rectangle r, float alpha) {
    rrect(r, 18 * U, Fade(C_GLASS, alpha));
    rline(r, 18 * U, 1, Fade(WHITE, 0.08f));
}

static int hover_track(int id, Rectangle r) { // returns hover, plays a soft tick on enter
    int over = CheckCollisionPointRec(GetMousePosition(), r);
    if (over && !wasOver[id]) ui(FX_HOVER);
    wasOver[id] = over;
    hov[id] = Lerp(hov[id], (float)over, Clamp(GetFrameTime() * 14, 0, 1));
    return over;
}

static int button(int id, const char *label, float x, float y, float w, int primary) {
    Rectangle r = {x, y, w, 58 * U};
    int over = hover_track(id, r);
    float h = hov[id], s = over && IsMouseButtonDown(MOUSE_BUTTON_LEFT) ? 0.97f : 1; // press-in
    Rectangle rr = {r.x + r.width * (1 - s) / 2, r.y + r.height * (1 - s) / 2, r.width * s, r.height * s};
    rrect(rr, rr.height / 2, primary ? ColorBrightness(C_MAIN, 0.15f * h) : Fade(WHITE, 0.1f + 0.07f * h));
    ctxt(label, rr.x + rr.width / 2, rr.y + 13 * U, 30, WHITE);
    if (over && LPRESS) { ui(FX_TICK); return 1; }
    return 0;
}

static void group(float x, float y, float w, int n, float rh) { // iOS grouped list background with separators
    rrect((Rectangle){x, y, w, n * rh}, 14 * U, Fade(C_GLASS, 0.88f));
    for (int i = 1; i < n; i++) DrawRectangle((int)(x + 20 * U), (int)(y + i * rh), (int)(w - 20 * U), 1, Fade(WHITE, 0.07f));
}

static void row_base(Rectangle row, const char *label, const char *hint) {
    if (CheckCollisionPointRec(GetMousePosition(), row)) rrect((Rectangle){row.x + 4 * U, row.y + 4 * U, row.width - 8 * U, row.height - 8 * U}, 10 * U, Fade(WHITE, 0.035f));
    if (label) txt(label, row.x + 20 * U, row.y + (hint ? 9 : 19) * U, 26, C_TEXT);
    if (hint) txt(hint, row.x + 20 * U, row.y + 37 * U, 18, C_MUTED);
}

// Drag, scroll or click the number to type a value.
static void slider(int id, Rectangle row, const char *label, const char *hint, float *v, float mn, float mx, float step, const char *fmt) {
    row_base(row, label, hint);
    Vector2 m = GetMousePosition();
    Rectangle vb = {row.x + row.width - 112 * U, row.y + 13 * U, 92 * U, row.height - 26 * U};
    Rectangle tr = {row.x + row.width * 0.45f, row.y + row.height / 2 - 2 * U, vb.x - 28 * U - row.x - row.width * 0.45f, 4 * U};
    if (clicked((Rectangle){tr.x - 12 * U, row.y, tr.width + 24 * U, row.height})) dragId = id, typeId = -1;
    if (dragId == id) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) *v = mn + roundf(Clamp((m.x - tr.x) / tr.width, 0, 1) * (mx - mn) / step) * step;
        else dragId = -1;
    }
    if (CheckCollisionPointRec(m, row) && typeId != id) *v = Clamp(*v + GetMouseWheelMove() * step, mn, mx);
    if (clicked(vb)) typeId = id, tbuf[0] = 0, ui(FX_TICK);
    else if (typeId == id) {
        int c, len = (int)strlen(tbuf);
        while ((c = GetCharPressed()))
            if (len < 10 && ((c >= '0' && c <= '9') || c == '.' || c == '-')) tbuf[len++] = (char)c, tbuf[len] = 0;
        if (IsKeyPressed(KEY_BACKSPACE) && len) tbuf[len - 1] = 0;
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || LPRESS) {
            float f;
            if (sscanf(tbuf, "%f", &f) == 1) *v = Clamp(f, mn, mx);
            typeId = -1;
        }
    }
    float t = Clamp((*v - mn) / (mx - mn), 0, 1);
    Vector2 k = {tr.x + tr.width * t, tr.y + tr.height / 2};
    rrect(tr, 2 * U, Fade(WHITE, 0.16f));
    rrect((Rectangle){tr.x, tr.y, fmaxf(tr.height, tr.width * t), tr.height}, 2 * U, C_ACCENT);
    DrawCircleV((Vector2){k.x, k.y + 2 * U}, 13 * U, Fade(BLACK, 0.3f)); // knob shadow
    DrawCircleV(k, (dragId == id ? 13 : 11.5f) * U, WHITE);
    rrect(vb, 9 * U, Fade(WHITE, typeId == id ? 0.14f : 0.07f));
    if (typeId == id) rline(vb, 9 * U, 2, C_ACCENT);
    const char *s = typeId == id ? TextFormat("%s%s", tbuf, ((int)(GetTime() * 2) % 2) ? "|" : " ") : TextFormat(fmt, *v);
    ctxt(s, vb.x + vb.width / 2, vb.y + (vb.height - 24 * U) / 2, 24, typeId == id ? C_ACCENT : C_TEXT);
}

// Popup-style value: click the right half for next, the left arrow for previous.
static int cycler(int id, Rectangle row, const char *label, const char *hint, const char *val, int *idx, int n) {
    row_base(row, label, hint);
    Rectangle vb = {row.x + row.width - 280 * U, row.y + 13 * U, 260 * U, row.height - 26 * U};
    Rectangle l = {vb.x, vb.y, 50 * U, vb.height};
    int over = hover_track(id, vb), changed = 0;
    if (clicked(l)) *idx = (*idx - 1 + n) % n, changed = 1;
    else if (clicked(vb)) *idx = (*idx + 1) % n, changed = 1;
    if (changed) ui(FX_TICK);
    rrect(vb, 9 * U, Fade(WHITE, 0.07f + 0.05f * hov[id]));
    txt("<", vb.x + 16 * U, vb.y + 7 * U, 24, over ? C_ACCENT : C_MUTED);
    txt(">", vb.x + vb.width - 28 * U, vb.y + 7 * U, 24, over ? C_ACCENT : C_MUTED);
    ctxt(val, vb.x + vb.width / 2, vb.y + 7 * U, 24, C_TEXT);
    return changed;
}

static float segX[NHOV], segW[NHOV], knob[NHOV];
static int seg(int id, Rectangle row, const char *label, const char *hint, const char **opts, int *idx, int n) {
    row_base(row, label, hint);
    float w[NMAPS], tot = 0;
    for (int i = 0; i < n; i++) tot += w[i] = tw(opts[i], 20) + 32 * U;
    Rectangle c = {row.x + row.width - 20 * U - tot - 6 * U, row.y + row.height / 2 - 19 * U, tot + 6 * U, 38 * U};
    rrect(c, 10 * U, Fade(WHITE, 0.08f));
    int changed = 0;
    float x = c.x + 3 * U, a = Clamp(GetFrameTime() * 16, 0, 1);
    for (int i = 0; i < n; i++, x += w[i - 1]) {
        if (clicked((Rectangle){x, c.y, w[i], c.height}) && *idx != i) *idx = i, changed = 1, ui(FX_TICK);
        if (i == *idx) {
            if (segW[id] == 0) segX[id] = x - c.x, segW[id] = w[i]; // first frame: no slide
            segX[id] = Lerp(segX[id], x - c.x, a), segW[id] = Lerp(segW[id], w[i], a);
        }
    }
    rrect((Rectangle){c.x + segX[id], c.y + 3 * U, segW[id], c.height - 6 * U}, 8 * U, Fade(WHITE, 0.24f)); // sliding thumb
    x = c.x + 3 * U;
    for (int i = 0; i < n; i++) ctxt(opts[i], x + w[i] / 2, c.y + 8 * U, 20, i == *idx ? WHITE : Fade(C_TEXT, 0.7f)), x += w[i];
    return changed;
}

static int toggle(int id, Rectangle row, const char *label, const char *hint, int *v) { // iOS switch; the whole row toggles
    row_base(row, label, hint);
    int changed = clicked(row);
    if (changed) *v = !*v, ui(FX_TICK);
    knob[id] = Lerp(knob[id], (float)!!*v, Clamp(GetFrameTime() * 14, 0, 1));
    Rectangle sw = {row.x + row.width - 20 * U - 58 * U, row.y + row.height / 2 - 17 * U, 58 * U, 34 * U};
    rrect(sw, sw.height / 2, ColorLerp(Fade(WHITE, 0.18f), (Color){48, 209, 88, 255}, knob[id]));
    Vector2 k = {sw.x + 17 * U + knob[id] * 24 * U, sw.y + 17 * U};
    if (VHUD) DrawRectangleRec((Rectangle){k.x - 13 * U, k.y - 13 * U, 26 * U, 26 * U}, WHITE);
    else DrawCircleV((Vector2){k.x, k.y + 1.5f * U}, 14 * U, Fade(BLACK, 0.25f)), DrawCircleV(k, 14 * U, WHITE);
    return changed;
}

static void crosshair(float cx, float cy, float k, float open) { // open: extra gap in pixels
    Color c = ch_col();
    float t = roundf(S.chThick) * k, l = roundf(S.chLen) * k, g = roundf(S.chGap) * k + roundf(open);
    cx = floorf(cx), cy = floorf(cy);
    Rectangle r[5];
    int n = 0;
    if (l > 0) {
        r[n++] = (Rectangle){cx - g - l, cy - t / 2, l, t}, r[n++] = (Rectangle){cx + g, cy - t / 2, l, t};
        r[n++] = (Rectangle){cx - t / 2, cy - g - l, t, l}, r[n++] = (Rectangle){cx - t / 2, cy + g, t, l};
    }
    if (S.chDot) r[n++] = (Rectangle){cx - t / 2, cy - t / 2, t, t};
    if (S.chOutline)
        for (int i = 0; i < n; i++) DrawRectangleRec((Rectangle){r[i].x - k, r[i].y - k, r[i].width + 2 * k, r[i].height + 2 * k}, Fade(BLACK, 0.85f));
    for (int i = 0; i < n; i++) DrawRectangleRec(r[i], c);
}

static int cs_code(const char *s, unsigned char *b) { // CS2 crosshair share code to bytes: base 57, last character first. Returns their number, 0 if it isn't one. "CSGO-" codes hold 18, today's "CS" codes 32
    static const char *D57 = "ABCDEFGHJKLMNOPQRSTUVWXYZabcdefhijkmnopqrstuvwxyz23456789", *p;
    int old = !strncmp(s, "CSGO-", 5), n = old ? 18 : 32, len = 0, sum = 0, d[44];
    for (s += old ? 5 : 2; *s && len < 44; s++) if (*s != '-') { if (!(p = strchr(D57, *s))) break; d[len++] = (int)(p - D57); }
    if (len != (old ? 25 : 44)) return 0;
    memset(b, 0, n);
    while (len--) for (int i = n - 1, c = d[len]; i >= 0; i--) c += b[i] * 57, b[i] = c & 255, c >>= 8;
    for (int i = 1; i < n; i++) sum += b[i];
    return b[0] == (sum & 255) ? n : 0;
}
static int ch_import(const char *s, int h) { // a crosshair copied out of CS2 or Valorant, as near as ours gets: whole pixels, nearest color. h: screen height. 0: not a code
    unsigned char b[32];
    int n, r = 255, g = 255, bl = 255, dot = 0, out = 1;
    float len = 6, gap = 3, th = 2; // Valorant's defaults: a code leaves out what was not changed
    while (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t') s++;
    if (!strncmp(s, "CS", 2)) {
        if (!(n = cs_code(s, b))) return 0;
        const unsigned char *c = b + 5;
        if (n == 32) { // since September 2026
            float k = h / fmaxf(b[2] | b[3] << 8, 240);
            dot = b[4] & 64, out = b[13] >> 6, th = (b[13] & 63) * k, gap = (short)(b[14] | b[15] << 8) * k, len = b[16] * k;
        } else if (b[1] == 1) { // CS:GO and CS2 until then: sizes in 480ths of the screen
            static const unsigned char PC[5][3] = {{255, 0, 0}, {0, 255, 0}, {255, 255, 0}, {0, 0, 255}, {0, 255, 255}};
            c = (b[10] & 7) < 5 ? PC[b[10] & 7] : b + 4;
            dot = b[13] & 16, out = b[10] & 8, th = b[12] / 10.0f * h / 480, gap = 4 + (signed char)b[2] / 10.0f, len = b[14] / 10.0f * h / 480;
        } else {
            float k = h / fmaxf(b[14] | b[15] << 8, 240);
            c = b + 3, dot = b[2] & 64, out = b[1] == 3 ? b[2] & 32 : b[13] & 48, th = (b[12] >> 7 | (b[13] & 15) << 1) * k, gap = b[7] * k, len = b[8] * k;
        }
        r = c[0], g = c[1], bl = c[2];
    } else if (*s == '0' && (s = strstr(s, ";P;"))) { // Valorant: key;value pairs, P = the normal crosshair, then A (aiming) and S (sniper)
        static const int VC[8] = {0xFFFFFF, 0x00FF00, 0x7FFF00, 0xDFFF00, 0xFFFF00, 0x00FFFF, 0xFF00FF, 0xFF0000};
        char k[8], v[16];
        int rgb = 0xFFFFFF, cust = -1, used;
        float z = 2;
        for (s += 3; sscanf(s, "%7[^;];%15[^;]%n", k, v, &used) == 2 && strcmp(k, "A") && strcmp(k, "S"); s += used + (s[used] == ';')) {
            float f = (float)atof(v);
            unsigned hex = 0;
            if (!strcmp(k, "c")) rgb = f >= 0 && f < 8 ? VC[(int)f] : -1;
            else if (!strcmp(k, "u") && sscanf(v, "%8x", &hex) == 1) cust = (int)(strlen(v) > 6 ? hex >> 8 : hex);
            else if (!strcmp(k, "h")) out = f != 0;
            else if (!strcmp(k, "d")) dot = f != 0;
            else if (!strcmp(k, "z")) z = f;
            else if (!strcmp(k, "0t")) th = f;
            else if (!strcmp(k, "0l")) len = f;
            else if (!strcmp(k, "0o")) gap = f;
            else if (!strcmp(k, "0b") && f == 0) len = -1;
        }
        if (len < 0) th = z; // inner lines off: a dot
        if (rgb < 0) rgb = cust < 0 ? 0xFFFFFF : cust;
        r = rgb >> 16 & 255, g = rgb >> 8 & 255, bl = rgb & 255;
    } else return 0;
    ch_set(r, g, bl);
    S.chLen = Clamp(roundf(len), 0, 20), S.chGap = Clamp(roundf(gap), 0, 20), S.chThick = Clamp(roundf(th), 1, 8), S.chDot = !!dot, S.chOutline = !!out;
    return 1;
}

static const char *ch_code(void) { // AM1-color-length-gap-thickness-dot-outline; the color is a preset's number or RRGGBB
    static char s[48];
    Color c = ch_col();
    snprintf(s, sizeof s, S.chColor < 6 ? "AM1-%X-%.0f-%.0f-%.0f-%d-%d" : "AM1-%06X-%.0f-%.0f-%.0f-%d-%d", S.chColor < 6 ? S.chColor : c.r << 16 | c.g << 8 | c.b, S.chLen, S.chGap, S.chThick, S.chDot, S.chOutline);
    return s;
}
static int ch_paste(const char *s, int h) { // any of the three kinds of code
    int d, o;
    unsigned v;
    float l, g, t;
    char c[7];
    if (!s) return 0;
    if (sscanf(s, " AM1-%6[0-9A-Fa-f]-%f-%f-%f-%d-%d", c, &l, &g, &t, &d, &o) != 6 || sscanf(c, "%x", &v) != 1) return ch_import(s, h);
    if (strlen(c) == 6) ch_set(v >> 16, v >> 8 & 255, v & 255); else S.chColor = v % 6;
    S.chLen = Clamp(l, 0, 20), S.chGap = Clamp(g, 0, 20), S.chThick = Clamp(t, 1, 8), S.chDot = !!d, S.chOutline = !!o; // untrusted text: clamp every field
    return 1;
}

// fullscreen: 0 windowed, 1 exclusive fullscreen (switches the monitor mode), 2 borderless (game renders at S.w x S.h, stretched to the monitor)
static void apply_window(void) {
    if (IsWindowFullscreen()) ToggleFullscreen();
    if (IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) ToggleBorderlessWindowed();
    if (S.fullscreen == 2) { ToggleBorderlessWindowed(), ClearWindowState(FLAG_WINDOW_TOPMOST); return; } // raylib makes borderless always-on-top: Alt-Tab to another game would leave this window over it
    int m = GetCurrentMonitor(), mw = GetMonitorWidth(m), mh = GetMonitorHeight(m);
    int w = S.fullscreen ? S.w : S.w < mw ? S.w : mw - 80, h = S.fullscreen ? S.h : S.h < mh - 80 ? S.h : mh - 120; // a window as big as the monitor hides its title bar and the taskbar cuts the UI: shrink it to fit
    SetWindowSize(w, h);
    if (S.fullscreen) ToggleFullscreen();
    else SetWindowPosition((mw - w) / 2, (mh - h) / 2);
}

static float cs_fov(void) { // CS2: 90 deg across a 4:3 frame, so wider screens see more (106.26 at 16:9). Uses the render aspect (4:3 stretched gives 90)
    float a = S.fullscreen == 2 && S.w && S.h ? (float)S.w / S.h : (float)GetScreenWidth() / GetScreenHeight();
    return 2 * atanf(0.75f * a) * RAD2DEG;
}
static void set_style(int st) { // look, HUD, movement and gunplay follow S.style; this also takes over that game's sensitivity unit and FOV
    if ((!netOn || netHost) && S.siteMap != DUEL && (S.siteMap < VMAPS ? st : map_slot(st, S.siteMap) < 0)) S.siteMap = MAP_ORDER[st][0]; // that game's maps
    S.style = st, val_rifle();
    if (S.sensCs < 2) S.sensCs = !st, S.recoilXh = !st, S.fov = st ? 103 : cs_fov(); // a Fortnite sensitivity and view stay
    if (!S.env || S.env == (st ? 6 : 4)) S.env = st ? 4 : 6; // each style's own arena and gun finish, unless you picked another
    if (S.gunSkin == (st ? 0 : 4)) S.gunSkin = st ? 4 : 0;
    for (int i = 0; i < 5; i++) ammo[i] = mag(i);
    parmor = fminf(parmor, ARMOR0), scope = 0;
    save_settings();
}
static float hzV; // refresh rate of the screen, 0 without VSync
static float even_time(float t) { // with VSync each picture is on screen for whole refreshes, the measured time only wavers round that. What it is off is paid back bit by bit
    static float owed;
    float hz = hzV, n = roundf(t * hz);
    if (n < 1 || n > 4 || fabsf(t * hz - n) > 0.35f) return owed = 0, t;
    float e = n / hz;
    return owed += t - e, e += owed * 0.05f, owed *= 0.95f, e;
}
static void apply_vsync(void) { if (S.vsync) SetWindowState(FLAG_VSYNC_HINT); else ClearWindowState(FLAG_VSYNC_HINT); hzV = S.vsync ? GetMonitorRefreshRate(GetCurrentMonitor()) : 0; }
static int prevW, prevH, prevFs, prevMap, prevSite;
#define NETLOCK (netOn && (!netHost || settingsReturn == PAUSE)) // on a server: its host picks map and style, before the match
static void open_settings(int from) { settingsReturn = from, prevW = S.w, prevH = S.h, prevFs = S.fullscreen, prevMap = S.customMap, prevSite = S.siteMap, typeId = dragId = bindWait = -1, go(SETTINGS); }
static void fix_prim(void) { // the primary may have changed (AK <-> AWP) under the gun in your hands
    int p = PRIM < 0 ? 1 : PRIM;
    if ((wep == 0 || wep == 3) && wep != p) wep = p, drawT = (float)GetTime();
    if ((lastWep == 0 || lastWep == 3) && lastWep != p) lastWep = p;
}
static void close_settings(void) {
    save_settings(), fix_prim(), typeId = dragId = -1;
    if (S.w != prevW || S.h != prevH || S.fullscreen != prevFs) apply_window(); // shortcut: CS2 FOV is set when switching to CS2, not re-fit after a resolution change; the FOV hint shows the right value
    if (BOTS && settingsReturn == PAUSE && (S.customMap != prevMap || S.siteMap != prevSite)) site_reset(); // map swapped mid-round: respawn on the new one
    go(settingsReturn);
}

static int invReturn = MENU; // where the inventory goes back to
static void piece_icon(int t, float x, float y, float k, float a);
static void set_icon(int i, Vector2 c, float r) { // the tab's sign, drawn in white, r = half its size
#define V(X, Y) ((Vector2){c.x + (X) * r, c.y + (Y) * r})
#define BAR(X, Y, W_, H_) DrawRectangleRec((Rectangle){c.x + (X) * r, c.y + (Y) * r, (W_) * r, (H_) * r}, WHITE)
#define LN(A, B) DrawLineEx(A, B, 0.2f * r, WHITE)
    if (i == T_AIM) DrawRing(c, r * 0.55f, r * 0.78f, 0, 360, 32, WHITE), DrawCircleV(c, r * 0.2f, WHITE), LN(V(0, -1), V(0, -0.6f)), LN(V(0, 1), V(0, 0.6f)), LN(V(-1, 0), V(-0.6f, 0)), LN(V(1, 0), V(0.6f, 0));
    else if (i == T_FN) piece_icon(2, c.x, c.y, r * 0.95f, 1);
    else if (i == T_GUNS) for (int k = -1; k < 2; k++) BAR(k * 0.6f - 0.2f, -0.35f, 0.4f, 1.15f), DrawCircleV(V(k * 0.6f, -0.4f), r * 0.2f, WHITE), DrawTriangle(V(k * 0.6f - 0.2f, -0.45f), V(k * 0.6f + 0.2f, -0.45f), V(k * 0.6f, -0.95f), WHITE); // rounds
    else if (i == T_XH) BAR(-0.95f, -0.12f, 0.65f, 0.24f), BAR(0.3f, -0.12f, 0.65f, 0.24f), BAR(-0.12f, -0.95f, 0.24f, 0.65f), BAR(-0.12f, 0.3f, 0.24f, 0.65f);
    else if (i == T_KEYS) { rline((Rectangle){c.x - r, c.y - 0.65f * r, 2 * r, 1.3f * r}, 0.25f * r, 0.18f * r, WHITE); for (int k = 0; k < 6; k++) BAR(-0.65f + k % 3 * 0.5f, -0.35f + k / 3 * 0.35f, 0.25f, 0.2f); BAR(-0.4f, 0.33f, 0.8f, 0.14f); }
    else if (i == T_DISP) rline((Rectangle){c.x - r, c.y - 0.8f * r, 2 * r, 1.25f * r}, 0.2f * r, 0.18f * r, WHITE), BAR(-0.12f, 0.45f, 0.24f, 0.35f), BAR(-0.5f, 0.75f, 1, 0.18f);
    else if (i == T_GFX) { rline((Rectangle){c.x - r, c.y - 0.75f * r, 2 * r, 1.5f * r}, 0.2f * r, 0.18f * r, WHITE), DrawCircleV(V(-0.45f, -0.25f), 0.2f * r, WHITE), DrawTriangle(V(0.3f, -0.3f), V(-0.4f, 0.6f), V(0.85f, 0.6f), WHITE); }
    else if (i == T_AUDIO) BAR(-0.9f, -0.3f, 0.4f, 0.6f), DrawTriangle(V(0, -0.8f), V(-0.7f, 0), V(0, 0.8f), WHITE), DrawRing(V(0.1f, 0), 0.4f * r, 0.58f * r, -50, 50, 16, WHITE), DrawRing(V(0.1f, 0), 0.75f * r, 0.93f * r, -50, 50, 16, WHITE);
    else DrawRing(V(0, 0.1f), 0.68f * r, 0.88f * r, 0, 360, 32, WHITE), BAR(-0.2f, -1, 0.4f, 0.2f), LN(V(0, 0.1f), V(0.3f, -0.3f)); // stopwatch
#undef V
#undef BAR
#undef LN
}
static void sens_row(Rectangle row, int g) { // the sensitivity as game g counts it. Stored as Valorant's; written back only on a change, so it never drifts
    static const char *L[3] = {"Valorant sensitivity", "CS2 sensitivity", "Fortnite sensitivity"}, *H[3] = {"Same number as in Valorant", "Same number as in CS2", "Percent, as in Fortnite's mouse settings"}, *F[3] = {"%.3f", "%.2f", "%.1f %%"};
    static const float MN[3] = {0.05f, 0.15f, 0.5f}, MX[3] = {3, 9.5f, 38}, ST[3] = {0.01f, 0.01f, 0.1f};
    float v = S.sens * SENS_K[g];
    slider(0, row, L[g], H[g], &v, MN[g], MX[g], ST[g], F[g]);
    if (v != S.sens * SENS_K[g]) S.sens = v / SENS_K[g];
}
static void bind_catch(void) { // a key box waits: the next key, mouse button 2-5 or wheel step is it. DELETE clears, ESC cancels
    if (bindWait < 0) return;
    int k = GetKeyPressed(), mb[4] = {MOUSE_BUTTON_RIGHT, MOUSE_BUTTON_MIDDLE, MOUSE_BUTTON_SIDE, MOUSE_BUTTON_EXTRA};
    float wh = GetMouseWheelMove();
    int nk = k == KEY_DELETE ? 0 : k && k != KEY_ESCAPE ? k : wh > 0 ? 500 : wh < 0 ? 501 : -1;
    for (int i = 0; i < 4; i++) if (IsMouseButtonPressed(mb[i])) nk = 400 + mb[i];
    if (nk < 0) return;
    int bld = bindWait >= B_WALL;
    for (int i = 0; i < NB; i++) if (nk && S.bind[i] == nk && (i >= B_WALL) == bld) S.bind[i] = 0; // one action per key. Build keys may share one with a weapon key: they win in Creative
    S.bind[bindWait] = nk, bindWait = -1, ui(FX_TICK);
}
static void bind_row(Rectangle r, int i, const char *label) {
    Rectangle kb = {r.x + r.width - 186 * U, r.y + 8 * U, 170 * U, r.height - 16 * U};
    row_base(r, NULL, NULL), txt(label, r.x + 20 * U, r.y + r.height / 2 - 13 * U, 25, C_TEXT);
    int over = hover_track(100 + i, kb);
    if (clicked(kb)) bindWait = i, ui(FX_TICK);
    rrect(kb, 9 * U, bindWait == i ? Fade(C_ACCENT, 0.35f) : Fade(WHITE, 0.07f + 0.05f * hov[100 + i]));
    ctxt(bindWait == i ? "PRESS A KEY" : key_name(S.bind[i]), kb.x + kb.width / 2, kb.y + kb.height / 2 - 12 * U, 22, bindWait == i || over ? C_ACCENT : C_TEXT);
}
static const char *TAB_NAMES[NTAB] = {"Aim", "Fortnite", "Weapons", "Crosshair", "Keys", "Display", "Graphics", "Audio", "Training"};
static void settings_screen(int W, int H) {
    static const char *SUB[NTAB] = {"Sensitivity, view and which game it plays like", "Building, editing and their keys", "Recoil and your custom gun", "Shape, color and share codes", "Click a box, then press a key, a mouse button or scroll. DELETE clears, ESC cancels", "Window, resolution and frame rate", "Looks of the room and what shows on screen", "Volume, shots, kills and music", "Rounds, bots and maps"};
    static const Color IC[NTAB] = {{10, 132, 255, 255}, {112, 92, 255, 255}, {255, 69, 58, 255}, {255, 159, 10, 255}, {120, 122, 134, 255}, {48, 176, 88, 255}, {191, 90, 242, 255}, {255, 55, 95, 255}, {40, 170, 200, 255}};
    static float resetT = -9;
    float pw = fminf(1320 * U, W - 80 * U), px = W / 2 - pw / 2, py = H * 0.07f, sbw = 270 * U, cx = px + sbw + 34 * U, cw = pw - sbw - 34 * U;
    panel((Rectangle){px - 24 * U, py - 24 * U, pw + 48 * U, H - 2 * py + 48 * U}, 0.86f); // window
    rrect((Rectangle){px - 12 * U, py - 12 * U, sbw + 12 * U, H - 2 * py + 24 * U}, 14 * U, Fade(WHITE, 0.03f)); // sidebar
    txt("Settings", px + 8 * U, py, 40, C_TEXT);
    for (int i = 0; i < NTAB; i++) {
        Rectangle r = {px, py + 66 * U + i * 56 * U, sbw - 12 * U, 50 * U};
        int over = hover_track(HSET + i, r);
        if (over && LPRESS && tab != i) tab = i, typeId = dragId = bindWait = -1, ui(FX_TICK);
        rrect(r, 10 * U, tab == i ? Fade(WHITE, 0.16f) : Fade(WHITE, 0.07f * hov[HSET + i]));
        if (tab == i) rrect((Rectangle){r.x, r.y + 12 * U, 4 * U, r.height - 24 * U}, 2 * U, C_ACCENT);
        Rectangle t = {r.x + 14 * U, r.y + 8 * U, 34 * U, 34 * U};
        rrect(t, 9 * U, IC[i]), set_icon(i, (Vector2){t.x + t.width / 2, t.y + t.height / 2}, 10 * U);
        txt(TAB_NAMES[i], r.x + 62 * U, r.y + 12 * U, 25, tab == i ? WHITE : Fade(C_TEXT, 0.8f));
    }
    Rectangle sf = {px, H - py - 62 * U, sbw - 12 * U, 62 * U}; // where they are saved, click to open it
    int sfo = hover_track(HSET + NTAB, sf);
    rrect(sf, 10 * U, Fade(WHITE, 0.07f * hov[HSET + NTAB]));
    txt("Changes save automatically", px + 8 * U, sf.y + 8 * U, 18, C_MUTED), txt("Open the settings folder", px + 8 * U, sf.y + 32 * U, 20, sfo ? C_ACCENT : Fade(C_TEXT, 0.8f));
    if (sfo && LPRESS) ui(FX_TICK), OpenURL(dataDir);
    txt(TAB_NAMES[tab], cx, py - 6 * U, 40, C_TEXT), txt(SUB[tab], cx + 2 * U, py + 38 * U, 20, C_MUTED);
    float ry = py + 76 * U, rh = 64 * U, rw = tab == T_XH ? cw * 0.58f : cw;
#define ROW(i) ((Rectangle){cx, ry + (i) * rh, rw, rh})
    if (tab == T_AIM) {
        group(cx, ry, rw, 6, rh);
        int was = S.sensCs;
        seg(16, ROW(0), "Sensitivity from", "Type the number from the game you play. Also sets that game's field of view", (const char *[]){"Valorant", "CS2", "Fortnite"}, &S.sensCs, 3);
        if (S.sensCs != was) S.fov = S.sensCs == 1 ? cs_fov() : S.sensCs ? 80 : 103;
        sens_row(ROW(1), S.sensCs);
        slider(1, ROW(2), "Mouse DPI", "Only used for the cm/360 readout", &S.dpi, 100, 6400, 50, "%.0f");
        slider(2, ROW(3), "Field of view", TextFormat("Valorant 103, Fortnite 80, CS2 here %.0f", cs_fov()), &S.fov, 70, 130, 1, "%.0f");
        int st = S.style;
        seg(14, ROW(4), "Game style", st ? "Look, HUD, movement and gunplay like Valorant" : "Look, HUD, movement and gunplay like CS2", (const char *[]){"CS2", "Valorant"}, &st, 2);
        if (st != S.style && !NETLOCK) set_style(st);
        toggle(159, ROW(5), "Movement in aim drills", "WASD, Shift walk, Space jump. Shots while running are inaccurate. Maps always move", &S.movement);
        Rectangle info = {cx, ry + 6 * rh + 24 * U, rw, 150 * U};
        rrect(info, 14 * U, Fade(C_GLASS, 0.88f));
        const char *lab[3] = {"eDPI", "cm / 360", "inches / 360"};
        const char *val[3] = {TextFormat("%.0f", S.sens * S.dpi), TextFormat("%.1f", cm360(S.sens, S.dpi)), TextFormat("%.1f", cm360(S.sens, S.dpi) / 2.54f)};
        for (int i = 0; i < 3; i++) {
            txt(lab[i], info.x + 24 * U + i * info.width / 3, info.y + 16 * U, 20, C_MUTED);
            txt(val[i], info.x + 24 * U + i * info.width / 3, info.y + 40 * U, 52, i == 1 ? C_ACCENT : C_TEXT);
        }
        txt(TextFormat("Same feel    Valorant %.3f    CS2 / Apex %.3f    Fortnite %.1f %%    Overwatch 2 %.2f", S.sens, S.sens * CS_SENS, S.sens * FN_SENS, S.sens * 10.6061f), info.x + 24 * U, info.y + 108 * U, 22, C_MUTED); // yaw 0.07, 0.022, 0.005555, 0.0066 deg/count
    } else if (tab == T_FN) {
        bind_catch();
        group(cx, ry, rw, 4, rh);
        sens_row(ROW(0), 2);
        float b = S.sensB * 100, e = S.sensE * 100;
        slider(HSET + 20, ROW(1), "While building", "Times the sensitivity above, with a piece in hand", &b, 10, 300, 1, "%.0f %%"), S.sensB = b / 100;
        slider(HSET + 21, ROW(2), "While editing", "Times the sensitivity above, in an edit", &e, 10, 300, 1, "%.0f %%"), S.sensE = e / 100;
        toggle(HSET + 22, ROW(3), "Confirm edit on release", "Let go of the mouse button to confirm. Off: press the edit key", &S.editRelease);
        static const int K[8] = {B_WALL, B_FLOOR, B_RAMP, B_CONE, B_EDIT, B_RELOAD, B_WALK, B_THIRD};
        static const char *KN[8] = {"Wall", "Floor", "Ramp", "Cone", "Edit", "Turn the piece (reload)", "Sprint (walk)", "Third / first person"};
        float hw = cw / 2 - 8 * U, y0 = ry + 4 * rh + 20 * U, kh = 58 * U;
        group(cx, y0, hw, 4, kh), group(cx + hw + 16 * U, y0, hw, 4, kh);
        for (int i = 0; i < 8; i++) bind_row((Rectangle){cx + i / 4 * (hw + 16 * U), y0 + i % 4 * kh, hw, kh}, K[i], KN[i]);
        txt("Click a key box, then press a key, a mouse button or scroll.", cx, y0 + 4 * kh + 16 * U, 20, C_MUTED);
        txt("Third person uses 80 degrees, as Fortnite does. Build keys may double as weapon keys: in Creative building wins.", cx, y0 + 4 * kh + 42 * U, 20, C_MUTED);
    } else if (tab == T_GUNS) {
        load_custom_gun(); // picks up a file dropped in while the game runs
        int cust = (S.rifleModel == 2 && customName) || (S.sniperModel == 1 && snName);
        group(cx, ry, rw, cust ? 9 : 4, rh);
        seg(62, ROW(0), "Recoil", S.recoil ? "Every gun kicks and spreads like the real one, except in hold-fire drills" : "Aim drills: no kick, no spread. Map modes always have both", (const char *[]){"Off", "On"}, &S.recoil, 2);
        seg(64, ROW(1), VAL ? "Rifle" : "Spray pattern", VAL ? "Vandal: one-tap at any range. Hush: less kick. Stag: single shots. Wasp: fast and light" : "The rifle's kick and speed", VAL ? (const char *[]){"Vandal", "Hush", "Stag", "Wasp"} : (const char *[]){"AK", "M4"}, &S.recoilPat, VAL ? 4 : 2), val_rifle();
        toggle(65, ROW(2), "Recoil crosshair", "Crosshair follows where the spray lands. On in today's CS2, not in Valorant", &S.recoilXh);
        Rectangle lr = ROW(3), lb = {lr.x + lr.width - 280 * U, lr.y + 13 * U, 260 * U, lr.height - 26 * U};
        row_base(lr, "Models, knife, gloves, finish", "Pick them with a preview in the Loadout");
        int over = hover_track(HSET + 23, lb);
        rrect(lb, 9 * U, Fade(WHITE, 0.07f + 0.08f * hov[HSET + 23])), ctxt("Open Loadout", lb.x + lb.width / 2, lb.y + 7 * U, 24, over ? C_ACCENT : C_TEXT);
        if (over && LPRESS) ui(FX_TICK), invReturn = SETTINGS, go(INVENTORY);
        if (cust) {
            slider(39, ROW(4), "Custom scale", "Auto-fitted to rifle size. 1 = default", &S.cScale, 0.1f, 3, 0.01f, "%.2f");
            slider(40, ROW(5), "Custom position X", "Left / right", &S.cX, -1, 1, 0.01f, "%.2f");
            slider(41, ROW(6), "Custom position Y", "Down / up", &S.cY, -1, 1, 0.01f, "%.2f");
            slider(42, ROW(7), "Custom position Z", "Forward (-) / back (+)", &S.cZ, -1, 1, 0.01f, "%.2f");
            slider(43, ROW(8), "Custom rotation", "Try 180 if the gun faces backwards", &S.cRot, 0, 360, 15, "%.0f");
        }
    } else if (tab == T_KEYS) {
        bind_catch();
        float hw = cw / 2 - 8 * U, krh = 54 * U;
        group(cx, ry, hw, 11, krh), group(cx + hw + 16 * U, ry, hw, 11, krh);
        for (int i = 0; i < B_WALL; i++) bind_row((Rectangle){cx + i / 11 * (hw + 16 * U), ry + i % 11 * krh, hw, krh}, i, BIND_NAMES[i]);
        txt("Build keys are on the Fortnite tab.", cx, ry + 11 * krh + 14 * U, 20, C_MUTED);
        txt("Jump on WHEEL DOWN makes bunny hops possible: press jump the moment you land.", cx, ry + 11 * krh + 40 * U, 20, C_MUTED);
    } else if (tab == T_TRAIN) {
        rh = 58 * U;
        group(cx, ry, rw, 10, rh);
        const char *ml[2] = {"First to 13", "First to 5"}, *cd[4] = {"0", "1", "2", "3"}, *rl[3] = {"30 s", "60 s", "120 s"};
        seg(54, ROW(0), "Countdown", "Seconds before a round starts", cd, &S.countdown, 4);
        seg(55, ROW(1), "Round length", "All modes. Best scores are kept per mode, not per length", rl, &S.roundLen, 3);
        seg(56, ROW(2), "Bot difficulty", "How fast bots react and how well they shoot", LEVELS, &S.botLevel, 3);
        { int k = map_slot(VAL, S.siteMap); if (k < 0) k = 0; if (cycler(63, ROW(3), "Map", NETLOCK ? "The server picks it" : "Combat modes and your server", MAP_NAMES[S.siteMap], &k, map_count(VAL)) && !NETLOCK) S.siteMap = MAP_ORDER[VAL][k]; }
        toggle(53, ROW(4), "Custom map in Site Clear", cmapMsg, &S.customMap);
        slider(58, ROW(5), "Custom map scale", "Multiplies the auto size. Applies on restart", &S.mapScale, 0.25f, 4, 0.05f, "%.2f");
        toggle(68, ROW(6), "Warn about moving shots", "Says under the crosshair how fast you ran when a shot was off because of it", &S.shotHint);
        toggle(HSET + 24, ROW(7), "Speed graph", "Your speed over the last 4 seconds, and which shots were exact. Always on in Counter-Strafe", &S.speedGraph);
        seg(HSET + 27, ROW(9), "5v5 match length", "First to 5: sides change after 4 rounds, about 10 minutes", ml, &S.shortM, 2);
        toggle(HSET + 25, ROW(8), "Bullet camera", "Slow motion along the shot that wins a round against bots", &S.killCam);
    } else if (tab == T_DISP) {
        group(cx, ry, rw, 5, rh);
        const char *dm[3] = {"Windowed", "Fullscreen", "Borderless"}, *dh[3] = {"A normal window, shrunk to fit the screen", "Exclusive. Switches the monitor resolution, slower Alt-Tab", "Windowed fullscreen: instant Alt-Tab. Other resolutions stretch"};
        seg(3, ROW(0), "Display mode", dh[S.fullscreen], dm, &S.fullscreen, 3);
        int ri = -1;
        for (int i = 0; i < NRES; i++) if (RES[i][0] == S.w && RES[i][1] == S.h) ri = i;
        if (cycler(4, ROW(1), "Resolution", S.fullscreen == 2 ? "Render resolution. 4:3 = stretched like Valorant" : "Applied when you leave settings", TextFormat("%d x %d", S.w, S.h), &ri, NRES)) S.w = RES[ri][0], S.h = RES[ri][1];
        int fi = 0;
        for (int i = 0; i < 8; i++) if (FPS_OPTS[i] == S.fps) fi = i;
        if (cycler(5, ROW(2), "FPS limit", NULL, S.fps ? TextFormat("%d", S.fps) : "Unlimited", &fi, 8)) S.fps = FPS_OPTS[fi], SetTargetFPS(S.fps);
        if (toggle(47, ROW(3), "VSync", "Smoother, no tearing. Off = lowest input delay", &S.vsync)) apply_vsync();
        toggle(6, ROW(4), "Show FPS", "Also the average and the slowest frame, in milliseconds", &S.showFps);
    } else if (tab == T_GFX) {
        rh = 60 * U, group(cx, ry, rw, 9, rh);
        const char *q[5] = {"Minimal", "Low", "Medium", "High", "Realistic"};
        const char *qh[5] = {"Flat colors, no room, no effects", "Lit room, no extras", "Sun shadows, glow, smooth edges, particles, bullet holes", "Floor reflections and corner shading too", "Scanned surfaces, real skies and light. Needs a good graphics card"};
        seg(31, ROW(0), "Quality", qh[S.quality], q, &S.quality, 5);
        cycler(34, ROW(1), "Arena", "Room of the aim drills. Grid and glow need Low / Medium", ENV_NAMES[S.env], &S.env, NENV);
        cycler(33, ROW(2), "Target color", NULL, TG_NAMES[S.targetColor], &S.targetColor, 6);
        Rectangle sw = ROW(2);
        DrawCircleV((Vector2){sw.x + sw.width - 312 * U, sw.y + sw.height / 2}, 13 * U, TG_COLORS[S.targetColor]);
        toggle(48, ROW(3), "Hit marker", "X on the crosshair when you hit", &S.hitMarker);
        toggle(49, ROW(4), "Points popup", "+points next to the crosshair", &S.pointsPopup);
        toggle(50, ROW(5), "Score counter", "Score box in the top left while playing", &S.scoreHud);
        toggle(57, ROW(6), "Head-height line", "Gold line on the walls at your eye level, on the maps", &S.headLine);
        const char *ec[3] = {"Red", "Purple", "Yellow"}, *cn[4] = {"Off", "Duck", "Die", "Target"};
        seg(HSET + 28, ROW(7), "Enemy edge", "Valorant style: colour of the line around enemies", ec, &S.edgeCol, 3);
        seg(HSET + 29, ROW(8), "Gun charm", "Valorant style: hangs from your gun and swings as you move", cn, &S.charm, 4);
    } else if (tab == T_AUDIO) {
        group(cx, ry, rw, 6, rh);
        slider(7, ROW(0), "Master volume", NULL, &S.volume, 0, 100, 1, "%.0f");
        SetMasterVolume(S.volume / 100);
        load_custom_sounds(); // picks up a file dropped in while the game runs
        const char *gs[5] = {"Its own", "Pistol", "Silenced", "Off", "Custom"}, *hs[5] = {"Chime", "Ding", "Click", "Off", "Custom"};
        const char *gh = S.gunSound != 4 ? NULL : shotName ? TextFormat("Loaded %s", shotName) : "Put shoot.wav / .ogg / .mp3 next to the exe";
        if (cycler(35, ROW(1), "Gun sound", gh, gs[S.gunSound], &S.gunSound, 5)) load_custom_sounds(), play_gun(0);
        const char *hh = S.hitSound != 4 ? NULL : killName ? TextFormat("Loaded %s", killName) : "Put kill.wav / .ogg / .mp3 next to the exe";
        if (cycler(36, ROW(2), "Kill sound", hh, hs[S.hitSound], &S.hitSound, 5)) load_custom_sounds(), play_hit();
        toggle(37, ROW(3), "Menu sounds", NULL, &S.uiSounds);
        slider(44, ROW(4), "Music volume", songs.count ? TextFormat("%d songs in the music folder", songs.count) : "Put songs in a folder called music next to the exe", &S.musicVol, 0, 100, 1, "%.0f");
        toggle(45, ROW(5), "Shuffle", NULL, &S.shuffle);
    } else {
        rh = 52 * U;
        group(cx, ry, rw, 10, rh);
        cycler(8, ROW(0), "Color", NULL, CH_NAMES[S.chColor], &S.chColor, 7);
        Color c0 = ch_col();
        float rgb[3] = {c0.r, c0.g, c0.b};
        for (int i = 0; i < 3; i++) slider(160 + i, ROW(1 + i), (const char *[]){"Red", "Green", "Blue"}[i], NULL, &rgb[i], 0, 255, 1, "%.0f");
        if (rgb[0] != c0.r || rgb[1] != c0.g || rgb[2] != c0.b) S.chColor = 6, memcpy(S.chCol, rgb, sizeof rgb); // stays Custom while you drag past a preset
        toggle(9, ROW(4), "Center dot", NULL, &S.chDot);
        toggle(10, ROW(5), "Outline", NULL, &S.chOutline);
        slider(11, ROW(6), "Line length", NULL, &S.chLen, 0, 20, 1, "%.0f");
        slider(12, ROW(7), "Gap", NULL, &S.chGap, 0, 20, 1, "%.0f");
        slider(13, ROW(8), "Thickness", NULL, &S.chThick, 1, 8, 1, "%.0f");
        toggle(HSET + 26, ROW(9), "Show the real spread", "Opens up as shots get less exact", &S.chDyn);
        Rectangle pv = {cx + rw + 16 * U, ry, cw - rw - 16 * U, 10 * rh};
        rrect(pv, 14 * U, (Color){44, 46, 54, 255});
        txt("Preview", pv.x + 20 * U, pv.y + 14 * U, 20, C_MUTED);
        crosshair(pv.x + pv.width / 2, pv.y + pv.height * 0.38f, 4, 0);
        txt("Actual size", pv.x + 20 * U, pv.y + pv.height * 0.72f, 20, C_MUTED);
        crosshair(pv.x + pv.width / 2, pv.y + pv.height * 0.86f, 1, 0);
        static float chMsgT = -9;
        static const char *chMsg = "";
        float by = ry + 10 * rh + 24 * U;
        if (button(66, "Copy code", cx, by, 240 * U, 0)) SetClipboardText(ch_code()), chMsg = "Copied to clipboard", chMsgT = (float)GetTime();
        if (button(67, "Paste code", cx + 256 * U, by, 240 * U, 0)) chMsg = ch_paste(GetClipboardText(), H) ? "Crosshair loaded" : "No crosshair code in the clipboard", chMsgT = (float)GetTime();
        txt(GetTime() - chMsgT < 2.5f ? chMsg : TextFormat("Your code  %s", ch_code()), cx + 520 * U, by + 18 * U, 22, C_MUTED);
        txt("Paste also takes the codes Valorant and CS2 give you for a crosshair, color included.", cx, by + 74 * U, 20, C_MUTED);
    }
#undef ROW
    int sure = GetTime() - resetT < 4;
    if (button(38, sure ? "Click again" : "Reset Defaults", cx + cw - 260 * U, H - py - 58 * U, 260 * U, 0) && !sure) resetT = (float)GetTime();
    else if (sure && hov[38] > 0 && LPRESS && CheckCollisionPointRec(GetMousePosition(), (Rectangle){cx + cw - 260 * U, H - py - 58 * U, 260 * U, 58 * U})) { // keeps display mode, scores, stats
        resetT = -9;
        Settings keep = S;
        S = DEF;
        S.w = keep.w, S.h = keep.h, S.fullscreen = keep.fullscreen, S.mode = keep.mode, S.trained = keep.trained;
        memcpy(S.best, keep.best, sizeof S.best), memcpy(S.recent, keep.recent, sizeof S.recent), memcpy(S.plays, keep.plays, sizeof S.plays);
        SetTargetFPS(S.fps), SetMasterVolume(S.volume / 100), apply_vsync();
    }
    if (IsKeyPressed(KEY_ESCAPE) && bindWait >= 0) bindWait = -1;
    else if (button(30, "Done", cx, H - py - 58 * U, 200 * U, 1) || (IsKeyPressed(KEY_ESCAPE) && typeId < 0)) close_settings();
    if (IsKeyPressed(KEY_ESCAPE)) typeId = -1;
}

// ---------- media player: songs from the "music" folder next to the exe. M = play/pause, N = next, B = previous ----------
int sys_media(char *title, int tn, char *app, int an); // net.c: another app's now playing (Windows)
int media_parse(const char *exe, const char *title, char *out, int on, char *app, int an); // net.c: one window title
void sys_media_key(int k);                            // net.c: 0 previous, 1 play/pause, 2 next media key
int cover_start(const char *query, const char *path); // net.c: fetch the playing song's cover on a thread; request id or 0 while busy
int cover_url(const char *json, char *out, int on);   // net.c: cover link out of a Deezer search reply
extern volatile int coverDone, coverOk;
static Texture coverTex;
static int coverReq, coverShown;
static char coverFor[128];
static Music mus;
static int song = -1, musOn, sysOn;
static char sysTitle[128], sysApp[32];
static float sysPoll = -9;
#define EXT_MEDIA (!musOn && (sysOn || !songs.count)) // the card and M / N / B drive the system's player (Spotify, YouTube...)
static volatile float musLevel; // peak of the last mixed audio block, drives the visualizer
static void mus_tap(void *buf, unsigned int frames) {
    float *s = buf, pk = 0;
    for (unsigned int i = 0; i < frames * 2; i++) pk = fmaxf(pk, fabsf(s[i])); // mixer format: float stereo
    musLevel = pk;
}
static void play_song(int i) {
    if (!songs.count || !IsAudioDeviceReady()) return; // no sound card: stream calls would block
    if (IsMusicValid(mus)) DetachAudioStreamProcessor(mus.stream, mus_tap), UnloadMusicStream(mus);
    song = (i % (int)songs.count + songs.count) % songs.count;
    mus = LoadMusicStream(songs.paths[song]);
    musOn = IsMusicValid(mus);
    if (!musOn) return;
    mus.looping = false;
    SetMusicVolume(mus, S.musicVol / 100);
    AttachAudioStreamProcessor(mus.stream, mus_tap);
    PlayMusicStream(mus);
}
static void next_song(int dir) {
    if (S.shuffle && songs.count > 1 && dir > 0) play_song(song + 1 + GetRandomValue(0, songs.count - 2));
    else play_song(song < 0 ? 0 : song + dir);
}
static void play_pause(void) {
    if (!IsMusicValid(mus)) next_song(1);
    else if (musOn) PauseMusicStream(mus), musOn = 0;
    else ResumeMusicStream(mus), musOn = 1;
}
static void media_cmd(int k) { // 0 previous, 1 play/pause, 2 next
    if (EXT_MEDIA) sys_media_key(k), sysPoll = (float)GetTime() - 0.6f; // look again shortly: the title changes
    else if (k == 1) play_pause();
    else next_song(k ? 1 : -1);
}
static void update_music(void) {
    float t = (float)GetTime();
    if (t - sysPoll > 1) sysPoll = t, sysOn = !musOn && sys_media(sysTitle, sizeof sysTitle, sysApp, sizeof sysApp);
    if (sysOn && strcmp(coverFor, sysTitle)) { // new song: fetch its cover
        int id = (MakeDirectory("downloads"), cover_start(sysTitle, TextFormat("%sdownloads/cover.img", GetApplicationDirectory())));
        if (id) coverReq = id, snprintf(coverFor, sizeof coverFor, "%s", sysTitle);
    }
    if (coverDone == coverReq && coverReq != coverShown) { // finished: show it, or drop the last song's
        coverShown = coverReq;
        if (coverTex.id) UnloadTexture(coverTex), coverTex = (Texture){0};
        int n = 0;
        unsigned char *d = coverOk ? LoadFileData("downloads/cover.img", &n) : NULL;
        if (d && n > 4) {
            Image im = LoadImageFromMemory(d[0] == 0x89 ? ".png" : ".jpg", d, n); // players hand out PNG or JPEG
            if (im.data) coverTex = LoadTextureFromImage(im), SetTextureFilter(coverTex, TEXTURE_FILTER_BILINEAR), UnloadImage(im);
        }
        UnloadFileData(d);
    }
    if (IsKeyPressed(KEY_M)) media_cmd(1);
    if (IsKeyPressed(KEY_N)) media_cmd(2);
    if (IsKeyPressed(KEY_B) && !(state == PLAY && (BUYS || S.mode == LINEUP) && S.bind[B_BUY] == KEY_B)) media_cmd(0); // B is also the buy menu in Bomb Plant and the way back in Grenade Practice
    if (!IsMusicValid(mus)) return;
    UpdateMusicStream(mus);
    SetMusicVolume(mus, S.musicVol / 100);
    if (musOn && !IsMusicStreamPlaying(mus)) next_song(1); // track ended
    if (!musOn) musLevel *= 0.9f;
}
static int icon_btn(int id, Vector2 c, float r) {
    int over = hover_track(id, (Rectangle){c.x - r, c.y - r, 2 * r, 2 * r});
    DrawCircleV(c, r, Fade(WHITE, 0.12f * hov[id]));
    return over && LPRESS;
}
static void tri(Vector2 c, float s, int dir, Color col) { // play-style triangle pointing right (dir 1) or left (-1)
    if (dir > 0) DrawTriangle((Vector2){c.x - s * 0.45f, c.y - s * 0.55f}, (Vector2){c.x - s * 0.45f, c.y + s * 0.55f}, (Vector2){c.x + s * 0.55f, c.y}, col);
    else DrawTriangle((Vector2){c.x + s * 0.45f, c.y - s * 0.55f}, (Vector2){c.x - s * 0.55f, c.y}, (Vector2){c.x + s * 0.45f, c.y + s * 0.55f}, col); // counter-clockwise
}
static void app_glyph(const char *app, Vector2 c, float r) { // simple mark of the app that plays, drawn in white on its color tile
    Color w = WHITE, k = Fade(BLACK, 0.85f);
    if (!strcmp(app, "Spotify")) { // circle with three arcs
        DrawCircleV(c, r, w);
        for (int i = 0; i < 3; i++) DrawRing((Vector2){c.x, c.y + r * (0.95f + 0.12f * i)}, r * (0.95f - 0.2f * i), r * (0.95f - 0.2f * i) + r * (0.16f - 0.03f * i), 205 + 8 * i, 335 - 8 * i, 24, k);
    } else if (!strcmp(app, "YouTube")) rrect((Rectangle){c.x - r * 1.2f, c.y - r * 0.82f, r * 2.4f, r * 1.64f}, r * 0.45f, w), tri((Vector2){c.x + r * 0.08f, c.y}, r * 0.8f, 1, (Color){255, 0, 51, 255});
    else if (!strcmp(app, "YouTube Music")) DrawCircleV(c, r, w), DrawRing(c, r * 0.6f, r * 0.72f, 0, 360, 32, (Color){255, 0, 51, 255}), tri((Vector2){c.x + r * 0.06f, c.y}, r * 0.5f, 1, (Color){255, 0, 51, 255});
    else if (!strcmp(app, "SoundCloud")) { // cloud
        DrawCircleV((Vector2){c.x + r * 0.35f, c.y + r * 0.05f}, r * 0.6f, w), DrawCircleV((Vector2){c.x - r * 0.35f, c.y + r * 0.25f}, r * 0.4f, w), rrect((Rectangle){c.x - r * 0.95f, c.y + r * 0.2f, r * 1.9f, r * 0.45f}, r * 0.2f, w);
        for (int i = 0; i < 4; i++) DrawRectangleRec((Rectangle){c.x - r * (1.05f - 0.22f * i), c.y - r * (0.05f + 0.1f * i), r * 0.1f, r * (0.7f + 0.1f * i)}, w);
    } else if (!strcmp(app, "Twitch")) { // speech box with two bars
        DrawRectangleRec((Rectangle){c.x - r * 0.8f, c.y - r * 0.9f, r * 1.6f, r * 1.4f}, w), DrawTriangle((Vector2){c.x - r * 0.4f, c.y + r * 0.5f}, (Vector2){c.x - r * 0.4f, c.y + r}, (Vector2){c.x, c.y + r * 0.5f}, w);
        DrawRectangleRec((Rectangle){c.x - r * 0.25f, c.y - r * 0.55f, r * 0.15f, r * 0.55f}, (Color){145, 70, 255, 255}), DrawRectangleRec((Rectangle){c.x + r * 0.15f, c.y - r * 0.55f, r * 0.15f, r * 0.55f}, (Color){145, 70, 255, 255});
    } else if (!strcmp(app, "VLC")) { // traffic cone
        DrawTriangle((Vector2){c.x, c.y - r}, (Vector2){c.x - r * 0.6f, c.y + r * 0.7f}, (Vector2){c.x + r * 0.6f, c.y + r * 0.7f}, w);
        DrawRectangleRec((Rectangle){c.x - r * 0.4f, c.y - r * 0.05f, r * 0.8f, r * 0.2f}, (Color){255, 136, 0, 255}), rrect((Rectangle){c.x - r * 0.85f, c.y + r * 0.62f, r * 1.7f, r * 0.3f}, r * 0.1f, w);
    } else { // music note: own radio, foobar2000, anything else
        DrawCircleV((Vector2){c.x - r * 0.35f, c.y + r * 0.55f}, r * 0.35f, w), DrawRectangleRec((Rectangle){c.x - r * 0.07f, c.y - r * 0.85f, r * 0.14f, r * 1.4f}, w);
        DrawTriangle((Vector2){c.x - r * 0.07f, c.y - r * 0.85f}, (Vector2){c.x + r * 0.07f, c.y - r * 0.2f}, (Vector2){c.x + r * 0.6f, c.y - r * 0.45f}, w);
    }
}
static void media_player(float x, float y, float w) { // Now Playing card
    Rectangle r = {x, y, w, 104 * U};
    panel(r, 0.8f);
    Rectangle art = {x + 16 * U, y + 16 * U, 72 * U, 72 * U};
    int ext = EXT_MEDIA;
    Color ac = ext ? (!sysOn ? Fade(WHITE, 0.1f) : !strcmp(sysApp, "Spotify") ? (Color){30, 215, 96, 255} : strstr(sysApp, "YouTube") ? (Color){255, 0, 51, 255} : !strcmp(sysApp, "Twitch") ? (Color){145, 70, 255, 255} : !strcmp(sysApp, "foobar2000") ? (Color){60, 60, 70, 255} : (Color){255, 136, 0, 255}) : (Color){255, 45, 85, 255};
    rrect(art, 12 * U, ac);
    float t = (float)GetTime(), lv = ext ? (sysOn ? 0.35f : 0) : musLevel; // no access to other apps' audio: gentle bars
    int cov = ext && sysOn && coverTex.id && !strcmp(coverFor, sysTitle);
    if (cov) { // the song's own cover, app mark in the corner
        float sq = fminf(coverTex.width, coverTex.height);
        DrawTexturePro(coverTex, (Rectangle){(coverTex.width - sq) / 2, (coverTex.height - sq) / 2, sq, sq}, art, (Vector2){0, 0}, 0, WHITE);
        DrawCircleV((Vector2){art.x + art.width - 4 * U, art.y + art.height - 4 * U}, 13 * U, ac);
        app_glyph(sysApp, (Vector2){art.x + art.width - 4 * U, art.y + art.height - 4 * U}, 8 * U);
    } else if (!ext || sysOn) app_glyph(ext ? sysApp : "", (Vector2){art.x + art.width / 2, art.y + 30 * U}, 17 * U); // which app plays
    for (int i = 0; i < 4 && !cov; i++) { // visualizer bars, low under the app mark
        float h = (3 + 12 * sqrtf(lv) * (0.45f + 0.55f * fabsf(sinf(t * (5 + i * 1.7f) + i)))) * U;
        rrect((Rectangle){art.x + 15 * U + i * 12 * U, art.y + art.height - 8 * U - h, 7 * U, h}, 2 * U, Fade(WHITE, 0.92f));
    }
    float tx = art.x + art.width + 16 * U, cx = x + w - 150 * U, avail = cx - tx - 10 * U;
    static char name[128], sub[96];
    snprintf(name, sizeof name, "%s", ext ? (sysOn ? sysTitle : "Nothing playing") : song >= 0 ? GetFileNameWithoutExt(songs.paths[song]) : "Not Playing");
    snprintf(sub, sizeof sub, "%s", ext ? (sysOn ? TextFormat("Playing in %s", sysApp) : "Spotify, YouTube or a music folder") : TextFormat("AimMaster Radio   %d / %d%s", song + 1, songs.count, S.shuffle ? "   Shuffle" : ""));
    for (int n = (int)strlen(name); n > 3 && tw(name, 25) > avail; n--) strcpy(name + n - 4, "..."); // truncate to fit
    for (int n = (int)strlen(sub); n > 3 && tw(sub, 18) > avail; n--) strcpy(sub + n - 4, "...");
    txt(name, tx, y + 18 * U, 25, C_TEXT);
    txt(sub, tx, y + 46 * U, 18, C_MUTED);
    Rectangle bar = {tx, y + 78 * U, avail, 4 * U};
    rrect(bar, 2 * U, Fade(WHITE, 0.16f));
    if (!ext && IsMusicValid(mus)) {
        float len = GetMusicTimeLength(mus), pos = GetMusicTimePlayed(mus);
        if (len > 0) rrect((Rectangle){bar.x, bar.y, fmaxf(bar.height, bar.width * pos / len), bar.height}, 2 * U, WHITE);
        if (len > 0 && clicked((Rectangle){bar.x, bar.y - 8 * U, bar.width, 20 * U})) SeekMusicStream(mus, len * (GetMousePosition().x - bar.x) / bar.width);
    }
    Color ic = WHITE;
    Vector2 p = {cx + 22 * U, y + 52 * U}, pp = {cx + 72 * U, y + 52 * U}, n = {cx + 122 * U, y + 52 * U};
    if (icon_btn(70, p, 22 * U)) media_cmd(0);
    tri((Vector2){p.x - 5 * U, p.y}, 14 * U, -1, ic), tri((Vector2){p.x + 6 * U, p.y}, 14 * U, -1, ic);
    if (icon_btn(71, pp, 25 * U)) media_cmd(1);
    if (musOn || (ext && sysOn)) rrect((Rectangle){pp.x - 9 * U, pp.y - 11 * U, 6 * U, 22 * U}, 2 * U, ic), rrect((Rectangle){pp.x + 3 * U, pp.y - 11 * U, 6 * U, 22 * U}, 2 * U, ic);
    else tri((Vector2){pp.x + 2 * U, pp.y}, 22 * U, 1, ic);
    if (icon_btn(72, n, 22 * U)) media_cmd(2);
    tri((Vector2){n.x - 6 * U, n.y}, 14 * U, 1, ic), tri((Vector2){n.x + 5 * U, n.y}, 14 * U, 1, ic);
}

// ---------- Downloads: free models from the internet, listed in catalog.txt (data/catalog.txt: add your own) ----------
int dl_start(const char *spec); // net.c: "path=url ..." fetched on a thread; 0 while busy
extern volatile int dlBusy, dlDone, dlTotal, dlFail;
typedef struct { int kind; char name[64], credit[96], thumb[256], id[64], main[96], files[8192]; Texture tex; int texTried; } DlItem; // kind: 0 gun, 1 sniper, 2 map
static DlItem *dli;
static int ndl = -1, dlJob = -1, thumbsAsked; // dlJob: item downloading, -2 thumbnails
static const char *DL_KIND[3] = {"gun", "sniper", "map"}, *DL_LABEL[3] = {"RIFLE SLOT", "SNIPER SLOT", "MAP"};
static char dlMsg[128];
static int catalog_parse(const char *txt, int n, DlItem *out, int max) { // items read; skips # comments and bad lines
    int c = 0;
    for (const char *l = txt, *end = txt + n; l < end && c < max;) {
        const char *e = l;
        while (e < end && *e != '\n') e++;
        static char line[8800];
        char *f[5];
        snprintf(line, sizeof line, "%.*s", (int)(e - l), l), line[strcspn(line, "\r")] = 0, l = e + 1;
        int nf = 0;
        for (char *p = line; p && nf < 5;) {
            f[nf++] = p;
            if (nf < 5 && (p = strchr(p, '|'))) *p++ = 0;
        }
        if (line[0] == '#' || nf < 5) continue;
        DlItem *d = &out[c];
        memset(d, 0, sizeof *d), d->kind = -1;
        for (int k = 0; k < 3; k++) if (!strcmp(f[0], DL_KIND[k])) d->kind = k;
        const char *eq = strchr(f[4], '=');
        if (d->kind < 0 || !eq || strstr(f[4], "..") || strchr(f[4], '\\')) continue; // files stay inside the item's folder
        snprintf(d->name, sizeof d->name, "%s", f[1]), snprintf(d->credit, sizeof d->credit, "%s", f[2]), snprintf(d->thumb, sizeof d->thumb, "%s", f[3]), snprintf(d->files, sizeof d->files, "%s", f[4]);
        snprintf(d->main, sizeof d->main, "%.*s", (int)(eq - f[4]), f[4]), snprintf(d->id, sizeof d->id, "%s", GetFileNameWithoutExt(d->main));
        if (strchr(d->main, '/') || strchr(d->main, ':') || !d->id[0]) continue;
        c++;
    }
    return c;
}
static void active_load(void) { // downloads/active.txt: "gun|path" lines
    if (!FileExists("downloads/active.txt")) return;
    char *t = LoadFileText("downloads/active.txt");
    for (char *l = t; l && *l;) {
        char *e = l + strcspn(l, "\r\n"), *bar = strchr(l, '|');
        for (int k = 0; k < 3; k++)
            if (bar && bar < e && (size_t)(bar - l) == strlen(DL_KIND[k]) && !strncmp(l, DL_KIND[k], bar - l)) snprintf(usePath[k], sizeof usePath[k], "%.*s", (int)(e - bar - 1), bar + 1);
        l = e + strspn(e, "\r\n");
    }
    UnloadFileText(t);
}
static void active_save(void) { SaveFileText("downloads/active.txt", (char *)TextFormat("gun|%s\nsniper|%s\nmap|%s\n", usePath[0], usePath[1], usePath[2])); }
static const char *dl_main(const DlItem *d) { return TextFormat("downloads/%s/%s", d->id, d->main); }
static void dl_use(DlItem *d) { // point the slot at the download and load it now
    int k = d->kind;
    snprintf(usePath[k], sizeof usePath[k], "%s", dl_main(d)), active_save();
    if (k < 2) {
        Model *md = k ? &customSn : &customGun;
        const char **nm = k ? &snName : &customName, **er = k ? &snError : &customError;
        if (*nm) UnloadModel(*md);
        *nm = *er = NULL;
        if (k) S.sniperModel = 1, S.gun = 1;
        else S.rifleModel = 2, S.gun = 0;
        load_custom(k);
        snprintf(dlMsg, sizeof dlMsg, *nm ? "%s is now your %s" : "Could not load %s", d->name, k ? "sniper" : "rifle");
    } else {
        if (cmap.meshCount) UnloadModel(cmap), cmap = (Model){0};
        cmapOk = 0, S.customMap = 1, load_custom_map();
        if (cmapOk) { if (!netOn) S.mode = SITE; }
        else usePath[2][0] = 0, active_save(), load_custom_map(); // keep the old map, not one that can't load
        snprintf(dlMsg, sizeof dlMsg, cmapOk ? "%s loaded. Play Site Clear on it" : "%s: %s", d->name, cmapMsg);
    }
    save_settings();
}
static void progress_screen(int W, int H) { // one small graph per skill: they share both axes, so they compare at a glance
    float x0 = W * 0.05f, gap = 16 * U, cw = (W - 2 * x0 - 2 * gap) / 3, y0 = 300 * U, ch = (H - 48 * U - y0 - gap) / 2;
    txt("Progress", x0, 84 * U, 56, C_TEXT);
    txt("Your average level per week, 0 to 100. Every round you play is also in history.csv", x0 + tw("Progress", 56) + 24 * U, 112 * U, 22, C_MUTED);
    if (IsKeyPressed(KEY_ESCAPE)) { go(MENU); return; }
    int row = 0, sp = wkSpan < 8 ? 8 : wkSpan;
    while (row < WMAX - 1 && wkAll[row + !wkAll[0]]) row++; // this week may still be empty
    const char *l[4] = {"Rounds played", "Time trained", "Rounds this week", "Weeks in a row"};
    const char *v[4] = {TextFormat("%d", histAll), S.trained < 7200 ? TextFormat("%.0f min", S.trained / 60) : TextFormat("%.1f h", S.trained / 3600), TextFormat("%d", wkAll[0]), TextFormat("%d", row)};
    for (int i = 0; i < 4; i++) {
        Rectangle r = {x0 + i * (W - 2 * x0 + gap) / 4, 164 * U, (W - 2 * x0 + gap) / 4 - gap, 116 * U};
        panel(r, 0.75f), txt(l[i], r.x + 22 * U, r.y + 14 * U, 20, C_MUTED), txt(v[i], r.x + 22 * U, r.y + 42 * U, 52, C_TEXT);
    }
    for (int i = 0; i < NSK; i++) {
        Rectangle c = {x0 + i % 3 * (cw + gap), y0 + i / 3 * (ch + gap), cw, ch}, g = {c.x + 62 * U, c.y + 92 * U, cw - 92 * U, ch - 134 * U};
        float step = g.width / (sp - 1);
        int new = -1, old = -1, at = -1;
        panel(c, 0.75f);
        txt(SK_NAMES[i], c.x + 22 * U, c.y + 14 * U, 28, C_TEXT);
        for (int j = 0; j < 3; j++) { // axis
            float y = g.y + g.height * j / 2;
            const char *a = TextFormat("%d", 100 - 50 * j);
            DrawRectangle((int)g.x, (int)y, (int)g.width, 1, Fade(WHITE, 0.1f)), txt(a, g.x - 14 * U - tw(a, 18), y - 9 * U, 18, C_MUTED);
        }
        txt(week_name(sp - 1), g.x, g.y + g.height + 12 * U, 18, C_MUTED), txt("This week", g.x + g.width - tw("This week", 18), g.y + g.height + 12 * U, 18, C_MUTED);
        for (int w = 0; w < sp; w++) if (wkS[i][w].n) new = new < 0 ? w : new, old = w;
        if (new < 0) { ctxt(TextFormat("No rounds yet. %s trains it", MODES[SK_DRILL[i]].name), g.x + g.width / 2, g.y + g.height / 2 - 34 * U, 20, C_MUTED); continue; }
#define WY(w) (g.y + g.height * (1 - wkS[i][w].sum / wkS[i][w].n / 100))
#define WX(w) (g.x + g.width - (w) * step)
        const char *lv = TextFormat("%.0f", skill[i]), *rk = rank_of(skill[i]);
        txt(lv, c.x + cw - 22 * U - tw(lv, 34), c.y + 11 * U, 34, C_TEXT), txt(rk, c.x + cw - 34 * U - tw(lv, 34) - tw(rk, 20), c.y + 22 * U, 20, C_MUTED);
        if (old > new) txt(TextFormat("%+.0f since %s", wkS[i][new].sum / wkS[i][new].n - wkS[i][old].sum / wkS[i][old].n, week_name(old)), c.x + 22 * U, c.y + 50 * U, 19, C_MUTED);
        for (int w = old, p = old; w >= new; w--) if (wkS[i][w].n) { // weeks without a round: a fainter line across
            DrawLineEx((Vector2){WX(p), WY(p)}, (Vector2){WX(w), WY(w)}, fmaxf(2, 2.5f * U), Fade(C_ACCENT, p - w > 1 ? 0.35f : 1)), p = w;
            if (CheckCollisionPointRec(GetMousePosition(), c) && (at < 0 || fabsf(GetMousePosition().x - WX(w)) < fabsf(GetMousePosition().x - WX(at)))) at = w;
        }
        for (int w = old; w >= new; w--) if (wkS[i][w].n && (sp <= 30 || w == new || w == at)) DrawCircle((int)WX(w), (int)WY(w), 7 * U, (Color){24, 26, 32, 255}), DrawCircle((int)WX(w), (int)WY(w), 4.5f * U, w == at ? WHITE : C_ACCENT);
        if (at >= 0) { // what the mouse is nearest to
            const char *t = TextFormat("Week of %s:  level %.0f,  %d round%s", week_name(at), wkS[i][at].sum / wkS[i][at].n, wkS[i][at].n, wkS[i][at].n > 1 ? "s" : "");
            float w = tw(t, 20) + 28 * U, x = Clamp(WX(at) - w / 2, c.x + 8 * U, c.x + cw - w - 8 * U), y = WY(at) - 54 * U < c.y + 6 * U ? WY(at) + 18 * U : WY(at) - 54 * U;
            DrawRectangle((int)WX(at), (int)g.y, 1, (int)g.height, Fade(WHITE, 0.3f));
            rrect((Rectangle){x, y, w, 38 * U}, 9 * U, (Color){52, 56, 68, 255}), txt(t, x + 14 * U, y + 9 * U, 20, C_TEXT);
        }
#undef WX
#undef WY
    }
}
static void downloads_screen(int W, int H) {
    (void)H;
    if (ndl < 0) dli = calloc(30, sizeof *dli), ndl = catalog_parse((const char *)cat_txt, (int)(cat_txt_end - cat_txt), dli, 30);
    float x0 = W * 0.05f;
    txt("Downloads", x0, 84 * U, 56, C_TEXT);
    txt("Free models from the internet. Download, then Use. Add more in data/catalog.txt", x0 + tw("Downloads", 56) + 24 * U, 112 * U, 22, C_MUTED);
    if (IsKeyPressed(KEY_ESCAPE)) { go(MENU); return; }
    if (dlJob != -1 && !dlBusy) { // a job just ended
        int j = dlJob;
        dlJob = -1;
        if (j >= 0 && dlFail) snprintf(dlMsg, sizeof dlMsg, "%s: %d of %d files failed. Check the connection and try again", dli[j].name, dlFail, dlTotal);
        else if (j >= 0) dl_use(&dli[j]);
    }
    if (!thumbsAsked && !dlBusy) { // thumbnails: one job for every missing one
        static char spec[8192];
        int n = 0;
        spec[0] = 0;
        for (int i = 0; i < ndl; i++)
            if (dli[i].thumb[0] && !FileExists(TextFormat("downloads/thumbs/%s.png", dli[i].id)) && strlen(spec) + strlen(dli[i].thumb) + 96 < sizeof spec) strcat(spec, TextFormat("%sdownloads/thumbs/%s.png=%s", n++ ? " " : "", dli[i].id, dli[i].thumb));
        thumbsAsked = 1;
        if (n && dl_start(spec)) dlJob = -2;
    }
    if (*dlMsg) txt(dlMsg, x0, 152 * U, 22, C_GOLD);
    if (!ndl) txt("data/catalog.txt lists nothing", x0, 200 * U, 26, C_TEXT);
    float cw = 330 * U, chh = 340 * U, gap = 22 * U, y0 = 190 * U;
    int cols = (int)fmaxf(1, (W - 2 * x0 + gap) / (cw + gap));
    for (int i = 0; i < ndl; i++) {
        DlItem *d = &dli[i];
        Rectangle r = {x0 + (i % cols) * (cw + gap), y0 + (i / cols) * (chh + gap), cw, chh};
        panel(r, 0.7f);
        Rectangle th = {r.x + 14 * U, r.y + 14 * U, r.width - 28 * U, 180 * U};
        const char *tp = TextFormat("downloads/thumbs/%s.png", d->id);
        if (!d->texTried && dlJob != -2 && FileExists(tp)) d->texTried = 1, d->tex = LoadTexture(tp), SetTextureFilter(d->tex, TEXTURE_FILTER_BILINEAR);
        rrect(th, 10 * U, Fade(WHITE, 0.06f));
        if (d->tex.id) {
            float sc = fminf(th.width / d->tex.width, th.height / d->tex.height);
            DrawTextureEx(d->tex, (Vector2){th.x + (th.width - d->tex.width * sc) / 2, th.y + (th.height - d->tex.height * sc) / 2}, 0, sc, WHITE);
        } else ctxt(dlJob == -2 ? "Loading picture..." : "No picture", th.x + th.width / 2, th.y + th.height / 2 - 12 * U, 20, C_MUTED);
        rrect((Rectangle){th.x + 8 * U, th.y + 8 * U, tw(DL_LABEL[d->kind], 16) + 16 * U, 24 * U}, 6 * U, Fade(BLACK, 0.6f)), txt(DL_LABEL[d->kind], th.x + 16 * U, th.y + 11 * U, 16, C_TEXT);
        txt(d->name, r.x + 16 * U, th.y + th.height + 10 * U, 26, C_TEXT);
        txt(d->credit, r.x + 16 * U, th.y + th.height + 42 * U, 16, C_MUTED);
        int have = FileExists(dl_main(d)), inUse = have && !strcmp(usePath[d->kind], dl_main(d)) && (d->kind == 0 ? S.rifleModel == 2 : d->kind == 1 ? S.sniperModel == 1 : S.customMap);
        float by = r.y + r.height - 60 * U, bw = r.width - 32 * U;
        if (dlJob == i) {
            rrect((Rectangle){r.x + 16 * U, by + 8 * U, bw, 34 * U}, 17 * U, Fade(WHITE, 0.1f));
            rrect((Rectangle){r.x + 16 * U, by + 8 * U, fmaxf(34 * U, bw * dlDone / fmaxf(dlTotal, 1)), 34 * U}, 17 * U, C_ACCENT);
            ctxt(TextFormat("Downloading %d / %d", dlDone, dlTotal), r.x + r.width / 2, by + 13 * U, 20, WHITE);
        } else if (inUse) ctxt("In use", r.x + r.width / 2, by + 13 * U, 24, C_ACCENT);
        else if (button(130 + i, have ? "Use" : dlBusy ? "Wait..." : "Download", r.x + 16 * U, by, bw, have) && !dlBusy) {
            if (have) dl_use(d);
            else {
                static char spec[16384];
                spec[0] = 0;
                for (const char *t = d->files; *t;) { // "file=url ..." becomes "downloads/<id>/file=url ..."
                    size_t n = strcspn(t, " ");
                    if (n && strlen(spec) + n + 80 < sizeof spec) strcat(spec, TextFormat("%sdownloads/%s/%.*s", spec[0] ? " " : "", d->id, (int)n, t));
                    t += n, t += strspn(t, " ");
                }
                if (dl_start(spec)) dlJob = i, *dlMsg = 0;
            }
        }
    }
}

// ---------- home: TV-app style. Live 3D scene behind, hero for the selected mode, playlist row of cards ----------
static Color amb = {0, 120, 255, 255}; // ambient glow, eases to the selected mode's color
static int menu_tab(int m) { return FNM(m) ? 2 : MAPMODE(m); } // home tabs: aim drills, combat on the maps, Fortnite
static int lastOf[3] = {0, SITE, CREATIVE}; // the mode each tab opens with
static float modeT = -9;
static void select_mode(int m) {
    lastOf[menu_tab(m)] = m;
    if (m == TAC && S.siteMap < VMAPS) S.siteMap = VAL ? 10 : 7; // ten players need a big map
    if (m == S.mode) return;
    S.mode = m, modeT = (float)GetTime(), layout(modeT - 1), memset(bots, 0, sizeof bots); // 12 bots of a deathmatch are too many for the ten players of 5v5
    ui(FX_TICK);
}
#define DEMO_EYE ((Vector3){18, 4.5f, 20})
#define DEMO_PITCH -12
static void demo_build(void) {
    static const Piece P[] = { // a two-story box with a ramp up to it
        {P_RAMP, 0, 0, -1, -3, 0}, {P_WALL, 0, 1, 0, -2, 0, 0x10}, {P_WALL, 0, 1, 0, -3, 0}, {P_WALL, 0, 0, 1, -3, 0}, {P_FLOOR, 0, 0, 0, -3, 1}, {P_WALL, 1, 1, 1, -2, 0, 0x12},
        {P_WALL, 1, 1, 1, -3, 0}, {P_WALL, 1, 0, 2, -3, 0}, {P_FLOOR, 0, 0, 1, -3, 1}, {P_WALL, 2, 1, 1, -2, 1, 0x10}, {P_WALL, 2, 0, 2, -3, 1}, {P_WALL, 2, 1, 1, -3, 1}, {P_CONE, 2, 0, 1, -3, 2}};
    npc = 0, demoB = 1;
    for (int i = 0; i < (int)(sizeof P / sizeof *P); i++) pcs[npc] = P[i], pcs[npc++].t = -999;
}
static Body demo_body(void) { return (Body){{-0.6f, 0, -9.5f}, {0}, {-0.6f, EYE, -9.5f}, 25, 4, 0, 0, 0, 0, S.knife, {70, 78, 64, 255}, {40, 150, 255, 255}}; }
static RenderTexture modeRT[NM];
static void render_mode_art(int m, int camLoc, int pw, int ph) { // the soldiers on a combat card, drawn once per size
    if (modeRT[m].texture.width == pw && modeRT[m].texture.height == ph) return;
    if (modeRT[m].id) UnloadRenderTexture(modeRT[m]);
    modeRT[m] = LoadRenderTexture(pw, ph), SetTextureFilter(modeRT[m].texture, TEXTURE_FILTER_BILINEAR);
    static const struct { int m; float x, z, yaw, duck; int wep, run; } A[] = {
        {SITE, 0, 0, 158, 0, 0, 0}, {ARENA, -0.55f, 0.3f, 128, 0, 1, 0}, {ARENA, 0.7f, -1.6f, 215, 0, 1, 0}, {DM, 0, 0.4f, 170, 0, 0, 1}, {DM, -0.95f, -2, 150, 0, 0, 1}, {DM, 1, -2.6f, 200, 0, 0, 1},
        {BOMB, 0, 0.2f, 150, 1, 0, 0}, {PEEK, 0.35f, 0, 176, 0, 0, 0}, {SOUND, 0, 0, 35, 0, 2, 1}, {PREFIRE, 0, 0, 178, 0, 3, 0}, {LINEUP, 0.2f, 0.1f, 205, 0, 1, 0}, {RANGE, 0, 0.3f, 180, 0, 2, 0}, {RANGE, -1.1f, -2, 172, 0, 2, 0}, {RANGE, 1.2f, -3.2f, 188, 0, 2, 0}, {MATCH, -0.75f, 0.3f, 165, 0, 0, 1}, {MATCH, 0.1f, -0.9f, 180, 0, 0, 1}, {MATCH, 0.95f, 0.2f, 195, 0, 1, 1},
        {TAC, 0, 0.9f, 180, 0, 0, 1}, {TAC, -0.8f, 0, 172, 0, 0, 1}, {TAC, 0.8f, 0, 188, 0, 3, 1}, {TAC, -1.6f, -1, 165, 0, 1, 1}, {TAC, 1.6f, -1, 195, 0, 0, 1}};
    float zero = 0, f4[4] = {0};
    SetShaderValue(sh, siteLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, shOnLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, headLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, flashLoc, f4, SHADER_UNIFORM_VEC4);
    Camera3D c = {{0, 1.9f, 5.2f}, {0, 1.45f, 0}, {0, 1, 0}, 36, CAMERA_PERSPECTIVE};
    SetShaderValue(sh, camLoc, &c.position, SHADER_UNIFORM_VEC3);
    BeginTextureMode(modeRT[m]), ClearBackground(BLANK), BeginMode3D(c);
    for (int i = 0; i < (int)(sizeof A / sizeof *A); i++) {
        if (A[i].m != m) continue;
        Vector3 p = {A[i].x, 0, A[i].z};
        Body b = {p, Vector3Scale(forward_dir(A[i].yaw, 0), A[i].run * 4.0f), {p.x, EYE_AT(A[i].duck), p.z}, A[i].yaw, 0, A[i].duck, 2 + i, A[i].wep, 0, 2, {92, 98, 112, 255}, MODES[m].b};
        fitI = i, draw_body(&b, 0.3f * i, 2), fitI = 0;
    }
    if (m == LINEUP) for (int i = 0; i < 14; i++) ball((Vector3){-0.1f - 0.13f * i, 1.75f + 0.17f * i - 0.0135f * i * i, 0.7f}, i == 13 ? 0.13f : 0.035f, i == 13 ? MODES[m].b : WHITE); // the path of a throw
    if (m == PEEK) box((Vector3){-1.35f, 1.5f, 0.6f}, (Vector3){2.2f, 3.6f, 0.5f}, (Color){70, 78, 96, 255}); // steps out from behind a wall
    EndMode3D(), EndTextureMode();
}
static Body match_body(int i, float now, Vector3 eye) { // faces you once it sees you, else where it walks or where you were last
    Bot *b = &bots[i];
    Vector3 h = bot_head(b, now), h1 = bot_head(b, now + 0.05f), t = b->seen ? eye : tm.t > 0 ? tm.at : eye, d = {t.x - h.x, 0, t.z - h.z};
    int go = b->walk && b->moving;
    float yw = go && !b->seen ? 180 - b->face * RAD2DEG : atan2f(d.x, -d.z) * RAD2DEG;
    Vector3 v = Vector3Add((Vector3){b->v.x, 0, b->v.y}, Vector3Scale(Vector3Subtract(h1, h), 20));
    return (Body){{h.x, b->p.y, h.z}, v, h, yw, b->seen ? atan2f(eye.y - h.y, hypotf(d.x, d.z)) * RAD2DEG : 0, 0, go ? b->ph : now * 2 + b->phase, !tb[i].rifle, 0, -1, WHITE, WHITE, .soft = 1};
}
static int pill(int id, const char *label, float x, float y, int primary, int play) { // rounded pill button, returns click
    float w = tw(label, 30) + (play ? 92 : 64) * U;
    Rectangle r = {x, y, w, 64 * U};
    int over = hover_track(id, r);
    float h = hov[id];
    Color bg = FNITE ? (Color){255, 214, 10, 255} : C_MAIN;
    rrect(r, r.height / 2, primary ? ColorBrightness(bg, 0.15f * h) : Fade(WHITE, 0.12f + 0.1f * h));
    Color tc = primary && FNITE ? (Color){10, 10, 14, 255} : C_TEXT;
    float tx = r.x + 32 * U;
    if (play) DrawTriangle((Vector2){tx, r.y + 20 * U}, (Vector2){tx, r.y + 44 * U}, (Vector2){tx + 20 * U, r.y + 32 * U}, tc), tx += 34 * U;
    txt(label, tx, r.y + 15 * U, 30, tc);
    return over && LPRESS ? ui(FX_TICK), 1 : 0;
}
static void piece_icon(int t, float x, float y, float k, float a), edit_icon(float x, float y, float k); // below
static void card(int i, Rectangle r, float f, int on) { // f = hover 0..1, on: the mode Play starts
    const Mode *M = &MODES[i];
    r.y -= 6 * U * f;
    rrect(r, 16 * U, ColorLerp(ColorLerp((Color){22, 25, 34, 255}, M->a, 0.42f), M->a, 0.55f * f));
    BeginScissorMode((int)r.x, (int)r.y, (int)r.width, (int)r.height);
    Vector2 o = {r.x + r.width * 0.68f, r.y + r.height * (MAPMODE(i) ? 0.45f : 0.36f)};
    DrawCircleGradient((int)o.x, (int)o.y, fminf(r.height, r.width) * 0.8f, Fade(M->b, 0.45f + 0.35f * f), Fade(M->b, 0)); // light behind the art
    for (int k = 0; k < M->n; k++) { // the mode's targets as art
        static const float SLOT[6][2] = {{0.5f, 0.26f}, {0.73f, 0.18f}, {0.63f, 0.5f}, {0.86f, 0.44f}, {0.41f, 0.54f}, {0.92f, 0.14f}};
        int sl = (k + i) % 6;
        Vector2 p = M->n == 1 ? o : (Vector2){r.x + r.width * SLOT[sl][0], r.y + r.height * SLOT[sl][1]};
        float rad = M->r * 56 * U;
        if (i == 4 || i == 7) for (int j = 1; j < 14; j++) DrawCircleV((Vector2){p.x - j * 9 * U, p.y + sinf(j * 0.45f) * 10 * U}, rad * (1 - j / 16.0f) * 0.5f, Fade(WHITE, 0.25f * (1 - j / 14.0f)));
        if (i == 5) DrawRing(p, rad * 1.5f, rad * 1.5f + 3 * U, 0, 360, 48, Fade(WHITE, 0.5f));
        DrawCircleV(p, rad * 1.35f, Fade(WHITE, 0.16f));
        DrawCircleV(p, rad, Fade(WHITE, 0.92f));
    }
    if (i == SPRAY) { int n; const Vector2 *q = spray_path(&n); for (int j = 0; j < n; j++) DrawCircleV((Vector2){o.x + q[j].x * 5.5f * U, o.y + (5.8f - q[j].y) * 5.5f * U}, 4 * U, Fade(WHITE, 0.95f - 0.02f * j)); }
    if (FNM(i)) { // Fortnite: blueprints for art
        float k = fminf(r.height * 0.2f, r.width * 0.13f);
        o.x = r.x + r.width * (i == CREATIVE || i == CLIMB ? 0.6f : 0.68f);
        if (i == CREATIVE) piece_icon(P_WALL, o.x - 1.15f * k, o.y, k, 1), piece_icon(P_CONE, o.x + 1.15f * k, o.y, k, 1);
        else if (i == COURSE) for (int j = 2; j >= 0; j--) edit_icon(o.x + (0.5f - j) * 1.3f * k, o.y - j * 0.16f * k, (1.5f - 0.3f * j) * k);
        else if (i == BOXF) piece_icon(P_WALL, o.x, o.y + 0.45f * k, k, 1), piece_icon(P_CONE, o.x, o.y - 0.85f * k, k, 1);
        else if (i == EDSH) DrawCircleV((Vector2){o.x, o.y + 0.28f * k}, 0.62f * k, Fade(C_RED, 0.95f)), DrawCircleV((Vector2){o.x, o.y + 0.28f * k}, 0.26f * k, WHITE), edit_icon(o.x, o.y, 1.7f * k);
        else for (int j = 0; j < 3; j++) piece_icon(P_RAMP, o.x + (j - 1) * 1.1f * k, o.y + (1 - j) * 0.75f * k, 0.75f * k, 1);
    }
    if (modeRT[i].id) {
        Texture t = modeRT[i].texture;
        float w = r.height * t.width / t.height * (1 + 0.04f * f), h = r.height * (1 + 0.04f * f);
        DrawTexturePro(t, (Rectangle){0, 0, (float)t.width, (float)-t.height}, (Rectangle){r.x + (r.width - w) / 2, r.y + (r.height - h) / 2, w, h}, (Vector2){0, 0}, 0, WHITE);
    }
    DrawRectangleGradientV((int)r.x, (int)(r.y + r.height * 0.45f), (int)r.width + 1, (int)(r.height * 0.55f) + 1, Fade((Color){8, 9, 14, 255}, 0), Fade((Color){8, 9, 14, 255}, 0.82f));
    EndScissorMode();
    float sz = fminf(30, 30 * (r.width - 36 * U) / tw(M->name, 30)); // long names shrink to the card
    txt(M->name, r.x + 18 * U, r.y + r.height - 66 * U, sz, WHITE);
    txt(M->tag, r.x + 19 * U, r.y + r.height - 32 * U, 17, Fade(WHITE, 0.6f));
    const char *b = S.best[i] ? TextFormat("%d", S.best[i]) : "", *rk = S.best[i] ? rank_name(i, S.best[i]) : "";
    txt(b, r.x + r.width - 18 * U - tw(b, 20), r.y + r.height - 34 * U, 20, WHITE);
    txt(rk, r.x + 18 * U, r.y + 14 * U, 18, C_GOLD);
    if (on) rline(r, 16 * U, 3 * U, C_ACCENT);
    else if (f > 0.01f) rline(r, 16 * U, 2 * U, Fade(WHITE, 0.5f * f));
}
// ---------- inventory: one loadout slot per category, cards with a rarity stripe, turning 3D preview ----------
typedef struct { const char *name, *src; int rar; } Item;
static const Color RARITY[6] = {{176, 195, 217, 255}, {75, 105, 255, 255}, {136, 71, 255, 255}, {211, 44, 230, 255}, {235, 75, 75, 255}, {228, 174, 57, 255}};
static const Item INV_RIFLE[3] = {{"M4 Carbine", "Red dot, rail handguard", 4}, {"AK-47", "Wood and blued steel", 4}, {"Custom Rifle", "From Downloads, or gun.glb next to the exe", 3}};
static const Item INV_RIFLE_V[5] = {{"Hush", "Silenced: faster, less kick, 30 rounds", 4}, {"Vandal", "One-tap at any range, 25 rounds", 4}, {"Custom Rifle", "From Downloads, or gun.glb next to the exe", 3}, {"Stag", "Single shots, two to the body, 12 rounds", 3}, {"Wasp", "Submachine gun: light, silenced, 30 rounds", 2}};
static const Item INV_PISTOL[3] = {{"9mm Silenced", "Quiet shot, almost no flash", 4}, {"9mm Pistol", "Polymer frame, steel slide", 3}, {"Desert Eagle", "One to the head, 7 rounds, kicks hard", 5}};
static const Item INV_PISTOL_V[3] = {{"Moth", "Silenced: quiet shot, almost no flash", 4}, {"9mm Pistol", "Polymer frame, steel slide", 3}, {"Sheriff", "Revolver: one to the head up to 30 m, 6 rounds", 5}};
static const Item INV_KNIFE[5] = {{"Karambit", "Claw blade, spins on its ring", 5}, {"Butterfly", "Channel handles, real flips", 5}, {"M9 Bayonet", "Saw back, F tosses it", 5}, {"Dagger", "Double edge, brass guard", 5}, {"Kukri", "Heavy forward-curved chopper", 5}};
static const Item INV_SNIPER[2] = {{"AWP", "Bolt action with scope and bipod", 5}, {"Custom Sniper", "From Downloads, or sniper.glb next to the exe", 3}};
static const Item INV_SNIPER_V[3] = {{"Heron", "Bolt action, square hooded scope", 5}, {"Custom Sniper", "From Downloads, or sniper.glb next to the exe", 3}, {"Kestrel", "Light and quick, one zoom, 5 rounds", 3}};
static const Item INV_GLOVES[3] = {{"Gloves", "Dark tactical gloves", 2}, {"Bare Hands", "Bare hands, jacket sleeve", 1}, {"Tan Gloves", "Desert gloves", 2}};
static const Item INV_FINISH[NSKIN] = {{"Factory", "The guns and knives as they come", 0}, {"Ivory", "Cream running into gold", 1}, {"Fade", "Pink running into blue, on metal too", 5}, {"Crimson", "Deep red anodized", 2}, {"Graphite", "Grey-blue, no wood. Default of the Valorant style", 1}};
static const Item INV_SHOTGUN[1] = {{"Breaker", "Pump shotgun, five shells. Buy it in 5v5", 3}};
static const Item *inv_item(int c, int i) { return &(const Item *[]){VAL ? INV_RIFLE_V : INV_RIFLE, VAL ? INV_PISTOL_V : INV_PISTOL, INV_KNIFE, VAL ? INV_SNIPER_V : INV_SNIPER, INV_GLOVES, INV_FINISH, INV_FINISH, INV_SHOTGUN}[c][i]; }
static const int INV_N[2][8] = {{3, 3, 5, 2, 3}, {5, 3, 5, 3, 3, 0, 0, 1}}; // items per slot. 0 rifle, 1 pistol, 2 knife, 3 sniper, 4 gloves, 7 shotgun
static int mi_of(int c, int i) { // the model of an item, -1: a custom gun or no gun
    return c == 0 ? VAL ? (int[]){WP_HUSH, WP_VANDAL, -1, WP_STAG, WP_WASP}[i] : (int[]){WP_M4, WP_AK, -1}[i] : c == 1 ? i == 2 ? VAL ? WP_SHERIFF : WP_DEAGLE : VAL && !i ? WP_MOTH : WP_PISTOL : c == 2 ? WP_KNIFE + i : c == 3 ? VAL ? (int[]){WP_HERON, -1, WP_KESTREL}[i] : (int[]){WP_AWP, -1}[i] : c == 7 ? WP_PUMP : -1;
}
static int shotVar; // the shotgun has one model
static int *inv_var(int c) { return c == 0 ? &S.rifleModel : c == 1 ? &S.pistolModel : c == 2 ? &S.knife : c == 3 ? &S.sniperModel : c == 4 ? &S.hands : &shotVar; }
static const char *inv_missing(int c, int i) { // custom slot without its file: say what to do
    if (c == 0 && i == 2 && !customName) return customError ? customError : "Not found: put gun.glb next to the exe";
    if (c == 3 && i == 1 && !snName) return snError ? snError : "Not found: put sniper.glb next to the exe";
    return NULL;
}
static void render_preview(RenderTexture *rt, int cat, int item, int fin, int camLoc, float now, int pw, int ph, float zoom) { // draws one item of a slot into rt. fin: a finish to try on, -1 its own
    if (rt->texture.width != pw || rt->texture.height != ph) {
        if (rt->id) UnloadRenderTexture(*rt);
        *rt = LoadRenderTexture(pw, ph), SetTextureFilter(rt->texture, TEXTURE_FILTER_BILINEAR);
    }
    Settings keep = S;
    int kw = wep;
    float ky = yaw, kp = pitch, ki = inspT, kd = drawT, ksw = swingT, kk = kick, km = moveFrac, kj = jumpH, kt = vmTilt, kl = landT, kb = boltT;
    Vector2 ks = sway;
    Vector3 kv = {airV, bobK, tiltK};
    int kg[5];
    memcpy(kg, gk, sizeof gk), *inv_var(cat) = item;
    if (fin >= 0 && mi_of(cat, item) >= 0) S.skin[mi_of(cat, item)] = fin;
    if (VAL && !cat && item != 2) S.recoilPat = (int[]){1, 0, 0, 2, 3}[item];
    gk[0] = S.recoilPat, gk[1] = S.pistolModel == 2, gk[3] = S.sniperModel == 2;
    wep = cat == 7 ? 4 : cat < 4 ? cat : 0;
    yaw = pitch = kick = moveFrac = jumpH = vmTilt = airV = bobK = tiltK = boltT = 0, inspT = drawT = swingT = landT = -9, sway = (Vector2){0, 0};
    preview = cat != 4, vmSpin = iconPass ? -90 : 90 + 35 * sinf(now * 0.7f); // gloves: first-person view so the hands show
    float zero = 0, f4[4] = {0};
    SetShaderValue(sh, siteLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, headLoc, &zero, SHADER_UNIFORM_FLOAT), SetShaderValue(sh, flashLoc, f4, SHADER_UNIFORM_VEC4);
    float half = cat == 3 || cat == 7 ? 0.5f : cat == 0 ? 0.45f : cat == 2 ? 0.13f : 0.2f, d = fmaxf(half / (tanf(18 * DEG2RAD) * pw / ph), half * 1.6f) / zoom; // HUD icons: guns to scale, custom models by guess
    int custom = (cat == 0 && item == 2 && customName) || (cat == 3 && item == 1 && snName);
    if (iconPass != 1 && preview && !custom) { BoundingBox b = wp_box(); d = 0.36f * fmaxf((b.max.z - b.min.z) * ph / pw, b.max.y - b.min.y) / tanf(18 * DEG2RAD) + 0.05f; } // the whole weapon fits the panel, with a fifth to spare
    Camera3D c = preview ? (Camera3D){{0, 0.02f, d}, {0, 0, 0}, {0, 1, 0}, 36, CAMERA_PERSPECTIVE}
                         : (Camera3D){{0, 0, 0}, {0.1f, -0.14f, -0.5f}, {0, 1, 0}, 37, CAMERA_PERSPECTIVE};
    SetShaderValue(sh, camLoc, &c.position, SHADER_UNIFORM_VEC3);
    BeginTextureMode(*rt);
    ClearBackground(BLANK);
    BeginMode3D(c);
    draw_gun((Vector3){0, 0, 0}, now, 0);
    EndMode3D();
    EndTextureMode();
    memcpy(gk, kg, sizeof gk), S = keep, wep = kw, yaw = ky, pitch = kp, inspT = ki, drawT = kd, swingT = ksw, kick = kk, moveFrac = km, jumpH = kj, vmTilt = kt, airV = kv.x, bobK = kv.y, tiltK = kv.z, landT = kl, boltT = kb, sway = ks, preview = 0;
}
static int item_of(int g) { // the loadout item of a gun number
    int w = g & 7, k = g >> 3;
    return (!VAL && w != 1) || w == 2 || w == 4 ? *inv_var(w == 4 ? 7 : w) : w == 0 ? S.rifleModel == 2 && customName && k < 2 ? 2 : (int[]){1, 0, 3, 4}[k] : k ? 2 : w == 1 ? S.pistolModel & 1 : S.sniperModel == 1;
}
static void inv_leave(void) { save_settings(), fix_prim(), go(invReturn); }
static int chip(int id, float *x, float y, const char *s, int on) { // one of a row of choices; x moves on to the next
    Rectangle r = {*x, y, tw(s, 22) + 26 * U, 40 * U};
    int over = hover_track(id, r);
    rrect(r, r.height / 2, on ? Fade(WHITE, 0.9f) : Fade(WHITE, 0.08f + 0.1f * hov[id]));
    ctxt(s, r.x + r.width / 2, r.y + 8 * U, 22, on ? (Color){10, 10, 14, 255} : C_TEXT);
    *x += r.width + 6 * U;
    return over && LPRESS && !on ? ui(FX_TICK), 1 : 0;
}
static void map_chips(float x, float y) { // pick the map right on the home screen (same setting as Settings > Training > Map)
    txt("MAP", x, y + 10 * U, 18, C_MUTED);
    x += 60 * U;
    for (int k = 0; MAP_ORDER[VAL][k] >= 0; k++) {
        int i = MAP_ORDER[VAL][k];
        if (S.mode == TAC && i < VMAPS) continue; // big ones only
        if (chip(HMAP + i, &x, y, MAP_NAMES[i], S.siteMap == i)) S.siteMap = i, save_settings();
    }
}
static Vector2 modeCard = {240, 430}; // size of a card, from the last frame
static void edit_icon(float x, float y, float k) { // a wall in edit view: nine tiles, a door taken out
    for (int t = 0; t < 9; t++) {
        Rectangle q = {x + (t % 3 - 1.5f) * k * 0.62f, y + (t / 3 - 1.5f) * k * 0.56f, k * 0.56f, k * 0.5f};
        if (t == 4 || t == 7) DrawRectangleLinesEx(q, 2 * U, Fade(WHITE, 0.5f)); else DrawRectangleRec(q, (Color){96, 170, 255, 235});
    }
}
static void build_card(int i, Rectangle r, float f) { // Fortnite tab: a piece and its key. i 4: editing
    static const char *N[5] = {"Wall", "Floor", "Ramp", "Cone", "Edit"};
    r.y -= 4 * U * f;
    rrect(r, 14 * U, ColorLerp((Color){20, 34, 66, 245}, (Color){34, 62, 124, 250}, f));
    float k = r.height * 0.3f, y = r.y + r.height / 2;
    if (i < 4) piece_icon(i, r.x + 24 * U + k, y, k, 1); else edit_icon(r.x + 24 * U + k, y, k);
    txt(N[i], r.x + 44 * U + 2 * k, y - 18 * U, 32, WHITE);
    const char *kn = key_name(S.bind[B_WALL + i]);
    float kw = fmaxf(40 * U, tw(kn, 24) + 20 * U);
    Rectangle kb = {r.x + r.width - 20 * U - kw, y - 20 * U, kw, 40 * U};
    rrect(kb, 8 * U, Fade(WHITE, 0.94f)), ctxt(kn, kb.x + kw / 2, kb.y + 8 * U, 24, (Color){16, 24, 44, 255});
    if (f > 0.01f) rline(r, 14 * U, 2 * U, Fade(WHITE, 0.5f * f)), txt("Change key", r.x + 44 * U + 2 * k, y + 16 * U, 17, Fade(C_GOLD, f));
}
static void menu_screen(int W, int H) { // the MODES page
    static int hovM = -1, seen = -1; // the card under the mouse: the title shows it, Play and the room behind keep the chosen one
    static float seenT;
    int cat = menu_tab(S.mode), sel = hovM >= 0 && menu_tab(hovM) == cat ? hovM : S.mode, any = 0;
    const Mode *M = &MODES[sel];
    float dt = GetFrameTime(), x0 = fmaxf(48 * U, W * 0.045f), now = (float)GetTime();
    if (sel != seen) seen = sel, seenT = now;
    for (int i = 0; i < MODES[S.mode].n; i++) any |= alive[i];
    if (!any) layout(now - 1);
    amb = ColorLerp(amb, M->a, Clamp(dt * 4, 0, 1));
    if (cat < 2) DrawCircleGradient((int)(W * 0.7f), (int)(H * 0.42f), H * 0.75f, Fade(amb, 0.22f), Fade(amb, 0));
    DrawRectangleGradientH(0, 0, (int)(W * 0.6f), H, Fade(C_BG, cat == 2 ? 0.88f : 0.95f), Fade(C_BG, 0));
    DrawRectangleGradientV(0, (int)(H * 0.42f), W, (int)(H * 0.58f) + 1, Fade(C_BG, 0), C_BG);
    DrawRectangleGradientV(0, 0, W, (int)(150 * U), Fade(C_BG, 0.75f), Fade(C_BG, 0));
    if (cat < 2) DrawRectangle(0, 0, W, H, Fade(C_BG, 0.5f * THEME->clear.g / 255)); // bright arenas: dim the room so the text stays readable
    static const char *TABS[3] = {"Aim Drills", "Combat", "Fortnite"};
    float x = x0 + 6 * U, bw = 12 * U;
    for (int i = 0; i < 3; i++) bw += tw(TABS[i], 26) + 48 * U;
    rrect((Rectangle){x0, 108 * U, bw, 58 * U}, 29 * U, Fade((Color){40, 44, 56, 255}, 0.75f));
    for (int i = 0; i < 3; i++) {
        Rectangle r = {x, 114 * U, tw(TABS[i], 26) + 48 * U, 46 * U};
        int over = hover_track(HTABS + i, r);
        rrect(r, 23 * U, i == cat ? WHITE : Fade(WHITE, 0.14f * hov[HTABS + i]));
        ctxt(TABS[i], r.x + r.width / 2, r.y + 9 * U, 26, i == cat ? (Color){10, 10, 14, 255} : C_TEXT);
        if (over && LPRESS && i != cat) select_mode(lastOf[i]);
        x += r.width;
    }
    float mw = fminf(440 * U, W * 0.36f), rx = W - x0 - mw;
    media_player(rx, 108 * U, mw);
    // the mode: name, facts, start
    float y = 176 * U, k = Clamp((now - seenT) / 0.3f, 0, 1), a = 1 - (1 - k) * (1 - k) * (1 - k), hx = x0 + (1 - a) * 26 * U, mx = hx; // slides in when it changes
    txt(M->name, hx - 4 * U, y, 112, Fade(C_TEXT, a));
    const char *meta[3] = {UNTIMED(sel) ? "NO LIMIT" : sel == MATCH || sel == TAC ? "FIRST TO 13" : TextFormat("%.0f SEC", RLENM(sel)), M->tag, sel == CREATIVE ? "SAME KEYS, GRID AND EDITS AS IN FORTNITE" : sel == LINEUP ? "YOUR THROWS ARE KEPT IN lineups.csv" : sel == DAILY ? TextFormat("TODAY BEST %d", S.dailyDay == today() ? S.dailyBest : 0) : S.best[sel] ? TextFormat("BEST %d   %s", S.best[sel], rank_name(sel, S.best[sel])) : "NOT PLAYED YET"};
    for (int i = 0; i < 3; i++) {
        if (i == 0) {
            Rectangle c = {mx, y + 128 * U, tw(meta[0], 22) + 20 * U, 32 * U};
            rline(c, 6 * U, 1.5f, Fade(C_TEXT, 0.6f * a));
            txt(meta[0], c.x + 10 * U, c.y + 5 * U, 22, Fade(C_TEXT, a));
            mx += c.width + 16 * U;
        } else {
            DrawCircleV((Vector2){mx, y + 144 * U}, 3 * U, Fade(C_MUTED, a));
            txt(meta[i], mx + 14 * U, y + 132 * U, 24, Fade(i == 2 ? C_GOLD : C_TEXT, a));
            mx += tw(meta[i], 24) + 34 * U;
        }
    }
    txt(M->desc, hx, y + 176 * U, 26, Fade(C_TEXT, 0.75f * a));
    float by = y + 226 * U;
    if (sel == ARENA) { if (pill(0, "Servers", x0, by, 1, 1)) homePg = 2, ui(FX_TICK); }
    else {
        if (pill(0, "Play", x0, by, 1, 1) || (typeId < 0 && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)))) select_mode(sel), start_round();
        float sx = x0 + tw("Play", 30) + 110 * U;
        const char *second = cat == 2 ? "Keys and settings" : "Warm-up";
        if (pill(150, second, sx, by, 0, 0)) { if (cat == 2) tab = T_FN, open_settings(MENU); else warm_go(0); }
        if (!UNTIMED(sel)) { // recent scores of this mode, newest right
            int top = 1;
            for (int i = 0; i < 8; i++) top = S.recent[sel][i] > top ? S.recent[sel][i] : top;
            float bx = sx + tw(second, 30) + 100 * U;
            txt(cat < 2 && hov[150] > 0.05f ? "Six drills, 30 s each, a level for every skill" : "RECENT", bx, by, 18, C_MUTED);
            for (int i = 0; i < 8; i++) {
                int sc = S.recent[sel][7 - i];
                float bh = fmaxf(3 * U, 38 * U * sc / top * a);
                rrect((Rectangle){bx + i * 14 * U, by + 64 * U - bh, 9 * U, bh}, 4 * U, i == 7 && sc ? M->b : Fade(WHITE, sc ? 0.3f : 0.08f));
            }
        }
    }
    if (cat == 1) map_chips(x0, by + 76 * U);
    if (BOTTED) {
        float bx = x0 + 640 * U;
        txt("BOTS", bx, by + 34 * U, 18, C_MUTED), bx += 60 * U;
        for (int i = 0; i < 3; i++) if (chip(HLOB + 116 + i, &bx, by + 24 * U, LEVELS[i], S.botLevel == i)) S.botLevel = i, save_settings();
    }
    Rectangle p = {rx, 232 * U, mw, 226 * U};
    panel(p, 0.8f);
    if (cat < 2) { // skill profile: a bar per skill, click one to train it
        int wk = weakest(skill, NSK);
        txt("SKILL PROFILE", p.x + 20 * U, p.y + 12 * U, 18, C_MUTED);
        const char *hint = wk < 0 ? "Play the warm-up to fill it" : "Progress per week  >";
        for (int i = 0; i < NSK; i++) if (wasOver[151 + i]) hint = "Click to train it";
        Rectangle hr = {p.x + p.width - 34 * U - tw(hint, 18), p.y + 6 * U, tw(hint, 18) + 28 * U, 30 * U};
        int go2 = wk >= 0 && hover_track(163, hr);
        rrect(hr, 15 * U, Fade(WHITE, wk >= 0 ? 0.14f * hov[163] : 0));
        txt(hint, hr.x + 14 * U, p.y + 12 * U, 18, wk >= 0 ? C_TEXT : C_MUTED);
        if (go2 && LPRESS) ui(FX_TICK), load_hist(), go(PROGRESS);
        for (int i = 0; i < NSK; i++) {
            Rectangle r = {p.x + 8 * U, p.y + (40 + i * 30) * U, p.width - 16 * U, 28 * U};
            int over = hover_track(151 + i, r);
            float bx = p.x + 134 * U, bw = p.x + p.width - 74 * U - bx;
            rrect(r, 8 * U, Fade(WHITE, 0.08f * hov[151 + i]));
            txt(SK_NAMES[i], p.x + 20 * U, r.y + 3 * U, 22, i == wk ? C_RED : C_TEXT);
            rrect((Rectangle){bx, r.y + 10 * U, bw, 8 * U}, 4 * U, Fade(WHITE, 0.1f));
            if (skill[i] > 0) rrect((Rectangle){bx, r.y + 10 * U, fmaxf(8 * U, bw * skill[i] / 100), 8 * U}, 4 * U, i == wk ? C_RED : C_ACCENT);
            const char *v = skill[i] > 0 ? TextFormat("%.0f", skill[i]) : "-";
            txt(v, p.x + p.width - 20 * U - tw(v, 22), r.y + 3 * U, 22, C_TEXT);
            if (over && LPRESS) select_mode(SK_DRILL[i]), start_round();
        }
    } else { // what the build settings are now, click to change them
        int over = hover_track(151, p);
        if (hov[151] > 0.01f) rline(p, 18 * U, 2 * U, Fade(C_ACCENT, hov[151]));
        txt("YOUR SETUP", p.x + 20 * U, p.y + 12 * U, 18, C_MUTED), txt("Click to change", p.x + p.width - 20 * U - tw("Click to change", 18), p.y + 12 * U, 18, C_MUTED);
        const char *l[6] = {"Mouse sensitivity", "While building", "While editing", "Confirm edit", "Field of view", "Turn 360"};
        for (int i = 0; i < 6; i++) {
            const char *v = i == 0 ? TextFormat("%.1f %%", S.sens * FN_SENS) : i < 3 ? TextFormat("%.0f %%", 100 * (i == 1 ? S.sensB : S.sensE)) : i == 3 ? S.editRelease ? "On release" : key_name(S.bind[B_EDIT]) : i == 4 ? "80, as in Fortnite" : TextFormat("%.1f cm", cm360(S.sens, S.dpi));
            txt(l[i], p.x + 20 * U, p.y + (43 + i * 30) * U, 22, C_TEXT), txt(v, p.x + p.width - 20 * U - tw(v, 22), p.y + (43 + i * 30) * U, 22, (Color){176, 166, 255, 255});
        }
        if (over && LPRESS) tab = T_FN, ui(FX_TICK), open_settings(MENU);
    }
    // the cards: a click plays (Online: opens the servers)
    int list[NM], nl = 0, at = 0, cols, rows, was = hovM;
    for (int i = 0; i < NM; i++) if (menu_tab(i) == cat) at = i == S.mode ? nl : at, list[nl++] = i;
    cols = nl > 12 ? 7 : nl > 10 ? 6 : nl > 7 ? 5 : nl, rows = (nl + cols - 1) / cols;
    float gap = 16 * U, ry = 562 * U, kh = cat == 2 ? 104 * U : 0, cw = (W - 2 * x0 - (cols - 1) * gap) / cols, ch = (H - 66 * U - ry - (rows - 1) * gap - (kh ? kh + gap : 0)) / rows;
    for (int j = 0; kh && j < 5; j++) { // the build keys, under the Fortnite modes
        Rectangle r = {x0 + j * ((W - 2 * x0 - 4 * gap) / 5 + gap), ry + ch + gap, (W - 2 * x0 - 4 * gap) / 5, kh};
        int over = hover_track(HCARDS + 8 + j, r);
        build_card(j, r, hov[HCARDS + 8 + j]);
        if (over && LPRESS) tab = T_FN, ui(FX_TICK), open_settings(MENU);
    }
    modeCard = (Vector2){cw, ch}, hovM = -1;
    for (int j = 0; j < nl; j++) {
        Rectangle r = {x0 + j % cols * (cw + gap), ry + j / cols * (ch + gap), cw, ch};
        int id = HCARDS + j, over = hover_track(id, r);
        card(list[j], r, hov[id], list[j] == S.mode);
        if (over && state == MENU) {
            hovM = list[j];
            if (LPRESS) { if (list[j] == ARENA) homePg = 2, ui(FX_TICK); else select_mode(list[j]), start_round(); }
        }
    }
    float whl = GetMouseWheelMove();
    int free = typeId < 0 && state == MENU; // not in the frame a click started a round
    int step = !free ? 0 : IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || whl < 0 ? 1 : IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || whl > 0 ? -1 : rows > 1 && (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_S)) ? cols : 0;
    if (step) { int m = list[(at + nl + step) % nl]; select_mode(m == ARENA ? list[(at + nl + 2 * step) % nl] : m); } // Online has its own page
    if (step || (was >= 0 && !Vector2Length(GetMouseDelta()) && seen == S.mode)) hovM = was == hovM && !step ? hovM : -1; // the keyboard takes the title back from a resting mouse
    if (free && IsKeyPressed(KEY_TAB)) select_mode(lastOf[(cat + 1) % 3]);
    int rounds = 0;
    for (int i = 0; i < NM; i++) rounds += S.plays[i];
    txt("ENTER  play     ARROWS  pick a mode     TAB  next tab     F11  fullscreen", x0, H - 42 * U, 19, Fade(C_MUTED, 0.8f));
    static const char *GN[3] = {"VAL", "CS2", "FORTNITE"};
    const char *st = TextFormat("%s sens %.3g   %.1f cm/360   FOV %.0f      %d rounds, %.0f min trained      %s", GN[S.sensCs], S.sens * SENS_K[S.sensCs], cm360(S.sens, S.dpi), S.fov, rounds, S.trained / 60, VERSION);
    txt(st, W - x0 - tw(st, 19), H - 42 * U, 19, Fade(C_MUTED, 0.8f));
}
