// Valorant style: what tells one agent from the next. Hair, hood, visor, cape, pack, shoulder plates, holster, on the bones of the soldier (bind pose in meters, facing +z, left is +x). Included by main.c
// Skipped: cloth that swings, meshes of their own; everything here is boxes, balls and rods inside the body's hit zones or flat on them
#define KIT(fit) (((fit) + 2 * ((fit) > 4)) % 5) // 0 visor, 1 pony tail, 2 hood and cape, 3 heavy, 4 cap
static const Color KIT_GLOW[10] = {{64, 236, 220, 255}, {255, 214, 92, 255}, {120, 255, 190, 255}, {92, 176, 255, 255}, {255, 160, 92, 255}, {255, 84, 72, 255}, {255, 190, 60, 255}, {255, 110, 60, 255}, {236, 84, 190, 255}, {255, 70, 110, 255}};
static const Color KIT_HAIR[10] = {{40, 42, 52, 255}, {232, 206, 150, 255}, {70, 48, 40, 255}, {34, 34, 40, 255}, {150, 80, 52, 255}, {60, 34, 36, 255}, {40, 34, 48, 255}, {226, 226, 232, 255}, {180, 52, 66, 255}, {48, 40, 38, 255}};
static void tilted(Vector3 c, Vector3 s, float ax, float az, Color k) { rlPushMatrix(), rlTranslatef(c.x, c.y, c.z), rlRotatef(az, 0, 0, 1), rlRotatef(ax, 1, 0, 0), box((Vector3){0}, s, k), rlPopMatrix(); }
static void draw_kit(const Color *f, float flash, int near_) { // f: top, trousers, vest. near_: close enough to see the small things
    int id = Clamp(fitI, 0, 9), k = KIT(id), m = id > 4 ? -1 : 1; // m: which side the single things are on
#define TINT(c, b) ColorLerp(ColorBrightness(c, b), WHITE, flash)
    Color v = TINT(f[2], 0.1f), d = TINT(f[1], -0.35f), p = TINT(f[1], 0.12f), hair = TINT(KIT_HAIR[id], 0), gl = KIT_GLOW[id], me = TINT(((Color){78, 82, 92, 255}), 0);
    set_nrm(0), set_rough(0.7f), set_em(0);
    on_bone("DEF-head");
    if (k == 0) { // a visor right across, an aerial
        blob(0, 1.655f, 0.03f, 0.098f, 0.05f, 0.112f, me), caps((Vector3){m * 0.1f, 1.68f, -0.04f}, (Vector3){m * 0.115f, 1.83f, -0.07f}, 0.004f, me);
        set_em(0.8f), set_rough(0.2f), blob(0, 1.655f, 0.05f, 0.09f, 0.027f, 0.105f, gl), set_em(0), set_rough(0.7f);
    } else if (k == 1) { // hair, a tail that hangs down the back, a band
        blob(0, 1.675f, -0.022f, 0.092f, 0.088f, 0.104f, hair), blob(m * 0.035f, 1.722f, 0.05f, 0.062f, 0.034f, 0.05f, hair), blob(-m * 0.05f, 1.7f, 0.055f, 0.04f, 0.045f, 0.04f, hair), blob(0, 1.722f, -0.1f, 0.036f, 0.036f, 0.034f, gl);
        caps((Vector3){0, 1.72f, -0.115f}, (Vector3){0, 1.64f, -0.165f}, 0.034f, hair), caps((Vector3){0, 1.64f, -0.165f}, (Vector3){0, 1.53f, -0.165f}, 0.028f, hair), caps((Vector3){0, 1.53f, -0.165f}, (Vector3){m * 0.015f, 1.43f, -0.145f}, 0.016f, hair);
    } else if (k == 2) { // a hood, two lit eyes in its shade
        blob(0, 1.668f, -0.025f, 0.112f, 0.118f, 0.122f, v), blob(0, 1.6f, -0.05f, 0.12f, 0.075f, 0.105f, v), blob(0, 1.65f, 0.052f, 0.078f, 0.076f, 0.06f, TINT(((Color){26, 26, 34, 255}), 0));
        set_em(0.9f);
        for (int s = -1; s <= 1; s += 2) tilted((Vector3){s * 0.032f, 1.66f, 0.108f}, (Vector3){0.03f, 0.009f, 0.01f}, 0, s * 14, gl);
        set_em(0);
    } else if (k == 3) { // a jaw guard with filters, lamps on the helmet
        blob(0, 1.592f, 0.055f, 0.068f, 0.048f, 0.066f, me);
        for (int s = -1; s <= 1; s += 2) caps((Vector3){s * 0.045f, 1.585f, 0.085f}, (Vector3){s * 0.075f, 1.575f, 0.115f}, 0.021f, d), set_em(0.7f), ball((Vector3){s * 0.083f, 1.735f, 0.085f}, 0.013f, gl), set_em(0);
    } else { // a cap turned the right way round, goggles pushed up
        blob(0, 1.7f, -0.012f, 0.1f, 0.062f, 0.112f, v), tilted((Vector3){0, 1.69f, 0.13f}, (Vector3){0.13f, 0.012f, 0.1f}, 20, 0, v), blob(0, 1.635f, -0.05f, 0.088f, 0.07f, 0.075f, hair), ball((Vector3){0, 1.762f, -0.012f}, 0.01f, d);
        caps((Vector3){-0.1f, 1.735f, 0.02f}, (Vector3){0.1f, 1.735f, 0.02f}, 0.014f, d), set_rough(0.15f);
        for (int s = -1; s <= 1; s += 2) blob(s * 0.038f, 1.738f, 0.082f, 0.034f, 0.024f, 0.02f, gl);
        set_rough(0.7f);
    }
    rlPopMatrix();
    on_bone("DEF-spine.003");
    if (k == 2) for (int i = 0; i < 5; i++) tilted((Vector3){(i - 2) * 0.078f, 1.2f - 0.02f * (i & 1), -0.14f - 0.008f * (i & 1)}, (Vector3){0.084f, 0.56f, 0.012f}, 2, (i - 2) * 2.5f, i & 1 ? v : TINT(f[2], -0.12f)); // a cape in five strips
    else if (k == 3) { // a pack with two bottles
        box((Vector3){0, 1.3f, -0.165f}, (Vector3){0.26f, 0.32f, 0.11f}, d);
        for (int s = -1; s <= 1; s += 2) caps((Vector3){s * 0.085f, 1.2f, -0.235f}, (Vector3){s * 0.085f, 1.42f, -0.235f}, 0.045f, me), set_em(0.7f), caps((Vector3){s * 0.085f, 1.3f, -0.24f}, (Vector3){s * 0.085f, 1.32f, -0.24f}, 0.047f, gl), set_em(0);
        for (int s = -1; s <= 1; s += 2) caps((Vector3){s * 0.12f, 1.5f, -0.03f}, (Vector3){s * 0.05f, 1.52f, 0.07f}, 0.026f, me); // collar
    } else { // a flat pack with a lit line
        box((Vector3){0, 1.33f, -0.14f}, (Vector3){0.2f, 0.24f, 0.07f}, k ? p : d), box((Vector3){0, 1.42f, -0.145f}, (Vector3){0.21f, 0.05f, 0.08f}, v), set_em(0.7f), box((Vector3){0, 1.33f, -0.177f}, (Vector3){0.012f, 0.13f, 0.006f}, gl), set_em(0);
        if (k == 1) for (int i = 0; i < 6; i++) { float a = i * PI / 3; caps((Vector3){0.085f * sinf(a), 1.5f, 0.085f * cosf(a)}, (Vector3){0.085f * sinf(a + PI / 3), 1.495f, 0.085f * cosf(a + PI / 3)}, 0.03f, gl); } // scarf
    }
    if (near_) set_em(0.7f), box((Vector3){m * 0.1f, 1.41f, 0.165f}, (Vector3){0.05f, 0.012f, 0.012f}, gl), set_em(0), box((Vector3){-m * 0.11f, 1.42f, 0.15f}, (Vector3){0.045f, 0.09f, 0.035f}, d), caps((Vector3){-m * 0.125f, 1.46f, 0.15f}, (Vector3){-m * 0.13f, 1.56f, 0.13f}, 0.0035f, d); // unit light, radio
    rlPopMatrix();
    for (int s = -1; s <= 1; s += 2) {
        if (k == 0 || k == 3 || (k == 4 && s == m)) { // shoulder plates, two layers
            on_bone(s > 0 ? "DEF-upper_arm.L" : "DEF-upper_arm.R");
            blob(s * 0.225f, 1.462f, -0.03f, 0.082f, 0.05f, 0.078f, v), blob(s * 0.275f, 1.45f, -0.03f, 0.06f, 0.05f, 0.07f, k == 3 ? me : TINT(f[2], -0.15f));
            if (near_) set_em(0.6f), box((Vector3){s * 0.25f, 1.507f, -0.03f}, (Vector3){0.045f, 0.012f, 0.012f}, gl), set_em(0);
            rlPopMatrix();
        }
        on_bone(s > 0 ? "DEF-forearm.L" : "DEF-forearm.R"); // elbow, and a bracer with a screen on one arm
        blob(s * 0.47f, 1.425f, -0.065f, 0.05f, 0.042f, 0.04f, d);
        if (s == m) caps((Vector3){s * 0.58f, 1.42f, -0.045f}, (Vector3){s * 0.66f, 1.42f, -0.045f}, 0.045f, me), set_em(0.5f), box((Vector3){s * 0.62f, 1.466f, -0.045f}, (Vector3){0.06f, 0.008f, 0.036f}, gl), set_em(0);
        rlPopMatrix();
        on_bone(s > 0 ? "DEF-shin.L" : "DEF-shin.R"); // knee pad, shin guard
        blob(s * 0.089f, 0.5f, 0.045f, 0.056f, 0.072f, 0.045f, v);
        if (near_) blob(s * 0.089f, 0.37f, 0.035f, 0.048f, 0.095f, 0.045f, d);
        rlPopMatrix();
        on_bone(s > 0 ? "DEF-thigh.L" : "DEF-thigh.R");
        if (s != m) box((Vector3){s * 0.168f, 0.79f, 0}, (Vector3){0.03f, 0.17f, 0.075f}, d), box((Vector3){s * 0.176f, 0.9f, -0.005f}, (Vector3){0.028f, 0.08f, 0.045f}, me); // holster with the sidearm
        else box((Vector3){s * 0.165f, 0.83f, 0}, (Vector3){0.045f, 0.12f, 0.11f}, p), box((Vector3){s * 0.168f, 0.875f, 0}, (Vector3){0.05f, 0.035f, 0.115f}, d); // pouch
        if (near_) for (int e = 0; e < 2; e++) blob(s * 0.1f, 0.84f - 0.08f * e, 0, 0.09f, 0.011f, 0.092f, d); // its straps
        rlPopMatrix();
    }
    on_bone("DEF-hips");
    blob(0, 0.985f, -0.01f, 0.178f, 0.03f, 0.135f, d), box((Vector3){0, 0.985f, 0.125f}, (Vector3){0.05f, 0.04f, 0.02f}, me);
    if (near_) for (int i = 0; i < 3; i++) box((Vector3){(i - 1) * 0.085f, 0.965f, -0.15f}, (Vector3){0.07f, 0.08f, 0.045f}, i & 1 ? d : p);
    rlPopMatrix(), set_rough(0.6f);
#undef TINT
}
