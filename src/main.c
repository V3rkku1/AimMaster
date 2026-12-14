// AimMaster - Gridshot FPS. C + raylib only.
// Skipped: asset loading at runtime (font embedded via .incbin, gun = shaded boxes, sounds synthesized), physics, ECS.
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void *glfwGetCurrentContext(void);
void glfwSetInputMode(void *window, int mode, int value);
int glfwRawMouseMotionSupported(void);

#ifdef _WIN32
#define RODATA ".section .rdata,\"dr\"\n"
#else
#define RODATA ".section .rodata\n"
#endif
__asm__(RODATA ".global font_ttf\nfont_ttf:\n.incbin \"assets/Rajdhani-Bold.ttf\"\n.global font_ttf_end\nfont_ttf_end:\n.byte 0\n.text\n");
extern const unsigned char font_ttf[], font_ttf_end[];

#define YAW_PER_COUNT 0.07f // Valorant: degrees per mouse count at sens 1.0
#define EYE 2.6f
#define WALL_D 10.0f
#define SPACING 1.6f
#define RADIUS 0.42f
#ifndef ROUND
#define ROUND 60.0f
#endif
#define VERSION "v1.2"

static const Color C_ACCENT = {0, 212, 255, 255}, C_TEXT = {235, 240, 248, 255}, C_MUTED = {140, 150, 168, 255},
                   C_GOLD = {255, 196, 70, 255}, C_RED = {255, 84, 104, 255};

typedef struct { float sens, fov, volume; int w, h, fullscreen, fps, best; } Settings;
static Settings S = {0.4f, 103, 60, 1920, 1440, 1, 0, 0};
static const char *SETTINGS_FILE = "settings.txt";

static void save_settings(void) {
    FILE *f = fopen(SETTINGS_FILE, "w");
    if (!f) return;
    fprintf(f, "valorant_sens=%g\nwidth=%d\nheight=%d\nfullscreen=%d\nfov=%g\nfps_cap=%d\nvolume=%g\nbest=%d\n",
            S.sens, S.w, S.h, S.fullscreen, S.fov, S.fps, S.volume, S.best);
    fclose(f);
}

static void load_settings(void) {
    FILE *f = fopen(SETTINGS_FILE, "r");
    if (f) {
        char k[32]; float v;
        while (fscanf(f, " %31[^=]=%f", k, &v) == 2) {
            if (!strcmp(k, "valorant_sens")) S.sens = v;
            else if (!strcmp(k, "width")) S.w = (int)v;
            else if (!strcmp(k, "height")) S.h = (int)v;
            else if (!strcmp(k, "fullscreen")) S.fullscreen = (int)v;
            else if (!strcmp(k, "fov")) S.fov = v;
            else if (!strcmp(k, "fps_cap")) S.fps = (int)v;
            else if (!strcmp(k, "volume")) S.volume = v;
            else if (!strcmp(k, "best")) S.best = (int)v;
        }
        fclose(f);
    }
    if (S.sens <= 0) S.sens = 0.4f;
    if (S.w < 640 || S.h < 480) S.w = 1920, S.h = 1440;
    S.fov = Clamp(S.fov, 60, 130);
    save_settings();
}

// ---------- math ----------
static Vector3 forward_dir(float yaw, float pitch) { // yaw + = right, pitch + = up, 0/0 looks -z
    float y = yaw * DEG2RAD, p = pitch * DEG2RAD;
    return (Vector3){sinf(y) * cosf(p), sinf(p), -cosf(y) * cosf(p)};
}

static int kill_points(float ttk, float acc) {
    // shortcut: Aim Lab's real Gridshot formula is not public; this approximates it (faster kills + accuracy = more points).
    return (int)roundf((100 + 200 * fmaxf(0, 1 - ttk)) * acc);
}

static Vector3 grid_pos(int i) { return (Vector3){(i % 3 - 1) * SPACING, EYE + (1 - i / 3) * SPACING, -WALL_D}; }

