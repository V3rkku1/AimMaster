// The players: a mesh and the moves out of another game, put on the skeleton of the bots (assets/models/bot.glb). The game bends hands, back and feet itself, so all of that has to be there under the same names.
// Skipped: a retargeting library. A bone turns as far from its rest pose here as it does there, that is all it takes.
using System.Numerics;
using System.Text.RegularExpressions;
using CUE4Parse.UE4.Assets.Exports.Animation;
using CUE4Parse.UE4.Objects.Core.Math;
using CUE4Parse_Conversion.Dto;
using SharpGLTF.Schema2;

record Pose(Vector3[] P, Quaternion[] R) // every bone in the model: metres, y up
{
    public static Pose Of(FMeshBoneInfo[] bones, Func<int, FTransform> local)
    {
        var g = new FTransform[bones.Length];
        for (var i = 0; i < g.Length; i++) g[i] = bones[i].ParentIndex < 0 ? local(i) : local(i) * g[bones[i].ParentIndex];
        return new([.. g.Select(t => Bake.V(t.Translation) * 0.01f)], [.. g.Select(t => Quaternion.Normalize(new(-(float)t.Rotation.X, -(float)t.Rotation.Z, -(float)t.Rotation.Y, (float)t.Rotation.W)))]);
    }
    public Pose Turned(Quaternion q) => new([.. P.Select(p => Vector3.Transform(p, q))], [.. R.Select(r => q * r)]);
}

class Body
{
    const int Steps = 32; // poses kept of a clip that repeats
    static readonly ModelRoot Bot = ModelRoot.ReadGLB(typeof(Body).Assembly.GetManifestResourceStream("bot.glb")!);
    public static readonly Node[] Joint = [.. Enumerable.Range(0, Bot.LogicalSkins[0].JointsCount).Select(i => Bot.LogicalSkins[0].GetJoint(i).Joint)];
    public static readonly int[] Up = [.. Joint.Select(j => Array.IndexOf(Joint, j.VisualParent))];
    public static readonly Pose Rest = PoseOf(j => j.WorldMatrix);
    static Pose PoseOf(Func<Node, Matrix4x4> at)
    {
        var m = Joint.Select(j => { Matrix4x4.Decompose(at(j), out _, out var r, out var p); return (p, r); }).ToArray();
        return new([.. m.Select(x => x.p)], [.. m.Select(x => x.r)]);
    }
    public static Pose Own(string clip, float u) // the bots' own move
    {
        var a = Bot.LogicalAnimations.First(a => a.Name == clip);
        return PoseOf(j => j.GetWorldMatrix(a, u * a.Duration));
    }
    static int J(string name) => Array.FindIndex(Joint, j => j.Name == "DEF-" + name);
    static readonly int Hips = J("hips"), Head = J("head"), FootL = J("foot.L"), FootR = J("foot.R");

    // what the bones are called: Unreal's mannequin, 3ds Max bipeds, Mixamo, VRoid, Source. Without side, prefix and signs
    static readonly (string Def, string Name)[] Names =
    [
        ("shoulder", "clavicle|collar(bone)?"), ("upper_arm", "upperarm|uparm|arm|armupper|bicep"), ("forearm", "lowerarm|forearm|elbow|armlower"), ("hand", "hand|wrist"),
        ("thigh", "thigh|upleg|upperleg|legupper|hip"), ("shin", "calf|shin|lowerleg|leglower|knee|leg"), ("foot", "foot|ankle"), ("toe", "ball|toes?|toe0|toebase"),
    ];
    static (char Side, string Name) Plain(string n)
    {
        n = Regex.Replace(n, @"^(mixamorig\d*:|bip\d+|valvebiped|j_bip_|def-)", "", RegexOptions.IgnoreCase);
        var m = Regex.Match(n, "left|right", RegexOptions.IgnoreCase);
        if (!m.Success) m = Regex.Match(n, "(?<![A-Za-z])[LRlr](?![A-Za-z])|^[LR](?=[A-Z][a-z])");
        return (m.Success ? char.ToUpper(m.Value[0]) : ' ', Regex.Replace(m.Success ? n.Remove(m.Index, m.Length) : n, "[^A-Za-z0-9]", "").ToLower());
    }
    static bool Is(string s, string pattern) => Regex.IsMatch(s, $"^({pattern})$");

