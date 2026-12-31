// Which skin fits which gun, by the words in their names.
using System.Text.RegularExpressions;

static class Names
{
    static readonly HashSet<string> Empty = ["sk", "skm", "sm", "mi", "mic", "m", "t", "tx", "mat", "material", "inst", "mesh", "skin", "w", "p", "wp", "wpn", "weapon", "gun", "d", "bc", "basecolor", "base", "color", "albedo", "diffuse", "tex", "texture"];
    public static HashSet<string> Words(string name) => Regex.Matches(name, @"[A-Z]+(?![a-z])\d*|[A-Z]?[a-z]+\d*").Select(m => m.Value.ToLower()).Where(w => !Empty.Contains(w)).ToHashSet();
    const string NotColor = "_(n|nm|nrm|norm|normals?|r|rough|roughness|m|metal|metallic|s|spec|orm|rma|mra|arm|mrae?|ao|occlusion|e|em|emissive|emis|h|height|masks?|msk|id|a|alpha|opacity|curv.*|noise|lut)$";
    public static bool Skin(string path) => Regex.IsMatch(path, "(^|/)(mi|mic|m|mat)_[^/]*$|/(materials?|skins?)/", RegexOptions.IgnoreCase) || (Regex.IsMatch(path, "(^|/)(t|tx|tex)_[^/]*$|/textures?/", RegexOptions.IgnoreCase) && !Regex.IsMatch(path, NotColor, RegexOptions.IgnoreCase));
    public static int Fit(string model, string skin) // both with their folders. 0: has nothing to do with it
    {
        string[] a = model.Split('/'), b = skin.Split('/');
        var same = a.Zip(b).TakeWhile(x => x.First.Equals(x.Second, StringComparison.OrdinalIgnoreCase)).Count();
        var words = Words(a[^1]).Intersect(Words(b[^1])).Count();
        return words * 100 + (same >= a.Length - (Regex.IsMatch(a[^2], "mesh|model", RegexOptions.IgnoreCase) ? 2 : 1) ? 50 : 0) is var s and > 0 ? s + same : 0; // next to the model, or beside its folder of meshes
    }
    public static string Slot(Dictionary<string, int> slots, string skin) // a gold magazine goes on the magazine; no name says so: on the biggest part
    {
        var w = Words(skin);
        return slots.MaxBy(s => (Words(s.Key).Count(w.Contains) * 2 - Words(s.Key).Count(x => !w.Contains(x)), s.Value)).Key;
    }
}
