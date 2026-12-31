// Players seen from outside, and your own legs. Clips are blended by speed with their steps in phase, legs turn to where the player goes, back and gun to where they aim,
// feet are put on the ground by IK, the head stays on its hitbox, hands go on the grips of the weapon and reload it with the tracks of your own hands.
// Skipped: physics ragdolls, motion matching.
enum { CL_AIM, CL_WALK, CL_JOG, CL_SPRINT, CL_CROUCH, CL_CRWALK, CL_JUMP, CL_DEATH, NCL };
static const char *CLIPS[NCL] = {"Pistol_Aim_Neutral", "Walk_Loop", "Jog_Fwd_Loop", "Sprint_Loop", "Crouch_Idle_Loop", "Crouch_Fwd_Loop", "Jump_Loop", "Death01"};
enum { BN_HIPS, BN_S1, BN_S2, BN_S3, BN_NECK, BN_HEAD, BN_THR, BN_THL, BN_SHR, BN_SHL, BN_FTR, BN_FTL, BN_MIDR, BN_MIDL, BN_IDXR, BN_IDXL, BN_PNKR, BN_PNKL, NBN };
static const char *BONES[NBN] = {"DEF-hips", "DEF-spine.001", "DEF-spine.002", "DEF-spine.003", "DEF-neck", "DEF-head", "DEF-thigh.R", "DEF-thigh.L", "DEF-shin.R", "DEF-shin.L", "DEF-foot.R", "DEF-foot.L",
    "DEF-f_middle.01.R", "DEF-f_middle.01.L", "DEF-f_index.01.R", "DEF-f_index.01.L", "DEF-f_pinky.01.R", "DEF-f_pinky.01.L"};
