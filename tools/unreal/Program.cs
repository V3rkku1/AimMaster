// Takes a map, a player with its moves, guns and sounds out of an Unreal Engine 4 / 5 game on this computer and writes them as the files AimMaster loads. Reads the game with CUE4Parse (Apache 2.0).
// It has no window: AimMaster (src/import.h) starts it and shows the screens. They talk in lines, "word<TAB>...". Lines without a tab only say what is going on.
//   out: game name | open name | ask game, version, key or swap | look kind | took kind name | none kind | item path | bad why | end why
//   in, after an ask: a game's number or folder | 5.3 | 0x... | list or skins<TAB>kind<TAB>part of a name | take, skin or pic<TAB>kind<TAB>index in that list
// What it takes is guessed from the names. Skipped: a look into AssetRegistry.bin for the types, opening the likely ones is enough.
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
if (!Console.IsInputRedirected) { Console.WriteLine("This is a part of AimMaster. Open AimMaster: Downloads > From your games"); Console.ReadLine(); return 1; }
using var input = new StreamReader(Console.OpenStandardInput()); // UTF-8 both ways, whatever the console is set to
Console.SetOut(new StreamWriter(Console.OpenStandardOutput()) { AutoFlush = true, NewLine = "\n" });
File.WriteAllBytes(Path.Combine(here, "UnrealImport-licenses.txt"), Resource("licenses.txt"));

// ---------- which game ----------
var games = Installed().Distinct().SelectMany(Paks).ToList();
string? paks = args.Length > 0 ? Paks(args[0]).FirstOrDefault() : null;
foreach (var g in games) Say("game", Name(g));
while (paks == null)
{
    var s = Ask("game");
    if (int.TryParse(s, out var n) && n > 0 && n <= games.Count) paks = games[n - 1];
    else if ((paks = Directory.Exists(s) ? Paks(s).FirstOrDefault() : null) == null) Say("bad", $"No Unreal Engine game in {s}");
}
var project = Path.GetFullPath(Path.Combine(paks, "..", ".."));
var exe = Directory.Exists(Path.Combine(project, "Binaries")) ? new DirectoryInfo(Path.Combine(project, "Binaries")).EnumerateFiles("*.exe", SearchOption.AllDirectories).MaxBy(f => f.Length)?.FullName : null;
Say("open", Name(paks));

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
        var k = Ask("key");
        if (k == "") break;
        try { foreach (var g in provider.RequiredKeys.ToList()) provider.SubmitKey(g, new FAesKey(k)); }
        catch (Exception e) { Say("bad", e.Message); continue; }
        provider.PostMount();
        if (provider.RequiredKeys.Count > 0) Say("bad", "This key does not open all of it");
    }
}
catch (Exception e) { return End($"Could not open the game: {e.Message}"); }
if (provider.Files.Count == 0) return End("Nothing to read in there.");

