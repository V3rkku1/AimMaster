// Downloads > From your games: the screens for UnrealImport.exe (tools/unreal), a hidden helper that talks in lines "word<TAB>...". Every piece is loaded and switched on as it comes.
// Skipped: a folder dialog (paste or drop the folder), pictures of what is not picked yet.
int imp_start(const char *exe), imp_line(char *s, int cap); // net.c
void imp_say(const char *s), imp_stop(void);
#define IMP_EXE "UnrealImport.exe"
enum { IP_SHOT, IP_KILL, IP_RIFLE, IP_SNIPER, IP_PLAYER, IP_MAP, NIP }; // the order of the helper
static const char *IP_NAMES[NIP] = {"Shot sound", "Kill sound", "Rifle", "Sniper", "Player and moves", "Map"};
static char impGames[64][64], impItems[200][256], impGot[NIP][96], impMsg[256], impSay[256], impText[256], impGame[64];
static int impNG, impNI, impSt[NIP], impPick = -1, impBusy, impDirty; // impSt 0: waits, 1: is looked for, 2: there, 3: nothing found. impPick: the piece that is being changed. impDirty: bits, pictures to draw
static float impScroll;
static RenderTexture impRT[NIP];

static int piece_on(int k) {
    return k == IP_SHOT ? S.gunSound == 4 && shotName : k == IP_KILL ? S.hitSound == 4 && killName : k == IP_RIFLE ? S.rifleModel == 2 && customName : k == IP_SNIPER ? S.sniperModel == 1 && snName : k == IP_PLAYER ? IMPORTED : S.customMap && cmapOk;
}
static void piece_set(int k, int on) { // off: back to the game's own
    if (k == IP_SHOT) S.gunSound = on ? 4 : 0, shotName = NULL, load_custom_sounds();
    else if (k == IP_KILL) S.hitSound = on ? 4 : 0, killName = NULL, load_custom_sounds();
    else if (k == IP_PLAYER) S.customBody = on, load_player(), body_init();
    else if (on) slot_use(k - IP_RIFLE, "", IP_NAMES[k]);
    else *(k == IP_RIFLE ? &S.rifleModel : k == IP_SNIPER ? &S.sniperModel : &S.customMap) = 0;
    if (on) impDirty |= 1 << k;
    save_settings();
}
static void import_close(void) { imp_stop(), impAt = IMP_OFF, impPick = typeId = -1, dlMsg[0] = 0; }
static void import_begin(void) {
    memset(impSt, 0, sizeof impSt), impNG = impNI = impBusy = 0, impPick = -1, impScroll = 0, *impMsg = *impText = 0;
    snprintf(impSay, sizeof impSay, "Looking for your games");
    impAt = imp_start(IMP_EXE) ? IMP_WAIT : IMP_END;
    if (impAt == IMP_END) snprintf(impMsg, sizeof impMsg, "Could not start " IMP_EXE);
}
static void import_open(void) { // the helper is fetched once for every version of the game
    if (FileExists(IMP_EXE) && GetFileModTime(IMP_EXE) >= GetFileModTime(TextFormat("%sAimMaster.exe", GetApplicationDirectory()))) import_begin();
    else if (dl_start(IMP_EXE "=https://github.com/V3rkku1/AimMaster/releases/download/latest/" IMP_EXE)) impAt = IMP_GET;
}
static void import_heard(char *l) { // one line of the helper
    char *a = strchr(l, '\t'), *b = NULL;
    if (!a) { snprintf(impSay, sizeof impSay, "%.255s", l); return; }
    *a++ = 0;
    if ((b = strchr(a, '\t'))) *b++ = 0;
    int k = Clamp(atoi(a), 0, NIP - 1);
    if (!strcmp(l, "game") && impNG < 64) snprintf(impGames[impNG++], sizeof *impGames, "%s", a);
    else if (!strcmp(l, "open")) snprintf(impGame, sizeof impGame, "%s", a), impAt = IMP_WAIT, *impMsg = 0, snprintf(impSay, sizeof impSay, "Opening %s", a);
    else if (!strcmp(l, "look")) impSt[k] = 1, impAt = IMP_WORK, *impMsg = 0;
    else if (!strcmp(l, "none")) impSt[k] = 3;
    else if (!strcmp(l, "took")) {
        snprintf(impGot[k], sizeof *impGot, "%s", b ? b : ""), piece_set(k, 1), impSt[k] = 2;
        if (!piece_on(k)) impSt[k] = 3, snprintf(impMsg, sizeof impMsg, "%s: %s", IP_NAMES[k], k == IP_MAP ? cmapMsg : "AimMaster could not load it");
        else if (impPick == k) impPick = typeId = -1;
        if (k <= IP_KILL && !impPick) play_me(k ? killC : shotC, 1, 1);
    } else if (!strcmp(l, "item") && impNI < 200) snprintf(impItems[impNI++], sizeof *impItems, "%s", a);
    else if (!strcmp(l, "bad")) snprintf(impMsg, sizeof impMsg, "%s", a);
    else if (!strcmp(l, "end")) snprintf(impMsg, sizeof impMsg, "%s", a), impAt = IMP_END, imp_stop();
    else if (!strcmp(l, "ask")) {
        impBusy = 0, *impSay = 0;
        impAt = !strcmp(a, "game") ? IMP_GAME : !strcmp(a, "version") ? IMP_VERSION : !strcmp(a, "key") ? IMP_KEY : IMP_WORK;
    }
}
static void import_say(const char *s) { imp_say(s), impBusy = 1; }
static void import_list(void) { impNI = 0, impScroll = 0, import_say(TextFormat("list\t%d\t%s", impPick, impText)); }

