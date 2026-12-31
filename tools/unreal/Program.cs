// Takes a map, a player with its moves, guns and sounds out of an Unreal Engine 4 / 5 game on this computer and writes them as the files AimMaster loads. Reads the game with CUE4Parse (Apache 2.0).
// Double-click it, or Downloads > From your games in AimMaster. What it takes is guessed from the names; afterwards every piece can be swapped.
// Skipped: a window of its own, a console does. A look into AssetRegistry.bin for the types: opening the likely ones is enough.
using System.Diagnostics;
using System.IO.Compression;
using System.Text.Json;
using System.Text.RegularExpressions;
using CUE4Parse.Encryption.Aes;
using CUE4Parse.FileProvider;
using CUE4Parse.FileProvider.Objects;
using CUE4Parse.MappingsProvider.Usmap;
using CUE4Parse.UE4.Assets.Exports;
using CUE4Parse.UE4.Assets.Exports.Animation;
using CUE4Parse.UE4.Assets.Exports.Engine;
using CUE4Parse.UE4.Assets.Exports.Sound;
using CUE4Parse.UE4.Assets.Exports.StaticMesh;
using CUE4Parse.UE4.Assets.Exports.Wwise;
using CUE4Parse.UE4.Objects.Core.Math;
using CUE4Parse.UE4.Objects.Engine;
using CUE4Parse.UE4.Versions;
using CUE4Parse.UE4.Wwise;
using CUE4Parse_Conversion.Dto;
using CUE4Parse_Conversion.Sounds;
using Microsoft.Win32;

const RegexOptions Any = RegexOptions.IgnoreCase | RegexOptions.CultureInvariant;
var here = AppContext.BaseDirectory;
if (args is ["--selftest"]) return Selftest.Run();
File.WriteAllBytes(Path.Combine(here, "UnrealImport-licenses.txt"), Resource("licenses.txt"));

// ---------- which game ----------
var games = Installed().Distinct().SelectMany(Paks).ToList();
string? paks = args.Length > 0 ? Paks(args[0]).FirstOrDefault() : null;
while (paks == null)
{
    Console.WriteLine(games.Count > 0 ? "Unreal Engine games on this computer:\n" : "Found no Unreal Engine game from Steam or Epic.\n");
    foreach (var (i, g) in games.Index()) Console.WriteLine($"  {i + 1,2}  {Name(g)}");
    var s = Ask(games.Count > 0 ? "\nWhich one? Its number, or drag the folder of another one in here:" : "Drag the folder of a game in here and press Enter:");
    if (s == "") return 1;
    if (int.TryParse(s, out var n) && n > 0 && n <= games.Count) paks = games[n - 1];
    else if ((paks = Directory.Exists(s) ? Paks(s).FirstOrDefault() : null) == null) Console.WriteLine($"\nNo Unreal Engine game in {s}\n");
}
var project = Path.GetFullPath(Path.Combine(paks, "..", ".."));
var exe = Directory.Exists(Path.Combine(project, "Binaries")) ? new DirectoryInfo(Path.Combine(project, "Binaries")).EnumerateFiles("*.exe", SearchOption.AllDirectories).MaxBy(f => f.Length)?.FullName : null;
Console.WriteLine($"\nOpening {Name(paks)}");

PropertyUtil.SearchPropertyInTemplate = true; // placed blueprints leave out what they did not change
var version = Version();
using var provider = new DefaultFileProvider(paks, SearchOption.AllDirectories, new VersionContainer(version), StringComparer.OrdinalIgnoreCase);
try
{
    if (Mappings() is { } maps) provider.MappingsContainer = new FileUsmapTypeMappingsProvider(maps);
    provider.Initialize();
    provider.Mount();
    provider.PostMount();
    while (provider.RequiredKeys.Count > 0)
    {
        var k = Ask($"{(provider.Files.Count > 0 ? "Part of this game" : "This game")} is locked. Its AES key (0x...), or Enter to go on without:");
        if (k == "") break;
        try { foreach (var g in provider.RequiredKeys.ToList()) provider.SubmitKey(g, new FAesKey(k)); }
        catch (Exception e) { Console.WriteLine(e.Message); }
        provider.PostMount();
    }
}
catch (Exception e) { return End($"Could not open the game: {e.Message}"); }
if (provider.Files.Count == 0) return End("Nothing to read in there.");

