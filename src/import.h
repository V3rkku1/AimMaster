// Downloads > From your games: the screens for UnrealImport.exe (tools/unreal), a hidden helper that talks in lines "word<TAB>...". Every piece is loaded and switched on as it comes.
// Skipped: a folder dialog (paste or drop the folder), pictures of other models, which take seconds each.
int imp_start(const char *exe), imp_line(char *s, int cap); // net.c
void imp_say(const char *s), imp_stop(void);
#define IMP_EXE "UnrealImport.exe"
enum { IP_SHOT, IP_KILL, IP_RELOAD, IP_STEP, IP_RIFLE, IP_SNIPER, IP_PISTOL, IP_KNIFE, IP_PLAYER, IP_MAP, NIP }; // the order of the helper
static const char *IP_NAMES[NIP] = {"Shot sound", "Kill sound", "Reload sound", "Footstep", "Rifle", "Sniper", "Pistol", "Knife", "Player and moves", "Map"};
static char impGames[64][64], impItems[200][256], impGot[NIP][96], impMsg[256], impSay[256], impText[256], impGame[64];
static int impNG, impNI, impSt[NIP], impPick = -1, impSkin, impBusy, impOut, impDirty; // impSt 0: waits, 1: is looked for, 2: there, 3: nothing found. impPick: the piece that is being changed, impSkin: only its skin. impOut: answers to come, impBusy: one of them is to a click. impDirty: bits, pictures to draw
static float impScroll;
static RenderTexture impRT[NIP];
static struct { RenderTexture rt; int is; } impPic[200]; // the skins on your gun. is 1: drawn, -1: there is nothing to see
static struct { int i, part; Color c; Texture t; } impNew = {-1}; // one that has come and is not drawn yet
static char impKept[NIP][400]; // where a piece is in the collection, without .glb. It has a .png, and a .txt when it was turned
static int impWorn, impShoot; // impShoot: bits, pieces whose picture goes to the collection