    readonly string[] names;
    readonly int[] from; // per joint of the bots: the bone it is, or -1
    readonly int[] to; // per bone: the joint it goes with
    readonly Quaternion yaw = Quaternion.Identity;
    readonly Quaternion[] bent; // per joint: from their rest pose to that of the bots
    readonly Matrix4x4[] put; // and with the size, for the skin
    readonly Pose src;
    readonly float legs;
    public readonly Dictionary<string, (Vector3[] Hips, Quaternion[][] Turn, float Time)> Clips = [];

    public static bool Fits(string[] names, int[] up) => Map(names, up) != null;
    static int[]? Map(string[] names, int[] up)
    {
        var plain = names.Select(Plain).ToArray();
        int Find(char side, string pattern) => Array.FindIndex(plain, p => p.Side == side && Is(p.Name, pattern));
        var f = new int[Joint.Length];
        Array.Fill(f, -1);
        foreach (var s in "LR")
        {
            foreach (var (def, name) in Names) f[J($"{def}.{s}")] = Find(s, name);
            int sh = Find(s, "shoulder"), cl = J($"shoulder.{s}"), ua = J($"upper_arm.{s}");
            if (f[ua] < 0) f[ua] = sh; else if (f[cl] < 0) f[cl] = sh;
            foreach (var (k, finger) in new[] { "thumb", "index", "middle|mid", "ring", "pinky|little" }.Index()) // the first three joints, not the bones in the palm
                foreach (var (i, b) in plain.Index().Where(p => p.Item.Side == s && Is(p.Item.Name, $"(hand)?({finger})(finger)?(\\d+|proximal|intermediate|distal)?|finger{k}\\d?")).Take(3).Select((p, i) => (i, p.Index)))
                    f[J($"{new[] { "thumb", "f_index", "f_middle", "f_ring", "f_pinky" }[k]}.0{i + 1}.{s}")] = b;
        }
        f[Hips] = Find(' ', "pelvis|hips?");
        f[Head] = Find(' ', "head");
        f[J("neck")] = Find(' ', "neck\\d*");
        if (f[Hips] < 0) f[Hips] = Find(' ', "cog|bip|root");
        if (new[] { "hips", "head", "upper_arm.L", "upper_arm.R", "forearm.L", "forearm.R", "hand.L", "hand.R", "thigh.L", "thigh.R", "shin.L", "shin.R", "foot.L", "foot.R" }.Any(n => f[J(n)] < 0)) return null;
        var back = new List<int>();
        for (var b = up[f[J("neck")] < 0 ? f[Head] : f[J("neck")]]; b >= 0 && b != f[Hips]; b = up[b]) back.Insert(0, b);
        if (back.Count > 0) f[J("spine.001")] = back[0];
        if (back.Count > 2) f[J("spine.002")] = back[back.Count / 2];
        if (back.Count > 1) f[J("spine.003")] = back[^1];
        return f;
    }

    static Quaternion Between(Vector3 a, Vector3 b) // the shortest turn
    {
        a = Vector3.Normalize(a);
        b = Vector3.Normalize(b);
        var d = Vector3.Dot(a, b);
        return d < -0.9999f ? Quaternion.CreateFromAxisAngle(Vector3.Normalize(Vector3.Cross(a, MathF.Abs(a.X) < 0.9f ? Vector3.UnitX : Vector3.UnitY)), MathF.PI) : Quaternion.Normalize(new(Vector3.Cross(a, b), 1 + d));
    }

