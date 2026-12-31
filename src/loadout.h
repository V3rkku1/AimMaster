// Inventory: every weapon in every finish. Included by main.c after lobby.h.
// Valorant style: COLLECTION, all weapons in columns, a click opens one with its finishes. CS2 style: LOADOUT, you with your gear and the slots, the items under it, and INVENTORY, all items with filters.
typedef struct { int key, used; RenderTexture rt; } Thumb;
static Thumb thumbs[72]; // pictures of the items, drawn when a page first shows them
static struct { int key, c, i, f; } wants[72];
static int nwant, frameN, bigC = -1, bigI, bigF; // big*: the turning weapon of the collection
static Vector2 bigSz = {900, 500};
static RenderTexture bigRT;
static Texture2D item_tex(int c, int i, int f) { // id 0 until it is drawn
    int mi = mi_of(c, i), key = 1 + S.style + 2 * c + 16 * i + 128 * (f + 1) + 1024 * (mi < 0 && c != 4 ? thumbGen & 1023 : 0);
    for (int k = 0; k < NA(thumbs); k++) if (thumbs[k].key == key) return thumbs[k].used = frameN, thumbs[k].rt.texture;
    if (nwant < NA(wants)) wants[nwant].key = key, wants[nwant].c = c, wants[nwant].i = i, wants[nwant++].f = f;
    return (Texture2D){0};
}
static void inv_render(int camLoc, float now) { // before the frame
    frameN++, iconPass = 2;
    for (int n = 0; n < nwant && n < 5; n++) { // a few at a time
        int k = 0;
        for (int j = 1; j < NA(thumbs); j++) if (thumbs[j].used < thumbs[k].used) k = j; // the longest unseen one goes
        render_preview(&thumbs[k].rt, wants[n].c, wants[n].i, wants[n].f, camLoc, now, 448, 224, 1), thumbs[k].key = wants[n].key, thumbs[k].used = frameN;
        GenTextureMipmaps(&thumbs[k].rt.texture), SetTextureFilter(thumbs[k].rt.texture, TEXTURE_FILTER_TRILINEAR);
    }
    nwant = iconPass = 0;
    if (state == INVENTORY && bigC >= 0) render_preview(&bigRT, bigC, bigI, bigF, camLoc, now, (int)fminf(bigSz.x * 1.5f, 2048), (int)fminf(bigSz.y * 1.5f, 2048), 1);
}
static int fin_of(int c, int i) { return mi_of(c, i) < 0 ? -1 : skin_of(mi_of(c, i)); }
static int on_now(int c, int i) { return c != 7 && *inv_var(c) == i && (c == 0 ? S.gun == 0 : c == 3 ? S.gun == 1 : 1); } // in your hands or on them
static void equip(int c, int i, int f) { // f -1: keep the finish
    int mi = mi_of(c, i);
    if (f >= 0 && mi >= 0) S.skin[mi] = f;
    if (c != 7) *inv_var(c) = i;
    if (c == 0) S.gun = 0, S.recoilPat = VAL && i != 2 ? rifle_kind(i) : S.recoilPat;
    if (c == 3) S.gun = 1;
    if (mi < 0 && c != 4) load_custom_gun();
    ui(FX_TICK), save_settings(), fix_prim();
}
static int tile(int id, Rectangle r, int c, int i, int f, int on, const char *name) { // an item with its picture; 1: clicked
    const Item *it = inv_item(c, i);
    Color rar = RARITY[f < 0 ? it->rar : inv_item(5, f)->rar];
    const char *miss = inv_missing(c, i);
    int over = hover_track(HLOB + id, r);
    float h = hov[HLOB + id];
    if (VAL) DrawRectangleRec(r, ColorLerp((Color){150, 176, 188, 34}, (Color){176, 206, 214, 74}, h)), DrawRectangleRec((Rectangle){r.x, r.y, r.width, 2 * U}, Fade(V_CREAM, 0.25f + 0.5f * h));
    else DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)r.height, ColorLerp((Color){74, 80, 92, 215}, (Color){104, 112, 128, 235}, h), ColorLerp((Color){36, 40, 48, 215}, (Color){52, 58, 70, 235}, h)), DrawRectangleRec((Rectangle){r.x, r.y + r.height - 3 * U, r.width, 3 * U}, rar);
    Texture2D t = item_tex(c, i, f);
    float s = fminf(r.width * 0.92f / 448, (r.height - 34 * U) / 224) * (1 + 0.05f * h);
    if (t.id) DrawTexturePro(t, (Rectangle){0, 0, 448, -224}, (Rectangle){r.x + r.width / 2 - 224 * s, r.y + (r.height - 26 * U) / 2 - 112 * s, 448 * s, 224 * s}, (Vector2){0}, 0, miss ? Fade(WHITE, 0.4f) : WHITE);
    txt(name, r.x + 12 * U, r.y + r.height - 28 * U, fminf(19, 19 * (r.width - 24 * U) / fmaxf(tw(name, 19), 1)), on ? WHITE : Fade(C_TEXT, 0.8f));
    if (miss) txt("File not found", r.x + 12 * U, r.y + 8 * U, 15, C_RED);
    if (on) DrawRectangleLinesEx(r, 2.5f * U, C_ACCENT), DrawTriangle((Vector2){r.x + r.width - 26 * U, r.y}, (Vector2){r.x + r.width, r.y + 26 * U}, (Vector2){r.x + r.width, r.y}, C_ACCENT);
    return over && LPRESS;
}
static void hide_toggle(int id, Rectangle r) { // S.gun 2: only the crosshair
    if (plain(id, r, S.gun == 2 ? "WEAPON HIDDEN" : "HIDE WEAPON", 17, S.gun == 2 ? C_ACCENT : Fade(WHITE, 0.1f), 0)) S.gun = S.gun == 2 ? 0 : 2, save_settings(), fix_prim();
}