typedef struct { // soft: turns at once in the game, shown with a turn. id: whose movement this continues, 0: a still picture. shotT, hitT, throwT: times. rel: reload 0..1, 0: none. low: 1 gun down, not aiming. ads: 1 down the sights. deadT: falls since then
    Vector3 p, v, eye; float yaw, pitch, duck, ph; int wep, air, knife; Color suit, joint; int skin; int id; float shotT, hitT, throwT, rel, low, deadT, swingT, ads; int soft;
} Body;
#define BID_BOT(i) (1 + (i))
#define BID_ME (1 + NBOT)
#define BID_SEAT(i) (2 + NBOT + (i))
#define NBID (13 + NBOT)
typedef struct {
    float t, ph, leg, legV, mv, air, landT, wepT, low, ads, yaw, yawV, pitch, pitchV, stepT; // leg: where the hips point (yaw)
    Vector3 v, vs, lean, leanV, off, foot[2], footV[2], at[2], slip[2], slipV[2], slip0; float footY[2], lift[2], liftV[2], sink, sinkV, airV; int up[2], wep, inAir, back, turn, gun, dead, stepF; // vs: v, slower. lean: into every start and stop. off: the head in the clips over their feet. foot: where each stands on the map (m), footY: where it points. slip: how far that is from where the clip wants it, y: degrees. at: that place, y: how high the foot was. lift: more than in the clip. up: on its way there. stepF: the foot that puts it right with a step, 1 or 2, stepT: how far it is. sink: the hips, so that the legs reach

    Transform pose[56], fell[56]; Matrix rm; // fell: how they stood when they died
    Vector3 root, mag, magR, muz, muzF, hip; float ry, bolt, cyl; int parts; // muz, muzF: the muzzle in the world and where it points. hip: from under the head to the hips
} Anim;
static Anim anims[NBID];
static int bn[NBN], clipI[NCL], bodyOK; // -1: not there
static unsigned char upperB[56], fingerB[56], under[56][56];
static const float STRIDE[NCL] = {0, 0.69f, 1.164f, 1.077f, 0, 0.76f}; // m a foot goes forth and back in the built-in clips
static float clipN[NCL], clipR[NCL]; // stored frames in one round of the clip; what makes its steps as long as the built-in ones
static int fing[2][4][3]; // right, left; index finger .. little finger; joints
static Vector3 fingAx[2][4][3]; // what they curl about, in their own frame
static Quaternion qmix(Quaternion a, Quaternion b, float w) { return QuaternionNlerp(a, a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? (Quaternion){-b.x, -b.y, -b.z, -b.w} : b, w); }
static float wrap180(float a) { return remainderf(a, 360); }
static void body_init(void) { // after the bot is loaded
    bodyOK = botAN > 0 && botM.meshCount && botM.boneCount <= 53;
    for (int i = 0; i < NBN && bodyOK; i++) if ((bn[i] = bone_of(&botM, BONES[i])) < 0) bodyOK = 0;
    for (int i = 0; i < NCL && bodyOK; i++) {
        clipI[i] = -1;
        for (int k = 0; k < botAN; k++) if (!strcmp(botA[k].name, CLIPS[i])) clipI[i] = k;
        if (clipI[i] < 0) clipI[i] = clipI[CL_AIM]; // a modded body without the newer clips: stands
    }
    for (int i = 0; i < NCL && bodyOK; i++) { // the walk comes with every frame twice: the mean with both neighbours makes even steps of that. Only once for a clip that stands in for others
        const ModelAnimation *an = &botA[clipI[i]];
        int n = an->frameCount, done = 0;
        clipN[i] = n - 1 + (i != CL_DEATH && Vector3Distance(an->framePoses[0][bn[BN_FTR]].translation, an->framePoses[n - 1][bn[BN_FTR]].translation) > 0.02f); // its last frame is the first again, or the one before that
        for (int k = 0; k < i; k++) done |= clipI[k] == clipI[i];
        for (int j = 0; j < botM.boneCount && i != CL_DEATH && !done && n > 2; j++) {
            Transform f0 = an->framePoses[0][j], p = an->framePoses[clipN[i] < n ? n - 2 : n - 1][j];
            for (int f = 0; f < n; f++) {
                Transform *t = &an->framePoses[f][j], was = *t, nx = f < n - 1 ? an->framePoses[f + 1][j] : f0;
                t->translation = Vector3Lerp(t->translation, Vector3Lerp(p.translation, nx.translation, 0.5f), 0.5f), t->rotation = qmix(t->rotation, qmix(p.rotation, nx.rotation, 0.5f), 0.5f), p = was;
            }
        }
        float lo = 9, hi = -9;
        for (int f = 0; f < n; f++) { float z = an->framePoses[f][bn[BN_FTR]].translation.z - an->framePoses[f][bn[BN_HIPS]].translation.z; lo = fminf(lo, z), hi = fmaxf(hi, z); }
        clipR[i] = IMPORTED && STRIDE[i] > 0 && hi - lo > 0.1f ? STRIDE[i] / (hi - lo) : 1;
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
static const Transform *clip_at(int i, float u) { // u 0..1 of the clip, between two stored frames: on the nearest one legs tick
    static Transform o[NCL][56];
    const ModelAnimation *an = &botA[clipI[i]];
    float f = u * clipN[i];
    const Transform *a = an->framePoses[(int)f % an->frameCount], *b = an->framePoses[((int)f + 1) % an->frameCount];
    for (int j = 0; j < botM.boneCount; j++) o[i][j] = (Transform){Vector3Lerp(a[j].translation, b[j].translation, f - floorf(f)), qmix(a[j].rotation, b[j].rotation, f - floorf(f)), {1, 1, 1}};
    return o[i];
}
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
static void body_pose(const Body *B0, Anim *a, float now) { // fills a->pose, a->rm
    Body T = *B0, *B = &T;
    float sc = EYE / 1.7f, dt = now - a->t, tau = 1;
    int n = botM.boneCount, vs = VHUD && B->id > 0, still = !B->id || dt < 0 || dt > 0.4f || a->t <= 0;
    a->t = now;
    if (still) dt = 0, a->v = a->vs = B->v, a->leg = B->yaw, a->ph = B->ph / 3, a->wep = B->wep, a->wepT = a->landT = -9, a->low = B->low, a->ads = B->ads, a->inAir = B->air, a->air = B->air, a->back = a->turn = a->dead = a->stepF = 0, a->yaw = B->yaw, a->pitch = B->pitch, a->legV = a->yawV = a->pitchV = a->airV = a->sinkV = 0, a->slip[0] = a->slip[1] = (Vector3){0};
    else tau = 1 - expf(-dt * 12);
    if (B->id != BID_ME && !still) { // turns have a start and an end
        float w = B->soft ? 14 : 45;
        a->yaw = B->yaw - wrap180(B->yaw - a->yaw);
        B->yaw = a->yaw = spring(a->yaw, B->yaw, &a->yawV, w, dt), B->pitch = a->pitch = spring(a->pitch, B->pitch, &a->pitchV, w, dt);
    }

    // ---- where they go
    a->v = Vector3Lerp(a->v, B->v, 1 - expf(-dt * 20)), a->vs = Vector3Lerp(a->vs, a->v, 1 - expf(-dt * 5));
    float hs = hypotf(a->v.x, a->v.z) / sc, go = atan2f(a->v.x, -a->v.z) * RAD2DEG, rel = hs > 0.3f ? wrap180(go - B->yaw) : 0; // m/s of a real person; walking direction off the view
    int mi = wp_of(B->wep, B->knife >= 0 && B->knife < 5 ? B->knife : 2), kind = B->wep & 7, bare = kind == 2 || kind == 5, longG = kind == 0 || (kind > 2 && !bare), armed = wpModel[mi].meshCount > 0;
    a->ads = Clamp(B->ads, a->ads - dt / 0.083f, a->ads + dt / 0.083f); // as fast as your own
    int back = hs > 0.5f ? fabsf(rel) > (a->back ? 68 : 112) : a->back, flip = !still && back != a->back; // straight to the side: as before, no turn of the hips to the other side
    if (back) rel = wrap180(rel + 180);
    float mv = Clamp(hs / 0.9f, 0, 1), stand = longG ? 24 : kind == 1 ? 8 : 18, want = B->yaw + (mv > 0.05f ? Lerp(stand, Clamp(rel, vs ? -48 : -72, vs ? 48 : 72), sstep(0.2f, 2.2f, hs)) : stand), diff = wrap180(want - a->leg);
    if (still) a->leg = want, a->mv = mv;
    a->mv = Lerp(a->mv, mv, tau);
    if (mv > 0.05f) a->turn = 0;
    else if (fabsf(diff) > (vs ? 70 : 50)) a->turn = 1; // stands: the feet stay until the body has turned too far, then step after it
    else if (fabsf(diff) < 3) a->turn = 0;
    if (mv > 0.05f || a->turn) a->leg = spring(a->leg, a->leg + diff, &a->legV, mv > 0.05f ? 13 : 10, dt), diff = wrap180(want - a->leg);
    else a->leg += a->legV * dt, a->legV *= expf(-dt * 20);
    float m = a->mv, tw = Clamp(wrap180(a->leg - B->yaw), -88, 88), c = sstep(0, 1, B->duck) * 0.74f; // tw: from the legs to the view, about +y
    a->leg = B->yaw + tw; // the back turns no further
    float run = Clamp((hs - 1.1f) / 4.84f, 0, 1), spr = Clamp((hs - 5.94f) / 2.7f, 0, 1);
    float step = Lerp(Lerp(Lerp(1.5f, 5.4f, run), 5.6f, spr), 1.45f, c), hz = fmaxf(fminf(0.7f + 0.19f * hs, 1.7f), hs / (1.8f * step)), longer = hs / (hz * step); // step: m the clips go in one round of two steps. longer: their steps stretched until the feet stand still on the ground
    if (flip) a->back = back, a->ph = Lerp(2.4f, 2.22f, run) - a->ph; // the same step the other way: the foot on the ground stays the one it is
    a->ph += (back ? -1 : 1) * dt * hz, a->ph -= floorf(a->ph);
    if (a->inAir && !B->air) a->landT = now;
    a->inAir = B->air, a->air = still ? B->air : spring(a->air, B->air, &a->airV, 24, dt), a->low = Lerp(a->low, B->low, tau);
    if (B->wep != a->wep) a->wep = B->wep, a->wepT = now;

    // ---- clips, mixed bone by bone relative to the parent
    float w[NCL] = {(1 - c) * (1 - m), (1 - c) * m * (1 - run), (1 - c) * m * run * (1 - spr), (1 - c) * m * spr, c * (1 - m), c * m}, k0 = 1 - a->air;
    for (int i = 0; i < NCL; i++) w[i] *= k0;
    w[CL_JUMP] = a->air;
    Transform loc[56] = {0};
    Vector3 foot[2] = {0};
    float reach[2] = {0}; // how far ahead of the hips the step is
    Quaternion footQ[2] = {0};
    const Transform *fr[NCL];
    for (int i = 0; i < CL_DEATH; i++) {
        if (w[i] < 1e-3f && i != CL_AIM) continue;
        fr[i] = clip_at(i, i == CL_AIM ? 0 : i == CL_JUMP ? fmodf(now * 0.4f, 1) : i == CL_CROUCH ? fmodf(now / 2.93f, 1) : a->ph);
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
            Vector3 f = fr[i][bn[BN_FTR + s]].translation;
            if (i != CL_AIM && i != CL_CROUCH && i != CL_JUMP) reach[s] += (f.z - fr[i][bn[BN_HIPS]].translation.z) * w[i] * clipR[i], f.z = fr[i][bn[BN_HIPS]].translation.z;
            foot[s] = Vector3Add(foot[s], Vector3Scale(f, w[i])), footQ[s] = QuaternionAdd(footQ[s], QuaternionScale(q, footQ[s].x * q.x + footQ[s].y * q.y + footQ[s].z * q.z + footQ[s].w * q.w < 0 ? -w[i] : w[i]));
        }
    }
    for (int j = 0; j < n; j++) {
        int p = botM.bones[j].parent;
        Quaternion q = QuaternionNormalize(loc[j].rotation);
        if (upperB[j] && p >= 0) q = qmix(q, QuaternionMultiply(QuaternionInvert(fr[CL_AIM][p].rotation), fr[CL_AIM][j].rotation), fingerB[j] ? 1 : vs && !bare ? 1 : kind == 2 && j != bn[BN_S1] ? 0.55f : 0.72f); // the back stays calm over the legs
        botPose[j] = p < 0 ? (Transform){loc[j].translation, q, {1, 1, 1}} : (Transform){Vector3Add(botPose[p].translation, Vector3RotateByQuaternion(loc[j].translation, botPose[p].rotation)), QuaternionMultiply(botPose[p].rotation, q), {1, 1, 1}};
    }

    // ---- the weight goes with every start, stop and turn
    float lg = a->leg * DEG2RAD, k1 = 3.2f * DEG2RAD * (1 - a->air) * (1 - 0.6f * c), ax = Clamp((a->v.x - a->vs.x) / sc, -4, 4) * k1, az = Clamp((a->v.z - a->vs.z) / sc, -4, 4) * k1;
    a->lean.x = spring(a->lean.x, ax * sinf(lg) - az * cosf(lg), &a->leanV.x, 18, dt), a->lean.z = spring(a->lean.z, ax * cosf(lg) + az * sinf(lg), &a->leanV.z, 18, dt);
    if (still) a->lean = a->leanV = (Vector3){0};
    turn_bone(bn[BN_HIPS], QuaternionMultiply(QuaternionFromAxisAngle((Vector3){1, 0, 0}, a->lean.x), QuaternionFromAxisAngle((Vector3){0, 0, 1}, a->lean.z)));

    // ---- a fighter's stance: knees soft, feet apart. Valorant (vs), traced from the replay view: upright with a gun, bent forward with a knife or with the hand at the holster. CS2 is bent half as much. st: how much of it, for those in the round only: not in pictures, not in the lobby, not for your own legs
    float pull = vs && kind == 1 && armed && B->shotT < a->wepT ? now - a->wepT : 9, holster = 1 - sstep(0.17f, 0.34f, pull), sky = 1 - sstep(0.7f, 0.92f, pull); // a pistol comes out of the holster, waits muzzle up beside the head, then aims. A shot cuts it short
    Vector3 up = {0, 1, 0}, side = Vector3RotateByAxisAngle((Vector3){1, 0, 0}, up, tw * DEG2RAD); // side: bending about it by + leans forward
    float st = B->id <= 0 || B->id >= BID_ME ? 0 : VAL ? 1 : 0.5f, going = m * run, stance = st * (1 - m) * (1 - 0.6f * c) * k0;
    Vector3 fwd0 = botPose[bn[BN_HEAD]].translation;
    turn_bone(bn[BN_HIPS], QuaternionFromAxisAngle(side, st * (1 - 0.7f * c) * (1 - 0.5f * a->air) * (1 - 0.5f * a->low) * (vs && !bare ? 3 + 2 * a->ads + 13 * holster - (back ? 2 : 9) * going : 13 + (back ? -4 : 4) * going + (kind == 2 && !back ? 12 * going : 0)) * DEG2RAD));
    if (vs && !bare && c < 1 && a->air < 1) { // with a gun the shoulders do not swing with the steps, whatever the hips do
        const Transform *h = &fr[CL_AIM][bn[BN_S1]];
        Vector3 q0 = Vector3RotateByQuaternion((Vector3){1, 0, 0}, h->rotation), q1 = Vector3RotateByQuaternion((Vector3){1, 0, 0}, botPose[bn[BN_S1]].rotation);
        turn_bone(bn[BN_S1], QuaternionFromAxisAngle(up, m * wrap180((atan2f(q0.z, q0.x) - atan2f(q1.z, q1.x)) * RAD2DEG) * -DEG2RAD));
    }
    fwd0 = Vector3Subtract(botPose[bn[BN_HEAD]].translation, fwd0); // how far that moves the head: taken back in full below

    // ---- back and head toward the aim
    float blade = (longG ? -26 : 0) * (vs ? 1 : 1 - (0.3f - 0.65f * st) * a->mv), ht = now - B->hitT, hk = B->hitT > 0 && ht >= 0 && ht < 0.5f ? sinf(fminf(ht / 0.07f, 1) * PI / 2) * expf(-ht * 9) : 0, sh = now - B->shotT, heavy = SNIP(mi) || BRK(mi) || mi == WP_GAVEL || mi == WP_PUMP || mi == WP_SHERIFF || mi == WP_DEAGLE, kick = B->shotT > 0 && sh >= 0 && sh < 0.6f && !bare ? expf(-sh * (heavy ? 8 : 15)) * (heavy ? 2 : 1) : 0, jolt = kick * sinf(B->shotT * 977), shake = vs ? 0.25f : 1; // jolt: to a side, another one each shot
    float bend = -B->pitch * 0.55f - 5 * kick * shake - 14 * hk + 0.8f * sinf(now * 1.8f + B->id); // and they breathe
    for (int k = 0; k < 3; k++) turn_bone(bn[BN_S1 + k], QuaternionMultiply(QuaternionFromAxisAngle(side, bend * (float[]){.25f, .35f, .4f}[k] * DEG2RAD), QuaternionFromAxisAngle(up, (tw + blade + 10 * hk + (1.5f * jolt - 3 * kick) * shake) * (float[]){.3f, .35f, .35f}[k] * DEG2RAD)));
    float cheek = vs ? 1.4f * a->ads : 1; // on the stock: down the sights only
    for (int k = 0; k < 2; k++) { // neck half of the way, head the rest: level and on the target, cheek toward the stock
        Quaternion q = QuaternionMultiply(QuaternionMultiply(QuaternionFromAxisAngle(up, tw * DEG2RAD), QuaternionFromEuler((-B->pitch * 0.9f + (longG ? 4 * cheek : 0) - 8 * hk - 2.5f * kick * shake) * DEG2RAD, 0, ((longG && !B->low ? 7 * cheek : 0) + 2 * jolt * shake) * DEG2RAD)), fr[CL_AIM][bn[BN_NECK + k]].rotation);
        turn_bone(bn[BN_NECK + k], qmix(QuaternionIdentity(), QuaternionMultiply(q, QuaternionInvert(botPose[bn[BN_NECK + k]].rotation)), k ? 1 : 0.5f));
    }

    // ---- head on its hitbox but for a little bounce, feet on the ground
    float ld = now - a->landT, ll = vs ? 0.32f : 0.45f, dip = ld >= 0 && ld < ll ? 0.13f * sinf(sstep(0, 1, powf(ld / ll, vs ? 0.7f : 0.5f)) * PI) : 0, drop = 0, r0 = (180 - a->leg) * DEG2RAD, cr = cosf(r0), sr = sinf(r0);
    Vector3 e = Vector3Subtract(botPose[bn[BN_HEAD]].translation, (Vector3){0, (B->eye.y - B->p.y) / sc - 0.18f, 0});
    e = Vector3Subtract(e, fwd0), a->off = still ? e : Vector3Lerp(a->off, e, 1 - expf(-dt * 4));
    e = Vector3Add(fwd0, (Vector3){Lerp(e.x, a->off.x, 0.6f), Lerp(e.y, a->off.y, 0.25f), Lerp(e.z, a->off.z, 0.6f)});
    float k2 = (back ? -1 : 1) / (hz * step * fmaxf(m, 0.05f) * sc), sx = (a->v.x * cr - a->v.z * sr) * k2, sz = (a->v.x * sr + a->v.z * cr) * k2; // the step goes where they go, also when the hips do not point there
    if (a->stepF && (a->stepT += dt / 0.22f) >= 1) a->slip[a->stepF - 1] = (Vector3){0}, a->stepF = 0;
    if (a->stepF && (m > 0.35f || B->air || flip)) a->up[a->stepF - 1] = 3, a->stepF = 0; // they walk off in the middle of it
    for (int s = 0; s < 2; s++) {
        float t1 = fmaxf(dt, 1e-4f);
        foot[s] = (Vector3){foot[s].x + reach[s] * sx - e.x, 0.103f + (foot[s].y - 0.103f) * Lerp(1, Clamp(longer, 0.5f, 1), m), foot[s].z + reach[s] * sz - e.z};
        foot[s].x += (s ? 0.04f : -0.05f) * (vs ? 3 : 1) * stance, foot[s].z += (s ? 0.03f : 0.05f) * stance;
        Vector3 at = {B->p.x / sc + foot[s].x * cr + foot[s].z * sr, a->at[s].y, B->p.z / sc + foot[s].z * cr - foot[s].x * sr}, was = a->foot[s], *o = &a->slip[s], *ov = &a->slipV[s], *fv = &a->footV[s];
        Vector3 av = flip ? (Vector3){0} : Vector3Scale(Vector3Subtract(at, a->at[s]), 1 / t1); // how fast that place moves
        int down = !B->air && (m < 0.35f || foot[s].y < 0.16f), *up1 = &a->up[s];
        a->at[s] = at;
        float up2 = 0;
        if (flip) a->lift[s] = at.y - foot[s].y;
        if (still) a->liftV[s] = 0;
        if (*up1 == 3) *up1 = 2, *ov = (Vector3){fv->x - av.x, 0, fv->z - av.z};
        if (*up1 == 1 && down) *up1 = 0;
        if (*up1 == 2 && !down) *up1 = 1;
        if (*up1 && flip) *o = (Vector3){was.x - at.x, o->y, was.z - at.z}, *ov = *fv;
        if (still || Vector2Distance((Vector2){was.x, was.z}, (Vector2){at.x, at.z}) > 1) *o = *ov = *fv = (Vector3){0}, *up1 = 0; // somewhere else at once
        else if (a->stepF == s + 1) *o = Vector3Scale(a->slip0, 1 - sstep(0, 1, a->stepT)), up2 = 0.07f * sinf(a->stepT * PI), *fv = (Vector3){(at.x + o->x - was.x) / t1, 0, (at.z + o->z - was.z) / t1};
        else if (!*up1) { // on the ground: stays where it came down
            *fv = Vector3Scale(*fv, expf(-dt * 40)), *o = (Vector3){was.x + fv->x * dt - at.x, Clamp(wrap180(a->footY[s] - a->leg), -45, 45), was.z + fv->z * dt - at.z};
            if (!down || (m >= 0.35f && hypotf(o->x, o->z) > 0.3f)) *up1 = 1 + down, *ov = (Vector3){fv->x - av.x, 0, fv->z - av.z}; // lifts off, or is dragged along
        }
        if (*up1) {
            o->x = spring(o->x, 0, &ov->x, 15, dt), o->y = spring(o->y, 0, &ov->y, 15, dt), o->z = spring(o->z, 0, &ov->z, 15, dt), up2 = *up1 == 2 ? fminf(0.06f, 0.2f * hypotf(o->x, o->z)) : 0;
            *fv = (Vector3){(at.x + o->x - was.x) / t1, 0, (at.z + o->z - was.z) / t1};
        }
        float g = B->p.y, x = at.x + o->x, zz = at.z + o->z;
        if (B->id && ONMAP && MD->v && !FNITE && !B->air) g = floor_h(x * sc, zz * sc), g = fabsf(g - B->p.y) < 0.6f ? g : B->p.y; // steps and slopes
        a->foot[s] = (Vector3){x, still ? g / sc : Lerp(was.y, g / sc, 1 - expf(-dt * 18)), zz}, a->footY[s] = a->leg + o->y;
        foot[s].x += o->x * cr - o->z * sr, foot[s].z += o->x * sr + o->z * cr, foot[s].y += a->lift[s] = still ? 0 : spring(a->lift[s], up2, &a->liftV[s], 32, dt), a->at[s].y = foot[s].y, drop = fminf(drop, a->foot[s].y - B->p.y / sc);
    }
    for (int s = 0; s < 2 && !a->stepF && m < 0.35f && !B->air; s++) { // stopped or turned: one foot after the other goes to its place
        float l[2]; for (int k = 0; k < 2; k++) l[k] = hypotf(a->slip[k].x, a->slip[k].z) + fabsf(a->slip[k].y) / 300;
        if (l[s] > 0.06f && l[s] >= l[!s]) a->stepF = s + 1, a->stepT = 0, a->slip0 = a->slip[s];
    }
    float dy = -e.y - (dip - drop * 0.7f) * (1 - a->air), need = 0;
    for (int s = 0; s < 2; s++) { // the hips come down when a foot on the ground is too far for the leg
        Vector3 *t = &botPose[bn[BN_THR + s]].translation;
        float l = 0.96f * (Vector3Distance(*t, botPose[bn[BN_SHR + s]].translation) + Vector3Distance(botPose[bn[BN_SHR + s]].translation, botPose[bn[BN_FTR + s]].translation)), x = t->x - e.x - foot[s].x, z = t->z - e.z - foot[s].z;
        if (!a->up[s]) need = fmaxf(need, t->y + dy - foot[s].y - a->foot[s].y + B->p.y / sc - sqrtf(fmaxf(l * l - x * x - z * z, 0)));
    }
    a->sink = still ? Clamp(need, 0, 0.09f) : spring(a->sink, Clamp(need, 0, 0.09f) * (1 - a->air), &a->sinkV, 14, dt), dy -= a->sink;
    for (int j = 0; j < n; j++) botPose[j].translation = Vector3Add(botPose[j].translation, (Vector3){-e.x, dy, -e.z});
    for (int s = 0; s < 2; s++) {
        int th = bn[BN_THR + s], sn = bn[BN_SHR + s], ft = bn[BN_FTR + s];
        Vector3 A = botPose[th].translation, to = Vector3Lerp(Vector3Add(foot[s], (Vector3){0, a->foot[s].y - B->p.y / sc, 0}), botPose[ft].translation, a->air);
        float l = Vector3Distance(A, botPose[sn].translation) + Vector3Distance(botPose[sn].translation, botPose[ft].translation);
        if (vs) to = Vector3Lerp(Vector3Add(foot[s], (Vector3){0, a->foot[s].y - B->p.y / sc, 0}), Vector3Add(A, s ? (Vector3){0.05f, -0.93f * l, 0.06f} : (Vector3){-0.06f, -0.55f * l, 0.05f}), a->air); // a jump: right knee up, left leg hanging
        float d = Vector3Distance(A, to), d0 = 0.94f * l, d1 = 0.05f * l;
        if (d > d0) to = Vector3Lerp(A, to, (d0 + d1 * (1 - expf((d0 - d) / d1))) / d); // never quite straight: there the knee would jump
        limb_ik(th, sn, ft, to, Vector3Add(A, (Vector3){s ? 0.1f : -0.1f, -0.4f, 1})); // knees forward
        turn_bone(ft, QuaternionMultiply(QuaternionMultiply(QuaternionFromAxisAngle(up, -a->slip[s].y * DEG2RAD), QuaternionNormalize(footQ[s])), QuaternionInvert(botPose[ft].rotation)));
    }

    a->hip = Vector3Scale(Vector3RotateByAxisAngle((Vector3){botPose[bn[BN_HIPS]].translation.x, 0, botPose[bn[BN_HIPS]].translation.z}, up, (180 - a->leg) * DEG2RAD), sc);

    // ---- weapon and arms
    a->gun = armed, a->mag = a->magR = (Vector3){0}, a->bolt = a->cyl = 0, a->parts = mi < WP_KNIFE ? GUN_PARTS(mi) & (mi == WP_PUMP ? 13 : 15) : mi < WP_HE || mi == WP_HE + 3 ? 1 : 7;
    if (armed) {
        float sw = Clamp((now - a->wepT) / 0.42f, 0, 1), o[6], u = B->rel > 0 && B->rel < 1 && mi < WP_KNIFE ? B->rel : -1, low = fmaxf(a->low, pull < 9 ? 0 : 1 - sstep(0.1f, 1, sw)), busy = u >= 0 ? sstep(0, .12f, u) * (1 - sstep(.82f, 1, u)) : 0;
        Vector3 shR = botPose[bArm[0][0]].translation, shL = botPose[bArm[1][0]].translation, out = Vector3Normalize(Vector3Subtract(shR, shL)), mid = Vector3Lerp(shR, shL, 0.5f);
        Vector3 pk = Vector3Add(Vector3Lerp(shR, shL, 0.16f), Vector3Add((Vector3){0, -0.045f, 0}, Vector3Scale(Vector3CrossProduct(out, up), -0.05f)));
        if (vs && longG) pk = Vector3Lerp(Vector3Add(Vector3Lerp(shR, shL, 0.14f), Vector3Add((Vector3){0, -0.17f, 0}, Vector3Scale(Vector3CrossProduct(out, up), -0.05f))), Vector3Add(Vector3Lerp(shR, shL, 0.3f), Vector3Add((Vector3){0, -0.04f, 0}, Vector3Scale(Vector3CrossProduct(out, up), -0.05f))), a->ads); // the stock: in front of the shoulder, down the sights under the cheek
        Vector3 tg = Vector3RotateByAxisAngle((Vector3){0, (B->eye.y - B->p.y + 10 * tanf(B->pitch * DEG2RAD)) / sc, 10 / sc}, up, tw * DEG2RAD), fa = Vector3Normalize(Vector3Subtract(tg, longG ? pk : mid)), fwd = Vector3CrossProduct(side, up);
        Vector3 fl = Vector3Normalize(Vector3Add(Vector3Scale(fwd, longG ? 1 : 0.8f), Vector3Add((Vector3){0, longG ? -0.8f : -1.1f, 0}, Vector3Scale(side, longG ? 0.35f : 0)))); // low ready, across the body
        fa = Vector3Normalize(Vector3Lerp(fa, fl, low));
        fa = Vector3RotateByAxisAngle(Vector3RotateByAxisAngle(fa, side, (-3.5f * kick - 14 * busy) * DEG2RAD), up, 1.2f * jolt * DEG2RAD);
        if (bare) fa = Vector3Normalize(Vector3Add(fwd, (Vector3){0, kind == 2 ? 0.25f : 0, 0}));
        Vector3 z = Vector3Negate(fa), y = Vector3Normalize(Vector3Subtract(up, Vector3Scale(fa, fa.y))), x = Vector3CrossProduct(y, z);
        float roll = (busy * (kind == 1 ? 12 : -24)) * DEG2RAD;
        x = Vector3RotateByAxisAngle(x, z, roll), y = Vector3RotateByAxisAngle(y, z, roll);
        float butt = Clamp(wpBox[mi][0].max.z, 0.30f, 0.50f);
        Vector3 at = longG ? Vector3Add(Vector3Add(pk, Vector3Scale(y, 0.03f)), Vector3Scale(fa, butt - 0.05f * shake * fminf(kick, 1.5f)))
                   : kind == 1 ? Vector3Add(mid, Vector3Add(Vector3Scale(fa, Lerp(vs ? 0.42f : 0.47f, 0.30f, fmaxf(low, 0.6f * busy)) - 0.05f * kick), Vector3Add(Vector3Scale(out, 0.03f), (Vector3){0, Lerp(vs ? 0.09f * a->ads - 0.02f : 0.09f, -0.12f, fmaxf(low, 0.5f * busy)), 0})))
                   : Vector3Add(shR, Vector3Add(Vector3Scale(fwd, 0.34f), Vector3Add((Vector3){0, -0.24f, 0}, Vector3Scale(out, 0.02f))));
        if (pull < 0.92f) { // about the gun's own side axis: muzzle down, then up, then level
            float an = (Lerp(80, -90, holster)) * sky * DEG2RAD;
            y = Vector3RotateByAxisAngle(y, x, an), z = Vector3RotateByAxisAngle(z, x, an);
            at = Vector3Lerp(at, Vector3Lerp(Vector3Add(shR, Vector3Add(Vector3Scale(fwd, 0.26f), Vector3Add((Vector3){0, 0.04f, 0}, Vector3Scale(out, -0.02f)))), Vector3Add(shR, Vector3Add(Vector3Scale(fwd, 0.08f), Vector3Add((Vector3){0, -0.5f, 0}, Vector3Scale(out, 0.08f)))), holster), sky);
        }
        float swg = now - B->swingT, pump = kind == 2 ? st * going * Clamp((foot[1].z - foot[0].z) / 0.7f, -1, 1) : 0, wide = kind == 2 ? st * going : 0; // pump: the arms swing against the legs
        at = Vector3Add(at, Vector3Add(Vector3Scale(fwd, 0.17f * pump - 0.12f * wide), Vector3Add(Vector3Scale(out, 0.14f * wide), (Vector3){0, 0.10f * pump - 0.04f * wide, 0})));
        if (kind == 2 && B->swingT > 0 && swg >= 0 && swg < 0.4f) { // knife across the front and back
            float q = sinf(sstep(0, 0.4f, swg) * PI);
            at = Vector3Add(at, Vector3Add(Vector3Scale(out, -0.42f * q), Vector3Add(Vector3Scale(fwd, 0.2f * q), (Vector3){0, 0.12f * q, 0})));
        }
        float tt = now - B->throwT, thr = B->throwT > 0 && tt >= 0 && tt < 0.6f ? sinf(sstep(0, 0.6f, tt) * PI) : 0; // over the shoulder
        if (kind == 5) { // the grenade: held at the chest, thrown from behind the ear
            at = Vector3Add(at, (Vector3){0, 0.08f, 0});
            if (thr > 0) a->parts = 0, at = Vector3Lerp(at, Vector3Add(shR, Vector3Add(Vector3Scale(fwd, Lerp(-0.12f, 0.52f, sstep(0, 0.16f, tt))), Vector3Add((Vector3){0, 0.36f - 0.7f * sstep(0.12f, 0.45f, tt), 0}, Vector3Scale(out, -0.25f * sstep(0.08f, 0.4f, tt))))), 1 - sstep(0.4f, 0.6f, tt)), thr = 0;
        }
        a->rm = (Matrix){x.x, y.x, z.x, at.x, x.y, y.y, z.y, at.y, x.z, y.z, z.z, at.z, 0, 0, 0, 1};
        float my = (180 - a->leg) * DEG2RAD;
        a->muz = Vector3Add(B->p, Vector3Scale(Vector3RotateByAxisAngle(Vector3Transform((Vector3){0, 0.03f, wpBox[mi][PIST(mi) && a->parts & 4 ? 2 : 0].min.z}, a->rm), up, my), sc)), a->muzF = Vector3RotateByAxisAngle(fa, up, my);
        Vector3 poleR = Vector3Add(Vector3Add(shR, Vector3Scale(out, 0.5f)), (Vector3){0, -1, 0}), poleL = Vector3Add(Vector3Subtract(shL, Vector3Scale(out, 0.35f)), (Vector3){0, -1, 0});
        if (vs && !bare) { float e = longG ? a->ads : 0; poleR = Vector3Add(Vector3Add(shR, Vector3Scale(out, Lerp(0.35f, 0.9f, e))), (Vector3){0, Lerp(-1, -0.6f, e), 0}), poleL = Vector3Add(Vector3Subtract(shL, Vector3Scale(out, Lerp(0.35f, 0.7f, e))), (Vector3){0, Lerp(-1, -0.7f, e), 0}); } // elbows: down, out to the sides down the sights
        if (wide > 0) poleR = Vector3Lerp(poleR, Vector3Add(shR, Vector3Subtract(Vector3Scale(out, 0.7f), Vector3Add(fwd, (Vector3){0, 0.4f, 0}))), wide), poleL = Vector3Lerp(poleL, Vector3Subtract(shL, Vector3Add(Vector3Scale(out, 0.7f), Vector3Add(fwd, (Vector3){0, 0.4f, 0}))), wide);
        static const float LOOSE[20] = {[4] = 25, 30, 20, 0, 30, 35, 20, 0, 35, 40, 25, 0, 40, 40, 25};
        if (bare) {
            const int *b = bArm[1];
            body_hand(0, GRIPS[mi][R_GRIP], a->rm, poleR, 1);
            limb_ik(b[0], b[1], b[2], Vector3Add(shL, Vector3Add(Vector3Scale(fwd, kind == 5 ? 0.24f : 0.33f - 0.12f * wide - 0.17f * pump), Vector3Add((Vector3){0, kind == 5 ? -0.3f : -0.13f - 0.14f * wide - 0.1f * pump, 0}, Vector3Scale(out, kind == 5 ? -0.02f : 0.1f - 0.26f * wide)))), poleL), body_fingers(1, LOOSE); // the free hand guards the chest
        } else {
            Vector3 mo = magOff, mr = magRot;
            float bz = boltZ, br = boltR;
            magOff = magRot = (Vector3){0}, boltZ = boltR = 0;
            Grip l = hand_grip(mi, L_FORE, 1), r = GRIPS[mi][R_GRIP];
            if (u >= 0) {
                const Reload *k = reload_mi(mi);
                track(k->mag, u, o), magOff = (Vector3){o[0], o[1], o[2]}, magRot = (Vector3){o[3], o[4], o[5]}, l = hand_at(mi, k->left, u, 1), r = hand_at(mi, k->right, u, 0);
                if (k->drop && u < .3f) a->parts &= ~2; // shortcut: the old magazine just goes, nobody sees it fall
                if (mi == WP_SHERIFF) a->cyl = REV_OPEN(u), a->parts |= REV_LOADER(u) ? 2 : 0;
                if (BRK(mi)) a->cyl = REV_OPEN(u), a->parts |= u > .26f && u < .69f ? 2 : 0;
                if (mi == WP_PUMP && u < .75f && fmodf(u + .1f, .15f) < .09f) a->parts |= 2;
            } else if (sh >= 0 && sh < 0.12f && B->shotT > 0 && !SNIP(mi) && mi != WP_PUMP && mi != WP_SHERIFF) boltZ = 0.05f * (1 - sh / 0.12f);
            a->mag = magOff, a->magR = magRot, a->bolt = boltZ;
            magOff = mo, magRot = mr, boltZ = bz, boltR = br;
            if (holster > 0) limb_ik(bArm[1][0], bArm[1][1], bArm[1][2], Vector3Add(shL, Vector3Add(Vector3Scale(fwd, 0.14f), Vector3Add((Vector3){0, -0.5f, 0}, Vector3Scale(out, -0.06f)))), poleL), body_fingers(1, LOOSE); // the other hand lets go of the rifle at the hip
            body_hand(1, l, a->rm, poleL, (1 - 0.85f * thr) * (1 - holster));
            body_hand(0, r, a->rm, poleR, 1);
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
    if (!a->dead) memcpy(a->fell, a->pose, sizeof a->fell), a->dead = 1;
    float t = now - B->deadT, k = a->t > 0 ? sstep(0, 0.22f, t) : 1;
    const Transform *d = clip_at(CL_DEATH, Clamp(t * (VAL ? 78 : 60) / clipN[CL_DEATH], 0, 0.9999f));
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
    if (IMPORTED) draw_player(B->suit, fl * 0.35f);
    else if (SOLDIER) draw_soldier(B->suit, fl * 0.35f, mode == 1);
    else set_bones(1);
    for (int m = 0; !IMPORTED && !SOLDIER && m < botM.meshCount; m++) {
        if (mode == 1 && botM.meshMaterial[m] == 2) continue; // first person: no glowing joints in your view
        Material mt = botM.materials[botM.meshMaterial[m]];
        int jn = botM.meshMaterial[m] == 2;
        mt.maps[MATERIAL_MAP_ALBEDO].color = jn ? ColorLerp(B->joint, (Color){44, 48, 54, 255}, 0.7f) : ColorLerp(botM.meshMaterial[m] == 1 ? B->suit : mt.maps[MATERIAL_MAP_ALBEDO].color, WHITE, fl * 0.35f); // 1 uniform (tinted), 2 gloves (a dull glow), 3+ skin / hair / eyes as loaded
        set_em(jn && mode == 2 && !dead ? 0.3f : 0);
        DrawMesh(botM.meshes[m], mt, botM.transform);
    }
    set_em(0), set_bones(0);
    if (mode == 2 && SOLDIER && VHUD) { Color f[3]; fit_colors(B->suit, f), draw_kit(f, fl * 0.35f, Vector3Length(Vector3Transform(B->p, rlGetMatrixModelview())) < 40); }
    if (mode == 2 && !IMPORTED && !SOLDIER) draw_gear(ColorBrightness(B->suit, -0.25f), fl * 0.35f);
    if (a->gun && mode != 1) {
        Matrix rm = a->rm;
        if (dead) { // it drops out of the hands and lies down on its side
            float t = now - B->deadT, y0 = rm.m13, lie = 0.05f, v0 = 1.6f, tf = (v0 + sqrtf(v0 * v0 + 19.6f * fmaxf(y0 - lie, 0))) / 9.8f, k = Clamp(t / fmaxf(tf, 0.05f), 0, 1);
            rm = MatrixMultiply(MatrixRotateZ(80 * DEG2RAD * k), rm);
            Quaternion q = QuaternionFromMatrix(rm), flat = QuaternionMultiply(QuaternionFromAxisAngle((Vector3){0, 1, 0}, atan2f(rm.m8, rm.m10)), QuaternionFromAxisAngle((Vector3){0, 0, 1}, 86 * DEG2RAD));
            Matrix r2 = QuaternionToMatrix(qmix(q, flat, k * k));
            r2.m12 = rm.m12, r2.m13 = k < 1 ? fmaxf(lie, y0 + v0 * t - 4.9f * t * t) : lie, r2.m14 = rm.m14 + 0.35f * k, rm = r2;
        }
        rlPushMatrix(), rlMultMatrixf(MatrixToFloat(rm));
        Vector3 mo = magOff, mr = magRot;
        float bz = boltZ, br = boltR;
        magOff = a->mag, magRot = a->magR, boltZ = a->bolt, boltR = 0, cylO = a->cyl;
        int fin = B->skin ? B->skin - 1 : S.gunSkin;
        if (mi == WP_KNIFE + 1) draw_balisong(0, 0, fin);
        else draw_wp(mi, a->parts, fin);
        cylO = 0, magOff = mo, magRot = mr, boltZ = bz, boltR = br;
        rlPopMatrix();
    }
    rlPopMatrix();
}
#define HUSHED(mi) ((mi) == WP_HUSH || (mi) == WP_WASP || (mi) == WP_MOTH || ((mi) == WP_PISTOL && !S.pistolModel)) // silenced: no tracer, hardly a flash
static Vector3 foe_muz(int i, Vector3 h, Vector3 to, float now) { // where the shot of bots[i] leaves its gun. Nobody drew it last frame: beside the eye
    const Anim *a = &anims[BID_BOT(i)];
    Vector3 f = Vector3Normalize(Vector3Subtract(to, h));
    return a->gun && now - a->t < 0.1f && now >= a->t && Vector3Distance(a->muz, h) < 4 ? a->muz : Vector3Add(Vector3Add(h, Vector3Scale(f, 0.7f)), Vector3Add(Vector3Scale(Vector3Normalize(Vector3CrossProduct(f, (Vector3){0, 1, 0})), 0.15f), (Vector3){0, -0.15f, 0}));
}
static void body_flash(int i, float shotT, float now) { // the light of a shot at the muzzle of bots[i], like Valorant's: a white star with red spikes, wider than high, for four frames at 60
    const Anim *a = &anims[BID_BOT(i)];
    int mi = wp_of(a->wep, 0);
    float t = now - shotT, k = 1 - t / 0.07f, q = shotT * 977 - floorf(shotT * 977), z = EYE / 1.7f * (HUSHED(mi) ? 0.35f : SNIP(mi) || BRK(mi) || mi == WP_GAVEL || mi == WP_PUMP ? 1.6f : PIST(mi) ? 0.8f : 1) * (0.8f + 0.4f * q) * (0.6f + 0.4f * k), n = q * 2 * PI;
    if (shotT <= 0 || k <= 0 || k > 1 || mi >= WP_KNIFE || !a->gun || a->t != now) return;
    Vector3 p = Vector3Add(a->muz, Vector3Scale(a->muzF, 0.04f)), x = Vector3Add(Vector3Scale(camR, cosf(n)), Vector3Scale(camU, sinf(n))), y = Vector3Add(Vector3Scale(camR, -sinf(n)), Vector3Scale(camU, cosf(n)));
    glow(p, 0.22f * z, Fade((Color){255, 84, 48, 255}, 0.3f * k)); // no bigger: from the front it must not hide the head
    sprite(starT, p, Vector3Scale(x, 0.13f * z), Vector3Scale(y, 0.13f * z), Fade((Color){255, 196, 120, 255}, 0.3f + 0.5f * k));
    sprite(glowT, p, Vector3Scale(camR, 0.44f * z), Vector3Scale(camU, 0.018f * z), Fade((Color){255, 96, 64, 255}, 0.8f * k));
    streak3(p, Vector3Add(p, Vector3Scale(a->muzF, 0.26f * z)), 0.035f * z, Fade((Color){255, 210, 140, 255}, 0.7f * k));
    glow(p, 0.05f * z, Fade((Color){255, 244, 214, 255}, 0.3f + 0.5f * k));
}
static Vector3 body_mid(int i, float now) { const Anim *a = &anims[BID_BOT(i)]; return now >= a->t && now - a->t < 0.1f ? Vector3Scale(a->hip, 0.5f) : (Vector3){0}; } // how far the middle of the body leans out from under its head, as it was last drawn
static int step_due(float *acc, int id, float adv, float now) { // the sound of a step, when the foot comes down if somebody is in view, else by the distance covered
    const Anim *a = &anims[id];
    float v = now - a->t < 0.05f && a->t <= now ? fmodf(a->ph * 2 + 0.84f, 1) : fmodf(*acc + adv, 1), d = fabsf(v - *acc);
    return *acc = v, d > 0.5f;
}
