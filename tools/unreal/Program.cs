// Turns a map or a gun out of an Unreal Engine 4 / 5 game you own into the map.glb, gun.glb or sniper.glb AimMaster loads. Reads the game with CUE4Parse (Apache 2.0).
// Why not CUE4Parse's own exporters: they write a map as USD with a file per mesh. Here everything is baked into one mesh per material, so a map costs hundreds of draw calls and not thousands.
using System.Numerics;
using System.Runtime.CompilerServices;
using CUE4Parse.Encryption.Aes;
using CUE4Parse.FileProvider;
using CUE4Parse.MappingsProvider.Usmap;
using CUE4Parse.UE4.Assets.Exports;
using CUE4Parse.UE4.Assets.Exports.Actor;
using CUE4Parse.UE4.Assets.Exports.Component.Landscape;
using CUE4Parse.UE4.Assets.Exports.Component.SplineMesh;
using CUE4Parse.UE4.Assets.Exports.Engine;
using CUE4Parse.UE4.Assets.Exports.Material;
using CUE4Parse.UE4.Assets.Exports.StaticMesh;
using CUE4Parse.UE4.Assets.Exports.Texture;
using CUE4Parse.UE4.Objects.Core.Math;
using CUE4Parse.UE4.Objects.Core.Misc;
using CUE4Parse.UE4.Objects.Engine;
using CUE4Parse.UE4.Objects.UObject;
using CUE4Parse.UE4.Versions;
using CUE4Parse_Conversion;
using CUE4Parse_Conversion.Dto;
using CUE4Parse_Conversion.Options;
using CUE4Parse_Conversion.Textures;
using SharpGLTF.Schema2;
using SkiaSharp;

string? key = null, usmap = null;
var sniper = false;
var a = new List<string>();
for (var i = 0; i < args.Length; i++)
    if (args[i] == "--sniper") sniper = true;
    else if (args[i] == "--key" && i + 1 < args.Length) key = args[++i];
    else if (args[i] == "--usmap" && i + 1 < args.Length) usmap = args[++i];
    else a.Add(args[i]);
if (a.Count != 3 || !(Enum.TryParse("GAME_" + a[1], true, out EGame game) || Enum.TryParse(a[1], true, out game)))
{
    Console.WriteLine("""
        UnrealImport <Paks folder> <version> <name> [--key 0x...] [--usmap file.usmap] [--sniper]

          version   the engine or the game: UE4_27, UE5_3, Valorant ...
          name      a map, a mesh or a blueprint. Part of a name lists what matches
          --key     the AES key, if the game is encrypted
          --usmap   the mappings file, needed by most UE5 games
          --sniper  write sniper.glb instead of gun.glb

        Writes map.glb, gun.glb or sniper.glb next to this program. Keep it in the folder of AimMaster.exe.
        """);
    return 1;
}
if (!Directory.Exists(a[0])) return Fail($"No such folder: {a[0]}");
if (usmap != null && !File.Exists(usmap)) return Fail($"No such file: {usmap}");

PropertyUtil.SearchPropertyInTemplate = true; // placed blueprints leave out what they did not change
using var provider = new DefaultFileProvider(a[0], SearchOption.AllDirectories, new VersionContainer(game), StringComparer.OrdinalIgnoreCase);
try
{
    if (usmap != null) provider.MappingsContainer = new FileUsmapTypeMappingsProvider(usmap);
    provider.Initialize();
    provider.Mount();
    if (key != null) provider.SubmitKey(new FGuid(), new FAesKey(key));
    provider.PostMount();
}
catch (Exception e) { return Fail($"Could not open the game: {e.Message}. Right version, key and mappings?"); }
if (provider.RequiredKeys.Count > 0) Console.Error.WriteLine($"Some of the game is locked: {(key == null ? "--key is missing" : "--key is wrong, or it has more keys than this one")}");
if (provider.Files.Count == 0) return Fail("No files to read in that folder");