// ---------- what to take ----------
const string NoMesh = @"(^|/)(T|M|MI|MF|MM|MPC|A|AS|AM|AO|BS|ABP|SKEL|PHYS|PA|NS|P|FX|W|WBP|UI|DA|DT|S|SW|SC|CR|IK|RTG)_[^/]*$|/(anims?|animations?|materials?|textures?|ui|fx|vfx|effects|audio|sounds?)/|skeleton|physics|_phys|animbp";
const string NoVoice = @"voice|(^|/|_)vo_|dialog|music|(^|/|_)ui(_|/)|footstep|foley";
const string NoGun = @"projectile|bullet|shell|(^|_)mag(_|$|azine)|scope|sight|ammo|attach|barrel|stock|grip|silenc|supp?ress|arms|hand|icon|pickup|holster|rack|case|toy)[^/]*$";
Kind[] kinds =
[
    new("Shot sound", "shoot.wav", "fire|shot|shoot", "rifle|assault|ak_?47|m4|(^|_)ar(_|\\d)|close|1p|gun", NoVoice + "|(reload|empty|dry|tail|dist|far(_|$)|impact|explo|fire(place|ball|work|d)|(camp|wild|bon)fire|whiz|flyby|supp?ress|silenc|shotgun|pistol|sniper|loop|rocket|grenade|turret|screenshot|headshot|laser|bow)[^/]*$"),
    new("Kill sound", "kill.wav", "kill|elimin|headshot", "confirm|hitmarker|feedback|notif|2d", NoVoice + "|(streak|skill|painkill)[^/]*$"),
    new("Rifle", "gun.glb", "rifle|ak_?47|m4a|ar_?15|scar|assault", "weapon|(^|/)skm?_|gun|full|complete", NoMesh + "|(sniper|scarf|scare|" + NoGun),
    new("Sniper", "sniper.glb", "sniper|awp|awm|kar98|bolt_?action|barrett|dmr", "weapon|(^|/)skm?_|gun|full|complete|rifle", NoMesh + "|(tower|nest|" + NoGun),
    new("Player", "player.glb", "character|player|hero|agent|soldier|operator|operative|mannequin|manny|quinn|trooper|body", "(^|/)skm?_|(^|_)(3p|tp)(_|$)|third|full|soldier|manny", NoMesh + "|(^|/)(weapons?|vehicles?)/|((^|_)(1p|fp|fps)(_|$)|first_?person|arms|hair|(^|_)(face|head|eyes?|teeth|hat|helmet|gloves?|shoes?|boots)(_|$)|weapon|gun|animal|monster|creature|zombie|boss|vehicle|ragdoll|cloth)[^/]*$"),
    new("Map", "map.glb", "", "map|level|arena", @"/engine/|_generated_|menu|lobby|login|entry|transition|loading|test|empty|demo|dev|showcase|cine|gym|template|_(audio|sound|light|lighting|vfx|fx|gameplay|logic|art|nav|sky|post)$"),
];
(string Clip, string Want, string Bonus, string Avoid)[] moves =
[
    ("Walk_Loop", "walk", "fwd|forward|_f(_|$)|loop|rifle|aim", "crouch"), ("Jog_Fwd_Loop", "jog|run", "jog|fwd|forward|_f(_|$)|loop|rifle", "crouch|sprint|walk"), ("Sprint_Loop", "sprint", "fwd|forward|_f(_|$)|loop|rifle", "crouch"),
    ("Crouch_Idle_Loop", "crouch.*idle|idle.*crouch", "loop|rifle", "walk"), ("Crouch_Fwd_Loop", "crouch.*(walk|run|move|fwd|forward)|(walk|run|fwd).*crouch", "fwd|forward|_f(_|$)|loop|rifle", "idle"),
    ("Jump_Loop", "jump|fall|air", "fall_?loop|jump_?loop|apex|air", "crouch|pad|land|recover"), ("Death01", "death|die(_|$)|dying", "front|fwd|rifle|stand", "crouch|loop|pose"),
];
const string NoMove = "/(abp|bs|am|ao)_|(back|bwd|left|right|_(l|r|b|bl|br|fl|fr|lf|rf)(_|$)|start|stop|turn|pivot|prone|swim|injur|wound|limp|crawl|climb|ladder|_add|lean|_to_|cine|(^|_)(1p|fp|fps)(_|$)|montage|curve|slide|vault|dodge|roll|aim_?offset)[^/]*$";

