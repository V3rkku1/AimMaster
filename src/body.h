// Players seen from outside, and your own legs. Clips are blended by speed with their steps in phase, legs turn to where the player goes, back and gun to where they aim,
// feet are put on the ground by IK, the head stays on its hitbox, hands go on the grips of the weapon and reload it with the tracks of your own hands.
// Skipped: physics ragdolls, motion matching.
enum { CL_AIM, CL_WALK, CL_JOG, CL_SPRINT, CL_CROUCH, CL_CRWALK, CL_JUMP, CL_DEATH, NCL };
static const char *CLIPS[NCL] = {"Pistol_Aim_Neutral", "Walk_Loop", "Jog_Fwd_Loop", "Sprint_Loop", "Crouch_Idle_Loop", "Crouch_Fwd_Loop", "Jump_Loop", "Death01"};
enum { BN_HIPS, BN_S1, BN_S2, BN_S3, BN_NECK, BN_HEAD, BN_THR, BN_THL, BN_SHR, BN_SHL, BN_FTR, BN_FTL, BN_MIDR, BN_MIDL, BN_IDXR, BN_IDXL, BN_PNKR, BN_PNKL, NBN };
static const char *BONES[NBN] = {"DEF-hips", "DEF-spine.001", "DEF-spine.002", "DEF-spine.003", "DEF-neck", "DEF-head", "DEF-thigh.R", "DEF-thigh.L", "DEF-shin.R", "DEF-shin.L", "DEF-foot.R", "DEF-foot.L",
    "DEF-f_middle.01.R", "DEF-f_middle.01.L", "DEF-f_index.01.R", "DEF-f_index.01.L", "DEF-f_pinky.01.R", "DEF-f_pinky.01.L"};