// ---------- sound synth ----------
static Sound make_sound(float secs, int kind) {
    int n = (int)(44100 * secs);
    short *d = MemAlloc(n * sizeof(short));
    float ph = 0, ph2 = 0;
    for (int i = 0; i < n; i++) {
        float t = i / 44100.0f, s = 0;
        if (kind == 0) { // gunshot: noise crack + falling thump
            float noise = (float)GetRandomValue(-1000, 1000) / 1000;
            ph += 2 * PI * (140 * expf(-t * 25) + 45) / 44100;
            s = noise * expf(-t * 38) * 0.8f + sinf(ph) * expf(-t * 18) * 0.9f;
        } else if (kind == 1) { // hit: two-tone chime
            ph += 2 * PI * 1568 / 44100, ph2 += 2 * PI * 2349 / 44100;
            s = (sinf(ph) + 0.6f * sinf(ph2) * (t > 0.03f)) * expf(-t * 22) * 0.4f;
        } else { // ui tick
            ph += 2 * PI * 1100 / 44100;
            s = sinf(ph) * expf(-t * 120) * 0.4f;
        }
        d[i] = (short)(Clamp(s, -1, 1) * 32000);
    }
    Wave w = {(unsigned)n, 44100, 16, 1, d};
    Sound snd = LoadSoundFromWave(w);
    UnloadWave(w);
    return snd;
}

// ---------- rendering ----------
static Model cube, sphere;
static Shader sh;
static int emLoc;
static const char *VS =
    "#version 330\nin vec3 vertexPosition; in vec3 vertexNormal;\n"
    "uniform mat4 mvp; uniform mat4 matModel; uniform mat4 matNormal;\nout vec3 n; out vec3 wp;\n"
    "void main(){ wp=vec3(matModel*vec4(vertexPosition,1.0)); n=normalize(vec3(matNormal*vec4(vertexNormal,0.0)));"
    " gl_Position=mvp*vec4(vertexPosition,1.0); }\n";
static const char *FS =
    "#version 330\nin vec3 n; in vec3 wp; uniform vec4 colDiffuse; uniform vec3 camPos; uniform float emissive; out vec4 o;\n"
    "void main(){ vec3 N=normalize(n); vec3 L=normalize(vec3(0.35,1.0,0.55)); vec3 V=normalize(camPos-wp);"
    " float d=max(dot(N,L),0.0); float s=pow(max(dot(reflect(-L,N),V),0.0),32.0);"
    " float rim=pow(1.0-max(dot(N,V),0.0),2.5);"
    " vec3 c=colDiffuse.rgb*(0.28+0.72*d)+vec3(0.45*s)+colDiffuse.rgb*rim*(0.2+emissive);"
    " c=mix(c,colDiffuse.rgb,emissive*0.6);"
    " float f=clamp((length(camPos-wp)-6.0)/28.0,0.0,0.7); c=mix(c,vec3(0.045,0.05,0.07),f);"  // distance fog
    " o=vec4(c,colDiffuse.a); }\n";

static void set_em(float e) { SetShaderValue(sh, emLoc, &e, SHADER_UNIFORM_FLOAT); }
static void box(Vector3 p, Vector3 size, Color c) { DrawModelEx(cube, p, (Vector3){0, 1, 0}, 0, size, c); }
static void ball(Vector3 p, float r, Color c) { DrawModelEx(sphere, p, (Vector3){0, 1, 0}, 0, (Vector3){r, r, r}, c); }

static void draw_room(void) {
    Color wall = {32, 36, 46, 255}, side = {26, 29, 38, 255}, line = {38, 43, 54, 255};
    set_em(0);
    box((Vector3){0, -0.05f, -5}, (Vector3){28, 0.1f, 26}, (Color){20, 22, 28, 255});
    box((Vector3){0, 10, -5}, (Vector3){28, 0.1f, 26}, (Color){16, 18, 23, 255});
    box((Vector3){0, 5, -WALL_D - 1}, (Vector3){28, 10, 0.2f}, wall);
    box((Vector3){-14, 5, -5}, (Vector3){0.2f, 10, 26}, side);
    box((Vector3){14, 5, -5}, (Vector3){0.2f, 10, 26}, side);
    box((Vector3){0, 5, 8}, (Vector3){28, 10, 0.2f}, side);
    float pw = SPACING * 3.4f;
    box((Vector3){0, EYE, -WALL_D - 0.88f}, (Vector3){pw, pw, 0.04f}, (Color){38, 43, 56, 255});
    for (int i = -13; i <= 13; i += 2) { // floor lines for depth
        box((Vector3){(float)i, 0.01f, -5}, (Vector3){0.03f, 0.01f, 26}, line);
        box((Vector3){0, 0.01f, -5 + i * 0.95f}, (Vector3){28, 0.01f, 0.03f}, line);
    }
    set_em(1); // neon strips
    Color neon = {0, 170, 220, 255};
    box((Vector3){0, EYE + pw / 2, -WALL_D - 0.85f}, (Vector3){pw, 0.03f, 0.03f}, neon);
    box((Vector3){0, EYE - pw / 2, -WALL_D - 0.85f}, (Vector3){pw, 0.03f, 0.03f}, neon);
    box((Vector3){-pw / 2, EYE, -WALL_D - 0.85f}, (Vector3){0.03f, pw, 0.03f}, neon);
    box((Vector3){pw / 2, EYE, -WALL_D - 0.85f}, (Vector3){0.03f, pw, 0.03f}, neon);
    box((Vector3){0, 0.04f, -WALL_D - 0.88f}, (Vector3){28, 0.05f, 0.05f}, neon);
    box((Vector3){-13.88f, 0.04f, -5}, (Vector3){0.05f, 0.05f, 26}, neon);
    box((Vector3){13.88f, 0.04f, -5}, (Vector3){0.05f, 0.05f, 26}, neon);
    set_em(0);
}