var assets = provider.Files.Values.Where(f => f.IsUePackage).Select(f => (File: f, Path: "/" + f.PathWithoutExtension)).DistinctBy(a => a.Path, StringComparer.OrdinalIgnoreCase).ToList(); // patches bring the same file again
var took = new string?[kinds.Length];
WwiseProvider? wwise = null;
if (assets.Count == 0) return End("Nothing to read in there: the version, the key or the mappings are wrong.");
for (var i = 0; i < kinds.Length; i++)
{
    Console.WriteLine($"\nLooking for: {kinds[i].Name}");
    foreach (var f in Rank(i).Take(60))
        if (Take(i, f, true)) break;
}
if (took.All(t => t == null) && provider.MappingsContainer == null && version >= EGame.GAME_UE5_0) Console.WriteLine($"\nThis game probably needs its mappings: put the .usmap of exactly this version in {here} and try again.");

while (true) // ---------- and what to swap ----------
{
    Console.WriteLine();
    for (var i = 0; i < kinds.Length; i++) Console.WriteLine($"  {i + 1}  {kinds[i].Name,-11} {took[i] ?? "-"}");
    if (!int.TryParse(Ask("\nEnter: done. A number: take another one for it:"), out var n) || n < 1 || n > kinds.Length) return 0;
    var part = Ask("Part of its name, or Enter for the likely ones:");
    var list = (part == "" ? Rank(n - 1) : assets.Where(a => IsFor(n - 1, a.File) && a.Path.Contains(part, StringComparison.OrdinalIgnoreCase)).OrderBy(a => a.Path.Length).Select(a => a.File)).Take(40).ToList();
    foreach (var (i, f) in list.Index()) Console.WriteLine($"  {i + 1,2}  {f.PathWithoutExtension}");
    if (list.Count == 0) Console.WriteLine("Nothing is called that");
    else if (int.TryParse(Ask("Which one?"), out var m) && m > 0 && m <= list.Count && !Take(n - 1, list[m - 1], false)) Console.WriteLine($"{list[m - 1].NameWithoutExtension} is no {kinds[n - 1].Name.ToLower()}, or could not be read");
}

bool IsFor(int kind, GameFile f) => f.Extension.Equals("umap", StringComparison.OrdinalIgnoreCase) == (kinds[kind].File == "map.glb");
IEnumerable<GameFile> Rank(int kind) => Best(assets.Where(a => IsFor(kind, a.File)), kinds[kind].Want, kinds[kind].Bonus, kinds[kind].Avoid);
IEnumerable<GameFile> Best(IEnumerable<(GameFile File, string Path)> from, string want, string bonus, string avoid) => from
    .Where(a => Regex.IsMatch(a.Path, want, Any) && !Regex.IsMatch(a.Path, avoid, Any))
    .OrderByDescending(a => (Regex.IsMatch(a.File.NameWithoutExtension, want, Any) ? 2 : 0) + Regex.Matches(a.Path, bonus, Any).Select(m => m.Value.ToLower()).Distinct().Count()).ThenByDescending(a => a.File.Size).Select(a => a.File);

UObject? Load(GameFile f)
{
    try { return provider.TryLoadPackageObject($"{f.PathWithoutExtension}.{f.NameWithoutExtension}", out var o) || provider.TryLoadPackageObject($"{f.PathWithoutExtension}.{f.NameWithoutExtension}_C", out o) ? o : null; }
    catch (Exception) { return null; }
}