// ---------- Valorant: COLLECTION ----------
static const char *HD[5] = {"SIDEARMS", "SMG / SHOTGUN", "RIFLES", "SNIPER / HEAVY", "MELEE"}; // the weapons of the collection in columns
static int selC = -1, selI; // the open weapon, -1: all of them
static void weapon_page(int W, int H, float y0) { // one weapon: finishes on the left, the weapon turning
    float x0 = 40 * U, gw = 166 * U, gap = 10 * U, gh = fminf(116 * U, (H - y0 - 100 * U) / 6 - gap), px = x0 + 3 * gw + 2 * gap + 40 * U;
    const Item *it = inv_item(selC, selI);
    int fin = fin_of(selC, selI), hovF = -1, mi = mi_of(selC, selI);
    txt(TextToUpper(it->name), px, y0, 60, V_CREAM), txt(it->src, px, y0 + 66 * U, 22, C_MUTED);
    txt("FINISHES", x0, y0 + 10 * U, 20, C_MUTED);
    for (int f = 0; mi >= 0 && f < NSKIN; f++) {
        Rectangle r = {x0 + f % 3 * (gw + gap), y0 + 44 * U + f / 3 * (gh + gap), gw, gh};
        if (tile(160 + f, r, selC, selI, f, f == fin, INV_FINISH[f].name)) S.skin[mi] = f, ui(FX_TICK), save_settings();
        if (wasOver[HLOB + 160 + f]) hovF = f;
    }
    if (mi < 0) txt("This one has no finishes", x0, y0 + 50 * U, 20, C_MUTED);
    else if (plain(110, (Rectangle){x0 + NSKIN % 3 * (gw + gap), y0 + 44 * U + NSKIN / 3 * (gh + gap), gw, gh}, "ON ALL GUNS", 19, Fade(WHITE, 0.08f), 0)) { S.gunSkin = fin; for (int i = 0; i < WP_HE; i++) S.skin[i] = -1; save_settings(); }
    Rectangle v = {px, y0 + 100 * U, W - px - 40 * U, H - y0 - 240 * U};
    DrawCircleGradient((int)(v.x + v.width / 2), (int)(v.y + v.height / 2), v.width * 0.42f, Fade((Color){60, 190, 180, 255}, 0.22f), Fade((Color){60, 190, 180, 255}, 0));
    bigC = selC, bigI = selI, bigF = hovF >= 0 ? hovF : fin, bigSz = (Vector2){v.width, v.height}, draw_rt(&bigRT, v, WHITE);
    if (mi >= 0) txt(INV_FINISH[bigF].name, px, H - 112 * U, 28, V_CREAM), txt(INV_FINISH[bigF].src, px, H - 78 * U, 20, C_MUTED);
    const char *miss = inv_missing(selC, selI);
    if (miss) txt(miss, px, H - 150 * U, 22, C_RED);
    int on = on_now(selC, selI);
    if (selC == 7) txt("Bought in 5v5 matches", W - 40 * U - tw("Bought in 5v5 matches", 22), H - 90 * U, 22, C_MUTED);
    else if (plain(111, (Rectangle){W - 40 * U - 300 * U, H - 110 * U, 300 * U, 62 * U}, on ? "EQUIPPED" : "EQUIP", 28, V_RED, on)) equip(selC, selI, -1);
}
static void collection(int W, int H) {
    float x0 = 40 * U, y0 = 100 * U, pw = 230 * U, gap = 14 * U, gx = x0 + pw + 34 * U, cw = (W - gx - 40 * U - 4 * gap) / 5, ch = fminf(170 * U, (H - y0 - 90 * U - 5 * gap) / 6);
    if (selC >= 0) { weapon_page(W, H, y0); return; }
    card_art((Rectangle){x0, y0 + 36 * U, pw, 420 * U}, S.card, 1); // the player card
    txt("PLAYER CARD", x0, y0, 20, C_MUTED);
    DrawRectangleRec((Rectangle){x0 - 4 * U, y0 + 330 * U, pw + 8 * U, 40 * U}, V_CREAM), name_fit(myName, x0 + pw / 2, y0 + 337 * U, 26, pw - 20 * U, V_NAVY);
    ctxt(TextFormat("LEVEL %d", my_level()), x0 + pw / 2, y0 + 384 * U, 20, V_CREAM), ctxt(rank_str(my_rank()), x0 + pw / 2, y0 + 410 * U, 20, Fade(V_CREAM, 0.7f));
    int d = pick_row(112, x0, y0 + 474 * U, pw, "CARD", CARDS[S.card].name, 1);
    if (d) S.card = (S.card + (d == -1 ? 7 : 1)) % 8, save_settings();
    if (tile(113, (Rectangle){x0, y0 + 548 * U, pw, 124 * U}, 4, S.hands, -1, 0, inv_item(4, S.hands)->name)) equip(4, (S.hands + 1) % 3, -1);
    hide_toggle(114, (Rectangle){x0, y0 + 684 * U, pw, 40 * U});
    if (invReturn == MENU && plain(115, (Rectangle){x0, y0 + 732 * U, pw, 40 * U}, "MY IMPORTS", 17, Fade(WHITE, 0.1f), 0)) { fix_prim(), mine_open(INVENTORY); return; }
    static const signed char G[5][6][2] = {{{1, 1}, {1, 5}, {1, 3}, {1, 0}, {1, 4}, {1, 2}}, {{0, 6}, {0, 4}, {7, 0}, {7, 1}, {-1}, {-1}}, {{0, 5}, {0, 3}, {0, 0}, {0, 1}, {0, 9}, {0, 2}}, {{3, 2}, {3, 3}, {3, 0}, {3, 1}, {0, 7}, {0, 8}}, {{2, 0}, {2, 1}, {2, 2}, {2, 3}, {2, 4}, {-1}}}; // -1 nothing
    for (int c = 0; c < 5; c++) {
        float x = gx + c * (cw + gap), y = y0 + 36 * U;
        ctxt(HD[c], x + cw / 2, y0, 20, C_MUTED);
        for (int k = 0; k < 6 && G[c][k][0] != -1; k++) {
            int cat = G[c][k][0], i = G[c][k][1];
            if (tile(120 + c * 6 + k, (Rectangle){x, y, cw, ch}, cat, i, fin_of(cat, i), on_now(cat, i), TextToUpper(inv_item(cat, i)->name))) selC = cat, selI = i, ui(FX_TICK);
            y += ch + gap;
        }
    }
    ctxt("Click a weapon for its finishes, or to equip it", gx + (W - gx - 40 * U) / 2, H - 44 * U, 19, C_MUTED);
}