// ---------- what to take ----------
const string NoMesh = @"(^|/)(T|M|MI|MF|MM|MPC|A|AS|AM|AO|BS|ABP|SKEL|PHYS|PA|NS|P|FX|W|WBP|UI|DA|DT|S|SW|SC|CR|IK|RTG)_[^/]*$|/(anims?|animations?|materials?|textures?|ui|fx|vfx|effects|audio|sounds?)/|skeleton|physics|_phys|animbp";
const string NoTalk = @"voice|(^|/|_)vo_|dialog|music|(^|/|_)ui(_|/)", NoVoice = NoTalk + "|footstep|foley";
const string NoGun = @"projectile|bullet|shell|(^|_)mag(_|$|azine)|scope|sight|ammo|attach|barrel|stock|grip|silenc|supp?ress|arms|hand|icon|pickup|holster|rack|case|toy)[^/]*$";
Kind[] kinds =
[
    new("Shot sound", "shoot.wav", "fire|shot|shoot", "rifle|assault|ak_?47|m4|(^|_)ar(_|\\d)|close|1p|gun", NoVoice + "|(reload|empty|dry|tail|dist|far(_|$)|impact|explo|fire(place|ball|work|d)|(camp|wild|bon)fire|whiz|flyby|supp?ress|silenc|shotgun|pistol|sniper|loop|rocket|grenade|turret|screenshot|headshot|laser|bow)[^/]*$"),
    new("Kill sound", "kill.wav", "kill|elimin|headshot", "confirm|hitmarker|feedback|notif|2d", NoVoice + "|(streak|skill|painkill)[^/]*$"),
    new("Reload sound", "reload.wav", "reload|mag_?(in|insert)|clip_?in", "reload|rifle|assault|ak_?47|m4|full|complete|1p", NoTalk + "|(shotgun|shell|sniper|pistol|revolver|rocket|launcher|bow|3p|distant|loop)[^/]*$"),
    new("Footstep", "step.wav", "foot_?steps?|(^|/|_)steps?(_|\\d|$)", "concrete|default|stone|hard|run|walk|1p", NoTalk + "|(water|wet|mud|snow|ice|land|jump|slide|scuff|turn|creature|monster|horse|robot|loop)[^/]*$"),
    new("Rifle", "gun.glb", "rifle|ak_?47|m4a|ar_?15|scar|assault", "weapon|(^|/)skm?_|gun|full|complete", NoMesh + "|(sniper|scarf|scare|" + NoGun),
    new("Sniper", "sniper.glb", "sniper|awp|awm|kar98|bolt_?action|barrett|dmr", "weapon|(^|/)skm?_|gun|full|complete|rifle", NoMesh + "|(tower|nest|" + NoGun),
    new("Pistol", "pistol.glb", "pistol|handgun|glock|deagle|desert_?eagle|revolver|m1911|beretta|sidearm", "weapon|(^|/)skm?_|gun|full|complete", NoMesh + "|(" + NoGun),
    new("Knife", "knife.glb", "knife|dagger|karambit|bayonet|machete|katana|sword", "weapon|(^|/)skm?_|knife|melee", NoMesh + "|(sheath|scabbard|throw|" + NoGun),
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
var worn = new (GameFile Model, Bake Bake)?[kinds.Length];
WwiseProvider? wwise = null;
if (assets.Count == 0) return End("Nothing to read in there: the version, the key or the mappings are wrong.");
for (var i = 0; i < kinds.Length; i++)
{
    Say("look", $"{i}");
    if (!Rank(i).Take(60).Any(f => Take(i, f, true))) Say("none", $"{i}");
}
if (took.All(t => t == null) && provider.MappingsContainer == null && version >= EGame.GAME_UE5_0) Say("bad", $"This game needs its mappings: put the .usmap of exactly this version in {here} and try again");

for (List<GameFile> list = []; ;) // ---------- and what to swap ----------
{
    var c = Ask("swap").Split('\t');
    if (c.Length < 3 || !int.TryParse(c[1], out var kind) || kind < 0 || kind >= kinds.Length) return 0;
    if (c[0] is "skins" or "list") Say("items", "");
    if (c[0] == "skins" && worn[kind] is { } of)
    {
        list = assets.Where(a => !IsFor(kinds.Length - 1, a.File) && Names.Skin(a.Path) && a.Path.Contains(c[2], StringComparison.OrdinalIgnoreCase)).Select(a => (a.File, a.Path, Fit: Names.Fit("/" + of.Model.PathWithoutExtension, a.Path)))
            .Where(a => a.Fit > 0 || c[2] != "").OrderByDescending(a => a.Fit).ThenBy(a => a.Path.Length).Select(a => a.File).Take(200).ToList();
        foreach (var f in list) Say("item", f.PathWithoutExtension);
    }
    else if (c[0] == "list")
    {
        list = (c[2] == "" ? Rank(kind) : assets.Where(a => IsFor(kind, a.File) && a.Path.Contains(c[2], StringComparison.OrdinalIgnoreCase)).OrderBy(a => a.Path.Length).Select(a => a.File)).Take(200).ToList();
        foreach (var f in list) Say("item", f.PathWithoutExtension);
    }
    else if (c[0] == "pic" && int.TryParse(c[2], out var p) && p >= 0 && p < list.Count && worn[kind] is { } by)
    {
        string? look = null;
        by.Bake.Try(list[p].Name, () => look = Load(list[p]) is { } skin ? by.Bake.Show(skin, Path.Combine(here, "skin.jpg")) : null);
        Say("pic", $"{p}", look ?? "-1");
    }
    else if (c[0] == "skin" && int.TryParse(c[2], out var n) && n >= 0 && n < list.Count && worn[kind] is { } on)
    {
        if (Load(list[n]) is not { } skin || !Take(kind, on.Model, false, skin)) Say("bad", $"{list[n].NameWithoutExtension} has no color texture that can be put on this");
    }
    else if (c[0] == "take" && int.TryParse(c[2], out var m) && m >= 0 && m < list.Count && !Take(kind, list[m], false)) Say("bad", $"{list[m].NameWithoutExtension} is no {kinds[kind].Name.ToLower()}, or could not be read");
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

bool Take(int kind, GameFile f, bool guess, UObject? skin = null) // skin: on top of those it has
{
    var file = Path.Combine(here, kinds[kind].File);
    var o = Load(f);
    var note = "";
    var skins = skin != null && worn[kind] is { } was ? new Dictionary<string, UObject>(was.Bake.Skins) : [];
    Bake? made = null;
    try
    {
        switch (kinds[kind].File)
        {
            case "shoot.wav" or "kill.wav" or "reload.wav" or "step.wav":
                if (o is not (USoundWave or UAkAudioEvent) || Wave(o) is not { } wav) return false;
                var time = BitConverter.ToInt32(wav, 28) is > 0 and var rate ? (float)wav.Length / rate : 0;
                if (guess && (time < 0.05f || time > (kinds[kind].File == "step.wav" ? 1.5f : 5))) return false; // every shot starts it again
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
                var figure = made = new Bake(1024, body) { Skins = skins };
                figure.Try(f.NameWithoutExtension, () => figure.Mesh(person, [], FTransform.Identity));
                if ((skin != null && !figure.Wear(skin)) || !figure.Save(file, false)) return false;
                note = $", {body.Clips.Count} of {moves.Length} moves";
                break;
            default:
                var gun = made = new Bake(2048) { Skins = skins };
                if (o is UStaticMesh or USkinnedAsset) gun.Try(f.NameWithoutExtension, () => gun.Mesh(o, [], FTransform.Identity));
                else if (o is UBlueprintGeneratedClass b) gun.Try(f.NameWithoutExtension, () => gun.Scene(new BlueprintDto(b), FTransform.Identity));
                else return false;
                if ((skin != null && !gun.Wear(skin)) || !gun.Save(file, false, true)) return false;
                break;
        }
    }
    catch (Exception e) { Console.WriteLine($"Left out {f.NameWithoutExtension}: {e.Message}"); return false; }
    if (made != null) worn[kind] = (f, made);
    took[kind] = f.NameWithoutExtension + note + (skins.Count > 0 ? " in " + string.Join(", ", skins.Values.Select(x => x.Name)) : "");
    Say("took", $"{kind}", took[kind]!);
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
static void Say(params string[] s) => Console.WriteLine(string.Join('\t', s.Select(x => x.ReplaceLineEndings(" "))));
string Ask(string what)
{
    Say("ask", what);
    if (input.ReadLine() is { } s) return s.Trim(' ', '"');
    Environment.Exit(0); // AimMaster is gone
    return "";
}
static int End(string why) { Say("end", why); return 1; }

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
        var s = Ask("version");
        if (Enum.TryParse("GAME_UE" + s.Replace('.', '_'), true, out EGame said)) return said;
        Say("bad", $"No version {s}");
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