typedef struct { // id: whose movement this continues, 0: a still picture. shotT, hitT, throwT: times. rel: reload 0..1, 0: none. low: 1 gun down, not aiming. deadT: falls since then
    Vector3 p, v, eye; float yaw, pitch, duck, ph; int wep, air, knife; Color suit, joint; int skin; int id; float shotT, hitT, throwT, rel, low, deadT, swingT;
} Body;
#define BID_BOT(i) (1 + (i))
#define BID_ME (1 + NBOT)
#define BID_SEAT(i) (2 + NBOT + (i))
#define NBID (13 + NBOT)
typedef struct {
    float t, ph, leg, mv, air, landT, wepT, low, foot[2], dip; // leg: where the hips point (yaw), foot: height of the ground under each
    Vector3 v; int wep, inAir, back, turn, gun, dead;
    Transform pose[56], fell[56]; Matrix rm; // fell: how they stood when they died
    Vector3 root, mag, magR; float ry, bolt, cyl; int parts;
} Anim;
static Anim anims[NBID];
static int bn[NBN], clipI[NCL], bodyOK; // -1: not there
static unsigned char upperB[56], fingerB[56], under[56][56];
static int fing[2][4][3]; // right, left; index finger .. little finger; joints
static Vector3 fingAx[2][4][3]; // what they curl about, in their own frame
static void body_init(void) { // after the bot is loaded
    bodyOK = botAN > 0 && botM.meshCount && botM.boneCount <= 53;
    for (int i = 0; i < NBN && bodyOK; i++) if ((bn[i] = bone_of(&botM, BONES[i])) < 0) bodyOK = 0;
    for (int i = 0; i < NCL && bodyOK; i++) {
        clipI[i] = -1;
        for (int k = 0; k < botAN; k++) if (!strcmp(botA[k].name, CLIPS[i])) clipI[i] = k;
        if (clipI[i] < 0) clipI[i] = clipI[CL_AIM]; // a modded body without the newer clips: stands
    }
    for (int s = 0; s < 2; s++) for (int k = 0; k < 3; k++) if (bArm[s][k] < 0) bodyOK = 0;
    for (int j = 0; j < botM.boneCount && bodyOK; j++) {
        for (int r = 0; r < botM.boneCount; r++) under[r][j] = bone_under(j, r);
        const char *n = botM.bones[j].name;
        fingerB[j] = strstr(n, "f_") || strstr(n, "thumb"), upperB[j] = under[bn[BN_S1]][j];
    }
    for (int k = 0; k < 24 && bodyOK; k++) {
        int s = k / 12, f = k / 3 % 4, j = k % 3, b = fing[s][f][j] = bone_of(&botM, TextFormat("DEF-f_%s.0%d.%c", (const char *[]){"index", "middle", "ring", "pinky"}[f], j + 1, s ? 'L' : 'R'));
        if (b < 0) { bodyOK = 0; break; }
        const Transform *aim = botA[clipI[CL_AIM]].framePoses[0]; // here the fingers hold a pistol: that way they bend
        Vector3 d0 = Vector3Subtract(aim[fing[0][1][0]].translation, aim[bArm[0][2]].translation), ac = Vector3Subtract(aim[bn[BN_IDXR]].translation, aim[bn[BN_PNKR]].translation), pn = Vector3CrossProduct(d0, ac);
        int sg = Vector3DotProduct(pn, Vector3RotateByQuaternion((Vector3){0, 1, 0}, aim[bone_of(&botM, "DEF-f_middle.03.R")].rotation)) > 0 ? -1 : 1; // bones run along their y
        const Transform *t = botM.bindPose;
        Vector3 across = Vector3Subtract(t[bn[BN_IDXR + s]].translation, t[bn[BN_PNKR + s]].translation), y = Vector3RotateByQuaternion((Vector3){0, 1, 0}, t[b].rotation);
        across = Vector3Normalize(Vector3Subtract(across, Vector3Scale(y, Vector3DotProduct(y, across))));
        fingAx[s][f][j] = Vector3RotateByQuaternion(Vector3Scale(across, sg * (s ? -1 : 1)), QuaternionInvert(t[b].rotation));
    }
}
static Quaternion qmix(Quaternion a, Quaternion b, float w) { return QuaternionNlerp(a, a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? (Quaternion){-b.x, -b.y, -b.z, -b.w} : b, w); }
static float wrap180(float a) { return remainderf(a, 360); }
static void turn_bone(int root, Quaternion q) { // a bone and all below it, about its own joint
    Vector3 pv = botPose[root].translation;
    for (int j = 0; j < botM.boneCount; j++) if (under[root][j]) botPose[j].translation = Vector3Add(pv, Vector3RotateByQuaternion(Vector3Subtract(botPose[j].translation, pv), q)), botPose[j].rotation = QuaternionNormalize(QuaternionMultiply(q, botPose[j].rotation));
}
static void limb_ik(int a, int b, int c, Vector3 to, Vector3 pole) { // two bones: the end to `to`, the middle joint bent toward pole
    Vector3 A = botPose[a].translation, B = botPose[b].translation, C = botPose[c].translation;
    float l1 = Vector3Distance(A, B), l2 = Vector3Distance(B, C), d = Clamp(Vector3Distance(A, to), 0.05f, (l1 + l2) * 0.998f), ca = Clamp((l1 * l1 + d * d - l2 * l2) / (2 * l1 * d), -1, 1);
    Vector3 dir = Vector3Normalize(Vector3Subtract(to, A)), p = Vector3Subtract(pole, A);
    p = Vector3Normalize(Vector3Subtract(p, Vector3Scale(dir, Vector3DotProduct(p, dir))));
    Vector3 N = Vector3Add(A, Vector3Add(Vector3Scale(dir, l1 * ca), Vector3Scale(p, l1 * sqrtf(1 - ca * ca)))), E = Vector3Add(A, Vector3Scale(dir, d));
    turn_bone(a, QuaternionFromVector3ToVector3(Vector3Normalize(Vector3Subtract(B, A)), Vector3Normalize(Vector3Subtract(N, A))));
    B = botPose[b].translation, C = botPose[c].translation;
    turn_bone(b, QuaternionFromVector3ToVector3(Vector3Normalize(Vector3Subtract(C, B)), Vector3Normalize(Vector3Subtract(E, B))));
}
static Quaternion basis_q(Vector3 f, Vector3 s) { // the turn that takes +z to f and +x to s
    f = Vector3Normalize(f), s = Vector3Normalize(Vector3Subtract(s, Vector3Scale(f, Vector3DotProduct(s, f))));
    Vector3 y = Vector3CrossProduct(f, s);
    return QuaternionFromMatrix((Matrix){s.x, y.x, f.x, 0, s.y, y.y, f.y, 0, s.z, y.z, f.z, 0, 0, 0, 0, 1});
}
static void body_fingers(int side, const float *a) { // curls of a grip, degrees: 3 joints and the spread of thumb, index finger ..
    for (int f = 0; f < 4; f++) for (int j = 0; j < 3; j++) {
        int b = fing[side][f][j], p = botM.bones[b].parent;
        const Transform *t = botM.bindPose;
        Quaternion ip = QuaternionInvert(t[p].rotation), l = QuaternionMultiply(QuaternionMultiply(ip, t[b].rotation), QuaternionFromAxisAngle(fingAx[side][f][j], 1.2f * a[4 + f * 4 + j] * DEG2RAD));
        botPose[b].rotation = QuaternionMultiply(botPose[p].rotation, l), botPose[b].translation = Vector3Add(botPose[p].translation, Vector3RotateByQuaternion(Vector3RotateByQuaternion(Vector3Subtract(t[b].translation, t[p].translation), ip), botPose[p].rotation));
    }
}
static void body_hand(int side, Grip g, Matrix rm, Vector3 pole, float w) { // side 1: left. Wrist, palm and all where your own hand would be on this weapon. w: how much
    const Transform *b = handM.bindPose;
    const int *arm = bArm[side];
    Vector3 pt[4]; // wrist, middle, index, little finger
    for (int k = 0; k < 4; k++) {
        Vector3 v = Vector3Add(g.p, Vector3RotateByQuaternion(Vector3Scale(b[(int[]){1, 8, 5, 14}[k]].translation, HAND_SC), g.q));
        if (side) v.x = -v.x;
        pt[k] = Vector3Transform(v, rm);
    }
    Quaternion was = botPose[arm[2]].rotation;
    limb_ik(arm[0], arm[1], arm[2], Vector3Lerp(botPose[arm[2]].translation, pt[0], w), pole);
    if (w < 1) { turn_bone(arm[2], QuaternionMultiply(was, QuaternionInvert(botPose[arm[2]].rotation))); }
    Quaternion to = basis_q(Vector3Subtract(pt[1], pt[0]), Vector3Subtract(pt[2], pt[3])), at = basis_q(Vector3Subtract(botPose[bn[BN_MIDR + side]].translation, botPose[arm[2]].translation), Vector3Subtract(botPose[bn[BN_IDXR + side]].translation, botPose[bn[BN_PNKR + side]].translation));
    turn_bone(arm[2], qmix(QuaternionIdentity(), QuaternionMultiply(to, QuaternionInvert(at)), w)), body_fingers(side, g.a);
}
static const Reload *reload_mi(int mi) { return mi == WP_PUMP ? &RL_PUMP : SNIP(mi) ? &RL_AWP : mi == WP_SHERIFF ? &RL_REV : PIST(mi) ? &RL_PISTOL : mi == WP_AK ? &RL_AK : &RL_BOX; }
static void body_pose(const Body *B, Anim *a, float now) { // fills a->pose, a->rm
    float sc = EYE / 1.7f, dt = now - a->t, tau = 1;
    int n = botM.boneCount, still = !B->id || dt < 0 || dt > 0.4f || a->t <= 0;
    a->t = now;
    if (still) dt = 0, a->v = B->v, a->leg = B->yaw, a->ph = B->ph / 3, a->wep = B->wep, a->wepT = a->landT = -9, a->low = B->low, a->inAir = B->air, a->air = B->air, a->back = a->turn = 0, a->foot[0] = a->foot[1] = a->dip = 0, a->dead = 0;
    else tau = 1 - expf(-dt * 12);

    // ---- where they go
    a->v = Vector3Lerp(a->v, B->v, tau);
    float hs = hypotf(a->v.x, a->v.z) / sc, rel = hs > 0.3f ? wrap180(atan2f(a->v.x, -a->v.z) * RAD2DEG - B->yaw) : 0; // m/s of a real person; walking direction off the view
    int mi = wp_of(B->wep, B->knife >= 0 && B->knife < 5 ? B->knife : 2), kind = B->wep & 7, longG = kind == 0 || kind > 2, armed = wpModel[mi].meshCount > 0;
    a->back = hs > 0.3f && fabsf(rel) > (a->back ? 80 : 100);
    if (a->back) rel = wrap180(rel + 180);
    float mv = Clamp(hs / 0.9f, 0, 1), stand = longG ? 24 : kind == 1 ? 8 : 18, want = B->yaw + (mv > 0.05f ? Clamp(rel, -72, 72) : stand), diff = wrap180(want - a->leg);
    if (still) a->leg = want, a->mv = mv;
    a->mv = Lerp(a->mv, mv, tau);
    if (mv > 0.05f) a->leg += diff * (1 - expf(-dt * 9)), a->turn = 0;
    else { // stands: the feet stay until the body has turned too far, then step after it
        if (fabsf(diff) > 50) a->turn = 1;
        if (a->turn) a->leg += Clamp(diff, -260 * dt, 260 * dt), a->turn = fabsf(diff) > 5;
        if (fabsf(diff) > 75) a->leg += diff - copysignf(75, diff);
    }
    float m = fmaxf(a->mv, a->turn && !still ? 0.45f : 0), tw = wrap180(a->leg - B->yaw), c = Clamp(B->duck, 0, 1) * 0.74f; // tw: from the legs to the view, about +y
    float run = Clamp((hs - 1.1f) / 4.84f, 0, 1), spr = Clamp((hs - 5.94f) / 2.7f, 0, 1), step = Lerp(Lerp(1.47f, 5.55f, run), 1.4f, c), hz = m > 0.02f ? fmaxf(hs, a->turn ? 1.1f : 0) / fmaxf(step, 0.5f) : 0, longer = 1;
    if (hz > 1.45f) longer = fminf(hz / 1.45f, 1.7f), hz = 1.45f; // longer steps before frantic ones
    a->ph += (a->back ? -1 : 1) * dt * hz, a->ph -= floorf(a->ph);
    if (a->inAir && !B->air) a->landT = now;
    a->inAir = B->air, a->air = Lerp(a->air, B->air, still ? 1 : 1 - expf(-dt * 14)), a->low = Lerp(a->low, B->low, tau);
    if (B->wep != a->wep) a->wep = B->wep, a->wepT = now;

    // ---- clips, mixed bone by bone relative to the parent
    float w[NCL] = {(1 - c) * (1 - m), (1 - c) * m * (1 - run), (1 - c) * m * run * (1 - spr), (1 - c) * m * spr, c * (1 - m), c * m}, k0 = 1 - a->air;
    for (int i = 0; i < NCL; i++) w[i] *= k0;
    w[CL_JUMP] = a->air;
    Transform loc[56] = {0};
    Vector3 foot[2] = {0};
    Quaternion footQ[2] = {0};
    const Transform *fr[NCL];
    for (int i = 0; i < CL_DEATH; i++) {
        const ModelAnimation *an = &botA[clipI[i]];
        float u = i == CL_AIM ? 0 : i == CL_JUMP ? fmodf(now * 0.4f, 1) : i == CL_CROUCH ? fmodf(now / 2.93f, 1) : a->ph;
        fr[i] = an->framePoses[(int)(u * (an->frameCount - 1) + 0.5f) % an->frameCount];
        if (w[i] < 1e-3f) continue;
        for (int j = 0; j < n; j++) {
            int p = botM.bones[j].parent;
            Vector3 t = fr[i][j].translation;
            Quaternion q = fr[i][j].rotation;
            if (p >= 0) { Quaternion ip = QuaternionInvert(fr[i][p].rotation); t = Vector3RotateByQuaternion(Vector3Subtract(t, fr[i][p].translation), ip), q = QuaternionMultiply(ip, q); }
            float s = loc[j].rotation.x * q.x + loc[j].rotation.y * q.y + loc[j].rotation.z * q.z + loc[j].rotation.w * q.w < 0 ? -w[i] : w[i];
            loc[j].translation = Vector3Add(loc[j].translation, Vector3Scale(t, w[i])), loc[j].rotation = QuaternionAdd(loc[j].rotation, QuaternionScale(q, s));
        }
        for (int s = 0; s < 2; s++) { // where the clips themselves put the feet
            Quaternion q = fr[i][bn[BN_FTR + s]].rotation;
            foot[s] = Vector3Add(foot[s], Vector3Scale(fr[i][bn[BN_FTR + s]].translation, w[i])), footQ[s] = QuaternionAdd(footQ[s], QuaternionScale(q, footQ[s].x * q.x + footQ[s].y * q.y + footQ[s].z * q.z + footQ[s].w * q.w < 0 ? -w[i] : w[i]));
        }
    }
    for (int j = 0; j < n; j++) {
        int p = botM.bones[j].parent;
        Quaternion q = QuaternionNormalize(loc[j].rotation);
        if (upperB[j] && p >= 0) q = qmix(q, QuaternionMultiply(QuaternionInvert(fr[CL_AIM][p].rotation), fr[CL_AIM][j].rotation), fingerB[j] ? 1 : kind == 2 && j != bn[BN_S1] ? 0.55f : 0.72f); // the back stays calm over the legs
        botPose[j] = p < 0 ? (Transform){loc[j].translation, q, {1, 1, 1}} : (Transform){Vector3Add(botPose[p].translation, Vector3RotateByQuaternion(loc[j].translation, botPose[p].rotation)), QuaternionMultiply(botPose[p].rotation, q), {1, 1, 1}};
    }

    // ---- back and head toward the aim
    Vector3 up = {0, 1, 0}, side = Vector3RotateByAxisAngle((Vector3){1, 0, 0}, up, tw * DEG2RAD); // side: bending about it by + leans forward
    float blade = (longG ? -26 : 0) * (1 - 0.3f * a->mv), ht = now - B->hitT, hk = B->hitT > 0 && ht >= 0 && ht < 0.5f ? sinf(fminf(ht / 0.07f, 1) * PI / 2) * expf(-ht * 9) : 0, sh = now - B->shotT, kick = B->shotT > 0 && sh >= 0 && sh < 0.5f ? expf(-sh * 16) : 0;
    float bend = -B->pitch * 0.55f - 5 * kick - 14 * hk + 0.8f * sinf(now * 1.8f + B->id); // and they breathe
    for (int k = 0; k < 3; k++) turn_bone(bn[BN_S1 + k], QuaternionMultiply(QuaternionFromAxisAngle(side, bend * (float[]){.25f, .35f, .4f}[k] * DEG2RAD), QuaternionFromAxisAngle(up, (tw + blade + 10 * hk) * (float[]){.3f, .35f, .35f}[k] * DEG2RAD)));
    for (int k = 0; k < 2; k++) { // neck half of the way, head the rest: level and on the target, cheek toward the stock
        Quaternion q = QuaternionMultiply(QuaternionMultiply(QuaternionFromAxisAngle(up, tw * DEG2RAD), QuaternionFromEuler((-B->pitch * 0.9f + (longG ? 4 : 0) - 8 * hk) * DEG2RAD, 0, (longG && !B->low ? 7 : 0) * DEG2RAD)), fr[CL_AIM][bn[BN_NECK + k]].rotation);
        turn_bone(bn[BN_NECK + k], qmix(QuaternionIdentity(), QuaternionMultiply(q, QuaternionInvert(botPose[bn[BN_NECK + k]].rotation)), k ? 1 : 0.5f));
    }

    // ---- head on its hitbox, feet on the ground
    float ld = now - a->landT, dip = ld >= 0 && ld < 0.45f ? 0.13f * sinf(sstep(0, 0.45f, sqrtf(ld / 0.45f) * 0.45f) * PI) : 0;
    Vector3 e = Vector3Subtract(botPose[bn[BN_HEAD]].translation, (Vector3){0, (B->eye.y - B->p.y) / sc - 0.18f, 0});
    float drop = 0, r0 = (180 - a->leg) * DEG2RAD, cr = cosf(r0), sr = sinf(r0);
    for (int s = 0; s < 2; s++) {
        foot[s].z = (foot[s].z - loc[bn[BN_HIPS]].translation.z) * Lerp(1, longer, m) + loc[bn[BN_HIPS]].translation.z;
        foot[s].x -= e.x, foot[s].z -= e.z;
        float g = 0;
        if (B->id && ONMAP && MD->v && !FNITE && !B->air) { // steps and slopes
            Vector3 q = {B->p.x + (foot[s].x * cr + foot[s].z * sr) * sc, 0, B->p.z + (foot[s].z * cr - foot[s].x * sr) * sc};
            g = floor_h(q.x, q.z) - B->p.y, g = fabsf(g) < 0.6f ? g / sc : 0;
        }
        a->foot[s] = still ? g : Lerp(a->foot[s], g, 1 - expf(-dt * 18)), drop = fminf(drop, a->foot[s]);
    }
    float dy = -e.y * (1 - a->air) - dip * (1 - a->air) + drop * 0.7f;
    for (int j = 0; j < n; j++) botPose[j].translation = Vector3Add(botPose[j].translation, (Vector3){-e.x, a->air > 0.5f ? -e.y : dy, -e.z});
    if (a->air < 0.98f) for (int s = 0; s < 2; s++) {
        int th = bn[BN_THR + s], sn = bn[BN_SHR + s], ft = bn[BN_FTR + s];
        Vector3 to = Vector3Lerp(Vector3Add(foot[s], (Vector3){0, a->foot[s], 0}), botPose[ft].translation, a->air);
        limb_ik(th, sn, ft, to, Vector3Add(botPose[sn].translation, (Vector3){0, 0, 0.35f}));
        turn_bone(ft, QuaternionMultiply(QuaternionNormalize(footQ[s]), QuaternionInvert(botPose[ft].rotation)));
    }

    // ---- weapon and arms
    a->gun = armed, a->mag = a->magR = (Vector3){0}, a->bolt = a->cyl = 0, a->parts = mi < WP_KNIFE ? GUN_PARTS(mi) & (mi == WP_PUMP ? 13 : 15) : 1;
    if (armed) {
        float sw = Clamp((now - a->wepT) / 0.42f, 0, 1), o[6], u = B->rel > 0 && B->rel < 1 && mi < WP_KNIFE ? B->rel : -1, low = fmaxf(a->low, 1 - sstep(0.1f, 1, sw)), busy = u >= 0 ? sstep(0, .12f, u) * (1 - sstep(.82f, 1, u)) : 0;
        Vector3 shR = botPose[bArm[0][0]].translation, shL = botPose[bArm[1][0]].translation, out = Vector3Normalize(Vector3Subtract(shR, shL)), mid = Vector3Lerp(shR, shL, 0.5f);
        Vector3 pk = Vector3Add(Vector3Lerp(shR, shL, 0.16f), Vector3Add((Vector3){0, -0.045f, 0}, Vector3Scale(Vector3CrossProduct(out, up), -0.05f)));
        Vector3 tg = Vector3RotateByAxisAngle((Vector3){0, (B->eye.y - B->p.y + 10 * tanf(B->pitch * DEG2RAD)) / sc, 10 / sc}, up, tw * DEG2RAD), fa = Vector3Normalize(Vector3Subtract(tg, longG ? pk : mid)), fwd = Vector3CrossProduct(side, up);
        Vector3 fl = Vector3Normalize(Vector3Add(Vector3Scale(fwd, longG ? 1 : 0.8f), Vector3Add((Vector3){0, longG ? -0.8f : -1.1f, 0}, Vector3Scale(side, longG ? 0.35f : 0)))); // low ready, across the body
        fa = Vector3Normalize(Vector3Lerp(fa, fl, low));
        fa = Vector3RotateByAxisAngle(fa, side, (-3.5f * kick - 14 * busy) * DEG2RAD);
        if (kind == 2) fa = Vector3Normalize(Vector3Add(fwd, (Vector3){0, 0.25f, 0}));
        Vector3 z = Vector3Negate(fa), y = Vector3Normalize(Vector3Subtract(up, Vector3Scale(fa, fa.y))), x = Vector3CrossProduct(y, z);
        float roll = (busy * (kind == 1 ? 12 : -24)) * DEG2RAD;
        x = Vector3RotateByAxisAngle(x, z, roll), y = Vector3RotateByAxisAngle(y, z, roll);
        float butt = Clamp(wpBox[mi][0].max.z, 0.30f, 0.50f);
        Vector3 at = longG ? Vector3Add(Vector3Add(pk, Vector3Scale(y, 0.03f)), Vector3Scale(fa, butt - 0.045f * kick))
                   : kind == 1 ? Vector3Add(mid, Vector3Add(Vector3Scale(fa, Lerp(0.47f, 0.30f, fmaxf(low, 0.6f * busy)) - 0.05f * kick), Vector3Add(Vector3Scale(out, 0.03f), (Vector3){0, Lerp(0.09f, -0.12f, fmaxf(low, 0.5f * busy)), 0})))
                   : Vector3Add(shR, Vector3Add(Vector3Scale(fwd, 0.34f), Vector3Add((Vector3){0, -0.24f, 0}, Vector3Scale(out, 0.02f))));
        float st = now - B->swingT;
        if (kind == 2 && B->swingT > 0 && st >= 0 && st < 0.4f) { // knife across the front and back
            float q = sinf(sstep(0, 0.4f, st) * PI);
            at = Vector3Add(at, Vector3Add(Vector3Scale(out, -0.42f * q), Vector3Add(Vector3Scale(fwd, 0.2f * q), (Vector3){0, 0.12f * q, 0})));
        }
        a->rm = (Matrix){x.x, y.x, z.x, at.x, x.y, y.y, z.y, at.y, x.z, y.z, z.z, at.z, 0, 0, 0, 1};
        Vector3 poleR = Vector3Add(Vector3Add(shR, Vector3Scale(out, 0.5f)), (Vector3){0, -1, 0}), poleL = Vector3Add(Vector3Subtract(shL, Vector3Scale(out, 0.35f)), (Vector3){0, -1, 0});
        float tt = now - B->throwT, thr = B->throwT > 0 && tt >= 0 && tt < 0.6f ? sinf(sstep(0, 0.6f, tt) * PI) : 0; // over the shoulder
        if (kind == 2) {
            static const float LOOSE[20] = {[4] = 25, 30, 20, 0, 30, 35, 20, 0, 35, 40, 25, 0, 40, 40, 25};
            const int *b = bArm[1];
            body_hand(0, GRIPS[mi][R_GRIP], a->rm, poleR, 1);
            limb_ik(b[0], b[1], b[2], Vector3Add(shL, Vector3Add(Vector3Scale(fwd, 0.33f), Vector3Add((Vector3){0, -0.13f, 0}, Vector3Scale(out, 0.1f)))), poleL), body_fingers(1, LOOSE); // the free hand guards the chest
        } else {
            Vector3 mo = magOff, mr = magRot;
            float bz = boltZ, br = boltR;
            magOff = magRot = (Vector3){0}, boltZ = boltR = 0;
            Grip l = hand_grip(mi, L_FORE, 1);
            if (u >= 0) {
                const Reload *k = reload_mi(mi);
                track(k->mag, u, o), magOff = (Vector3){o[0], o[1], o[2]}, magRot = (Vector3){o[3], o[4], o[5]}, l = hand_at(mi, k->left, u, 1);
                if (mi == WP_SHERIFF) a->cyl = REV_OPEN(u), a->parts |= REV_LOADER(u) ? 2 : 0;
                if (mi == WP_PUMP && u < .75f && fmodf(u + .1f, .15f) < .09f) a->parts |= 2;
            } else if (sh >= 0 && sh < 0.12f && B->shotT > 0 && !SNIP(mi) && mi != WP_PUMP && mi != WP_SHERIFF) boltZ = 0.05f * (1 - sh / 0.12f);
            a->mag = magOff, a->magR = magRot, a->bolt = boltZ;
            magOff = mo, magRot = mr, boltZ = bz, boltR = br;
            body_hand(1, l, a->rm, poleL, 1 - 0.85f * thr);
            body_hand(0, GRIPS[mi][R_GRIP], a->rm, poleR, 1);
        }
        if (thr > 0) { // the free arm throws
            const int *b = bArm[1];
            Vector3 to = Vector3Add(shL, Vector3Add(Vector3Scale(fwd, Lerp(-0.25f, 0.5f, sstep(0.12f, 0.35f, tt))), (Vector3){0, 0.35f, 0}));
            limb_ik(b[0], b[1], b[2], Vector3Lerp(botPose[b[2]].translation, to, thr), Vector3Add(shL, Vector3Scale(out, -1)));
        }
    }
    memcpy(a->pose, botPose, n * sizeof *botPose);
    a->ry = 180 - a->leg, a->root = B->p;
}
static void body_fall(const Body *B, Anim *a, float now) { // from how they stood into the fall
    const ModelAnimation *an = &botA[clipI[CL_DEATH]];
    if (!a->dead) memcpy(a->fell, a->pose, sizeof a->fell), a->dead = 1;
    float t = now - B->deadT, k = a->t > 0 ? sstep(0, 0.22f, t) : 1;
    int f = (int)(fmaxf(t, 0) * 60);
    const Transform *d = an->framePoses[f < an->frameCount ? f : an->frameCount - 1];
    for (int j = 0; j < botM.boneCount; j++) a->pose[j].translation = Vector3Lerp(a->fell[j].translation, d[j].translation, k), a->pose[j].rotation = qmix(a->fell[j].rotation, d[j].rotation, k), a->pose[j].scale = (Vector3){1, 1, 1};
}
static void draw_body(const Body *B, float now, int mode) { // mode 0: shadow (whole body), 1: first person (head, chest and arms gone: look down to see legs and feet), 2: whole body seen from outside
    if (!bodyOK) return;
    static Anim pic;
    Anim *a = B->id > 0 && B->id < NBID ? &anims[B->id] : &pic;
    float sc = EYE / 1.7f;
    int mi = wp_of(B->wep, B->knife >= 0 && B->knife < 5 ? B->knife : 2), dead = B->deadT > 0;
    if (dead) body_fall(B, a, now);
    else if (!B->id || a->t != now || Vector3Distance(a->root, B->p) > 1e-4f) body_pose(B, a, now), a->dead = 0; // once a frame, not once a pass
    memcpy(botPose, a->pose, botM.boneCount * sizeof *botPose);
    if (mode == 1) // first person: the camera sits in the head, so head, chest and arms collapse to a point (hips and legs stay)
        for (int j = 0; j < botM.boneCount; j++) if (upperB[j]) botPose[j].scale = (Vector3){0, 0, 0};
    bot_bones();
    rlPushMatrix();
    rlTranslatef(B->p.x, B->p.y, B->p.z);
    rlRotatef(a->ry, 0, 1, 0);
    if (mode == 1) { Vector3 b = Vector3RotateByAxisAngle((Vector3){0, 0, -0.1f - 0.45f * Clamp(-B->pitch / 80, 0, 1)}, (Vector3){0, 1, 0}, (a->leg - B->yaw) * DEG2RAD); rlTranslatef(b.x, 0, b.z); } // body behind the eyes, further back the more you look down: legs and feet show, the cut-off waist stays out of view
    rlScalef(sc, sc, sc);
    float fl = B->hitT > 0 ? 1 - Clamp((now - B->hitT) / 0.2f, 0, 1) : 0;
    if (SOLDIER) draw_soldier(B->suit, fl * 0.35f, mode == 1);
    else set_bones(1);
    for (int m = 0; !SOLDIER && m < botM.meshCount; m++) {
        if (mode == 1 && botM.meshMaterial[m] == 2) continue; // first person: no glowing joints in your view
        Material mt = botM.materials[botM.meshMaterial[m]];
        int jn = botM.meshMaterial[m] == 2;
        mt.maps[MATERIAL_MAP_ALBEDO].color = jn ? B->joint : ColorLerp(botM.meshMaterial[m] == 1 ? B->suit : mt.maps[MATERIAL_MAP_ALBEDO].color, WHITE, fl * 0.35f); // 1 uniform (tinted), 2 gloves (glow), 3+ skin / hair / eyes as loaded
        set_em(jn && mode == 2 && !dead ? 0.8f : 0);
        DrawMesh(botM.meshes[m], mt, botM.transform);
    }
    set_em(0), set_bones(0);
    if (mode == 2 && !SOLDIER) draw_gear(ColorBrightness(B->suit, -0.25f), fl * 0.35f);
    if (a->gun && mode != 1) {
        Matrix rm = a->rm;
        if (dead) { // it drops out of the hands and lies down on its side
            float t = now - B->deadT, y0 = rm.m13, lie = 0.05f, tf = sqrtf(fmaxf(y0 - lie, 0) / 4.9f), k = Clamp(t / fmaxf(tf, 0.05f), 0, 1);
            rm = MatrixMultiply(MatrixRotateZ(80 * DEG2RAD * k), rm);
            Quaternion q = QuaternionFromMatrix(rm), flat = QuaternionMultiply(QuaternionFromAxisAngle((Vector3){0, 1, 0}, atan2f(rm.m8, rm.m10)), QuaternionFromAxisAngle((Vector3){0, 0, 1}, 86 * DEG2RAD));
            Matrix r2 = QuaternionToMatrix(qmix(q, flat, k * k));
            r2.m12 = rm.m12, r2.m13 = fmaxf(lie, y0 - 4.9f * t * t), r2.m14 = rm.m14 + 0.25f * k, rm = r2;
        }
        rlPushMatrix(), rlMultMatrixf(MatrixToFloat(rm));
        Vector3 mo = magOff, mr = magRot;
        float bz = boltZ, br = boltR;
        magOff = a->mag, magRot = a->magR, boltZ = a->bolt, boltR = 0, cylO = a->cyl;
        int fin = B->skin ? B->skin - 1 : S.gunSkin;
        if (mi == WP_KNIFE + 1) draw_balisong(1, fin);
        else draw_wp(mi, a->parts, fin);
        cylO = 0, magOff = mo, magRot = mr, boltZ = bz, boltR = br;
        rlPopMatrix();
    }
    rlPopMatrix();
}
static int step_due(float *acc, int id, float adv, float now) { // the sound of a step, when the foot comes down if somebody is in view, else by the distance covered
    const Anim *a = &anims[id];
    float v = now - a->t < 0.05f && a->t <= now ? fmodf(a->ph * 2 + 0.84f, 1) : fmodf(*acc + adv, 1), d = fabsf(v - *acc);
    return *acc = v, d > 0.5f;
}