var found = provider.Files.Values.Where(f => f.IsUePackage && f.Path.Contains(a[2], StringComparison.OrdinalIgnoreCase)).Select(f => f.PathWithoutExtension).Distinct().Order().ToList();
var exact = found.Where(p => p.Equals(a[2], StringComparison.OrdinalIgnoreCase) || p.EndsWith("/" + a[2], StringComparison.OrdinalIgnoreCase)).ToList();
if (exact.Count == 1) found = exact;
if (found.Count != 1)
{
    foreach (var p in found.Take(100)) Console.WriteLine(p);
    return Fail(found.Count == 0 ? $"Nothing is called {a[2]}" : $"{found.Count} matches{(found.Count > 100 ? ", the first 100 above" : "")}. Give one of them as the name");
}
var name = found[0][(found[0].LastIndexOf('/') + 1)..];
if (!provider.TryLoadPackageObject($"{found[0]}.{name}", out var asset) && !provider.TryLoadPackageObject($"{found[0]}.{name}_C", out asset))
    return Fail($"Could not read {found[0]}. Wrong version{(usmap == null ? ", or it needs --usmap" : "")}?");

var bake = new Bake(asset is UWorld ? 512 : 2048);
switch (asset)
{
    case UWorld w: bake.World(w, FTransform.Identity); break;
    case UBlueprintGeneratedClass b: bake.Try(name, () => bake.Scene(new BlueprintDto(b), FTransform.Identity)); break;
    case UStaticMesh or USkinnedAsset: bake.Try(name, () => bake.Mesh(asset, [], FTransform.Identity)); break;
    default: return Fail($"{name} is a {asset.ExportType}, not a map, a mesh or a blueprint");
}
var file = Path.Combine(AppContext.BaseDirectory, asset is UWorld ? "map.glb" : sniper ? "sniper.glb" : "gun.glb");
return bake.Save(file, asset is UWorld) ? 0 : Fail($"Nothing to draw in {name}");

static int Fail(string why) { Console.Error.WriteLine(why); return 1; }

class Surf(string name, PbrMaterialDto? pbr) // everything of one material, 65535 corners at most: raylib counts in 16 bits
{
    public string Name = name;
    public PbrMaterialDto? Pbr = pbr;
    public bool Masked => Pbr is { BlendMode: EBlendMode.BLEND_Masked, UseOpacity: true };
    public List<Vector3> Pos = [], Nor = [];
    public List<Vector2> Uv = [];
    public List<int> Idx = [];
}