    public Body(string[] names, int[] up, Pose rest) // the way assets/real/soldier.py does it
    {
        this.names = names;
        from = Map(names, up) ?? throw new InvalidDataException("not a person, or its bones have names of their own");
        Vector3 l = rest.P[from[J("thigh.L")]] - rest.P[from[J("thigh.R")]];
        Vector3 H(int j) => Rest.P[j];
        yaw = Quaternion.CreateFromAxisAngle(Vector3.UnitY, MathF.Atan2(l.Z, l.X)); // facing +z like the bots
        src = rest.Turned(yaw);
        Vector3 S(int j) => src.P[from[j]];
        int neck = from[J("neck")] < 0 ? Head : J("neck"), chest = J("spine.001");
        float size = (H(Head) - H(FootL)).Y / (S(Head) - S(FootL)).Y, torso = (H(neck) - H(Hips)).Y / (S(neck) - S(Hips)).Y;
        legs = (H(Hips) - H(FootL)).Y / (S(Hips) - S(FootL)).Y;
        if (!(size > 0) || !(torso > 0) || !(legs > 0)) throw new InvalidDataException("it does not stand upright");
        bent = new Quaternion[Joint.Length];
        put = new Matrix4x4[Joint.Length];
        for (var j = 0; j < Joint.Length; j++)
        {
            bent[j] = Quaternion.Identity;
            if (from[j] < 0) { if (Up[j] >= 0) bent[j] = bent[Up[j]]; continue; }
            string n = Joint[j].Name[4..], limb = Regex.Replace(n, @"\.\d+|\.[LR]$", "");
            var t = H(j);
            var scale = new Vector3(size);
            var stretch = size;
            var along = Vector3.UnitY;
            int next = limb switch { "upper_arm" => J("forearm" + n[^2..]), "forearm" => J("hand" + n[^2..]), "hand" => J("f_middle.01" + n[^2..]), "thigh" => J("shin" + n[^2..]), "shin" => J("foot" + n[^2..]), "foot" => J("toe" + n[^2..]), _ => limb.StartsWith("f_") || limb == "thumb" ? Array.FindIndex(Up, u => u == j) : -1 };
            if (n.StartsWith("hips") || n.StartsWith("spine") || n.StartsWith("neck"))
            {
                scale = new(size * 1.02f, torso, size);
                if (j != Hips && j != neck) t.Y = H(Hips).Y + (S(j) - S(Hips)).Y * torso; // their back bends elsewhere
            }
            else if (next >= 0 && from[next] >= 0)
            {
                Vector3 a = S(next) - S(j), c = H(next) - H(j);
                if (a.Length() > 1e-4f)
                {
                    stretch = c.Length() / a.Length();
                    if (limb == "foot") { var flat = MathF.Sqrt((a.X * a.X + a.Z * a.Z) / MathF.Max(c.X * c.X + c.Z * c.Z, 1e-9f)); c = new(c.X * flat, a.Y, c.Z * flat); } // soles stay flat
                    along = Vector3.Normalize(a);
                    bent[j] = Between(a, c);
                }
            }
            else if (limb.StartsWith("f_") || limb == "thumb" || limb == "hand") { bent[j] = bent[Up[j]]; }
            Vector3 M(Vector3 v) => Vector3.Transform(v * scale + along * (Vector3.Dot(along, v) * (stretch - size)), bent[j]);
            Vector3 x = M(Vector3.UnitX), y = M(Vector3.UnitY), z = M(Vector3.UnitZ), o = t - M(S(j));
            put[j] = new(x.X, x.Y, x.Z, 0, y.X, y.Y, y.Z, 0, z.X, z.Y, z.Z, 0, o.X, o.Y, o.Z, 1);
        }
        to = new int[names.Length];
        for (var b = 0; b < to.Length; b++) to[b] = Array.IndexOf(from, b) is >= 0 and var j ? j : up[b] >= 0 ? to[up[b]] : Hips;
    }
    static string[] NamesOf(FReferenceSkeleton s) => [.. s.FinalRefBoneInfo.Select(b => b.Name.Text)];
    static int[] UpOf(FReferenceSkeleton s) => [.. s.FinalRefBoneInfo.Select(b => b.ParentIndex)];
    public static bool Fits(FReferenceSkeleton s) => Fits(NamesOf(s), UpOf(s));
    public Body(FReferenceSkeleton s) : this(NamesOf(s), UpOf(s), Pose.Of(s.FinalRefBoneInfo, i => s.FinalRefBonePose[i])) { }

    public (Vector3 P, Vector3 N, Vector4 Joints, Vector4 Weights) Skin(Vector3 p, Vector3 n, IEnumerable<(int Bone, float Weight)> on)
    {
        p = Vector3.Transform(p, yaw);
        n = Vector3.Transform(n, yaw);
        var w = on.GroupBy(x => to[x.Bone]).Select(g => (J: g.Key, W: g.Sum(x => x.Weight))).OrderByDescending(x => x.W).Take(4).ToArray();
        if (w.Length == 0 || w[0].W <= 0) w = [(Hips, 1)];
        var sum = w.Sum(x => x.W);
        Vector3 q = default, m = default;
        Vector4 js = default, ws = default;
        for (var i = 0; i < w.Length; i++)
        {
            q += Vector3.Transform(p, put[w[i].J]) * (ws[i] = w[i].W / sum);
            m += Vector3.TransformNormal(n, put[w[i].J]) * ws[i];
            js[i] = w[i].J;
        }
        return (q, m.LengthSquared() > 1e-12f ? Vector3.Normalize(m) : Vector3.UnitY, js, ws);
    }

