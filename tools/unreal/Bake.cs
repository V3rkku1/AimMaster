// Turns maps, guns and players into one glb each. Why not CUE4Parse's own exporters: they write a map as USD with a file per mesh. Here everything is baked into one mesh per material, so a map costs hundreds of draw calls and not thousands.
using System.Numerics;
using System.Runtime.CompilerServices;
using CUE4Parse.UE4.Assets.Exports;
using CUE4Parse.UE4.Assets.Exports.Actor;
using CUE4Parse.UE4.Assets.Exports.Component.Landscape;
using CUE4Parse.UE4.Assets.Exports.Component.SplineMesh;
using CUE4Parse.UE4.Assets.Exports.Engine;
using CUE4Parse.UE4.Assets.Exports.Material;
using CUE4Parse.UE4.Assets.Exports.StaticMesh;
using CUE4Parse.UE4.Assets.Exports.Texture;
using CUE4Parse.UE4.Objects.Core.Math;
using CUE4Parse.UE4.Objects.Engine;
using CUE4Parse.UE4.Objects.UObject;
using CUE4Parse_Conversion;
using CUE4Parse_Conversion.Dto;
using CUE4Parse_Conversion.Options;
using CUE4Parse_Conversion.Textures;
using SharpGLTF.Memory;
using SharpGLTF.Schema2;
using SkiaSharp;

class Surf(string name, PbrMaterialDto? pbr, string slot, UTexture? color = null) // everything of one material, 65535 corners at most: raylib counts in 16 bits
{
    public string Name = name, Slot = slot;
    public PbrMaterialDto? Pbr = pbr;
    public UTexture? Color = color ?? pbr?.BaseColorTexture;
    public bool Masked => Pbr is { BlendMode: EBlendMode.BLEND_Masked, UseOpacity: true };
    public List<Vector3> Pos = [], Nor = [];
    public List<Vector2> Uv = [];
    public List<Vector4> Joints = [], Weights = []; // players only
    public List<int> Idx = [];
}

class Bake(int maxTexture, Body? body = null)
{
    // shortcut: a map is cut to 580 m around its middle, which drops the sky and the scenery far away. The game takes anything over 600 for Source units. Add an option when a bigger map is wanted
    const float Half = 290;
    readonly ExportOptions opt = new(EMeshFormat.Gltf2);
    readonly ExportSessionCache cache = new();
    readonly HashSet<string> levels = [], failed = [];
    readonly Dictionary<string, object?> meshes = [];
    readonly Dictionary<string, Surf> open = [];
    readonly List<Surf> surfs = [];
    readonly List<(Vector3 Min, Vector3 Max, Action Add)> placed = [];
    readonly Dictionary<string, int> slots = []; // what the mesh wears, and on how many triangles
    public Dictionary<string, UObject> Skins = []; // what it wears instead: a material or a colour texture

    List<string> parts = []; // the slot of every material of the file

    (Vector4 Tint, UTexture? Color)? Look(UObject skin) // null: nothing to see on it
    {
        if (slots.Count == 0) return null;
        if (skin is UTexture t) return (Vector4.One, t);
        PbrMaterialDto? pbr = null;
        if (skin is UMaterialInterface m) Try(skin.Name, () => pbr = cache.ResolveMaterial(m, EMaterialDepth.TopLayerOnly));
        return pbr is { BlendMode: EBlendMode.BLEND_Opaque or EBlendMode.BLEND_Masked } && (pbr.BaseColorTexture != null || pbr.BaseColor != Vector4.One) ? (pbr.BaseColor, pbr.BaseColorTexture) : null;
    }

    public bool Wear(UObject skin)
    {
        if (Look(skin) is not { } look) return false;
        var seen = look.Color == null;
        if (!seen) Try(skin.Name, () => seen = look.Color!.Decode(maxTexture, opt) != null);
        if (seen) Skins[Names.Slot(slots, skin.Name)] = skin;
        return seen;
    }