class Bake(int maxTexture)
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

    static Vector3 V(FVector v) => new((float)v.X, (float)v.Z, (float)v.Y); // Unreal: Z up, left-handed

    void Place<T>(MeshDto<T> mesh, FPackageIndex?[] over, FTransform at) where T : struct, IMeshVertex
    {
        if (mesh.LODs.Count == 0) return;
        var lod = mesh.LODs[0];
        var box = lod.CalculateLodBounds();
        Vector3 lo = new(1e9f), hi = new(-1e9f);
        for (var i = 0; i < 8; i++)
        {
            var p = V(at.TransformPosition(new FVector((i & 1) > 0 ? box.Max.X : box.Min.X, (i & 2) > 0 ? box.Max.Y : box.Min.Y, (i & 4) > 0 ? box.Max.Z : box.Min.Z))) * 0.01f;
            lo = Vector3.Min(lo, p);
            hi = Vector3.Max(hi, p);
        }
        placed.Add((lo, hi, () => Add(mesh, lod, over, at)));
    }

    void Add<T>(MeshDto<T> mesh, MeshLodDto<T> lod, FPackageIndex?[] over, FTransform at) where T : struct, IMeshVertex
    {
        var sc = at.Scale3D;
        var mirrored = sc.X * sc.Y * sc.Z < 0;
        var inv = new FVector(sc.X == 0 ? 0 : 1 / sc.X, sc.Y == 0 ? 0 : 1 / sc.Y, sc.Z == 0 ? 0 : 1 / sc.Z);
        foreach (var sec in lod.Sections)
        {
            var ptr = sec.MaterialIndex >= 0 && sec.MaterialIndex < over.Length && over[sec.MaterialIndex] is { IsNull: false } o ? o : mesh.GetMaterial(sec)?.Material;
            if (Surface(ptr) is not { } s) continue;
            var id = s.Name;
            var map = new Dictionary<uint, int>();
            for (var f = 0; f < sec.NumFaces; f++)
            {
                if (s.Pos.Count > 65532)
                {
                    open[id] = s = new Surf(id, s.Pbr);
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
                        s.Pos.Add(V(at.TransformPosition(q.Position)) * 0.01f);
                        s.Nor.Add(n.LengthSquared() > 1e-12f ? Vector3.Normalize(n) : Vector3.UnitY);
                        s.Uv.Add(new Vector2(q.Uv.U, q.Uv.V));
                    }
                    s.Idx.Add(at2);
                }
            }
        }
    }

    Surf? Surface(FPackageIndex? ptr) // null: glass, light shafts, decals. The game has no see-through walls and would stop bullets at them
    {
        var m = ptr is { IsNull: false } && ptr.TryLoad<UMaterialInterface>(out var x) ? x : null;
        var id = m?.GetPathName() ?? "none";
        if (open.TryGetValue(id, out var s)) return s;
        PbrMaterialDto? pbr = null;
        if (m != null) Try(id, () => pbr = cache.ResolveMaterial(m, EMaterialDepth.TopLayerOnly));
        if (pbr != null && pbr.BlendMode is not (EBlendMode.BLEND_Opaque or EBlendMode.BLEND_Masked)) return null;
        surfs.Add(open[id] = s = new Surf(id, pbr));
        return s;
    }

    readonly Dictionary<string, Image?> images = [];
    Image? Texture(ModelRoot model, Surf s)
    {
        if (s.Pbr?.BaseColorTexture is not { } t) return null;
        var mask = s.Masked ? s.Pbr.OpacityTexture : null;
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

    public bool Save(string file, bool map)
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

        var model = ModelRoot.CreateModel();
        var mesh = model.CreateMesh("unreal");
        var mats = new Dictionary<string, Material>();
        foreach (var s in surfs.OrderBy(s => s.Masked)) // leaves and fences last: what is behind them has to be drawn already
        {
            if (!mats.TryGetValue(s.Name, out var mt))
            {
                mats[s.Name] = mt = model.CreateMaterial(s.Name).WithPBRMetallicRoughness(s.Pbr?.BaseColor ?? Vector4.One, null, null, 0, 1);
                if (Texture(model, s) is { } img) mt.FindChannel("BaseColor")!.Value.SetTexture(0, img);
                if (s.Masked) mt.Alpha = AlphaMode.MASK;
            }
            mesh.CreatePrimitive().WithVertexAccessor("POSITION", s.Pos).WithVertexAccessor("NORMAL", s.Nor).WithVertexAccessor("TEXCOORD_0", s.Uv)
                .WithIndicesAccessor(PrimitiveType.TRIANGLES, s.Idx).WithMaterial(mt);
        }
        var scene = model.UseScene(0);
        scene.CreateNode("unreal").Mesh = mesh;
        if (File.Exists(file)) File.Move(file, file + ".bak", true);
        model.SaveGLB(file);
        Console.WriteLine($"{file}: {surfs.Sum(s => s.Idx.Count / 3)} triangles, {mats.Count} materials, {all.Count} meshes{(all.Count < placed.Count ? $", {placed.Count - all.Count} too far out" : "")}{(failed.Count > 0 ? $", {failed.Count} left out" : "")}");
        return true;
    }
}