    (Vector3 Hips, Quaternion[] Turn) Move(Pose a) // one moment of a move: where the hips are, how every joint is turned against the one above
    {
        a = a.Turned(yaw);
        var w = new Quaternion[Joint.Length];
        for (var j = 0; j < w.Length; j++)
            w[j] = from[j] >= 0 ? Quaternion.Normalize(a.R[from[j]] * Quaternion.Inverse(src.R[from[j]]) * Quaternion.Inverse(bent[j]) * Rest.R[j])
                : Up[j] < 0 ? Rest.R[j] : Quaternion.Normalize(w[Up[j]] * Quaternion.Inverse(Rest.R[Up[j]]) * Rest.R[j]);
        return (Rest.P[Hips] + (a.P[from[Hips]] - src.P[from[Hips]]) * legs, [.. w.Select((q, j) => Up[j] < 0 ? q : Quaternion.Inverse(w[Up[j]]) * q)]);
    }
    public static Pose World(Vector3 hips, Quaternion[] turn)
    {
        var p = new Vector3[turn.Length];
        var r = new Quaternion[turn.Length];
        for (var j = 0; j < p.Length; j++)
        {
            r[j] = Up[j] < 0 ? turn[j] : r[Up[j]] * turn[j];
            p[j] = j == Hips ? hips : Up[j] < 0 ? Rest.P[j] : p[Up[j]] + Vector3.Transform(Vector3.Transform(Rest.P[j] - Rest.P[Up[j]], Quaternion.Inverse(Rest.R[Up[j]])), r[Up[j]]);
        }
        return new(p, r);
    }
    static Vector2[] Stride(IEnumerable<Pose> clip) // how far the right foot is ahead of the left and above it: together that tells forward from back
    {
        var d = clip.Select(p => p.P[FootR] - p.P[FootL]).Select(v => new Vector2(v.Z, 2 * v.Y)).ToArray();
        var mid = d.Aggregate((a, b) => a + b) / d.Length;
        return [.. d.Select(x => x - mid)];
    }

    // Takes a move over if it is what its name says: walks step like the bots' own (only then can the game blend them), somebody crouching is low, somebody dying ends on the ground. u 0..1
    public bool Take(string clip, Func<float, Pose> at, float seconds)
    {
        bool loop = clip != "Death01", walks = loop && clip is not ("Crouch_Idle_Loop" or "Jump_Loop");
        int n = loop ? Steps : Math.Clamp((int)(seconds * 30), 2, 120), shift = 0, rounds = 1;
        (Vector3 Hips, Quaternion[] Turn)[] Read(int rounds)
        {
            var m = Enumerable.Range(0, n).Select(k => Move(at((float)k / (loop ? n * rounds : n - 1)))).ToArray();
            if (!loop) return m;
            var end = Move(at(1f / rounds)).Hips - m[0].Hips;
            for (var k = 0; k < n; k++) m[k].Hips -= new Vector3(end.X, 0, end.Z) * k / n; // walks on the spot
            var mid = m.Aggregate(Vector3.Zero, (s, x) => s + x.Hips) / n - Rest.P[Hips];
            for (var k = 0; k < n; k++) m[k].Hips -= new Vector3(mid.X, 0, mid.Z);
            return m;
        }
        var f = Read(1);
        if (walks)
        {
            var own = Stride(Enumerable.Range(0, Steps).Select(k => Own(clip, (float)k / Steps)));
            float best = 0.7f; // how alike the steps are, 1: the same
            for (var r = 1; r < 4; r++)
            {
                var m = Read(r);
                var d = Stride(m.Select(x => World(x.Hips, x.Turn)));
                if (d.Max(x => x.X) - d.Min(x => x.X) < 0.2f) continue;
                for (var s = 0; s < Steps; s++)
                {
                    var like = Enumerable.Range(0, Steps).Sum(k => Vector2.Dot(own[k], d[(k + s) % Steps])) / MathF.Sqrt(own.Sum(x => x.LengthSquared()) * d.Sum(x => x.LengthSquared()));
                    if (like > best) (best, shift, rounds, f) = (like, s, r, m);
                }
            }
            if (best <= 0.7f) return false;
        }
        var head = f.Select(x => World(x.Hips, x.Turn).P[Head].Y).ToArray();
        if (clip.StartsWith("Crouch") ? head.Average() is < 0.6f or > 1.25f : loop && clip != "Jump_Loop" && head.Average() < 1.25f) return false;
        if (!loop && (head[0] < 1 || head[^1] > 0.6f)) return false;
        var o = Enumerable.Range(0, loop ? n + 1 : n).Select(k => f[(k + shift) % n]).ToArray(); // a loop ends as it began
        Clips[clip] = ([.. o.Select(x => x.Hips)], [.. o.Select(x => x.Turn)], loop ? 1 : MathF.Max(seconds, 0.2f));
        return true;
    }