bool Take(int kind, GameFile f, bool guess)
{
    var file = Path.Combine(here, kinds[kind].File);
    var o = Load(f);
    var note = "";
    try
    {
        switch (kinds[kind].File)
        {
            case "shoot.wav" or "kill.wav":
                if (o is not (USoundWave or UAkAudioEvent) || Wave(o) is not { } wav) return false;
                var time = BitConverter.ToInt32(wav, 28) is > 0 and var rate ? (float)wav.Length / rate : 0;
                if (guess && time is < 0.05f or > 5) return false; // every shot starts it again
                Bake.Keep(file);
                File.WriteAllBytes(file, wav);
                break;
            case "map.glb":
                if (o is not UWorld w) return false;
                var map = new Bake(512);
                map.World(w, FTransform.Identity);
                if (!map.Save(file, true)) return false;
                break;
            case "player.glb":
                if (o is not USkinnedAsset { ReferenceSkeleton: { } bones } person || !Body.Fits(bones)) return false;
                var body = new Body(bones);
                foreach (var (clip, want, bonus, avoid) in moves)
                    foreach (var a in Best(assets, want, bonus, $"{NoMove}|({avoid})[^/]*$").Take(60))
                        if (Load(a) is UAnimSequence seq && Try(() => body.Take(clip, seq))) { Console.WriteLine($"  {clip}: {a.NameWithoutExtension}"); break; }
                var skin = new Bake(1024, body);
                skin.Try(f.NameWithoutExtension, () => skin.Mesh(person, [], FTransform.Identity));
                if (!skin.Save(file, false)) return false;
                note = $", {body.Clips.Count} of {moves.Length} moves";
                break;
            default:
                var gun = new Bake(2048);
                if (o is UStaticMesh or USkinnedAsset) gun.Try(f.NameWithoutExtension, () => gun.Mesh(o, [], FTransform.Identity));
                else if (o is UBlueprintGeneratedClass b) gun.Try(f.NameWithoutExtension, () => gun.Scene(new BlueprintDto(b), FTransform.Identity));
                else return false;
                if (!gun.Save(file, false)) return false;
                break;
        }
    }
    catch (Exception e) { Console.WriteLine($"Left out {f.NameWithoutExtension}: {e.Message}"); return false; }
    took[kind] = f.NameWithoutExtension + note;
    Console.WriteLine($"{kinds[kind].Name}: {took[kind]}");
    return true;
}
static bool Try(Func<bool> f) { try { return f(); } catch (Exception) { return false; } }

byte[]? Wave(UObject sound)
{
    string format;
    byte[]? data;
    if (sound is UAkAudioEvent e)
    {
        var s = (wwise ??= new WwiseProvider(provider, paks)).ExtractAudioEventSounds(e).FirstOrDefault();
        (format, data) = (s?.Extension ?? "", s?.GetData());
    }
    else sound.Decode(true, out format, out data);
    if (data == null || data.Length < 44 || format == "WAV") return data is { Length: >= 44 } ? data : null;
    if (!OperatingSystem.IsWindows()) throw new PlatformNotSupportedException($"{format} needs Windows");
    var dir = Directory.CreateTempSubdirectory("UnrealImport").FullName; // the other formats go through vgmstream
    try
    {
        ZipFile.ExtractToDirectory(new MemoryStream(Resource("vgmstream.zip")), dir);
        File.WriteAllBytes(Path.Combine(dir, "in." + format.ToLower()), data);
        using var p = Process.Start(new ProcessStartInfo(Path.Combine(dir, "vgmstream-cli.exe"), ["-i", "-o", "out.wav", "in." + format.ToLower()]) { WorkingDirectory = dir, RedirectStandardOutput = true, RedirectStandardError = true })!;
        p.OutputDataReceived += (_, _) => { };
        p.BeginOutputReadLine();
        p.StandardError.ReadToEnd();
        p.WaitForExit();
        var wav = Path.Combine(dir, "out.wav");
        return File.Exists(wav) ? File.ReadAllBytes(wav) : throw new InvalidDataException($"cannot convert {format} sound");
    }
    finally { Directory.Delete(dir, true); }
}