static void draw_gun(Vector3 pos, float yaw, float pitch, float kick, float t, int flash) {
    Color dark = {48, 52, 62, 255}, mid = {84, 90, 104, 255};
    float bob = sinf(t * 1.6f) * 0.004f;
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(-yaw, 0, 1, 0);
    rlRotatef(pitch, 1, 0, 0);
    rlTranslatef(0.2f, -0.2f + bob, -0.48f + kick * 0.04f);
    rlRotatef(kick * 9, 1, 0, 0);
    rlScalef(0.6f, 0.6f, 0.6f);
    box((Vector3){0, 0, 0}, (Vector3){0.075f, 0.09f, 0.42f}, mid);              // receiver
    box((Vector3){0, 0.015f, -0.32f}, (Vector3){0.035f, 0.035f, 0.24f}, dark);  // barrel
    box((Vector3){0, 0.015f, -0.25f}, (Vector3){0.06f, 0.06f, 0.1f}, dark);     // handguard
    box((Vector3){0, 0.085f, -0.17f}, (Vector3){0.015f, 0.03f, 0.015f}, dark);  // front sight
    box((Vector3){0, -0.1f, -0.08f}, (Vector3){0.045f, 0.12f, 0.07f}, dark);    // magazine
    box((Vector3){0, 0, 0.25f}, (Vector3){0.06f, 0.07f, 0.12f}, dark);          // stock
    rlPushMatrix();
    rlTranslatef(0, -0.1f, 0.12f);
    rlRotatef(-15, 1, 0, 0);
    box((Vector3){0, 0, 0}, (Vector3){0.055f, 0.14f, 0.07f}, dark);             // grip
    rlPopMatrix();
    set_em(0.7f);
    box((Vector3){0, 0.055f, -0.02f}, (Vector3){0.08f, 0.02f, 0.36f}, C_ACCENT);  // glowing top rail
    box((Vector3){0.039f, 0, 0.05f}, (Vector3){0.004f, 0.012f, 0.2f}, C_ACCENT);  // side light strip
    set_em(0);
    if (flash) DrawSphere((Vector3){0, 0.015f, -0.46f}, 0.02f + kick * 0.015f, (Color){255, 230, 150, 255}); // unlit flash
    rlPopMatrix();
}

// ---------- UI ----------
static float U; // UI scale (1080p = 1)
static Font F;
static Sound sTick;
static float hov[16];

static void txt(const char *s, float x, float y, float size, Color c) { DrawTextEx(F, s, (Vector2){x, y}, size * U, 1, c); }
static float tw(const char *s, float size) { return MeasureTextEx(F, s, size * U, 1).x; }
static void ctxt(const char *s, float cx, float y, float size, Color c) { txt(s, cx - tw(s, size) / 2, y, size, c); }

static void panel(Rectangle r, float alpha) {
    DrawRectangleRounded(r, 0.18f, 8, Fade((Color){10, 12, 18, 255}, alpha));
    DrawRectangleRoundedLinesEx(r, 0.18f, 8, 1.5f, Fade(WHITE, 0.08f));
}