static int *piece_sw(int k) { return (int *[]){&S.gunSound, &S.hitSound, &S.ownReload, &S.ownStep, &S.rifleModel, &S.sniperModel, &S.ownPistol, &S.ownKnife, &S.customBody, &S.customMap}[k]; }
static int piece_val(int k) { return k <= IP_KILL ? 4 : k == IP_RIFLE ? 2 : 1; } // of the switch, when it is on
static int piece_on(int k) { return *piece_sw(k) == piece_val(k) && (k <= IP_STEP ? sndName[k] != NULL : k < IP_PLAYER ? ownName[k - IP_RIFLE] != NULL : k == IP_PLAYER ? IMPORTED : cmapOk); }
static void piece_set(int k, int on) { // off: back to the game's own
    *piece_sw(k) = on ? piece_val(k) : 0;
    if (k <= IP_STEP) sndName[k] = NULL, load_custom_sounds();
    else if (k == IP_PLAYER) load_player(), body_init();
    else if (k == IP_PISTOL || k == IP_KNIFE) own_set(k - IP_RIFLE, on, S.turn[k - IP_RIFLE]);
    else if (on) slot_use(k == IP_MAP ? 2 : k - IP_RIFLE, "", IP_NAMES[k]);
    if (on) impDirty |= 1 << k;
    save_settings();
}
// The collection: every gun, knife and player that ever came, as imported/<piece>/<game> - <name>.glb. shortcut: a whole file for every skin, 1 to 20 MB each. Share the meshes when that gets too much
static const char *IP_FILE[NIP] = {[IP_RIFLE] = "gun.glb", [IP_SNIPER] = "sniper.glb", [IP_PISTOL] = "pistol.glb", [IP_KNIFE] = "knife.glb", [IP_PLAYER] = "player.glb"};
static const char *mine_dir(int k) { return TextFormat("imported/%s", GetFileNameWithoutExt(IP_FILE[k])); }
static int file_copy(const char *from, const char *to) {
    int n = 0;
    unsigned char *d = LoadFileData(from, &n);
    int ok = d && n > 0 && SaveFileData(to, d, n);
    UnloadFileData(d);
    return ok;
}
static void mine_now(int k) { SaveFileText(TextFormat("%s/now", mine_dir(k)), impKept[k]); }
static void mine_name(char *out, int cap, const char *dir, const char *game, const char *name) { // names from a game: only what a file name can hold, and long ones stay apart
    int n = snprintf(out, cap, "%s/", dir), from = n;
    n += snprintf(out + n, cap - n, "%.40s - %.90s", game, name);
    if (strlen(name) > 90) snprintf(out + n, cap - n, " %08x", ComputeCRC32((unsigned char *)name, (int)strlen(name)));
    for (char *c = out + from; *c; c++) if ((unsigned char)*c < 32 || strchr("<>:\"/\\|?*.", *c)) *c = '_';
}
static void mine_keep(int k, const char *name) {
    MakeDirectory(mine_dir(k)), mine_name(impKept[k], sizeof *impKept, mine_dir(k), impGame, name);
    if (file_copy(IP_FILE[k], TextFormat("%s.glb", impKept[k]))) impShoot |= 1 << k, mine_now(k);
}
static int mine_use(int k, const char *path) { // path: without .glb
    const char *f = IP_FILE[k], *bak = TextFormat("%s.bak", f);
    if (FileExists(f) && !FileExists(bak)) rename(f, bak); // your own one
    if (!file_copy(TextFormat("%s.glb", path), f)) return 0;
    char *t = FileExists(TextFormat("%s.txt", path)) ? LoadFileText(TextFormat("%s.txt", path)) : NULL;
    if (k < IP_PLAYER) S.turn[k - IP_RIFLE] = t ? atoi(t) & 3 : 0;
    UnloadFileText(t), snprintf(impKept[k], sizeof *impKept, "%s", path), mine_now(k), piece_set(k, 1);
    return piece_on(k);
}
static void import_close(void) { imp_stop(), impAt = IMP_OFF, impPick = typeId = -1, dlMsg[0] = 0; }
static void import_begin(void) {
    memset(impSt, 0, sizeof impSt), impNG = impNI = impBusy = impOut = 0, *impGame = 0, impPick = -1, impScroll = 0, *impMsg = *impText = 0;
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
    else if (!strcmp(l, "items")) { // from here on the numbers mean these
        impNI = 0;
        for (int i = 0; i < 200; i++) if (impPic[i].is) UnloadRenderTexture(impPic[i].rt), memset(&impPic[i], 0, sizeof *impPic);
    } else if (!strcmp(l, "pic")) {
        int i = atoi(a), part = -1, c[3];
        if (impBusy || i < 0 || i >= impNI) return; // a list from before
        if (!b || sscanf(b, "%d %d %d %d", &part, c, c + 1, c + 2) != 4) { impPic[i].is = -1; return; }
        Image im = FileExists("skin.jpg") ? LoadImage("skin.jpg") : GenImageColor(1, 1, WHITE);
        impNew.i = i, impNew.part = part, impNew.c = (Color){c[0], c[1], c[2], 255}, impNew.t = LoadTextureFromImage(im), UnloadImage(im);
    } else if (!strcmp(l, "open")) snprintf(impGame, sizeof impGame, "%s", a), impAt = IMP_WAIT, *impMsg = 0, snprintf(impSay, sizeof impSay, "Opening %s", a);
    else if (!strcmp(l, "look")) impSt[k] = 1, impAt = IMP_WORK, *impMsg = 0;
    else if (!strcmp(l, "none")) impSt[k] = 3;
    else if (!strcmp(l, "took")) {
        int was = impPick;
        if (k >= IP_RIFLE && k <= IP_KNIFE && !(impPick == k && impSkin)) S.turn[k - IP_RIFLE] = 0;
        snprintf(impGot[k], sizeof *impGot, "%s", b ? b : ""), piece_set(k, 1), impSt[k] = 2;
        if (piece_on(k) && IP_FILE[k]) mine_keep(k, b ? b : "");
        if (!piece_on(k)) impSt[k] = 3, snprintf(impMsg, sizeof impMsg, "%s: %s", IP_NAMES[k], k == IP_MAP ? cmapMsg : "AimMaster could not load it");
        else if (impPick == k && !impSkin) impPick = typeId = -1; // more skins to try
        if (k <= IP_STEP && was == k) play_me(sndC[k], 1, 1);
    } else if (!strcmp(l, "item") && impNI < 200) snprintf(impItems[impNI++], sizeof *impItems, "%s", a);
    else if (!strcmp(l, "bad")) impWorn = -1, snprintf(impMsg, sizeof impMsg, "%s", a);
    else if (!strcmp(l, "end")) snprintf(impMsg, sizeof impMsg, "%s", a), impAt = IMP_END, imp_stop();
    else if (!strcmp(l, "ask")) {
        if (impOut) impOut--;
        if (!impOut) impBusy = 0, *impSay = 0;
        impAt = !strcmp(a, "game") ? IMP_GAME : !strcmp(a, "version") ? IMP_VERSION : !strcmp(a, "key") ? IMP_KEY : IMP_WORK;
    }
}
static void import_say(const char *s) { imp_say(s), impBusy = 1, impOut++; }
static void import_list(void) { impNI = 0, impScroll = 0, impWorn = -1, import_say(TextFormat("%s\t%d\t%s", impSkin ? "skins" : "list", impPick, impText)); }

