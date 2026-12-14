// AimMaster - Gridshot FPS. C + raylib only.
// Skipped: asset files (gun = shaded boxes, sounds = synthesized at startup), physics, scene/ECS layers.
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

#define YAW_PER_COUNT 0.07f // Valorant: degrees per mouse count at sens 1.0
#define EYE 2.6f
#define WALL_D 10.0f
#define SPACING 1.6f
#define RADIUS 0.42f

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
    float ph = 0;
    for (int i = 0; i < n; i++) {
        float t = i / 44100.0f, s = 0;
        if (kind == 0) { // gunshot: noise crack + falling thump
            float noise = (float)GetRandomValue(-1000, 1000) / 1000;
            ph += 2 * PI * (140 * expf(-t * 25) + 45) / 44100;
            s = noise * expf(-t * 38) * 0.8f + sinf(ph) * expf(-t * 18) * 0.9f;
        } else if (kind == 1) { // hit ping
            ph += 2 * PI * (1400 + 900 * t / secs) / 44100;
            s = sinf(ph) * expf(-t * 30) * 0.6f;
        } else { // ui tick
            ph += 2 * PI * 900 / 44100;
            s = sinf(ph) * expf(-t * 120) * 0.5f;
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
static const char *VS =
    "#version 330\nin vec3 vertexPosition; in vec3 vertexNormal;\n"
    "uniform mat4 mvp; uniform mat4 matModel; uniform mat4 matNormal;\nout vec3 n; out vec3 wp;\n"
    "void main(){ wp=vec3(matModel*vec4(vertexPosition,1.0)); n=normalize(vec3(matNormal*vec4(vertexNormal,0.0)));"
    " gl_Position=mvp*vec4(vertexPosition,1.0); }\n";
static const char *FS =
    "#version 330\nin vec3 n; in vec3 wp; uniform vec4 colDiffuse; uniform vec3 camPos; out vec4 o;\n"
    "void main(){ vec3 N=normalize(n); vec3 L=normalize(vec3(0.35,1.0,0.55)); vec3 V=normalize(camPos-wp);"
    " float d=max(dot(N,L),0.0); float s=pow(max(dot(reflect(-L,N),V),0.0),24.0);"
    " float rim=pow(1.0-max(dot(N,V),0.0),3.0);"
    " o=vec4(colDiffuse.rgb*(0.32+0.68*d)+vec3(0.35*s)+colDiffuse.rgb*rim*0.25,colDiffuse.a); }\n";

static void box(Vector3 p, Vector3 size, Color c) { DrawModelEx(cube, p, (Vector3){0, 1, 0}, 0, size, c); }
static void ball(Vector3 p, float r, Color c) { DrawModelEx(sphere, p, (Vector3){0, 1, 0}, 0, (Vector3){r, r, r}, c); }

static void draw_room(void) {
    Color wall = {46, 50, 62, 255}, side = {38, 42, 52, 255};
    box((Vector3){0, -0.05f, -5}, (Vector3){28, 0.1f, 26}, (Color){30, 33, 40, 255});
    box((Vector3){0, 10, -5}, (Vector3){28, 0.1f, 26}, (Color){24, 26, 32, 255});
    box((Vector3){0, 5, -WALL_D - 1}, (Vector3){28, 10, 0.2f}, wall);
    box((Vector3){-14, 5, -5}, (Vector3){0.2f, 10, 26}, side);
    box((Vector3){14, 5, -5}, (Vector3){0.2f, 10, 26}, side);
    box((Vector3){0, 5, 8}, (Vector3){28, 10, 0.2f}, side);
    box((Vector3){0, EYE, -WALL_D - 0.88f}, (Vector3){SPACING * 3.4f, SPACING * 3.4f, 0.04f}, (Color){58, 64, 80, 255});
    for (int i = -13; i <= 13; i += 2) { // floor lines for depth
        box((Vector3){(float)i, 0.01f, -5}, (Vector3){0.03f, 0.01f, 26}, (Color){45, 50, 60, 255});
        box((Vector3){0, 0.01f, -5 + i * 0.95f}, (Vector3){28, 0.01f, 0.03f}, (Color){45, 50, 60, 255});
    }
}

static void draw_gun(Vector3 pos, float yaw, float pitch, float kick, float t, int flash) {
    Color dark = {34, 36, 42, 255}, mid = {62, 66, 76, 255}, acc = {0, 200, 255, 255};
    float bob = sinf(t * 1.6f) * 0.004f;
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(-yaw, 0, 1, 0);
    rlRotatef(pitch, 1, 0, 0);
    rlTranslatef(0.2f, -0.2f + bob, -0.48f + kick * 0.04f);
    rlRotatef(kick * 9, 1, 0, 0);
    rlScalef(0.6f, 0.6f, 0.6f);
    box((Vector3){0, 0, 0}, (Vector3){0.075f, 0.09f, 0.42f}, mid);              // receiver
    box((Vector3){0, 0.055f, -0.02f}, (Vector3){0.08f, 0.025f, 0.36f}, acc);    // top rail accent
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
    if (flash) DrawSphere((Vector3){0, 0.015f, -0.46f}, 0.02f + kick * 0.015f, (Color){255, 230, 150, 255}); // unlit flash
    rlPopMatrix();
}

// ---------- UI ----------
static float U; // UI scale
static Sound sTick;
static int button(const char *label, float cx, float y, float w) {
    float h = 64 * U;
    Rectangle r = {cx - w / 2, y, w, h};
    int hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, hover ? (Color){0, 200, 255, 60} : (Color){255, 255, 255, 14});
    DrawRectangle((int)r.x, (int)r.y, (int)(6 * U), (int)h, hover ? (Color){0, 220, 255, 255} : (Color){90, 100, 120, 255});
    int fs = (int)(30 * U);
    DrawText(label, (int)(cx - MeasureText(label, fs) / 2), (int)(y + (h - fs) / 2), fs, hover ? WHITE : (Color){200, 205, 215, 255});
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { PlaySound(sTick); return 1; }
    return 0;
}

static void center_text(const char *s, float y, int fs, Color c) {
    DrawText(s, GetScreenWidth() / 2 - MeasureText(s, fs) / 2, (int)y, fs, c);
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
    int ok = hit && !miss && counts360 == 12857 && kill_points(0.2f, 1) > kill_points(0.8f, 1) && kill_points(0.8f, 1) > kill_points(0.8f, 0.5f);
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
    Sound sShot = make_sound(0.35f, 0), sHit = make_sound(0.12f, 1);
    sTick = make_sound(0.05f, 2);
    Sound shots[4];
    for (int i = 0; i < 4; i++) shots[i] = IsSoundValid(sShot) ? LoadSoundAlias(sShot) : sShot; // alias crashes without an audio device

    Shader sh = LoadShaderFromMemory(VS, FS);
    int camLoc = GetShaderLocation(sh, "camPos");
    cube = LoadModelFromMesh(GenMeshCube(1, 1, 1));
    sphere = LoadModelFromMesh(GenMeshSphere(1, 24, 24));
    cube.materials[0].shader = sh;
    sphere.materials[0].shader = sh;

    int state = MENU, targets[3], score = 0, hits = 0, shotsFired = 0, shotIdx = 0, edit = -1, newBest = 0, skipDelta = 0;
    float yaw = 0, pitch = 0, t0 = 0, lastKill = 0, ttkSum = 0, kick = 0;
    float pops[8][4] = {0}; // x, y, z, age
    int popIdx = 0;
    char fields[6][24];
    const char *names[6] = {"VALORANT SENS", "RESOLUTION", "FULLSCREEN", "FOV (horizontal)", "FPS CAP (0 = off)", "VOLUME"};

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
            state = PLAY, t0 = lastKill = now, score = hits = shotsFired = 0, ttkSum = 0;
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
                        score += kill_points(ttk, (float)hits / shotsFired);
                        PlaySound(sHit);
                        float *pp = pops[popIdx++ % 8];
                        pp[0] = p.x, pp[1] = p.y, pp[2] = p.z, pp[3] = 0.001f;
                        int nt;
                        do nt = GetRandomValue(0, 8);
                        while (nt == targets[0] || nt == targets[1] || nt == targets[2]);
                        targets[i] = nt;
                        break;
                    }
                }
            }
            if (now - t0 >= 60) {
                state = RESULTS;
                newBest = score > S.best;
                if (newBest) S.best = score, save_settings();
                EnableCursor();
            }
        }
        kick = fmaxf(0, kick - dt * 9);
        for (int i = 0; i < 8; i++) if (pops[i][3] > 0) pops[i][3] = pops[i][3] > 0.3f ? 0 : pops[i][3] + dt;

        // ---------- draw ----------
        Vector3 fwd = forward_dir(yaw, pitch);
        Camera3D cam = {eye, Vector3Add(eye, fwd), {0, 1, 0}, 0, CAMERA_PERSPECTIVE};
        if (state == MENU || state == SETTINGS) { // slow orbit look for menu background
            cam.target = Vector3Add(eye, forward_dir(sinf(now * 0.15f) * 25, sinf(now * 0.23f) * 6));
        }
        cam.fovy = 2 * atanf(tanf(S.fov * DEG2RAD / 2) / ((float)W / H)) * RAD2DEG; // fixed horizontal FOV like Valorant
        SetShaderValue(sh, camLoc, &eye, SHADER_UNIFORM_VEC3);

        BeginDrawing();
        ClearBackground((Color){18, 20, 24, 255});
        BeginMode3D(cam);
        draw_room();
        if (state != MENU && state != SETTINGS)
            for (int i = 0; i < 3; i++) ball(grid_pos(targets[i]), RADIUS, (Color){0, 190, 255, 255});
        if (state == MENU || state == SETTINGS)
            for (int i = 0; i < 9; i += 2) ball(grid_pos(i), RADIUS * (0.8f + 0.2f * sinf(now * 2 + i)), (Color){0, 190, 255, 255});
        for (int i = 0; i < 8; i++)
            if (pops[i][3] > 0) {
                float a = pops[i][3] / 0.3f;
                DrawSphere((Vector3){pops[i][0], pops[i][1], pops[i][2]}, RADIUS * (1 + a * 0.8f), Fade((Color){120, 230, 255, 255}, 0.5f * (1 - a)));
            }
        if (state == PLAY || state == COUNTDOWN) draw_gun(eye, yaw, pitch, kick, now, kick > 0.6f);
        EndMode3D();

        if (state == PLAY || state == COUNTDOWN) {
            Color ch = {0, 255, 120, 255};
            int cx = W / 2, cy = H / 2, g = 4, l = 7;
            DrawRectangle(cx - 1, cy - 1, 2, 2, ch);
            DrawRectangle(cx - g - l, cy - 1, l, 2, ch); DrawRectangle(cx + g, cy - 1, l, 2, ch);
            DrawRectangle(cx - 1, cy - g - l, 2, l, ch); DrawRectangle(cx - 1, cy + g, 2, l, ch);
            float left = state == PLAY ? fmaxf(0, 60 - (now - t0)) : 60;
            float acc = shotsFired ? 100.0f * hits / shotsFired : 100;
            DrawRectangle(W / 2 - (int)(110 * U), 0, (int)(220 * U), (int)(70 * U), (Color){0, 0, 0, 120});
            center_text(TextFormat("%.1f", left), 12 * U, (int)(48 * U), left < 10 ? (Color){255, 90, 90, 255} : WHITE);
            DrawText(TextFormat("SCORE %d", score), (int)(30 * U), (int)(24 * U), (int)(36 * U), WHITE);
            const char *r = TextFormat("KILLS %d   ACC %.1f%%", hits, acc);
            DrawText(r, W - MeasureText(r, (int)(30 * U)) - (int)(30 * U), (int)(28 * U), (int)(30 * U), (Color){200, 205, 215, 255});
            if (state == COUNTDOWN) center_text(TextFormat("%d", 3 - (int)(now - t0)), H / 2 - 160 * U, (int)(120 * U), (Color){0, 220, 255, 255});
        } else {
            DrawRectangleGradientH(0, 0, W, H, (Color){10, 12, 16, 235}, (Color){10, 12, 16, 120});
        }

        if (state == MENU) {
            float x = W * 0.12f, y = H * 0.18f;
            int fs = (int)(130 * U);
            for (int i = 1; i <= 3; i++) DrawText("AIMMASTER", (int)(x - i * 2), (int)(y + i * 2), fs, (Color){0, 200, 255, (unsigned char)(50 / i)});
            DrawText("AIM", (int)x, (int)y, fs, WHITE);
            DrawText("MASTER", (int)(x + MeasureText("AIM", fs)), (int)y, fs, (Color){0, 210, 255, 255});
            DrawRectangle((int)x, (int)(y + fs + 10 * U), (int)(120 * U), (int)(6 * U), (Color){0, 210, 255, 255});
            DrawText("GRIDSHOT  //  VALORANT SENS MATCH", (int)x, (int)(y + fs + 30 * U), (int)(28 * U), (Color){170, 175, 190, 255});
            DrawText(TextFormat("BEST  %d", S.best), (int)x, (int)(y + fs + 70 * U), (int)(28 * U), (Color){255, 200, 80, 255});
            float bx = x + 210 * U, by = H * 0.55f, bw = 420 * U;
            if (button("PLAY GRIDSHOT", bx, by, bw)) {
                state = COUNTDOWN, t0 = now, yaw = pitch = 0, skipDelta = 1;
                for (int i = 0; i < 3; i++) {
                    int nt;
                    do nt = GetRandomValue(0, 8);
                    while ((i > 0 && nt == targets[0]) || (i > 1 && nt == targets[1]));
                    targets[i] = nt;
                }
                DisableCursor();
            }
            if (button("SETTINGS", bx, by + 84 * U, bw)) {
                state = SETTINGS, edit = -1;
                snprintf(fields[0], 24, "%g", S.sens); snprintf(fields[1], 24, "%dx%d", S.w, S.h);
                snprintf(fields[2], 24, "%s", S.fullscreen ? "ON" : "OFF"); snprintf(fields[3], 24, "%g", S.fov);
                snprintf(fields[4], 24, "%d", S.fps); snprintf(fields[5], 24, "%g", S.volume);
            }
            if (button("QUIT", bx, by + 168 * U, bw)) break;
            DrawText(TextFormat("%dx%d  |  sens %g  |  fov %g", S.w, S.h, S.sens, S.fov), (int)(30 * U), H - (int)(50 * U), (int)(22 * U), (Color){120, 125, 140, 255});
        } else if (state == SETTINGS) {
            center_text("SETTINGS", H * 0.1f, (int)(80 * U), WHITE);
            float rw = 900 * U, rx = W / 2 - rw / 2, ry = H * 0.25f, rh = 70 * U;
            for (int i = 0; i < 6; i++) {
                Rectangle r = {rx, ry + i * (rh + 10 * U), rw, rh};
                int hover = CheckCollisionPointRec(GetMousePosition(), r);
                DrawRectangleRec(r, edit == i ? (Color){0, 200, 255, 50} : hover ? (Color){255, 255, 255, 24} : (Color){255, 255, 255, 12});
                DrawText(names[i], (int)(r.x + 24 * U), (int)(r.y + 20 * U), (int)(30 * U), (Color){180, 185, 200, 255});
                const char *v = edit == i && ((int)(now * 2) % 2) ? TextFormat("%s_", fields[i]) : fields[i];
                DrawText(v, (int)(r.x + r.width - 300 * U), (int)(r.y + 20 * U), (int)(30 * U), edit == i ? (Color){0, 220, 255, 255} : WHITE);
                if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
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
            center_text("Click a value, type, press Enter. Sens matches Valorant 1:1 at the same mouse DPI.", ry + 6 * (rh + 10 * U) + 10 * U, (int)(22 * U), (Color){130, 135, 150, 255});
            if (button("SAVE & BACK", W / 2.0f, ry + 6 * (rh + 10 * U) + 60 * U, 420 * U) || IsKeyPressed(KEY_ESCAPE)) {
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
            center_text("ROUND COMPLETE", H * 0.14f, (int)(70 * U), (Color){0, 210, 255, 255});
            center_text(TextFormat("%d", score), H * 0.24f, (int)(140 * U), WHITE);
            if (newBest) center_text("NEW BEST!", H * 0.24f + 150 * U, (int)(36 * U), (Color){255, 200, 80, 255});
            float acc = shotsFired ? 100.0f * hits / shotsFired : 0;
            center_text(TextFormat("KILLS %d    ACCURACY %.1f%%    AVG TTK %.0f ms    KILLS/SEC %.2f", hits, acc,
                                   hits ? ttkSum / hits * 1000 : 0, hits / 60.0f), H * 0.5f, (int)(30 * U), (Color){200, 205, 215, 255});
            if (button("PLAY AGAIN", W / 2.0f, H * 0.6f, 420 * U)) state = COUNTDOWN, t0 = now, yaw = pitch = 0, skipDelta = 1, DisableCursor();
            if (button("MAIN MENU", W / 2.0f, H * 0.6f + 84 * U, 420 * U)) state = MENU;
        }
        EndDrawing();
    }
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