static byte[] Resource(string name)
{
    using var s = typeof(Bake).Assembly.GetManifestResourceStream(name)!;
    var m = new MemoryStream();
    s.CopyTo(m);
    return m.ToArray();
}
static string Ask(string what) { Console.Write(what + " "); return Console.ReadLine()?.Trim().Trim('"') ?? ""; }
static int End(string why) { Ask($"\n{why}\nEnter closes this window."); return 1; }

static IEnumerable<string> Installed() // the folders of Steam's and Epic's games
{
    if (!OperatingSystem.IsWindows()) yield break;
    var vdf = Path.Combine(Registry.GetValue(@"HKEY_CURRENT_USER\Software\Valve\Steam", "SteamPath", null) as string ?? "", "steamapps", "libraryfolders.vdf");
    if (File.Exists(vdf))
        foreach (Match m in Regex.Matches(File.ReadAllText(vdf), "\"path\"\\s+\"([^\"]+)\""))
            if (Path.Combine(m.Groups[1].Value.Replace(@"\\", @"\"), "steamapps", "common") is var common && Directory.Exists(common))
                foreach (var d in Directory.GetDirectories(common)) yield return d;
    var epic = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonApplicationData), @"Epic\EpicGamesLauncher\Data\Manifests");
    if (Directory.Exists(epic))
        foreach (var f in Directory.GetFiles(epic, "*.item"))
        {
            string? at = null;
            try { at = JsonDocument.Parse(File.ReadAllText(f)).RootElement.GetProperty("InstallLocation").GetString(); } catch (Exception) { } // half a file: no game
            if (Directory.Exists(at)) yield return at;
        }
}
static IEnumerable<string> Paks(string root) // <game>/<project>/Content/Paks
{
    static bool Has(string d) => Directory.EnumerateFiles(d).Any(f => Path.GetExtension(f).ToLower() is ".pak" or ".utoc");
    if (Has(root)) return [Path.GetFullPath(root)];
    return Directory.EnumerateDirectories(root, "Paks", new EnumerationOptions { RecurseSubdirectories = true, MaxRecursionDepth = 4, IgnoreInaccessible = true }).Where(Has);
}
static string Name(string paks) // the folder in "common", or that of the project
{
    var p = paks.Replace('\\', '/').TrimEnd('/').Split('/');
    var c = Array.FindLastIndex(p, x => x.Equals("common", StringComparison.OrdinalIgnoreCase));
    return c >= 0 && c + 1 < p.Length ? p[c + 1] : p.Length > 3 && p[^1].Equals("Paks", StringComparison.OrdinalIgnoreCase) ? p[^3] : p[^1];
}

EGame Version() // Unreal stamps its own version into the exe of a game. Some games CUE4Parse knows by name
{
    foreach (var n in new[] { Path.GetFileName(project), Name(paks) }) if (Enum.TryParse("GAME_" + Regex.Replace(n, "[^A-Za-z0-9]", ""), true, out EGame known)) return known;
    if (exe != null)
    {
        var v = FileVersionInfo.GetVersionInfo(exe);
        var m = Regex.Match(v.ProductVersion ?? "", @"Release-(\d)\.(\d+)");
        if (Enum.TryParse(m.Success ? $"GAME_UE{m.Groups[1].Value}_{m.Groups[2].Value}" : $"GAME_UE{v.FileMajorPart}_{v.FileMinorPart}", out EGame stamped)) return stamped;
    }
    while (true)
    {
        var s = Ask("Which Unreal Engine version is it? (4.27, 5.3 ...)");
        if (Enum.TryParse("GAME_UE" + s.Replace('.', '_'), true, out EGame said)) return said;
        if (s == "") return EGame.GAME_UE5_3;
    }
}
string? Mappings() // the names of what is saved in most Unreal 5 games: a .usmap next to this program, or read out of the game's exe
{
    if (Directory.EnumerateFiles(here, "*.usmap").FirstOrDefault() is { } own) return own;
    var made = Path.Combine(Path.GetTempPath(), "UnrealImport.usmap");
    File.Delete(made);
    return exe != null && OperatingSystem.IsWindows() && UsmapGenerator.Generate(exe, made, EUsmapCompressionMethod.None) && File.Exists(made) ? made : null;
}

record Kind(string Name, string File, string Want, string Bonus, string Avoid);