static void piece_shot(int k, RenderTexture *rt, int w, int h, int camLoc) { // guns with the muzzle to the right
    Body b = {{0}, {0}, {0, EYE, 0}, 160, 0, 0, 0, 0, 0, -1, {92, 98, 112, 255}, {58, 64, 76, 255}, 1};
    body_shot(rt, w, h, &b, 0, camLoc, (Camera3D){{0, 0.62f * EYE, 3.3f * EYE}, {0, 0.545f * EYE, 0}, {0, 1, 0}, 20.5f, CAMERA_PERSPECTIVE});
    if (k == IP_PLAYER) return;
    Model *m = k == IP_MAP ? &cmap : &ownM[k - IP_RIFLE];
    BoundingBox bb = GetModelBoundingBox(*m);
    Vector3 c = Vector3Scale(Vector3Add(bb.min, bb.max), 0.5f), d = k == IP_MAP ? (Vector3){0.5f, 0.75f, 0.6f} : (Vector3){1, 0.22f, 0.3f};
    float r = Vector3Distance(bb.min, bb.max) / 2;
    Camera3D cam = {Vector3Add(c, Vector3Scale(Vector3Normalize(d), r * 5)), c, {0, 1, 0}, k == IP_MAP ? 20 : k < IP_PISTOL ? 14 : 19, CAMERA_PERSPECTIVE};
    SetShaderValue(sh, camLoc, &cam.position, SHADER_UNIFORM_VEC3);
    BeginTextureMode(*rt), ClearBackground(BLANK), BeginMode3D(cam);
    rlSetMatrixProjection(MatrixPerspective(cam.fovy * DEG2RAD, (double)w / h, r * 0.5, r * 12)); // a map is hundreds of metres wide
    DrawModel(*m, (Vector3){0}, 1, WHITE);
    EndMode3D(), EndTextureMode();
}
static void import_render(int camLoc) { // before the frame: pictures of what came
    for (int k = IP_RIFLE; k < NIP; k++) {
        if (state != DOWNLOADS || !(impDirty >> k & 1) || !piece_on(k)) continue;
        impDirty &= ~(1 << k), piece_shot(k, &impRT[k], 960, 540, camLoc);
        if (!(impShoot >> k & 1)) continue;
        Image im = LoadImageFromTexture(impRT[k].texture);
        impShoot &= ~(1 << k), ImageFlipVertical(&im), ImageResize(&im, 480, 270), ExportImage(im, TextFormat("%s.png", impKept[k])), UnloadImage(im);
    }
    if (impNew.i < 0) return;
    Model *m = impPick == IP_PLAYER ? &plM : impPick >= IP_RIFLE && impPick <= IP_KNIFE ? &ownM[impPick - IP_RIFLE] : NULL;
    if (m && impNew.i < impNI && !impPic[impNew.i].is && impNew.part + 1 < m->materialCount) { // put it on, take the picture, take it off
        MaterialMap *a = &m->materials[impNew.part + 1].maps[MATERIAL_MAP_ALBEDO], was = *a;
        a->texture = impNew.t, a->color = impNew.c;
        piece_shot(impPick, &impPic[impNew.i].rt, 480, 270, camLoc);
        *a = was, impPic[impNew.i].is = 1;
    }
    UnloadTexture(impNew.t), impNew.i = -1;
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
    float p = 14 * U, bh = 44 * U;
    int gun = k >= IP_RIFLE && k <= IP_KNIFE, nb = st == 2 ? 1 + (gun || k == IP_PLAYER) + gun : 1; // buttons below
    Rectangle pic = {r.x + p, r.y + 58 * U, r.width - 2 * p, r.height - 58 * U - bh - 66 * U}, b = {r.x + p, r.y + r.height - bh - p, (r.width - 2 * p - (nb - 1) * 8 * U) / nb, bh}, sw = {r.x + r.width - p - 66 * U, r.y + 12 * U, 66 * U, 36 * U};
    panel(r, 0.75f);
    fit_txt(IP_NAMES[k], r.x + p, r.y + 16 * U, r.width - 3 * p - sw.width, 26, C_TEXT);
    DrawRectangleRec(pic, Fade(BLACK, 0.25f));
    float cx = pic.x + pic.width / 2, cy = pic.y + pic.height / 2;
    if (st == 1) spinner(cx, cy, 26 * U);
    else if (st != 2) ctxt(st ? "Nothing usable found" : "Waiting", cx, cy - 11 * U, 22, C_MUTED);
    else if (k <= IP_STEP) { // the sound itself, a click plays it
        Snd *s = &sndC[k];
        int over = hover_track(HLOB + IMPID + k, pic);
        for (int i = 0; i < 96 && s->n; i++) {
            float m = 0;
            for (int j = s->n / 96 * i; j < s->n / 96 * (i + 1); j += 4) m = fmaxf(m, fabsf(s->d[2 * j]));
            float h = fmaxf(2 * U, fminf(1, m * (k < IP_RELOAD ? 1 : k == IP_STEP ? 3.5f : 2)) * pic.height * 0.85f);
            DrawRectangleRec((Rectangle){pic.x + pic.width * (i + 2) / 100, cy - h / 2, pic.width / 160, h}, over ? C_ACCENT : Fade(C_TEXT, 0.6f));
        }
        if (over) ctxt("Click to hear it", cx, pic.y + pic.height - 26 * U, 18, C_MUTED);
        if (over && LPRESS) play_me(*s, 1, 1);
    } else draw_rt(&impRT[k], pic, on ? WHITE : Fade(WHITE, 0.35f));
    if (st == 2) fit_txt(impGot[k], r.x + p, b.y - 31 * U, r.width - 2 * p, 21, C_MUTED);
    if (st < 2) return;
    if (plain(IMPID + NIP + k, b, st == 2 ? "Change" : "Pick one", 22, Fade(WHITE, 0.12f), impBusy)) impPick = k, impSkin = 0, *impText = 0, *impMsg = 0, import_list();
    if (st != 2) return;
    if (plain(IMPID + 2 * NIP + k, sw, on ? "ON" : "OFF", 20, on ? C_MAIN : Fade(WHITE, 0.12f), 0)) piece_set(k, !on);
    b.x += b.width + 8 * U;
    if (nb > 1 && plain(IMPID + 3 * NIP + k, b, "Skins", 22, Fade(WHITE, 0.12f), impBusy)) {
        if (!on) piece_set(k, 1);
        impPick = k, impSkin = 1, *impText = 0, *impMsg = 0, import_list();
    }
    b.x += b.width + 8 * U;
    if (nb > 2 && plain(IMPID + 4 * NIP + k, b, "Turn", 22, Fade(WHITE, 0.12f), !on)) { // it points the wrong way
        int g = k - IP_RIFLE;
        ownM[g].transform = MatrixMultiply(ownM[g].transform, turn_mtx(g)), S.turn[g] = (S.turn[g] + 1) & 3, own_turn(g), impDirty |= 1 << k, impShoot |= 1 << k, save_settings();
        SaveFileText(TextFormat("%s.txt", impKept[k]), (char *)TextFormat("%d", S.turn[g]));
    }
}
static int skin_tile(int id, Rectangle r, Texture2D t, int flip, const char *name, int on, int dim) {
    int over = hover_track(HLOB + id, r) && !dim;
    DrawRectangleRec(r, on ? Fade(C_MAIN, 0.35f) : Fade(C_GLASS, over ? 1 : 0.8f));
    if (t.id) DrawTexturePro(t, (Rectangle){0, 0, t.width, flip ? -t.height : t.height}, (Rectangle){r.x + 6 * U, r.y + 6 * U, r.width - 12 * U, r.height - 42 * U}, (Vector2){0}, 0, WHITE);
    const char *game = strstr(name, " - "); // "<game> - <name>": the name is what tells them apart
    fit_txt(game ? game + 3 : name, r.x + 12 * U, r.y + r.height - 29 * U, r.width - 36 * U, 20, dim ? C_MUTED : C_TEXT);
    if (on || over) DrawRectangleLinesEx(r, 2.5f * U, on ? C_MAIN : Fade(WHITE, 0.6f));
    return over && LPRESS;
}
static int mineK = IP_RIFLE, mineBack, mineLoaded, mineDel = -1; // the collection screen
static FilePathList mineF;
static Texture2D mineT[200];
static void mine_load(void) {
    for (int i = 0; i < 200; i++) if (mineT[i].id) UnloadTexture(mineT[i]), mineT[i].id = 0;
    if (mineLoaded) UnloadDirectoryFiles(mineF);
    mineF = DirectoryExists(mine_dir(mineK)) ? LoadDirectoryFilesEx(mine_dir(mineK), ".glb", false) : (FilePathList){0}, mineLoaded = 1, mineDel = -1, impScroll = 0; // shortcut: the first 200 are shown. Load pictures by row when somebody has more
    for (unsigned i = 0; i < mineF.count; i++) for (char *c = mineF.paths[i]; *c; c++) if (*c == '\\') *c = '/';
    const char *now = TextFormat("%s/now", mine_dir(mineK));
    char *t = FileExists(now) ? LoadFileText(now) : NULL;
    snprintf(impKept[mineK], sizeof *impKept, "%s", t ? t : ""), UnloadFileText(t);
}
static void mine_open(int back) { mineBack = back, impAt = IMP_MINE, *impMsg = 0, mine_load(), go(DOWNLOADS); }
static void mine_screen(int W, int H) {
    float x0 = W * 0.05f, w = W - 2 * x0, y0 = 220 * U, yb = H - 96 * U, x = x0;
    int n = (int)fminf(mineF.count, 200), again = 0;
    txt("My imports", x0, 84 * U, 56, C_TEXT);
    txt("Everything you ever imported. A click puts it in your hands", x0 + tw("My imports", 56) + 24 * U, 112 * U, 22, C_MUTED);
    for (int k = IP_RIFLE; k <= IP_PLAYER; k++) if (chip(HLOB + IMPID + k, &x, 160 * U, k == IP_PLAYER ? "Player" : IP_NAMES[k], k == mineK)) mineK = k, *impMsg = 0, mine_load(), again = 1;
    if (again) return;
    if (*impMsg) fit_txt(impMsg, x + 20 * U, 168 * U, W - x0 - x - 20 * U, 22, C_GOLD);
    Rectangle a = {x0, y0, w - 16 * U, yb - 10 * U - y0};
    float g = 14 * U, cw = (a.width - 4 * g) / 5, rh = (a.height + g) / fmaxf(1, floorf((a.height + g) / (cw * 0.62f + g)));
    int from = import_rows(a, n, 5, rh) * 5;
    if (!n) ctxt("Nothing here yet", W / 2.0f, H * 0.42f, 28, C_MUTED);
    for (int i = from; i < n && (i - from) / 5 < (int)(a.height / rh + 0.5f); i++) {
        Rectangle r = {a.x + (i - from) % 5 * (cw + g), a.y + (i - from) / 5 * rh, cw, rh - g}, del = {r.x + r.width - 96 * U, r.y + 8 * U, 88 * U, 30 * U};
        char p[400];
        snprintf(p, sizeof p, "%.*s", (int)strlen(mineF.paths[i]) - 4, mineF.paths[i]);
        if (!mineT[i].id && FileExists(TextFormat("%s.png", p))) mineT[i] = LoadTexture(TextFormat("%s.png", p)), SetTextureFilter(mineT[i], TEXTURE_FILTER_BILINEAR);
        int hit = skin_tile(IMPID + 52 + (i - from) % 50, r, mineT[i], 0, GetFileName(p), piece_on(mineK) && !strcmp(p, impKept[mineK]), 0), over = CheckCollisionPointRec(GetMousePosition(), r), onDel = CheckCollisionPointRec(GetMousePosition(), del);
        if (over) DrawRectangleRec(del, onDel || mineDel == i ? C_RED : Fade(BLACK, 0.6f)), ctxt(mineDel == i ? "Sure?" : "Delete", del.x + del.width / 2, del.y + 5 * U, 18, WHITE);
        if (hit && onDel && mineDel != i) mineDel = i;
        else if (hit && onDel) { remove(mineF.paths[i]), remove(TextFormat("%s.png", p)), remove(TextFormat("%s.txt", p)), mine_load(); return; }
        else if (hit) mineDel = -1, ui(FX_TICK), snprintf(impMsg, sizeof impMsg, mine_use(mineK, p) ? "On: %.200s" : "Could not load %.200s", GetFileName(p));
    }
    if (plain(IMPID + 50, (Rectangle){x0, yb + 6 * U, 340 * U, 60 * U}, "Back to the built-in one", 24, Fade(WHITE, 0.12f), !piece_on(mineK))) piece_set(mineK, 0), snprintf(impMsg, sizeof impMsg, "Off");
    if (plain(IMPID + 105, (Rectangle){W - x0 - 620 * U, yb + 6 * U, 300 * U, 60 * U}, "Import more", 26, Fade(WHITE, 0.12f), netOn)) { import_open(); return; }
    if (plain(IMPID + 51, (Rectangle){W - x0 - 300 * U, yb + 6 * U, 300 * U, 60 * U}, "Done", 28, C_MAIN, 0) || IsKeyPressed(KEY_ESCAPE)) impAt = IMP_OFF, go(mineBack);
}
static void import_screen(int W, int H) {
    if (impAt == IMP_MINE) { mine_screen(W, H); return; }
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
    txt(impAt != IMP_WORK ? HEAD[impAt] : impPick >= 0 ? TextFormat(impSkin ? "Skins for the %s. Click as many as you like, they are all kept in My imports" : "Another %s", TextToLower(IP_NAMES[impPick])) : todo ? TextFormat("Searching %s. What is found is on right away", impGame) : TextFormat("%s: %d of %d found. What is ON is in your game now. Barrel or blade to the left? Press Turn", impGame, have, NIP),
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
            int over = hover_track(HLOB + IMPID + 52 + i, r);
            DrawRectangleRec(r, over ? C_MAIN : Fade(C_GLASS, 0.85f)), fit_txt(impGames[i], r.x + 24 * U, r.y + 20 * U, cw - 150 * U, 30, C_TEXT);
            txt("Import", r.x + cw - 24 * U - tw("Import", 22), r.y + 25 * U, 22, over ? WHITE : C_MUTED);
            if (over && LPRESS && !impBusy) ui(FX_TICK), *impMsg = 0, import_say(TextFormat("%d", i + 1));
        }
        txt("Another one: drop its folder on this window, or paste where it is", x0, f.y - 34 * U, 22, C_MUTED);
        int go_ = field(IMPID + 50, f, impText, sizeof impText, "D:\\Games\\MyGame", 0);
        if (IsFileDropped()) {
            FilePathList d = LoadDroppedFiles();
            snprintf(impText, sizeof impText, "%s", d.paths[0]), go_ = 1, UnloadDroppedFiles(d);
        }
        if ((plain(IMPID + 51, (Rectangle){f.x + f.width + 16 * U, f.y, 220 * U, f.height}, "Open", 26, C_MAIN, !*impText || impBusy) || go_) && *impText && !impBusy) *impMsg = 0, import_say(impText);
    } else if (impAt == IMP_VERSION) {
        for (int i = 0; i < 19; i++) { // 4.18 to 4.27, 5.0 to 5.8
            const char *v = i < 10 ? TextFormat("4.%d", 18 + i) : TextFormat("5.%d", i - 10);
            float bw = (w - 4 * 16 * U) / 5;
            if (plain(IMPID + 52 + i, (Rectangle){x0 + i % 10 % 5 * (bw + 16 * U), y0 + (i / 5) * 88 * U, bw, 72 * U}, v, 30, Fade(WHITE, 0.12f), impBusy)) import_say(v);
        }
    } else if (impAt == IMP_KEY) {
        Rectangle f = {x0, y0 + 40 * U, w, 60 * U};
        txt("Paste the key (Ctrl+V). It starts with 0x and has 64 more characters. AimMaster has no keys and cannot look one up", x0, y0, 22, C_MUTED);
        int go_ = field(IMPID + 50, f, impText, 68, "0x...", 0);
        if ((plain(IMPID + 51, (Rectangle){x0, f.y + 80 * U, 300 * U, 60 * U}, "Unlock", 28, C_MAIN, !*impText || impBusy) || go_) && *impText && !impBusy) *impMsg = 0, import_say(impText);
        if (plain(IMPID + 52, (Rectangle){x0 + 320 * U, f.y + 80 * U, 300 * U, 60 * U}, "Go on without", 28, Fade(WHITE, 0.12f), impBusy)) *impMsg = 0, import_say("");
    } else if (impAt == IMP_WORK && impPick >= 0) {
        static char was[256];
        Rectangle f = {x0, y0, w - 236 * U, 56 * U}, a = {x0, y0 + 76 * U, w - 16 * U, yb - 30 * U - y0 - 76 * U};
        snprintf(was, sizeof was, "%s", impText), field(IMPID + 50, f, impText, 60, "Type a part of its name. Below are the likely ones", 0);
        if (strcmp(was, impText)) import_list();
        if (plain(IMPID + 51, (Rectangle){f.x + f.width + 16 * U, f.y, 220 * U, f.height}, "Back", 26, Fade(WHITE, 0.12f), 0)) { impPick = typeId = -1; return; }
        if (impSkin) { // pictures
            float g = 14 * U, cw = (a.width - 4 * g) / 5, th = (a.height + g) / fmaxf(1, floorf((a.height + g) / (cw * 0.62f + g)));
            int from = import_rows(a, impNI, 5, th) * 5;
            if (!impNI) ctxt(impBusy ? "Searching" : *impText ? "Nothing is called that" : "No skins next to it or with its name. Type a part of a name", W / 2.0f, H * 0.45f, 26, C_MUTED);
            for (int i = from; i < impNI && (i - from) / 5 < (int)(a.height / th + 0.5f); i++) {
                Rectangle r = {a.x + (i - from) % 5 * (cw + g), a.y + (i - from) / 5 * th, cw, th - g};
                int is = impPic[i].is, hit = skin_tile(IMPID + 52 + i % 50, r, is > 0 ? impPic[i].rt.texture : (Texture2D){0}, 1, GetFileName(impItems[i]), impWorn == i, is < 0);
                if (is < 0) ctxt("No colour to put on", r.x + r.width / 2, r.y + r.height / 2 - 30 * U, 19, C_MUTED);
                else if (!is) spinner(r.x + r.width / 2, r.y + r.height / 2 - 18 * U, 14 * U);
                if (!is && !impOut && impNew.i < 0) imp_say(TextFormat("pic\t%d\t%d", impPick, i)), impOut++; // the next one that can be seen
                if (hit && !impBusy) ui(FX_TICK), *impMsg = 0, impWorn = i, snprintf(impSay, sizeof impSay, "Putting on %s", GetFileName(impItems[i])), import_say(TextFormat("skin\t%d\t%d", impPick, i));
            }
            if (impBusy && impNI) spinner(W - x0 - 20 * U, yb + 14 * U, 16 * U);
            txt(impBusy && impNI ? impSay : TextFormat("On now: %s", impGot[impPick]), x0, yb, 20, C_MUTED);
            return;
        }
        float rh = 66 * U;
        int from = import_rows(a, impNI, 1, rh);
        if (!impNI) ctxt(impBusy ? "Searching" : "Nothing is called that", W / 2.0f, H * 0.45f, 26, C_MUTED);
        for (int i = from; i < impNI && i - from < (int)(a.height / rh); i++) {
            Rectangle r = {a.x, a.y + (i - from) * rh, a.width, rh - 8 * U};
            int over = hover_track(HLOB + IMPID + 52 + i % 64, r) && !impBusy;
            const char *n = GetFileName(impItems[i]);
            DrawRectangleRec(r, over ? C_MAIN : Fade(C_GLASS, 0.85f)), txt(n, r.x + 20 * U, r.y + 15 * U, 26, C_TEXT);
            fit_txt(impItems[i], r.x + 40 * U + tw(n, 26), r.y + 19 * U, r.width - 60 * U - tw(n, 26), 18, over ? WHITE : C_MUTED);
            if (over && LPRESS) ui(FX_TICK), *impMsg = 0, snprintf(impSay, sizeof impSay, "Reading %s", n), import_say(TextFormat("take\t%d\t%d", impPick, i));
        }
        if (impBusy && impNI) spinner(W - x0 - 20 * U, yb + 14 * U, 16 * U), txt(impSay, x0, yb, 20, C_MUTED);
    } else if (impAt == IMP_WORK) {
        float g = 18 * U, cw = (w - 4 * g) / 5, ch = (yb - y0 - g) / 2 - 8 * U;
        for (int k = 0; k < NIP; k++) { // big ones first, sounds last
            static const int ORD[NIP] = {IP_PLAYER, IP_RIFLE, IP_SNIPER, IP_PISTOL, IP_KNIFE, IP_MAP, IP_SHOT, IP_RELOAD, IP_STEP, IP_KILL};
            import_card(ORD[k], (Rectangle){x0 + k % 5 * (cw + g), y0 + k / 5 * (ch + g), cw, ch});
        }
        if (todo) fit_txt(impSay, x0, yb + 24 * U, w - 960 * U, 20, C_MUTED);
        if (plain(IMPID + 105, (Rectangle){W - x0 - 940 * U, yb + 6 * U, 300 * U, 60 * U}, "My imports", 26, Fade(WHITE, 0.12f), 0)) { import_close(), mine_open(MENU); return; }
        if (plain(IMPID + 50, (Rectangle){W - x0 - 620 * U, yb + 6 * U, 300 * U, 60 * U}, "Another game", 26, Fade(WHITE, 0.12f), 0)) import_begin();
        else if (plain(IMPID + 51, (Rectangle){W - x0 - 300 * U, yb + 6 * U, 300 * U, 60 * U}, todo ? "Stop here" : "Done", 28, C_MAIN, 0)) import_close(), go(MENU);
    } else if (impAt == IMP_END && plain(IMPID + 51, (Rectangle){x0, y0 + 10 * U, 300 * U, 60 * U}, "Try again", 28, C_MAIN, 0)) import_open();
}