    public bool Take(string clip, UAnimSequence a)
    {
        if (a.AdditiveAnimType != EAdditiveAnimationType.AAT_None || a.Skeleton == null || !a.Skeleton.TryLoad<USkeleton>(out var sk) || sk.ReferenceSkeleton is not { } r || a.SequenceLength <= 0) return false;
        var info = r.FinalRefBoneInfo;
        var at = names.Select(n => r.FinalNameToIndexMap.TryGetValue(n, out var i) ? i : -1).ToArray();
        if (from.Any(b => b >= 0 && at[b] < 0)) return false; // made for somebody else
        var s = CUE4Parse_Conversion.Animations.AnimConverter.ConvertAnims(sk, a).Sequences[0];
        Pose All(float u) => Pose.Of(info, i =>
        {
            var b = r.FinalRefBonePose[i];
            if (i < s.Tracks.Count) s.Tracks[i].GetBoneTransform(u * (s.NumFrames - 1), s.NumFrames, ref b.Rotation, ref b.Translation, ref b.Scale3D);
            return b;
        });
        return Take(clip, u => { var p = All(u); return new([.. at.Select(i => i < 0 ? default : p.P[i])], [.. at.Select(i => i < 0 ? Quaternion.Identity : p.R[i])]); }, a.SequenceLength / MathF.Max(a.RateScale, 0.01f));
    }

    public void Write(ModelRoot model, Scene scene, Node mesh) // skeleton, skin and every move: theirs, or the bots' own
    {
        var node = new Node[Joint.Length];
        for (var j = 0; j < node.Length; j++)
        {
            node[j] = Up[j] < 0 ? scene.CreateNode(Joint[j].Name) : node[Up[j]].CreateNode(Joint[j].Name);
            node[j].LocalTransform = SharpGLTF.Transforms.AffineTransform.CreateDecomposed(Up[j] < 0 ? Joint[j].WorldMatrix : Joint[j].LocalMatrix); // raylib does not read a matrix here
        }
        mesh.Skin = model.CreateSkin();
        mesh.Skin.BindJoints(node);
        foreach (var a in Bot.LogicalAnimations)
            if (Clips.TryGetValue(a.Name, out var c))
            {
                Dictionary<float, T> Keys<T>(Func<int, T> k) => Enumerable.Range(0, c.Hips.Length).ToDictionary(i => c.Time * i / (c.Hips.Length - 1), k);
                for (var j = 0; j < node.Length; j++) node[j].WithRotationAnimation(a.Name, Keys(i => c.Turn[i][j]));
                node[Hips].WithTranslationAnimation(a.Name, Keys(i => Vector3.Transform(c.Hips[i] - Rest.P[Up[Hips]], Quaternion.Inverse(Rest.R[Up[Hips]]))));
            }
            else
                for (var j = 0; j < node.Length; j++)
                {
                    if (a.FindRotationChannel(Joint[j]) is { } r) node[j].WithRotationAnimation(a.Name, r.GetRotationSampler().GetLinearKeys().ToDictionary(k => k.Key, k => k.Value));
                    if (a.FindTranslationChannel(Joint[j]) is { } t) node[j].WithTranslationAnimation(a.Name, t.GetTranslationSampler().GetLinearKeys().ToDictionary(k => k.Key, k => k.Value));
                }
    }
}