static void import_render(int camLoc) { // before the frame: pictures of what came
    for (int k = IP_RIFLE; k < NIP; k++) {
        if (state != DOWNLOADS || !(impDirty >> k & 1) || !piece_on(k)) continue;
        impDirty &= ~(1 << k);
        Body b = {{0}, {0}, {0, EYE, 0}, 160, 0, 0, 0, 0, 0, -1, {92, 98, 112, 255}, {58, 64, 76, 255}, 1};
        body_shot(&impRT[k], 960, 540, &b, 0, camLoc, (Camera3D){{0, 0.62f * EYE, 3.3f * EYE}, {0, 0.545f * EYE, 0}, {0, 1, 0}, 20.5f, CAMERA_PERSPECTIVE});
        if (k == IP_PLAYER) continue;
        Model *m = k == IP_RIFLE ? &customGun : k == IP_SNIPER ? &customSn : &cmap;
        BoundingBox bb = GetModelBoundingBox(*m);
        Vector3 c = Vector3Scale(Vector3Add(bb.min, bb.max), 0.5f), d = k == IP_MAP ? (Vector3){0.5f, 0.75f, 0.6f} : (Vector3){1, 0.22f, 0.3f};
        float r = Vector3Distance(bb.min, bb.max) / 2;
        Camera3D cam = {Vector3Add(c, Vector3Scale(Vector3Normalize(d), r * 5)), c, {0, 1, 0}, k == IP_MAP ? 20 : 12, CAMERA_PERSPECTIVE};
        SetShaderValue(sh, camLoc, &cam.position, SHADER_UNIFORM_VEC3);
        BeginTextureMode(impRT[k]), ClearBackground(BLANK), BeginMode3D(cam);
        rlSetMatrixProjection(MatrixPerspective(cam.fovy * DEG2RAD, 960 / 540.0, r * 0.5, r * 12)); // a map is hundreds of metres wide
        DrawModel(*m, (Vector3){0}, 1, WHITE);
        EndMode3D(), EndTextureMode();
    }
}