static int button(int id, const char *label, float x, float y, float w, int primary) {
    Rectangle r = {x, y, w, 62 * U};
    int over = CheckCollisionPointRec(GetMousePosition(), r);
    hov[id] = Lerp(hov[id], (float)over, Clamp(GetFrameTime() * 14, 0, 1));
    float h = hov[id];
    Color fill = primary ? ColorLerp(Fade(C_ACCENT, 0.85f), C_ACCENT, h) : ColorLerp(Fade(WHITE, 0.06f), Fade(WHITE, 0.14f), h);
    Rectangle rr = {r.x + h * 6 * U, r.y, r.width, r.height};
    DrawRectangleRounded(rr, 0.3f, 8, fill);
    if (!primary) DrawRectangleRoundedLinesEx(rr, 0.3f, 8, 1.5f, ColorLerp(Fade(WHITE, 0.12f), Fade(C_ACCENT, 0.9f), h));
    Color tc = primary ? (Color){6, 16, 24, 255} : C_TEXT;
    txt(label, rr.x + 26 * U, rr.y + 12 * U, 34, tc);
    txt(">", rr.x + rr.width - 40 * U, rr.y + 12 * U, 34, Fade(tc, 0.3f + 0.7f * h));
    if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { PlaySound(sTick); return 1; }
    return 0;
}

static void stat_card(const char *label, const char *value, float x, float y, float w, Color vc) {
    panel((Rectangle){x, y, w, 120 * U}, 0.6f);
    txt(label, x + 22 * U, y + 14 * U, 22, C_MUTED);
    txt(value, x + 22 * U, y + 44 * U, 58, vc);
}

static void apply_window(void) {
    if (IsWindowFullscreen()) ToggleFullscreen();
    SetWindowSize(S.w, S.h);
    if (S.fullscreen) ToggleFullscreen();
    else SetWindowPosition((GetMonitorWidth(GetCurrentMonitor()) - S.w) / 2, (GetMonitorHeight(GetCurrentMonitor()) - S.h) / 2);
    SetTargetFPS(S.fps);
    SetMasterVolume(S.volume / 100);
}

static int selftest(void) {
    Vector3 eye = {0, EYE, 0};
    Vector3 t = grid_pos(2); // top right
    float yaw = atan2f(t.x, -t.z) * RAD2DEG, pitch = atan2f(t.y - EYE, sqrtf(t.x * t.x + t.z * t.z)) * RAD2DEG;
    int hit = GetRayCollisionSphere((Ray){eye, forward_dir(yaw, pitch)}, t, RADIUS).hit;
    int miss = GetRayCollisionSphere((Ray){eye, forward_dir(0, 0)}, t, RADIUS).hit;
    int counts360 = (int)roundf(360 / (YAW_PER_COUNT * 0.4f)); // sens 0.4: 12857 counts per 360
    int ok = hit && !miss && counts360 == 12857 && font_ttf_end - font_ttf > 1000 &&
             kill_points(0.2f, 1) > kill_points(0.8f, 1) && kill_points(0.8f, 1) > kill_points(0.8f, 0.5f);
    printf(ok ? "selftest ok\n" : "selftest FAIL\n");
    return !ok;
}

enum { MENU, SETTINGS, COUNTDOWN, PLAY, RESULTS };