    public string? Show(UObject skin, string file) // what AimMaster needs to draw it on the gun it has: number of the material, tint, and the texture in a file
    {
        if (Look(skin) is not { } look) return null;
        using var bmp = look.Color?.Decode(512, opt)?.ToSkBitmap();
        if (look.Color != null && bmp == null) return null;
        File.Delete(file);
        if (bmp != null) { using var jpg = bmp.Encode(SKEncodedImageFormat.Jpeg, 85); File.WriteAllBytes(file, jpg.ToArray()); }
        static int Byte(float f) => (int)(Math.Clamp(f, 0, 1) * 255);
        return parts.IndexOf(Names.Slot(slots, skin.Name)) is var part and >= 0 ? $"{part} {Byte(look.Tint.X)} {Byte(look.Tint.Y)} {Byte(look.Tint.Z)}" : null;
    }

    public void World(UWorld w, FTransform at)
    {
        if (!levels.Add(w.GetPathName() + at)) return;
        Console.WriteLine($"Reading {w.Name}");
        Try(w.Name, () => { using var dto = new WorldDto(w); Scene(dto, at); });
        foreach (var p in w.StreamingLevels ?? []) // the DTO has them too, without where they go
            if (p is { IsNull: false } && p.TryLoad<ULevelStreaming>(out var l) && l.WorldAsset is { } s && s.TryLoad<UWorld>(out var sub)) World(sub, (l.LevelTransform ?? FTransform.Identity) * at);
    }

    public void Scene(SceneDto s, FTransform at) { foreach (var actor in s.Actors) Actor(actor, at); }

    void Actor(ActorDto actor, FTransform at)
    {
        if (actor.Name.Contains("HLOD") || actor.Name.StartsWith("LODActor")) return; // stand-ins for far away
        foreach (var l in actor.StreamingLevels ?? []) World(l.World, at);
        if (actor.RootComponent is { } root) Component(root, at);
    }

    void Component(SceneComponentDto c, FTransform parent)
    {
        var at = c.Transform * parent;
        if (c.Owner.IsVisible && c is not PrimitiveComponentDto { IsVisible: false })
            switch (c)
            {
                case InstancedStaticMeshComponentDto i: foreach (var t in i.Transforms) Mesh(i.MeshPtr, i.OverrideMaterials, t * at); break;
                case SplineMeshComponentDto s: Try(s.Name, () => Place(new StaticMeshDto(Inner(s), opt), s.OverrideMaterials, at)); break;
                case MeshComponentDto m: Mesh(m.MeshPtr, m.OverrideMaterials, at); break;
                case LandscapeMeshComponentDto l: // its corners already hold where the component is, hence parent
                    Try(l.Name, () => Place(new LandscapeMeshDto(Inner(l), opt), [Inner(l).OverrideMaterial ?? (Inner(l).Outer is { } o && o.TryLoad<ALandscapeProxy>(out var land) ? land.LandscapeMaterial : null)], parent)); break;
            }
        foreach (var k in c.Children) Component(k, at);
        foreach (var k in c.AttachedActors) Actor(k, at);
    }

    [UnsafeAccessor(UnsafeAccessorKind.Field, Name = "_component")] static extern ref USplineMeshComponent Inner(SplineMeshComponentDto c);
    [UnsafeAccessor(UnsafeAccessorKind.Field, Name = "_component")] static extern ref ULandscapeComponent Inner(LandscapeMeshComponentDto c);

    void Mesh(FPackageIndex ptr, FPackageIndex?[] over, FTransform at) => Try(ptr.Name, () => { if (ptr.Load() is { } o) Mesh(o, over, at); });

    public void Mesh(UObject o, FPackageIndex?[] over, FTransform at)
    {
        var id = o.GetPathName();
        if (!meshes.TryGetValue(id, out var m))
        {
            meshes[id] = null; // a broken one is tried once
            meshes[id] = m = o switch { UStaticMesh s => new StaticMeshDto(s, opt), USkinnedAsset s => new SkeletalMeshDto(s, opt), _ => null };
        }
        if (m is StaticMeshDto st) Place(st, over, at);
        else if (m is SkeletalMeshDto sk) Place(sk, over, at);
    }

