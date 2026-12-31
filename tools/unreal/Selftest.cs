// UnrealImport --selftest: a person with Unreal's bone names, other rest pose, size and direction, moving like the bots. On their skeleton it has to move and look like them again
using System.Numerics;

static class Selftest
{
    public static int Run()
    {
        string Theirs(string n)
        {
            var side = n.EndsWith(".L") ? "_l" : n.EndsWith(".R") ? "_r" : "";
            n = n.Replace("DEF-", "").Replace(".L", "").Replace(".R", "").Replace("f_", "").Replace('.', '_');
            foreach (var (a, b) in new[] { ("hips", "pelvis"), ("spine_00", "spine_0"), ("shoulder", "clavicle"), ("upper_arm", "upperarm"), ("forearm", "lowerarm"), ("shin", "calf"), ("toe", "ball"), ("neck", "neck_01") }) n = n.Replace(a, b);
            return n + side;
        }
        var names = Body.Joint.Select(j => Theirs(j.Name)).ToArray();
        int n = names.Length;
        const float big = 1.2f;
        var about = Quaternion.CreateFromAxisAngle(Vector3.UnitY, 1);
        var roll = Enumerable.Range(0, n).Select(i => Quaternion.CreateFromYawPitchRoll(i * 0.7f, i * 0.4f, i * 1.1f)).ToArray(); // their bones point wherever they like
        Pose Them(Func<int, Quaternion> bend, Pose bots) // bend: their pose against the bots', a joint and all below it
        {
            var p = new Vector3[n];
            var r = new Quaternion[n];
            for (var j = 0; j < n; j++)
            {
                var u = Body.Up[j];
                r[j] = (u < 0 ? Quaternion.Identity : r[u]) * bend(j);
                p[j] = u < 0 ? bots.P[j] : p[u] + Vector3.Transform(bots.P[j] - bots.P[u], r[u]);
            }
            return new Pose([.. p.Select(x => x * big)], [.. r.Select((q, j) => Quaternion.Normalize(q * bots.R[j] * roll[j]))]).Turned(about);
        }
        Quaternion Arms(int j) => names[j] is "upperarm_l" or "upperarm_r" ? Quaternion.CreateFromAxisAngle(Vector3.UnitZ, names[j][^1] == 'l' ? 0.6f : -0.6f) : Quaternion.Identity;
        var rest = Them(Arms, Body.Rest);
        var body = new Body(names, Body.Up, rest);
        var bad = 0;
        void Check(bool ok, string what) { if (!ok) { bad++; Console.WriteLine("FAILED: " + what); } }

        for (var j = 1; j < n; j++) // a point on every bone
        {
            var on = body.Skin(rest.P[j], Vector3.UnitY, [(j, 1)]);
            Check(Vector3.Distance(on.P, Body.Rest.P[j]) < 0.03f && (int)on.Joints.X == j, $"skin at {names[j]}: {on.P}, not {Body.Rest.P[j]}");
        }
        foreach (var clip in new[] { "Walk_Loop", "Jog_Fwd_Loop", "Sprint_Loop", "Crouch_Idle_Loop", "Crouch_Fwd_Loop", "Jump_Loop", "Death01" })
        {
            Check(body.Take(clip, u => Them(_ => Quaternion.Identity, Body.Own(clip, clip == "Death01" ? u : (u + 0.3f) % 1)), 1), clip + " is refused");
            if (!body.Clips.TryGetValue(clip, out var c)) continue;
            float off = 0;
            for (var k = 0; k < c.Hips.Length; k++)
            {
                var got = Body.World(c.Hips[k], c.Turn[k]);
                var own = Body.Own(clip, (k / (c.Hips.Length - 1f) + (clip is "Crouch_Idle_Loop" or "Jump_Loop" ? 0.3f : 0)) % 1.0001f);
                for (var j = 1; j < n; j++) off = MathF.Max(off, Vector3.Distance(got.P[j] - got.P[1], own.P[j] - own.P[1]));
            }
            Check(off < 0.12f, $"{clip}: a joint is {off:0.000} m off"); // the bots' walk keeps every frame twice: up to one frame late
        }
        Check(!body.Take("Walk_Loop", u => Them(_ => Quaternion.Identity, Body.Own("Walk_Loop", 1 - u)), 1), "walking backwards is taken for a walk");
        Check(!body.Take("Death01", u => Them(_ => Quaternion.Identity, Body.Own("Walk_Loop", u)), 1), "a walk is taken for a death");
        Check(Body.Fits(["Bip001 Pelvis", "Bip001 Spine", "Bip001 Neck", "Bip001 Head", "Bip001 L Thigh", "Bip001 L Calf", "Bip001 L Foot", "Bip001 R Thigh", "Bip001 R Calf", "Bip001 R Foot", "Bip001 L Clavicle", "Bip001 L UpperArm", "Bip001 L Forearm", "Bip001 L Hand", "Bip001 R Clavicle", "Bip001 R UpperArm", "Bip001 R Forearm", "Bip001 R Hand"], [-1, 0, 1, 2, 0, 4, 5, 0, 7, 8, 1, 10, 11, 12, 1, 14, 15, 16]), "a biped is no person");
        Check(Body.Fits(["mixamorig:Hips", "mixamorig:Spine", "mixamorig:Neck", "mixamorig:Head", "mixamorig:LeftUpLeg", "mixamorig:LeftLeg", "mixamorig:LeftFoot", "mixamorig:RightUpLeg", "mixamorig:RightLeg", "mixamorig:RightFoot", "mixamorig:LeftShoulder", "mixamorig:LeftArm", "mixamorig:LeftForeArm", "mixamorig:LeftHand", "mixamorig:RightShoulder", "mixamorig:RightArm", "mixamorig:RightForeArm", "mixamorig:RightHand"], [-1, 0, 1, 2, 0, 4, 5, 0, 7, 8, 1, 10, 11, 12, 1, 14, 15, 16]), "a Mixamo person is no person");
        Check(!Body.Fits(["root", "wheel_l", "wheel_r"], [-1, 0, 0]), "a car is a person");
        var glb = SharpGLTF.Schema2.ModelRoot.CreateModel();
        body.Write(glb, glb.UseScene(0), glb.UseScene(0).CreateNode("skin"));
        Check(glb.LogicalNodes.All(x => x.LocalTransform.IsSRT) && glb.LogicalAnimations.Count == 11, "raylib cannot move these bones");
        Console.WriteLine(bad == 0 ? "UnrealImport selftest: ok" : $"UnrealImport selftest: {bad} failed");
        return bad;
    }
}