int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "--selftest")) return selftest();
    load_settings();
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(S.w, S.h, "AimMaster");
    if (S.fullscreen) ToggleFullscreen();
    SetTargetFPS(S.fps);
    SetExitKey(0);
    if (glfwRawMouseMotionSupported()) glfwSetInputMode(glfwGetCurrentContext(), 0x00033005, 1); // GLFW_RAW_MOUSE_MOTION: no OS accel
    InitAudioDevice();
    SetMasterVolume(S.volume / 100);
    Sound sShot = make_sound(0.35f, 0), sHit = make_sound(0.25f, 1);
    sTick = make_sound(0.05f, 2);
    Sound shots[4];
    for (int i = 0; i < 4; i++) shots[i] = IsSoundValid(sShot) ? LoadSoundAlias(sShot) : sShot; // alias crashes without an audio device

    F = LoadFontFromMemory(".ttf", font_ttf, (int)(font_ttf_end - font_ttf), 128, NULL, 0);
    GenTextureMipmaps(&F.texture);
    SetTextureFilter(F.texture, TEXTURE_FILTER_TRILINEAR);
    Image vi = GenImageGradientRadial(256, 256, 0.35f, BLANK, (Color){0, 0, 0, 210});
    Texture vig = LoadTextureFromImage(vi);
    UnloadImage(vi);
    SetTextureFilter(vig, TEXTURE_FILTER_BILINEAR);

    sh = LoadShaderFromMemory(VS, FS);
    int camLoc = GetShaderLocation(sh, "camPos");
    emLoc = GetShaderLocation(sh, "emissive");
    cube = LoadModelFromMesh(GenMeshCube(1, 1, 1));
    sphere = LoadModelFromMesh(GenMeshSphere(1, 32, 32));
    cube.materials[0].shader = sh;
    sphere.materials[0].shader = sh;

    int state = MENU, targets[3] = {0, 4, 8}, score = 0, hits = 0, shotsFired = 0, shotIdx = 0, edit = -1, newBest = 0, skipDelta = 0, lastPts = 0;
    float yaw = 0, pitch = 0, t0 = 0, lastKill = 0, ttkSum = 0, kick = 0, hitT = -9, dispScore = 0, spawnT[3] = {0};
    float pops[8][4] = {0}; // x, y, z, age
    int popIdx = 0;
    char fields[6][24];
    const char *names[6] = {"VALORANT SENS", "RESOLUTION", "FULLSCREEN", "FOV (HORIZONTAL)", "FPS CAP (0 = UNCAPPED)", "VOLUME"};

    while (!WindowShouldClose()) {
        float now = (float)GetTime(), dt = GetFrameTime();
        int W = GetScreenWidth(), H = GetScreenHeight();
        U = H / 1080.0f;
        Vector3 eye = {0, EYE, 0};

        if (state == PLAY || state == COUNTDOWN) {
            Vector2 md = GetMouseDelta();
            if (skipDelta) skipDelta = 0, md = (Vector2){0, 0}; // first delta after grabbing the cursor is a jump
            float deg = YAW_PER_COUNT * S.sens;
            yaw += md.x * deg;
            pitch = Clamp(pitch - md.y * deg, -89, 89);
            if (IsKeyPressed(KEY_ESCAPE)) { state = MENU; EnableCursor(); }
            if (IsKeyPressed(KEY_R)) state = COUNTDOWN, t0 = now;
        }
        if (state == COUNTDOWN && now - t0 >= 3) {
            state = PLAY, t0 = lastKill = now, score = hits = shotsFired = 0, ttkSum = 0, dispScore = 0;
        }
        if (state == PLAY) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                shotsFired++;
                kick = 1;
                PlaySound(shots[shotIdx++ % 4]);
                Ray ray = {eye, forward_dir(yaw, pitch)};
                for (int i = 0; i < 3; i++) {
                    Vector3 p = grid_pos(targets[i]);
                    if (GetRayCollisionSphere(ray, p, RADIUS).hit) {
                        hits++;
                        float ttk = now - lastKill;
                        lastKill = now, ttkSum += ttk;
                        lastPts = kill_points(ttk, (float)hits / shotsFired);
                        score += lastPts;
                        hitT = now;
                        PlaySound(sHit);
                        float *pp = pops[popIdx++ % 8];
                        pp[0] = p.x, pp[1] = p.y, pp[2] = p.z, pp[3] = 0.001f;
                        int nt;
                        do nt = GetRandomValue(0, 8);
                        while (nt == targets[0] || nt == targets[1] || nt == targets[2]);
                        targets[i] = nt, spawnT[i] = now;
                        break;
                    }
                }
            }
            if (now - t0 >= ROUND) {
                state = RESULTS;
                newBest = score > S.best;
                if (newBest) S.best = score, save_settings();
                EnableCursor();
            }
        }
        kick = fmaxf(0, kick - dt * 9);
        dispScore = Lerp(dispScore, (float)score, Clamp(dt * 12, 0, 1));
        for (int i = 0; i < 8; i++) if (pops[i][3] > 0) pops[i][3] = pops[i][3] > 0.3f ? 0 : pops[i][3] + dt;

        // ---------- 3D ----------
        Vector3 fwd = forward_dir(yaw, pitch);
        Camera3D cam = {eye, Vector3Add(eye, fwd), {0, 1, 0}, 0, CAMERA_PERSPECTIVE};
        int inMenu = state == MENU || state == SETTINGS;
        if (inMenu) cam.target = Vector3Add(eye, forward_dir(sinf(now * 0.15f) * 25 - 8, sinf(now * 0.23f) * 6));
        cam.fovy = 2 * atanf(tanf(S.fov * DEG2RAD / 2) / ((float)W / H)) * RAD2DEG; // fixed horizontal FOV like Valorant
        SetShaderValue(sh, camLoc, &eye, SHADER_UNIFORM_VEC3);

        BeginDrawing();
        ClearBackground((Color){11, 12, 17, 255});
        BeginMode3D(cam);
        draw_room();
        set_em(0.35f);
        if (!inMenu)
            for (int i = 0; i < 3; i++) {
                float k = Clamp((now - spawnT[i]) / 0.09f, 0, 1);
                ball(grid_pos(targets[i]), RADIUS * (0.4f + 0.6f * (1 - (1 - k) * (1 - k))), C_ACCENT);
            }
        else
            for (int i = 0; i < 9; i += 2) ball(grid_pos(i), RADIUS * (0.8f + 0.2f * sinf(now * 2 + i)), C_ACCENT);
        set_em(0);
        for (int i = 0; i < 8; i++)
            if (pops[i][3] > 0) {
                float a = pops[i][3] / 0.3f;
                DrawSphere((Vector3){pops[i][0], pops[i][1], pops[i][2]}, RADIUS * (1 + a * 0.9f), Fade((Color){140, 235, 255, 255}, 0.45f * (1 - a)));
            }
        if (state == PLAY || state == COUNTDOWN) draw_gun(eye, yaw, pitch, kick, now, kick > 0.6f);
        EndMode3D();
        DrawTexturePro(vig, (Rectangle){0, 0, 256, 256}, (Rectangle){0, 0, (float)W, (float)H}, (Vector2){0, 0}, 0, WHITE);

        // ---------- 2D ----------
        if (state == PLAY || state == COUNTDOWN) {
            int cx = W / 2, cy = H / 2, g = 4, l = 7;
            Color ch = {0, 255, 140, 255};
            DrawRectangle(cx - 1, cy - 1, 2, 2, ch);
            DrawRectangle(cx - g - l, cy - 1, l, 2, ch); DrawRectangle(cx + g, cy - 1, l, 2, ch);
            DrawRectangle(cx - 1, cy - g - l, 2, l, ch); DrawRectangle(cx - 1, cy + g, 2, l, ch);
            float ha = 1 - (now - hitT) / 0.18f;
            if (ha > 0) // hit marker
                for (int sx = -1; sx <= 1; sx += 2)
                    for (int sy = -1; sy <= 1; sy += 2)
                        DrawLineEx((Vector2){cx + sx * 8 * U, cy + sy * 8 * U}, (Vector2){cx + sx * 16 * U, cy + sy * 16 * U}, 2.5f * U, Fade(WHITE, ha));
            float pa = 1 - (now - hitT) / 0.6f;
            if (pa > 0) txt(TextFormat("+%d", lastPts), cx + 28 * U, cy - 50 * U - (1 - pa) * 30 * U, 30, Fade(C_ACCENT, pa));

            float left = state == PLAY ? fmaxf(0, ROUND - (now - t0)) : ROUND;
            float acc = shotsFired ? 100.0f * hits / shotsFired : 100;
            Rectangle tp = {W / 2 - 120 * U, 20 * U, 240 * U, 86 * U};
            panel(tp, 0.55f);
            ctxt(TextFormat("%.1f", left), W / 2.0f, tp.y + 4 * U, 64, left < 10 ? C_RED : C_TEXT);
            DrawRectangleRounded((Rectangle){tp.x + 20 * U, tp.y + tp.height - 12 * U, tp.width - 40 * U, 4 * U}, 1, 4, Fade(WHITE, 0.1f));
            DrawRectangleRounded((Rectangle){tp.x + 20 * U, tp.y + tp.height - 12 * U, (tp.width - 40 * U) * left / ROUND, 4 * U}, 1, 4, left < 10 ? C_RED : C_ACCENT);
            panel((Rectangle){24 * U, 20 * U, 260 * U, 86 * U}, 0.55f);
            txt("SCORE", 44 * U, 26 * U, 20, C_MUTED);
            txt(TextFormat("%d", (int)roundf(dispScore)), 44 * U, 44 * U, 54, C_TEXT);
            panel((Rectangle){W - 324 * U, 20 * U, 300 * U, 86 * U}, 0.55f);
            txt("KILLS", W - 304 * U, 26 * U, 20, C_MUTED);
            txt(TextFormat("%d", hits), W - 304 * U, 44 * U, 54, C_TEXT);
            txt("ACCURACY", W - 170 * U, 26 * U, 20, C_MUTED);
            txt(TextFormat("%.1f%%", acc), W - 170 * U, 44 * U, 54, acc >= 90 ? C_ACCENT : C_TEXT);
            if (state == COUNTDOWN) {
                float f = now - t0 - floorf(now - t0);
                ctxt(TextFormat("%d", 3 - (int)(now - t0)), W / 2.0f, H / 2 - (200 + f * 20) * U, 160 * (1.2f - 0.2f * f), Fade(C_ACCENT, 1 - f * 0.6f));
                ctxt("GET READY", W / 2.0f, H / 2 + 60 * U, 28, C_MUTED);
            }
        } else {
            DrawRectangleGradientH(0, 0, W, H, (Color){8, 9, 13, 245}, (Color){8, 9, 13, 110});
        }

        if (state == MENU) {
            float x = W * 0.08f, y = H * 0.16f;
            txt("AIM TRAINER", x, y, 26, C_ACCENT);
            DrawRectangle((int)(x + tw("AIM TRAINER", 26) + 14 * U), (int)(y + 15 * U), (int)(60 * U), (int)(2 * U), C_ACCENT);
            txt("AIM", x, y + 30 * U, 150, C_TEXT);
            txt("MASTER", x + tw("AIM", 150) + 8 * U, y + 30 * U, 150, C_ACCENT);
            txt("GRIDSHOT  /  VALORANT SENS MATCH  /  RAW INPUT", x + 4 * U, y + 190 * U, 26, C_MUTED);
            float by = H * 0.5f, bw = 440 * U;
            if (button(0, "PLAY GRIDSHOT", x, by, bw, 1)) {
                state = COUNTDOWN, t0 = now, yaw = pitch = 0, skipDelta = 1;
                for (int i = 0; i < 3; i++) {
                    int nt;
                    do nt = GetRandomValue(0, 8);
                    while ((i > 0 && nt == targets[0]) || (i > 1 && nt == targets[1]));
                    targets[i] = nt, spawnT[i] = now + 3;
                }
                DisableCursor();
            }
            if (button(1, "SETTINGS", x, by + 78 * U, bw, 0)) {
                state = SETTINGS, edit = -1;
                snprintf(fields[0], 24, "%g", S.sens); snprintf(fields[1], 24, "%dx%d", S.w, S.h);
                snprintf(fields[2], 24, "%s", S.fullscreen ? "ON" : "OFF"); snprintf(fields[3], 24, "%g", S.fov);
                snprintf(fields[4], 24, "%d", S.fps); snprintf(fields[5], 24, "%g", S.volume);
            }
            if (button(2, "QUIT", x, by + 156 * U, bw, 0)) break;
            Rectangle card = {W - 460 * U - W * 0.06f, H * 0.5f, 460 * U, 218 * U};
            panel(card, 0.6f);
            txt("PERSONAL BEST", card.x + 28 * U, card.y + 22 * U, 22, C_MUTED);
            txt(TextFormat("%d", S.best), card.x + 28 * U, card.y + 48 * U, 80, C_GOLD);
            DrawRectangle((int)(card.x + 28 * U), (int)(card.y + 142 * U), (int)(card.width - 56 * U), 1, Fade(WHITE, 0.1f));
            txt(TextFormat("SENS %g   FOV %g   %dx%d", S.sens, S.fov, S.w, S.h), card.x + 28 * U, card.y + 160 * U, 24, C_TEXT);
            txt(VERSION "   ESC = MENU   R = RESTART", x, H - 56 * U, 22, Fade(C_MUTED, 0.7f));
        } else if (state == SETTINGS) {
            float rw = 920 * U, rh = 70 * U, gap = 12 * U, rx = W / 2 - rw / 2, ry = H * 0.22f;
            ctxt("SETTINGS", W / 2.0f, H * 0.08f, 90, C_TEXT);
            DrawRectangle((int)(W / 2 - 40 * U), (int)(H * 0.08f + 100 * U), (int)(80 * U), (int)(3 * U), C_ACCENT);
            for (int i = 0; i < 6; i++) {
                Rectangle r = {rx, ry + i * (rh + gap), rw, rh};
                int over = CheckCollisionPointRec(GetMousePosition(), r);
                panel(r, over || edit == i ? 0.85f : 0.6f);
                if (edit == i) DrawRectangleRoundedLinesEx(r, 0.18f, 8, 2, C_ACCENT);
                txt(names[i], r.x + 28 * U, r.y + 18 * U, 30, over ? C_TEXT : C_MUTED);
                Rectangle vf = {r.x + r.width - 300 * U, r.y + 12 * U, 276 * U, rh - 24 * U};
                DrawRectangleRounded(vf, 0.4f, 8, Fade(WHITE, edit == i ? 0.12f : 0.05f));
                const char *v = edit == i && ((int)(now * 2) % 2) ? TextFormat("%s|", fields[i]) : fields[i];
                txt(v, vf.x + 18 * U, vf.y + 6 * U, 32, edit == i || (i == 2 && !strcmp(fields[2], "ON")) ? C_ACCENT : C_TEXT);
                if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    PlaySound(sTick);
                    if (i == 2) strcpy(fields[2], strcmp(fields[2], "ON") ? "ON" : "OFF"), edit = -1;
                    else edit = i, fields[i][0] = 0;
                }
            }
            if (edit >= 0) {
                int c, len = (int)strlen(fields[edit]);
                while ((c = GetCharPressed()))
                    if (len < 20 && ((c >= '0' && c <= '9') || c == '.' || c == 'x')) fields[edit][len++] = (char)c, fields[edit][len] = 0;
                if (IsKeyPressed(KEY_BACKSPACE) && len) fields[edit][len - 1] = 0;
                if (IsKeyPressed(KEY_ENTER)) edit = -1;
            }
            float fy = ry + 6 * (rh + gap);
            ctxt("Click a value, type, press Enter.  Sens matches Valorant 1:1 at the same mouse DPI.", W / 2.0f, fy + 8 * U, 24, C_MUTED);
            if (button(3, "SAVE & BACK", W / 2 - 220 * U, fy + 56 * U, 440 * U, 1) || IsKeyPressed(KEY_ESCAPE)) {
                float f; int a, b;
                if (sscanf(fields[0], "%f", &f) == 1 && f > 0) S.sens = f;
                if (sscanf(fields[1], "%dx%d", &a, &b) == 2 && a >= 640 && b >= 480) S.w = a, S.h = b;
                S.fullscreen = !strcmp(fields[2], "ON");
                if (sscanf(fields[3], "%f", &f) == 1) S.fov = Clamp(f, 60, 130);
                if (sscanf(fields[4], "%d", &a) == 1 && a >= 0) S.fps = a;
                if (sscanf(fields[5], "%f", &f) == 1) S.volume = Clamp(f, 0, 100);
                save_settings();
                apply_window();
                state = MENU;
            }
        } else if (state == RESULTS) {
            ctxt("ROUND COMPLETE", W / 2.0f, H * 0.1f, 34, C_ACCENT);
            ctxt(TextFormat("%d", score), W / 2.0f, H * 0.14f, 190, C_TEXT);
            if (newBest) {
                Rectangle b = {W / 2 - 110 * U, H * 0.14f + 200 * U, 220 * U, 44 * U};
                DrawRectangleRounded(b, 1, 8, C_GOLD);
                ctxt("NEW BEST", W / 2.0f, b.y + 5 * U, 32, (Color){30, 20, 0, 255});
            } else ctxt(TextFormat("BEST  %d", S.best), W / 2.0f, H * 0.14f + 205 * U, 30, C_MUTED);
            float acc = shotsFired ? 100.0f * hits / shotsFired : 0, cw = 260 * U, cg = 20 * U, cx0 = W / 2 - (4 * cw + 3 * cg) / 2, cy0 = H * 0.5f;
            stat_card("KILLS", TextFormat("%d", hits), cx0, cy0, cw, C_TEXT);
            stat_card("ACCURACY", TextFormat("%.1f%%", acc), cx0 + (cw + cg), cy0, cw, acc >= 90 ? C_ACCENT : C_TEXT);
            stat_card("AVG TIME TO KILL", TextFormat("%.0f ms", hits ? ttkSum / hits * 1000 : 0), cx0 + 2 * (cw + cg), cy0, cw, C_TEXT);
            stat_card("KILLS / SEC", TextFormat("%.2f", hits / ROUND), cx0 + 3 * (cw + cg), cy0, cw, C_TEXT);
            if (button(4, "PLAY AGAIN", W / 2 - 450 * U, cy0 + 170 * U, 440 * U, 1)) {
                state = COUNTDOWN, t0 = now, yaw = pitch = 0, skipDelta = 1;
                for (int i = 0; i < 3; i++) spawnT[i] = now + 3;
                DisableCursor();
            }
            if (button(5, "MAIN MENU", W / 2 + 10 * U, cy0 + 170 * U, 440 * U, 0)) state = MENU;
        }
        EndDrawing();
    }
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