    public void Try(string what, Action f)
    {
        try { f(); }
        catch (Exception e) { if (failed.Add(what)) Console.Error.WriteLine($"Left out {what}: {e.Message}"); }
    }

    public static Vector3 V(FVector v) => new((float)v.X, (float)v.Z, (float)v.Y); // Unreal: Z up, left-handed

    static FPackageIndex? Worn<T>(MeshDto<T> mesh, MeshSectionDto sec, FPackageIndex?[] over) where T : struct, IMeshVertex => sec.MaterialIndex >= 0 && sec.MaterialIndex < over.Length && over[sec.MaterialIndex] is { IsNull: false } o ? o : mesh.GetMaterial(sec)?.Material;

    void Place<T>(MeshDto<T> mesh, FPackageIndex?[] over, FTransform at) where T : struct, IMeshVertex
    {
        if (mesh.LODs.Count == 0) return;
        var lod = body == null ? mesh.LODs[0] : mesh.LODs.FirstOrDefault(l => l.Indices.Length <= 120_000) ?? mesh.LODs[^1]; // ten of them are on the map
        var box = lod.CalculateLodBounds();
        Vector3 lo = new(1e9f), hi = new(-1e9f);
        for (var i = 0; i < 8; i++)
        {
            var p = V(at.TransformPosition(new FVector((i & 1) > 0 ? box.Max.X : box.Min.X, (i & 2) > 0 ? box.Max.Y : box.Min.Y, (i & 4) > 0 ? box.Max.Z : box.Min.Z))) * 0.01f;
            lo = Vector3.Min(lo, p);
            hi = Vector3.Max(hi, p);
        }
        foreach (var sec in lod.Sections)
            if (Worn(mesh, sec, over)?.Name is { } wears) slots[wears] = slots.GetValueOrDefault(wears) + (int)sec.NumFaces;
        placed.Add((lo, hi, () => Add(mesh, lod, over, at)));
    }

    void Add<T>(MeshDto<T> mesh, MeshLodDto<T> lod, FPackageIndex?[] over, FTransform at) where T : struct, IMeshVertex
    {
        var sc = at.Scale3D;
        var mirrored = sc.X * sc.Y * sc.Z < 0;
        var inv = new FVector(sc.X == 0 ? 0 : 1 / sc.X, sc.Y == 0 ? 0 : 1 / sc.Y, sc.Z == 0 ? 0 : 1 / sc.Z);
        foreach (var sec in lod.Sections)
        {
            var ptr = Worn(mesh, sec, over);
            if (Surface(ptr, ptr != null ? Skins.GetValueOrDefault(ptr.Name) : null) is not { } s) continue;
            var id = s.Name;
            var map = new Dictionary<uint, int>();
            for (var f = 0; f < sec.NumFaces; f++)
            {
                if (s.Pos.Count > 65532)
                {
                    open[id] = s = new Surf(id, s.Pbr, s.Slot, s.Color);
                    surfs.Add(s);
                    map.Clear();
                }
                for (var k = 0; k < 3; k++)
                {
                    var v = lod.Indices[sec.FirstIndex + 3 * f + (mirrored ? 2 - k : k)];
                    if (!map.TryGetValue(v, out var at2))
                    {
                        var q = lod.Vertices[v];
                        var n = V(at.Rotation.RotateVector(new FVector(q.Normal.X, q.Normal.Y, q.Normal.Z) * inv));
                        map[v] = at2 = s.Pos.Count;
                        var p = V(at.TransformPosition(q.Position)) * 0.01f;
                        n = n.LengthSquared() > 1e-12f ? Vector3.Normalize(n) : Vector3.UnitY;
                        if (body != null && q is SkinnedMeshVertex skin)
                        {
                            (p, n, var joints, var weights) = body.Skin(p, n, skin.Influences.Select(i => ((int)i.Bone, i.Weight)));
                            s.Joints.Add(joints);
                            s.Weights.Add(weights);
                        }
                        s.Pos.Add(p);
                        s.Nor.Add(n);
                        s.Uv.Add(new Vector2(q.Uv.U, q.Uv.V));
                    }
                    s.Idx.Add(at2);
                }
            }
        }
    }

