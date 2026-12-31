// What makes a map look lived in: wells, kiosks, boats and rocks in the place of plain boxes, crates and containers with their fittings, paving, flags, lanterns, snow. Only drawn; the box behind each stays the solid thing. Included by paint.h
#define UPV ((Vector3){0, 1, 0})
static void lump(int k, Vector3 c, float rx, float rz, float h, int n, float q) { // rounded block on c that fills a box 2 rx by 2 rz; q: how much it shrinks towards the top
    static const float Y[5] = {-0.05f, 0.35f, 0.7f, 0.92f, 1}, R[5] = {1, 0.97f, 0.86f, 0.62f, 0.3f};
    float j[24];
    for (int i = 0; i < n; i++) j[i] = vr(0.88f, 1.04f);
    for (int l = 0; l < 5; l++) for (int i = 0; i < n; i++) {
        Vector3 p[4];
        for (int e = 0; e < 4; e++) { // e: this corner or the next, this ring or the one above
            int a = (i + (e == 1 || e == 2)) % n, r = l + (e > 1);
            float t = a * 2 * PI / n, x = cosf(t), z = sinf(t), m = powf(powf(fabsf(x), 5) + powf(fabsf(z), 5), -0.2f) * j[a] * (r > 4 ? 0 : 1 - (1 - R[r]) * q); // nearly a box from above
            p[e] = (Vector3){c.x + x * m * rx, c.y + (r > 4 ? 1.01f : Y[r]) * h * (r && r < 4 ? 0.8f + 0.2f * j[(a + r * 3) % n] : 1), c.z + z * m * rz};
        }
        vt_face(k, p[0], p[1], p[2], p[3], Vector3Add(Vector3Subtract(Vector3Lerp(p[0], p[1], 0.5f), c), (Vector3){0, h * (l > 2 ? 3 : 0.2f), 0}), 0);
    }
}
static void disc(int k, Vector3 c, Vector3 n, float r, float d) { // round plate on a wall that looks along n
    Vector3 s = Vector3Normalize(Vector3CrossProduct(UPV, n)), o = Vector3Add(c, Vector3Scale(n, d));
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6;
        Vector3 u = Vector3Add(Vector3Scale(s, cosf(a) * r), (Vector3){0, sinf(a) * r, 0}), v = Vector3Add(Vector3Scale(s, cosf(b) * r), (Vector3){0, sinf(b) * r, 0});
        vt_face(k, o, Vector3Add(o, u), Vector3Add(o, v), o, n, 1), vt_face(k, Vector3Add(c, u), Vector3Add(o, u), Vector3Add(o, v), Vector3Add(c, v), u, 0);
    }
}
static void shape(const Blk *b) {
    float h = b->s.y, x = b->s.x / 2, z = b->s.z / 2, r = fminf(x, z);
    Vector3 c = {b->c.x, b->c.y - h / 2, b->c.z};
#define P_(k, y, r0, r1, t, n, a) prism(k, AT(0, y, 0), r0, r1, t, n, a)
    switch (b->sh) {
    case SH_WELL: P_(T_STONE, 0, r, r, h * 0.16f, 16, 0), P_(T_STONE, h * 0.16f, r * 0.8f, r * 0.72f, h * 0.66f, 16, 0), P_(T_STONE, h * 0.82f, r * 0.92f, r * 0.92f, h * 0.17f, 16, 0), P_(T_UNDER, h * 0.985f, r * 0.66f, r * 0.66f, 0.02f, 16, 0); break;
    case SH_KIOSK: { // eight sides of painted boards under a tin roof
        float a0 = PI / 8, R = r / cosf(a0);
        P_(T_STONE, 0, R, R, h * 0.07f, 8, a0), P_(T_UNDER, h * 0.07f, R * 0.93f, R * 0.93f, h * 0.68f, 8, a0), P_(T_BRACE, h * 0.75f, R * 1.1f, R * 1.1f, h * 0.045f, 8, a0), P_(T_ROOF, h * 0.795f, R * 1.08f, R * 0.12f, h * 0.17f, 8, a0), beam(T_BRACE, AT(0, h * 0.96f, 0), AT(0, h * 1.07f, 0), 0.08f);
        for (int i = 0; i < 8; i++) {
            float a = i * PI / 4, e = a0 + a, d = R * 0.93f * cosf(a0);
            Vector3 n = {cosf(a), 0, sinf(a)}, s = {-n.z, 0, n.x}, m = AT(n.x * d, 0, n.z * d);
            beam(T_BRACE, AT(cosf(e) * R * 0.93f, h * 0.07f, sinf(e) * R * 0.93f), AT(cosf(e) * R * 0.93f, h * 0.75f, sinf(e) * R * 0.93f), 0.13f);
            for (int k = 0; k < 2; k++) vt_bar(T_BRACE, Vector3Add(Vector3Add(m, Vector3Scale(s, -d * 0.4f)), (Vector3){0, h * (0.3f + 0.4f * k), 0}), Vector3Add(Vector3Add(m, Vector3Scale(s, d * 0.4f)), (Vector3){0, h * (0.3f + 0.4f * k), 0}), n, 0.1f, 0.05f);
            if (i & 1) vt_bar(T_PANE, Vector3Add(m, (Vector3){0, h * 0.34f, 0}), Vector3Add(m, (Vector3){0, h * 0.66f, 0}), n, d * 0.62f, 0.02f), vt_bar(T_BRACE, Vector3Add(m, (Vector3){0, h * 0.34f, 0}), Vector3Add(m, (Vector3){0, h * 0.66f, 0}), n, 0.05f, 0.04f);
        }
    } break;
    case SH_BASIN: { float a0 = PI / 8, R = r / cosf(a0); P_(T_STONE, 0, R, R, h * 0.35f, 8, a0), P_(T_AWN, h * 0.35f, R * 0.96f, R * 0.96f, h * 0.45f, 8, a0), P_(T_STONE, h * 0.8f, R, R, h * 0.2f, 8, a0), P_(T_PANE, h * 0.99f, R * 0.86f, R * 0.86f, 0.02f, 8, a0); } break;
    case SH_STAR: for (int i = 0; i < 2; i++) { float R = r * (i ? 1 : 0.98f); P_(T_AWN, 0, R, R, h * 0.82f - 0.01f * i, 4, i * SQ), P_(T_STONE, h * 0.82f, R * 1.05f, R * 1.05f, h * 0.18f - 0.01f * i, 4, i * SQ); } break;
    case SH_BOAT: { // bow to the defenders' side: ribs of a hull along z, a bench and a tarpaulin
        static const float W[7] = {0.02f, 0.45f, 0.78f, 0.96f, 1, 0.97f, 0.88f};
        for (int i = 0; i < 6; i++) for (int s = -1; s <= 1; s += 2) {
            float z0 = -z + i * z / 3, z1 = z0 + z / 3, w0 = W[i] * x * s, w1 = W[i + 1] * x * s, u0 = h + (i < 2 ? (2 - i) * 0.13f : 0), u1 = h + (i < 1 ? 0.13f : 0);
            Vector3 o = {s, -0.2f, i < 2 ? -0.8f : 0};
            vt_face(T_AWN, AT(w0 * 0.6f, 0, z0 * 0.94f), AT(w1 * 0.6f, 0, z1 * 0.94f), AT(w1, u1 - 0.3f, z1), AT(w0, u0 - 0.3f, z0), o, 0), vt_face(T_SIGN, AT(w0, u0 - 0.3f, z0), AT(w1, u1 - 0.3f, z1), AT(w1, u1, z1), AT(w0, u0, z0), o, 0);
            vt_face(T_UNDER, AT(0, u0 - 0.06f, z0), AT(0, u1 - 0.06f, z1), AT(w1, u1 - 0.01f, z1), AT(w0, u0 - 0.01f, z0), UPV, 0), beam(T_UNDER, AT(w0, u0, z0), AT(w1, u1, z1), 0.1f);
        }
        vt_face(T_AWN, AT(-x * 0.55f, 0, z * 0.94f), AT(x * 0.55f, 0, z * 0.94f), AT(x * 0.88f, h, z), AT(-x * 0.88f, h, z), (Vector3){0, 0, 1}, 0);
        for (int s = -1; s <= 1; s += 2) vt_face(T_AWN1, AT(0, h + 0.3f, -z * 0.2f), AT(0, h + 0.3f, z * 0.6f), AT(s * x * 0.94f, h, z * 0.6f), AT(s * x * 0.94f, h, -z * 0.2f), (Vector3){s, 2, 0}, 0);
        for (int s = -1; s <= 1; s += 2) vt_face(T_AWN1, AT(0, h + 0.3f, z * (0.2f + 0.4f * s)), AT(x * 0.94f, h, z * (0.2f + 0.4f * s)), AT(-x * 0.94f, h, z * (0.2f + 0.4f * s)), AT(0, h + 0.3f, z * (0.2f + 0.4f * s)), (Vector3){0, 0, s}, 0);
    } break;
    case SH_ROCK:
        lump(T_STONE, c, x, z, h, 13, 0.45f);
        if (S.siteMap == 18) lump(T_SALT, AT(0, h * 0.9f, 0), x * 0.7f, z * 0.7f, h * 0.13f, 11, 0.8f);
        else for (int i = 0; i < 3; i++) bush(AT(vr(-0.5f, 0.5f) * x, h, vr(-0.5f, 0.5f) * z), vr(0.4f, 0.8f), 0.25f, 40, 0.4f);
        break;
    case SH_SAND: lump(T_STONE, c, x, z, h, 13, 0.7f); break;
    }
#undef P_
}
#define RADIANITE(b, i) (PALT && (b)->k == MB_CRATE && (b)->s.y < 4 && !(b)->sh && (i) * 7 % 5 < 2) // the glowing crates of the Valorant palettes
static void crate_side(float L, float bot, int rad) { // one side of a crate: fields about 1.8 m wide between posts
    float H = dtB->s.y;
    int nu = (int)fmaxf(1, roundf(L / 1.8f)), nv = (int)fmaxf(1, roundf(H / 2.4f)), mt = rad || !PALT ? T_BRACE : T_WOOD;
    Vector3 n = dt_out();
    float w = L / nu, h = H / nv;
    for (float y = 0.36f; !rad && y < H - 0.1f; y += 0.36f) vt_bar(T_UNDER, DP(-L / 2, bot + y, 0), DP(L / 2, bot + y, 0), n, 0.025f, 0.003f); // gaps between the planks
    for (int u = 0; u < nu; u++) for (int v = 0; v < nv; v++) {
        float a0 = u * w - L / 2, y0 = bot + v * h, e = (u + v) % 2;
        if (rad) { // a grey plate over the lower half, a lattice in the glowing one
            Vector3 k = DP(a0 + (e ? 0 : w), y0, 0.03f), p = DP(a0, y0 + (e ? h : 0), 0.03f), q = DP(a0 + w, y0 + (e ? 0 : h), 0.03f), g = DP(a0 + (e ? w : 0), y0 + h, 0);
            vt_face(T_STONE, p, q, k, k, n, 0);
            for (int j = 1; j < 4; j++) {
                float t = j / 4.0f;
                Vector3 p0 = DP(a0, y0 + (e ? h : 0), 0), q0 = DP(a0 + w, y0 + (e ? 0 : h), 0), m = Vector3Lerp(p0, q0, t);
                vt_bar(T_BRACE, Vector3Lerp(g, p0, t), Vector3Lerp(g, q0, t), n, 0.022f, 0.012f), vt_bar(T_BRACE, m, Vector3Lerp(t < 0.5f ? p0 : q0, g, t < 0.5f ? 2 * t : 2 - 2 * t), n, 0.022f, 0.012f);
            }
        }
        vt_bar(mt, DP(a0, y0 + (e ? h : 0), 0), DP(a0 + w, y0 + (e ? 0 : h), 0), n, rad ? 0.1f : 0.16f, 0.045f);
        if (u) vt_bar(mt, DP(a0, y0, 0), DP(a0, y0 + h, 0), n, 0.15f, 0.06f);
        if (v) vt_bar(mt, DP(a0, y0, 0), DP(a0 + w, y0, 0), n, 0.15f, 0.06f);
    }
    for (int s = 0; s < 4; s++) vg_put(G_METAL, dt_box((s & 1 ? 1 : -1) * (L / 2 - 0.12f), bot + (s & 2 ? H - 0.12f : 0.12f), 0.34f, 0.34f, 0.04f, 0.09f)); // fittings at the corners
}
static void container_side(float L, float O, float bot) { // the short sides are doors with their rods, the long ones carry a mark
    float H = dtB->s.y;
    Vector3 n = dt_out();
    if (H < 2.2f || L < 1.6f) return;
    if (L <= O * 0.75f && L < 5) {
        vt_bar(T_BRACE, DP(0, bot + 0.1f, 0), DP(0, bot + H - 0.1f, 0), n, 0.05f, 0.02f);
        for (int s = 0; s < 4; s++) {
            float a = (s - 1.5f) * L * 0.21f;
            vt_bar(T_SIGN, DP(a, bot + 0.12f, 0.03f), DP(a, bot + H - 0.12f, 0.03f), n, 0.055f, 0.05f);
            for (int k = 0; k < 3; k++) vg_put(G_METAL, dt_box(a, bot + H * (0.12f + 0.38f * k), 0.17f, 0.1f, 0, 0.09f));
            vg_put(G_METAL, dt_box(a + (s & 1 ? -0.16f : 0.16f), bot + H * 0.42f, 0.34f, 0.06f, 0.07f, 0.1f));
        }
        for (int k = 0; k < 6; k++) vt_bar(k & 1 ? T_BRACE : T_AWN1, DP(-L * 0.42f + k * 0.17f, bot + H - 0.42f, 0), DP(-L * 0.42f + k * 0.17f + 0.1f, bot + H - 0.22f, 0), n, 0.15f, 0.012f); // warning stripes
    } else if (L > 4) {
        float a = vr(-0.25f, 0.25f) * L, y = bot + H * 0.62f;
        vt_bar(T_SIGN, DP(a, y - 0.45f, 0.02f), DP(a + 0.5f, y + 0.3f, 0.02f), n, 0.2f, 0.01f), vt_bar(T_SIGN, DP(a + 0.5f, y + 0.3f, 0.02f), DP(a + 1, y - 0.45f, 0.02f), n, 0.2f, 0.01f), vt_bar(T_SIGN, DP(a + 0.3f, y - 0.2f, 0.02f), DP(a + 0.7f, y - 0.2f, 0.02f), n, 0.13f, 0.01f);
        for (int k = 0; k < 2; k++) vt_bar(T_SIGN, DP(a + 1.3f, y + 0.12f - 0.34f * k, 0.02f), DP(a + 2.6f - 0.5f * k, y + 0.12f - 0.34f * k, 0.02f), n, 0.17f, 0.01f);
    }
    for (int s = 0; s < 4; s++) vg_put(G_METAL, dt_box((s & 1 ? 1 : -1) * (L / 2 - 0.1f), bot + (s & 2 ? H - 0.1f : 0.1f), 0.24f, 0.24f, 0, 0.1f)); // corner castings
}
static void snow_lip(float L, float top) { // hangs over the edge in uneven tongues
    Vector3 n = dt_out(), p[4] = {0}, q[4];
    int m = (int)(L / 0.45f) + 1;
    for (int i = 0; i <= m; i++) {
        float a = (i / (float)m - 0.5f) * (L + 0.1f), d = vr(0.08f, 0.38f), t = top + vr(0.1f, 0.16f);
        q[0] = DP(a, t, -0.3f), q[1] = DP(a, t - 0.02f, 0.05f), q[2] = DP(a, top - 0.05f, 0.14f), q[3] = DP(a, top - d, 0.03f);
        for (int k = 0; i && k < 3; k++) vt_face(T_SALT, p[k], q[k], q[k + 1], p[k + 1], k ? Vector3Add(n, (Vector3){0, 0.5f, 0}) : UPV, 0);
        memcpy(p, q, sizeof p);
    }
}
static void hang(Vector3 a, Vector3 b, float sag, int kind) { // things on the wire from a to b: 1 flags, 2 washing, 3 lanterns
    Vector3 d = Vector3Subtract(b, a);
    float l = Vector3Length(d), gap = (float[]){0, 0.5f, 1.15f, 1.9f}[kind];
    d = Vector3Normalize((Vector3){d.x, 0, d.z});
    Vector3 n = {-d.z, 0, d.x};
    static const int C[5] = {T_AWN, T_SIGN, T_LEAF1, T_SIGN1, T_AWN1};
    for (float s = gap; s < l - gap * 0.6f; s += gap) {
        float t = s / l, w = kind == 1 ? 0.17f : vr(0.25f, 0.4f), h = kind == 1 ? 0.42f : vr(0.6f, 1), sw = vr(-0.12f, 0.12f);
        Vector3 p = Vector3Lerp(a, b, t);
        p.y -= sag * 4 * t * (1 - t);
        int k = C[(int)vr(0, 4.99f)];
        if (kind == 3) { prism(T_AWN, (Vector3){p.x, p.y - 0.75f, p.z}, 0.16f, 0.3f, 0.2f, 10, 0), prism(T_AWN, (Vector3){p.x, p.y - 0.55f, p.z}, 0.3f, 0.3f, 0.2f, 10, 0), prism(T_AWN, (Vector3){p.x, p.y - 0.35f, p.z}, 0.3f, 0.14f, 0.18f, 10, 0), beam(T_SIGN1, (Vector3){p.x, p.y - 0.95f, p.z}, p, 0.05f); continue; }
        Vector3 q[4] = {Vector3Subtract(p, Vector3Scale(d, w)), Vector3Add(p, Vector3Scale(d, w)), Vector3Add(Vector3Add(p, Vector3Scale(d, w * 0.92f)), Vector3Scale(n, sw)), Vector3Add(Vector3Subtract(p, Vector3Scale(d, w * 0.92f)), Vector3Scale(n, sw))};
        q[2].y -= h, q[3].y -= h * (kind == 1 ? 1 : vr(0.9f, 1));
        for (int e = -1; e <= 1; e += 2) vt_face(k, q[0], q[1], q[2], q[3], Vector3Scale(n, (float)e), 0);
    }
}
static int hang_kind(void) { return S.siteMap == 6 || S.siteMap == 14 ? 1 : S.siteMap == 15 || S.siteMap == 3 || S.siteMap == 16 || S.siteMap == 9 ? 2 : S.siteMap == 4 ? 3 : 0; }
static void blossom(Vector3 c, float r) { // a lotus of light
    for (int l = 0; l < 2; l++) for (int i = 0; i < 7; i++) {
        float a = (i + 0.5f * l) * 2 * PI / 7, o = l ? 0.45f : 0.95f, u = l ? 1.15f : 0.75f, w = 0.42f * r;
        Vector3 t = {cosf(a), 0, sinf(a)}, s = {-t.z * w, 0, t.x * w}, m = AT(t.x * r * o * 0.8f, r * u * 0.45f, t.z * r * o * 0.8f), e = AT(t.x * r * o, r * u, t.z * r * o);
        for (int k = -1; k <= 1; k += 2) vt_face(T_CRYST, c, Vector3Add(m, s), e, Vector3Subtract(m, s), (Vector3){t.x * k, 0.4f, t.z * k}, 0);
    }
}
static void wall_deco(int i, float L, float bot, float top, int seen) { // what the walls of each map carry
    int m = S.siteMap, foot = bot < 0.1f;
    Vector3 n = dt_out();
    if ((m == 15 || m == 5 || m == 16 || m == 3) && foot && top > 5) for (int s = -1; s <= 1; s += 2) { // hewn stones at the corners of a house
        if (!open_at(DP(s * (L / 2 + 0.3f), 2, 0.3f)) || !open_at(DP(s * (L / 2 - 0.4f), 2, 0.3f))) continue;
        for (int k = 0; k * 0.5f + 0.5f < fminf(top, 7.5f); k++) { float w = k & 1 ? 0.42f : 0.7f; vg_put(G_STONE, dt_box(s * (L / 2 - w / 2 + 0.05f), 0.25f + k * 0.5f, w, 0.46f, 0, 0.055f)); }
    }
    if (!seen) return;
    if ((m == 18 || m == 13) && top > 5) snow_lip(L, top);
    if (m == 18 && L > 3 && foot) { // steel panels: seams, a strip of light, a vent
        for (float a = 1.6f - L / 2; a < L / 2 - 0.4f; a += 2.4f) vg_put(G_DARK, dt_box(a, 3.4f, 0.05f, 4, 0, 0.02f));
        if (vr(0, 1) < 0.4f) vg_put(G_DARK, dt_box(0, 4.9f, fminf(L * 0.7f, 5), 0.3f, 0, 0.08f)), vg_put(G_LIT, dt_box(0, 4.9f, fminf(L * 0.7f, 5) - 0.2f, 0.14f, 0.08f, 0.1f));
    }
    if (m == 6 && L > 3 && top > 6 && vr(0, 1) < 0.5f) for (int k = 0; k < 2; k++) { float a = (k - 0.5f) * 1.7f; if (dt_free(a, 4.4f, 1, 1)) disc(T_GOLD, DP(a, 4.4f, 0), n, 0.42f, 0.05f), disc(T_GOLD, DP(a, 4.4f, 0.05f), n, 0.2f, 0.05f); }
    if (m == 16 && L > 3) { // a frieze of tiles, a carpet hung out to air
        for (float a = 0.35f - L / 2; a < L / 2 - 0.2f; a += 0.7f) for (int k = 0; k < 2; k++) { float r = k ? 0.1f : 0.22f, d = 0.012f + 0.01f * k; vt_face(k ? T_SIGN : T_AWN, DP(a - r, 1.8f, d), DP(a, 1.8f - r, d), DP(a + r, 1.8f, d), DP(a, 1.8f + r, d), n, 0); }
        float a = vr(-0.3f, 0.3f) * L;
        if (vr(0, 1) < 0.4f && dt_free(a, 3.2f, 1.6f, 2)) for (int k = 0; k < 5; k++) vt_bar(k & 1 ? T_SIGN : k == 2 ? T_AWN1 : T_SIGN1, DP(a, 2.35f + k * 0.4f, 0), DP(a, 2.75f + k * 0.4f, 0), n, 1.3f, 0.035f);
    }
    if (m == 17 && L > 2.6f && foot) for (int k = 0, nb = (int)(L / 2.6f); k < nb; k++) { // carved panels; blossoms up on the edge
        float a = (k + 0.5f) * L / nb - L / 2;
        if (!dt_free(a, 3, 1.7f, 2) || vr(0, 1) < 0.4f) continue;
        for (int s = -1; s <= 1; s += 2) vg_put(G_STONE, dt_box(a + s * 0.85f, 3, 0.16f, 2, 0, 0.08f)), vg_put(G_STONE, dt_box(a, 3 + s * 0.95f, 1.86f, 0.16f, 0, 0.1f));
        for (int s = -2; s <= 2; s++) vt_bar(T_STONE, DP(a, 2.3f, 0), DP(a + s * 0.27f, 3.6f - 0.16f * s * s, 0), n, 0.2f, 0.05f - 0.008f * abs(s));
        if (vr(0, 1) < 0.35f) blossom(DP(a, top + 0.1f, -0.1f), vr(0.5f, 1));
    }
    if (m == 5 && top > 6 && L > 2 && vr(0, 1) < 0.35f) { // the violet stone breaks out of the masonry
        float a = vr(-0.4f, 0.4f) * L;
        for (int k = 0; k < 4; k++) { Vector3 p = DP(a + (k - 1.5f) * 0.3f, top + vr(-0.4f, 0), 0), q = Vector3Add(p, Vector3Add(Vector3Scale(n, vr(0.2f, 0.7f)), (Vector3){vr(-0.3f, 0.3f), vr(0.5f, 1.3f), vr(-0.3f, 0.3f)})); beam(T_CRYST, p, q, vr(0.1f, 0.22f)); }
    }
    if (m == 4 && L > 3 && top > 6 && vr(0, 1) < 0.3f) { // a sign that stands out from the wall, lit strokes on both sides
        float a = vr(-0.35f, 0.35f) * L;
        if (dt_free(a, 5, 0.4f, 2.4f)) { vg_put(G_DARK, dt_box(a, 5, 0.18f, 2.4f, 0.15f, 0.95f)); for (int k = 0; k < 4; k++) vg_put(G_NEON, dt_box(a, 4.15f + k * 0.56f, 0.22f, 0.07f, 0.3f, 0.8f)), vg_put(G_NEON, dt_box(a, 4.35f + k * 0.56f, 0.22f, 0.28f, 0.3f + 0.12f * (k % 3), 0.37f + 0.12f * (k % 3))); }
    }
    if ((m == 15 || m == 16 || m == 6 || m == 3 || m == 9) && foot && L > 2.4f && vr(0, 1) < 0.35f) { // pots with something green, no higher than a knee
        float a = vr(-0.42f, 0.42f) * L;
        for (int k = 0; k < 2; k++) { Vector3 c = DP(a + k * 0.55f, 0, 0.26f); float r = vr(0.16f, 0.24f); if (!open_at(AT(0, 0.3f, 0)) || open_at(AT(0, -0.2f, 0))) break; prism(T_AWN, c, r * 0.7f, r, 0.34f, 10, 0), prism(T_UNDER, AT(0, 0.34f, 0), r * 0.9f, r * 0.9f, 0.01f, 10, 0), bush(AT(0, 0.5f, 0), r * 1.3f, 0.22f, 26, 0.2f); }
    }
}
static void paving(void) { // single slabs that have settled, drains, gravel: the ground is not one sheet
    const float g = 3.2f;
    int n = (int)(512 * MD->v->s / g), wood = MD->mFloor == MT_WOOD;
    for (int i = -n; i <= n; i++) for (int j = -n; j <= n; j++) {
        Vector3 c = {i * g + vr(-0.8f, 0.8f), 0, j * g + vr(-0.8f, 0.8f)};
        float r = vr(0, 1);
        if (r > 0.5f || out_at(c)) continue;
        c.y = floor_h(c.x, c.z);
        if (c.y > 14 || !open_at(AT(0, 0.6f, 0)) || !open_at(AT(0.9f, 0.1f, 0.9f)) || !open_at(AT(-0.9f, 0.1f, -0.9f)) || !open_at(AT(0.9f, 0.1f, -0.9f)) || !open_at(AT(-0.9f, 0.1f, 0.9f)) || open_at(AT(0.9f, -0.12f, 0.9f)) || open_at(AT(-0.9f, -0.12f, -0.9f)) || open_at(AT(0.9f, -0.12f, -0.9f)) || open_at(AT(-0.9f, -0.12f, 0.9f))) continue; // level ground only
        if (r < 0.03f && !wood) prism(T_BRACE, c, 0.42f, 0.42f, 0.018f, 14, 0), prism(T_STONE, c, 0.52f, 0.52f, 0.012f, 14, 0);
        else if (r < 0.24f && !wood) for (int k = 0; k < 4; k++) { if (vr(0, 1) < 0.35f) continue; Blk b = {AT((k & 1 ? 0.42f : -0.42f), 0.005f, (k & 2 ? 0.42f : -0.42f)), {vr(0.7f, 0.82f), 0.02f, vr(0.7f, 0.82f)}}; vg_put(k == (int)(r * 100) % 4 ? G_CAP : G_FOOT, b); }
        else if (S.siteMap != 18) for (int k = 0; k < 5; k++) { float s = vr(0.03f, 0.08f); Blk b = {AT(vr(-0.9f, 0.9f), s * 0.3f, vr(-0.9f, 0.9f)), {s, s * 0.6f, s * 1.3f}, 0, vr(0, 3)}; vg_put(G_FOOT, b); }
        else lump(T_SALT, c, vr(0.5f, 0.9f), vr(0.5f, 0.9f), 0.07f, 9, 1);
    }
}