// ---------- CS2: LOADOUT and INVENTORY ----------
static void inv_grid(Rectangle a, int cat, int item, float *scroll) { // every finish of the items that match, -1: any
    static const int ORDER[5] = {1, 0, 3, 2, 4};
    float gap = 12 * U, cw = 208 * U, ch = 138 * U;
    int cols = (int)((a.width + gap) / (cw + gap)), n = 0;
    cw = (a.width - (cols - 1) * gap) / cols;
    if (CheckCollisionPointRec(GetMousePosition(), a)) *scroll -= GetMouseWheelMove() * (ch + gap) * 0.7f;
    BeginScissorMode((int)a.x, (int)a.y, (int)a.width, (int)a.height);
    for (int o = 0; o < 5; o++) for (int c = ORDER[o], i = 0; (cat < 0 || cat == c) && i < INV_N[S.style][c]; i++) {
        if (item >= 0 && item != i) continue;
        for (int f = mi_of(c, i) < 0 ? -1 : 0; f < (mi_of(c, i) < 0 ? 0 : NSKIN); f++, n++) {
            Rectangle r = {a.x + n % cols * (cw + gap), a.y + n / cols * (ch + gap) - *scroll, cw, ch};
            if (r.y > a.y + a.height || r.y + ch < a.y) continue;
            const char *nm = f < 0 ? inv_item(c, i)->name : TextFormat("%s | %s", inv_item(c, i)->name, INV_FINISH[f].name);
            if (tile(200 + n, r, c, i, f, on_now(c, i) && fin_of(c, i) == f, nm) && GetMousePosition().y > a.y && GetMousePosition().y < a.y + a.height) equip(c, i, f);
        }
    }
    EndScissorMode();
    *scroll = Clamp(*scroll, 0, fmaxf(0, (float)((n + cols - 1) / cols) * (ch + gap) - gap - a.height));
}
static void cs_loadout(int W, int H) {
    static int c = 0, i = -1; // the slot that is open
    static float scroll;
    float x0 = 40 * U, y0 = 96 * U, bh = fminf(640 * U, H * 0.6f), aw = 300 * U, gap = 12 * U;
    if (i < 0 || i >= INV_N[0][c]) i = *inv_var(c);
    DrawRectangleGradientV((int)x0, (int)y0, (int)(W - 2 * x0), (int)bh, (Color){44, 74, 112, 235}, (Color){24, 40, 64, 235});
    for (int k = 0; k < 2; k++) { // knife and gloves beside you
        int s = k ? 4 : 2;
        if (tile(140 + k, (Rectangle){x0 + 16 * U, y0 + (18 + 124 * k) * U, 176 * U, 112 * U}, s, *inv_var(s), fin_of(s, *inv_var(s)), c == s, inv_item(s, *inv_var(s))->name)) c = s, i = *inv_var(s), scroll = 0, ui(FX_TICK);
    }
    hide_toggle(142, (Rectangle){x0 + 16 * U, y0 + 270 * U, 176 * U, 36 * U});
    if (plain(143, (Rectangle){x0 + 16 * U, y0 + 316 * U, 176 * U, 36 * U}, "ONE FINISH FOR ALL", 16, Fade(WHITE, 0.1f), 0)) { S.gunSkin = fin_of(c, i) < 0 ? S.gunSkin : fin_of(c, i); for (int k = 0; k < WP_HE; k++) S.skin[k] = -1; save_settings(); }
    if (invReturn == MENU && plain(144, (Rectangle){x0 + 16 * U, y0 + 362 * U, 176 * U, 36 * U}, "MY IMPORTS", 16, Fade(WHITE, 0.1f), 0)) { fix_prim(), mine_open(INVENTORY); return; }
    Rectangle me = {x0 + 206 * U, y0 + 8 * U, aw, bh - 8 * U};
    agentOn = 1, draw_rt(&agentRT, me, WHITE);
    static const char *HD[3] = {"PISTOLS", "RIFLES", "SNIPERS"};
    float cx = me.x + aw + 16 * U, cw = (W - x0 - 20 * U - cx - 2 * gap) / 3, ch = (bh - 60 * U - 2 * gap) / 3;
    for (int k = 0; k < 3; k++) {
        int s = (int[]){1, 0, 3}[k];
        float x = cx + k * (cw + gap);
        txt(HD[k], x, y0 + 14 * U, 20, (Color){150, 196, 246, 255});
        for (int j = 0; j < INV_N[0][s]; j++) {
            Rectangle r = {x, y0 + 46 * U + j * (ch + gap), cw, ch};
            if (tile(145 + 3 * k + j, r, s, j, fin_of(s, j), on_now(s, j), inv_item(s, j)->name)) c = s, i = j, scroll = 0, equip(s, j, -1);
            if (c == s && i == j) DrawRectangleLinesEx(r, 2 * U, WHITE);
        }
    }
    float gy = y0 + bh + 18 * U;
    txt(c == 2 ? "KNIVES" : c == 4 ? "GLOVES" : TextToUpper(inv_item(c, i)->name), x0, gy, 24, C_TEXT), txt("Click a finish to equip it", x0 + 340 * U, gy + 4 * U, 18, C_MUTED);
    inv_grid((Rectangle){x0, gy + 38 * U, W - 2 * x0, H - gy - 62 * U}, c, c == 2 || c == 4 ? -1 : i, &scroll);
}
static void cs_inventory(int W, int H) {
    static const char *F[6] = {"ALL", "PISTOLS", "RIFLES", "SNIPERS", "KNIVES", "GLOVES"};
    static int f;
    static float scroll;
    float x = 40 * U;
    for (int i = 0; i < 6; i++) {
        Rectangle r = {x, 96 * U, tw(F[i], 21) + 32 * U, 42 * U};
        int over = hover_track(HLOB + 160 + i, r);
        DrawRectangleRec(r, f == i ? Fade(WHITE, 0.2f) : Fade(WHITE, 0.05f + 0.07f * hov[HLOB + 160 + i])), ctxt(F[i], r.x + r.width / 2, r.y + 10 * U, 21, f == i ? WHITE : C_MUTED);
        if (over && LPRESS) f = i, scroll = 0, ui(FX_TICK);
        x += r.width + 8 * U;
    }
    inv_grid((Rectangle){40 * U, 156 * U, W - 80 * U, H - 180 * U}, (int[]){-1, 1, 0, 3, 2, 4}[f], -1, &scroll);
}
static void inventory_screen(int W, int H) {
    int menu = invReturn == MENU, back;
    bigC = -1;
    if (VAL) DrawRectangleGradientV(0, 0, W, H, (Color){9, 34, 48, 200}, (Color){8, 20, 32, 235});
    if (VAL) collection(W, H); else if (invPg) cs_inventory(W, H); else cs_loadout(W, H);
    back = IsKeyPressed(KEY_ESCAPE);
    if (menu) nav_bar(W, H, invPg && !VAL ? PG_INV : PG_LOAD);
    else back |= button(96, "Back", 40 * U, 20 * U, 180 * U, 0);
    if (!back || state != INVENTORY) return;
    if (VAL && selC >= 0) selC = -1; else inv_leave();
}