    Surf? Surface(FPackageIndex? ptr, UObject? skin) // null: glass, light shafts, decals. The game has no see-through walls and would stop bullets at them
    {
        var m = skin as UMaterialInterface ?? (ptr is { IsNull: false } && ptr.TryLoad<UMaterialInterface>(out var x) ? x : null);
        var id = (m?.GetPathName() ?? "none") + (skin is UTexture ? skin.GetPathName() : "");
        if (open.TryGetValue(id, out var s)) return s;
        PbrMaterialDto? pbr = null;
        if (m != null) Try(id, () => pbr = cache.ResolveMaterial(m, EMaterialDepth.TopLayerOnly));
        if (pbr != null && pbr.BlendMode is not (EBlendMode.BLEND_Opaque or EBlendMode.BLEND_Masked)) return null;
        surfs.Add(open[id] = s = new Surf(id, pbr, ptr?.Name ?? "", skin as UTexture));
        return s;
    }

    readonly Dictionary<string, Image?> images = [];
    Image? Texture(ModelRoot model, Surf s)
    {
        if (s.Color is not { } t) return null;
        var mask = s.Masked ? s.Pbr!.OpacityTexture : null;
        var id = $"{t.GetPathName()}|{s.Masked}|{mask?.GetPathName()}";
        if (images.TryGetValue(id, out var img)) return img;
        images[id] = null;
        Try(t.Name, () =>
        {
            using var bmp = t.Decode(maxTexture, opt)?.ToSkBitmap();
            if (bmp == null) return;
            if (!s.Masked) { using var jpg = bmp.Encode(SKEncodedImageFormat.Jpeg, 90); images[id] = model.UseImage(new(jpg.ToArray())); return; } // without alpha: Unreal keeps other things in there
            using var rgba = bmp.Copy(SKColorType.Rgba8888);
            using var om = mask?.Decode(maxTexture, opt)?.ToSkBitmap();
            if (om != null)
                for (var y = 0; y < rgba.Height; y++)
                for (var x = 0; x < rgba.Width; x++)
                    rgba.SetPixel(x, y, rgba.GetPixel(x, y).WithAlpha(om.GetPixel(x * om.Width / rgba.Width, y * om.Height / rgba.Height).Red));
            using var png = rgba.Encode(SKEncodedImageFormat.Png, 100);
            images[id] = model.UseImage(new(png.ToArray()));
        });
        return images[id];
    }

    public static void Keep(string file) { if (File.Exists(file) && !File.Exists(file + ".bak")) File.Move(file, file + ".bak"); } // only the first time: what came later is an import

    public static void Aim(List<List<Vector3>> pos, List<List<Vector3>> nor, bool knife) // barrel or blade to -Z, whichever way the game has it
    {
        void Turn(Func<Vector3, Vector3> f) { foreach (var l in pos.Concat(nor)) for (var i = 0; i < l.Count; i++) l[i] = f(l[i]); }
        Vector3 Size(Func<Vector3, bool> of)
        {
            Vector3 lo = new(1e9f), hi = new(-1e9f);
            foreach (var p in pos.SelectMany(l => l).Where(of)) (lo, hi) = (Vector3.Min(lo, p), Vector3.Max(hi, p));
            return Vector3.Max(hi - lo, Vector3.Zero);
        }
        var s = Size(_ => true);
        if (knife && s.Y > s.X && s.Y > s.Z) Turn(v => new(v.X, -v.Z, v.Y));
        else if (s.X > s.Z) Turn(v => new(v.Z, v.Y, -v.X));
        float a = pos.SelectMany(l => l).Min(v => v.Z), b = pos.SelectMany(l => l).Max(v => v.Z), d = (b - a) * 0.15f;
        static float Thick(Vector3 v) => v.X * v.Y;
        if (Thick(Size(v => v.Z < a + d)) > Thick(Size(v => v.Z > b - d))) Turn(v => new(-v.X, v.Y, -v.Z)); // a muzzle or a point is thinner than a stock or a handle
        s = Size(_ => true);
        if (knife && s.X > s.Y) Turn(v => new(-v.Y, v.X, v.Z)); // it lies flat. shortcut: the edge can still be up, no way to tell from the shape
    }