static void fit_txt(const char *s, float x, float y, float w, float size, Color c) { txt(s, x, y, size * fminf(1, w / fmaxf(tw(s, size), 1)), c); }
static void spinner(float x, float y, float r) { float a = (float)GetTime() * 300; DrawRing((Vector2){x, y}, r * 0.74f, r, a, a + 270, 32, C_ACCENT); }
static int import_rows(Rectangle a, int n, int cols, float rh) { // room for a list that scrolls: the first row to draw
    int rows = (n + cols - 1) / cols;
    if (CheckCollisionPointRec(GetMousePosition(), a)) impScroll -= GetMouseWheelMove() * 3;
    impScroll = Clamp(impScroll, 0, fmaxf(0, rows - floorf(a.height / rh)));
    float see = floorf(a.height / rh);
    if (rows > see) rrect((Rectangle){a.x + a.width + 8 * U, a.y + a.height * impScroll / rows, 6 * U, a.height * see / rows}, 3 * U, Fade(WHITE, 0.3f));
    return (int)impScroll;
}
static void import_card(int k, Rectangle r) {
    int st = impSt[k], on = st == 2 && piece_on(k);
    float p = 16 * U, bh = 46 * U;
    Rectangle pic = {r.x + p, r.y + 50 * U, r.width - 2 * p, r.height - 50 * U - bh - 70 * U}, chg = {r.x + p, r.y + r.height - bh - p, (r.width - 3 * p) / 2, bh}, sw = {chg.x + chg.width + p, chg.y, chg.width, bh};
    panel(r, 0.75f);
    txt(IP_NAMES[k], r.x + p, r.y + 14 * U, 26, C_TEXT);
    if (st == 2) { const char *s = on ? "ON" : "OFF"; txt(s, r.x + r.width - p - tw(s, 20), r.y + 17 * U, 20, on ? C_ACCENT : C_MUTED); }
    DrawRectangleRec(pic, Fade(BLACK, 0.25f));
    float cx = pic.x + pic.width / 2, cy = pic.y + pic.height / 2;
    if (st == 1) spinner(cx, cy, 26 * U);
    else if (st != 2) ctxt(st ? "Nothing usable found" : "Waiting", cx, cy - 11 * U, 22, C_MUTED);
    else if (k <= IP_KILL) { // the sound itself, a click plays it
        Snd *s = k ? &killC : &shotC;
        int over = hover_track(HLOB + IMPID + k, pic);
        for (int i = 0; i < 96 && s->n; i++) {
            float m = 0;
            for (int j = s->n / 96 * i; j < s->n / 96 * (i + 1); j += 4) m = fmaxf(m, fabsf(s->d[2 * j]));
            float h = fmaxf(2 * U, m * pic.height * 0.85f);
            DrawRectangleRec((Rectangle){pic.x + pic.width * (i + 2) / 100, cy - h / 2, pic.width / 160, h}, over ? C_ACCENT : Fade(C_TEXT, 0.6f));
        }
        if (over) ctxt("Click to hear it", cx, pic.y + pic.height - 26 * U, 18, C_MUTED);
        if (over && LPRESS) play_me(*s, 1, 1);
    } else draw_rt(&impRT[k], pic, on ? WHITE : Fade(WHITE, 0.35f));
    if (st == 2) fit_txt(impGot[k], r.x + p, chg.y - 32 * U, r.width - 2 * p, 21, C_MUTED);
    if (st < 2) return;
    if (plain(IMPID + 6 + k, chg, st == 2 ? "Change" : "Pick one", 23, Fade(WHITE, 0.12f), impBusy)) impPick = k, *impText = 0, *impMsg = 0, import_list();
    if (st == 2 && plain(IMPID + 12 + k, sw, on ? "Turn off" : "Turn on", 23, on ? Fade(WHITE, 0.12f) : C_MAIN, 0)) piece_set(k, !on);
}
static void import_screen(int W, int H) {
    static const char *HEAD[] = {"", "Getting the importer. About 55 MB, once for every new version", "One moment", "Pick a game. AimMaster takes a map, a player, guns and sounds out of it", "Which Unreal Engine version is it made with? The game does not say", "This game is locked. It needs its AES key", "", ""};
    char l[600];
    int got;
    while ((got = imp_line(l, sizeof l)) > 0) import_heard(l);
    if (got < 0 && impAt > IMP_GET && impAt < IMP_END) impAt = IMP_END, snprintf(impMsg, sizeof impMsg, "The importer stopped. %.200s", impSay), imp_stop();
    if (impAt == IMP_GET && !dlBusy) {
        if (FileExists(IMP_EXE) && !dlFail) import_begin();
        else impAt = IMP_END, snprintf(impMsg, sizeof impMsg, "Could not download the importer. Check the connection and try again");
    }
    if (typeId < 0 && IsKeyPressed(KEY_ESCAPE)) {
        if (impPick >= 0) impPick = -1;
        else if (impAt != IMP_GET) { import_close(); return; }
        else { impAt = IMP_OFF; go(MENU); return; }
    }
    float x0 = W * 0.05f, w = W - 2 * x0, y0 = 196 * U, yb = H - 96 * U;
    int todo = 0, have = 0;
    for (int k = 0; k < NIP; k++) todo += impSt[k] < 2, have += impSt[k] == 2;
    txt("From your games", x0, 84 * U, 56, C_TEXT);
    txt(impAt != IMP_WORK ? HEAD[impAt] : impPick >= 0 ? TextFormat("Another %s", TextToLower(IP_NAMES[impPick])) : todo ? TextFormat("Searching %s. What is found is on right away", impGame) : TextFormat("%s: %d of %d found. Everything marked ON is in your game now", impGame, have, NIP),
        x0 + tw("From your games", 56) + 24 * U, 112 * U, 22, C_MUTED);
    if (*impMsg) fit_txt(impMsg, x0, 154 * U, w, 23, C_GOLD);
    if (impAt == IMP_GET || impAt == IMP_WAIT) spinner(W / 2.0f, H * 0.45f, 40 * U), ctxt(impAt == IMP_GET ? "Downloading" : impSay, W / 2.0f, H * 0.45f + 70 * U, 26, C_TEXT);
    if (impAt == IMP_GAME) {
        Rectangle a = {x0, y0, w - 16 * U, yb - 100 * U - y0}, f = {x0, yb - 40 * U, w - 236 * U, 56 * U};
        float rh = 84 * U, cw = (a.width - 16 * U) / 2;
        int from = import_rows(a, impNG, 2, rh) * 2;
        if (!impNG) ctxt("No Unreal Engine game from Steam or Epic on this computer", W / 2.0f, H * 0.4f, 28, C_TEXT);
        for (int i = from; i < impNG && (i - from) / 2 < (int)(a.height / rh); i++) {
            Rectangle r = {a.x + i % 2 * (cw + 16 * U), a.y + (i - from) / 2 * rh, cw, rh - 14 * U};
            int over = hover_track(HLOB + IMPID + 20 + i, r);
            DrawRectangleRec(r, over ? C_MAIN : Fade(C_GLASS, 0.85f)), fit_txt(impGames[i], r.x + 24 * U, r.y + 20 * U, cw - 150 * U, 30, C_TEXT);
            txt("Import", r.x + cw - 24 * U - tw("Import", 22), r.y + 25 * U, 22, over ? WHITE : C_MUTED);
            if (over && LPRESS && !impBusy) ui(FX_TICK), *impMsg = 0, import_say(TextFormat("%d", i + 1));
        }
        txt("Another one: drop its folder on this window, or paste where it is", x0, f.y - 34 * U, 22, C_MUTED);
        int go_ = field(IMPID + 18, f, impText, sizeof impText, "D:\\Games\\MyGame", 0);
        if (IsFileDropped()) {
            FilePathList d = LoadDroppedFiles();
            snprintf(impText, sizeof impText, "%s", d.paths[0]), go_ = 1, UnloadDroppedFiles(d);
        }
        if ((plain(IMPID + 19, (Rectangle){f.x + f.width + 16 * U, f.y, 220 * U, f.height}, "Open", 26, C_MAIN, !*impText || impBusy) || go_) && *impText && !impBusy) *impMsg = 0, import_say(impText);
    } else if (impAt == IMP_VERSION) {
        for (int i = 0; i < 19; i++) { // 4.18 to 4.27, 5.0 to 5.8
            const char *v = i < 10 ? TextFormat("4.%d", 18 + i) : TextFormat("5.%d", i - 10);
            float bw = (w - 4 * 16 * U) / 5;
            if (plain(IMPID + 20 + i, (Rectangle){x0 + i % 10 % 5 * (bw + 16 * U), y0 + (i / 5) * 88 * U, bw, 72 * U}, v, 30, Fade(WHITE, 0.12f), impBusy)) import_say(v);
        }
    } else if (impAt == IMP_KEY) {
        Rectangle f = {x0, y0 + 40 * U, w, 60 * U};
        txt("Paste the key (Ctrl+V). It starts with 0x and has 64 more characters. AimMaster has no keys and cannot look one up", x0, y0, 22, C_MUTED);
        int go_ = field(IMPID + 18, f, impText, 68, "0x...", 0);
        if ((plain(IMPID + 19, (Rectangle){x0, f.y + 80 * U, 300 * U, 60 * U}, "Unlock", 28, C_MAIN, !*impText || impBusy) || go_) && *impText && !impBusy) *impMsg = 0, import_say(impText);
        if (plain(IMPID + 20, (Rectangle){x0 + 320 * U, f.y + 80 * U, 300 * U, 60 * U}, "Go on without", 28, Fade(WHITE, 0.12f), impBusy)) *impMsg = 0, import_say("");
    } else if (impAt == IMP_WORK && impPick >= 0) {
        static char was[256];
        Rectangle f = {x0, y0, w - 236 * U, 56 * U}, a = {x0, y0 + 76 * U, w - 16 * U, yb - 30 * U - y0 - 76 * U};
        snprintf(was, sizeof was, "%s", impText), field(IMPID + 18, f, impText, 60, "Type a part of its name. Below are the likely ones", 0);
        if (strcmp(was, impText)) import_list();
        if (plain(IMPID + 19, (Rectangle){f.x + f.width + 16 * U, f.y, 220 * U, f.height}, "Back", 26, Fade(WHITE, 0.12f), 0)) { impPick = typeId = -1; return; }
        float rh = 66 * U;
        int from = import_rows(a, impNI, 1, rh);
        if (!impNI) ctxt(impBusy ? "Searching" : "Nothing is called that", W / 2.0f, H * 0.45f, 26, C_MUTED);
        for (int i = from; i < impNI && i - from < (int)(a.height / rh); i++) {
            Rectangle r = {a.x, a.y + (i - from) * rh, a.width, rh - 8 * U};
            int over = hover_track(HLOB + IMPID + 20 + i % 64, r) && !impBusy;
            const char *n = GetFileName(impItems[i]);
            DrawRectangleRec(r, over ? C_MAIN : Fade(C_GLASS, 0.85f)), txt(n, r.x + 20 * U, r.y + 15 * U, 26, C_TEXT);
            fit_txt(impItems[i], r.x + 40 * U + tw(n, 26), r.y + 19 * U, r.width - 60 * U - tw(n, 26), 18, over ? WHITE : C_MUTED);
            if (over && LPRESS) ui(FX_TICK), *impMsg = 0, snprintf(impSay, sizeof impSay, "Reading %s", n), import_say(TextFormat("take\t%d\t%d", impPick, i));
        }
        if (impBusy && impNI) spinner(W - x0 - 20 * U, yb + 14 * U, 16 * U), txt(impSay, x0, yb, 20, C_MUTED);
    } else if (impAt == IMP_WORK) {
        float g = 18 * U, cw = (w - 2 * g) / 3, ch = (yb - y0 - g) / 2 - 8 * U;
        for (int k = 0; k < NIP; k++) { // big ones first, sounds last
            static const int ORD[NIP] = {IP_PLAYER, IP_MAP, IP_RIFLE, IP_SNIPER, IP_SHOT, IP_KILL};
            import_card(ORD[k], (Rectangle){x0 + k % 3 * (cw + g), y0 + k / 3 * (ch + g), cw, ch});
        }
        if (todo) fit_txt(impSay, x0, yb + 24 * U, w - 640 * U, 20, C_MUTED);
        if (plain(IMPID + 18, (Rectangle){W - x0 - 620 * U, yb + 6 * U, 300 * U, 60 * U}, "Another game", 26, Fade(WHITE, 0.12f), 0)) import_begin();
        else if (plain(IMPID + 19, (Rectangle){W - x0 - 300 * U, yb + 6 * U, 300 * U, 60 * U}, todo ? "Stop here" : "Done", 28, C_MAIN, 0)) import_close(), go(MENU);
    } else if (impAt == IMP_END && plain(IMPID + 19, (Rectangle){x0, y0 + 10 * U, 300 * U, 60 * U}, "Try again", 28, C_MAIN, 0)) import_open();
}