    public bool Save(string file, bool map, bool weapon = false)
    {
        var all = placed;
        if (map && placed.Count > 0)
        {
            float Mid(Func<Vector3, float> k) => placed.Select(p => k((p.Min + p.Max) / 2)).Order().ElementAt(placed.Count / 2);
            var c = new Vector3(Mid(v => v.X), Mid(v => v.Y), Mid(v => v.Z));
            all = placed.Where(p => Vector3.Max(Vector3.Abs(p.Min - c), Vector3.Abs(p.Max - c)) is var d && Math.Max(d.X, Math.Max(d.Y, d.Z)) < Half).ToList();
        }
        foreach (var p in all) Try("a mesh", p.Add);
        surfs.RemoveAll(s => s.Idx.Count == 0);
        if (surfs.Count == 0) return false;
        if (weapon) Aim(surfs.Select(s => s.Pos).ToList(), surfs.Select(s => s.Nor).ToList(), file.EndsWith("knife.glb"));

        var model = ModelRoot.CreateModel();
        var mesh = model.CreateMesh("unreal");
        var mats = new Dictionary<string, Material>();
        parts = [];
        foreach (var s in surfs.OrderBy(s => s.Masked)) // leaves and fences last: what is behind them has to be drawn already
        {
            if (!mats.TryGetValue(s.Name, out var mt))
            {
                parts.Add(s.Slot);
                mats[s.Name] = mt = model.CreateMaterial(s.Name).WithPBRMetallicRoughness(s.Color == s.Pbr?.BaseColorTexture && s.Pbr != null ? s.Pbr.BaseColor : Vector4.One, null, null, 0, 1);
                if (Texture(model, s) is { } img) mt.FindChannel("BaseColor")!.Value.SetTexture(0, img);
                if (s.Masked) mt.Alpha = AlphaMode.MASK;
            }
            var prim = mesh.CreatePrimitive().WithVertexAccessor("POSITION", s.Pos).WithVertexAccessor("NORMAL", s.Nor).WithVertexAccessor("TEXCOORD_0", s.Uv)
                .WithIndicesAccessor(PrimitiveType.TRIANGLES, s.Idx).WithMaterial(mt);
            if (body == null) continue;
            void Attribute(string name, List<Vector4> v, EncodingType type)
            {
                var acc = model.CreateAccessor(name);
                acc.SetVertexData(model.CreateBufferView(v.Count * 4 * (type == EncodingType.FLOAT ? 4 : 2), 0, BufferMode.ARRAY_BUFFER), 0, v.Count, DimensionType.VEC4, type, false);
                var to = acc.AsVector4Array();
                for (var i = 0; i < v.Count; i++) to[i] = v[i];
                prim.SetVertexAccessor(name, acc);
            }
            Attribute("JOINTS_0", s.Joints, EncodingType.UNSIGNED_SHORT);
            Attribute("WEIGHTS_0", s.Weights, EncodingType.FLOAT);
        }
        var scene = model.UseScene(0);
        var node = scene.CreateNode("unreal");
        node.Mesh = mesh;
        body?.Write(model, scene, node);
        Keep(file);
        model.SaveGLB(file);
        Console.WriteLine($"{file}: {surfs.Sum(s => s.Idx.Count / 3)} triangles, {mats.Count} materials, {all.Count} meshes{(all.Count < placed.Count ? $", {placed.Count - all.Count} too far out" : "")}{(failed.Count > 0 ? $", {failed.Count} left out" : "")}");
        return true;
    }
}
