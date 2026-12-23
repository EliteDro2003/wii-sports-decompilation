// ocache: compile cache for mwcceppc, shared by all worktrees. Usage: ocache.exe [sjiswrap.exe] mwcceppc.exe <args>
// Reuses an object only if the flags, the source and the content of every dependency are the same.
// Build it with ocache/build.sh. The cache is the folder "ocache" next to the .exe; delete it to start over.
// OCACHE_OFF=1: only run the compiler. OCACHE_VERIFY=1: also compile on a hit and compare.
using System; using System.Collections.Generic; using System.Diagnostics; using System.IO; using System.Linq; using System.Security.Cryptography; using System.Text;
static class P {
  static readonly Encoding E = Encoding.GetEncoding(28591); static string root, dir; static DateTime start;
  static Dictionary<string,string> memo = new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
  static string Hex(byte[] b) { using (var s = SHA256.Create()) return BitConverter.ToString(s.ComputeHash(b), 0, 16).Replace("-", ""); }
  static byte[] Read(string p) { using (var f = new FileStream(p, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete)) { var b = new byte[f.Length]; int n = 0, r; while (n < b.Length && (r = f.Read(b, n, b.Length - n)) > 0) n += r; return b; } }
  // Worktrees can differ in line endings only. That does not change the object.
  static byte[] Text(string p) { var b = Read(p); int n = 0; for (int i = 0; i < b.Length; i++) if (b[i] != 13 || i + 1 >= b.Length || b[i + 1] != 10) b[n++] = b[i]; Array.Resize(ref b, n); return b; }
  // A precompiled header differs in every worktree. Its .key file, written when it was built, says what it was built from.
  static string HashOf(string p) {
    string h; if (memo.TryGetValue(p, out h)) return h;
    try {
      if (p.EndsWith(".mch", StringComparison.OrdinalIgnoreCase)) { var k = File.ReadAllText(p + ".key").Split('\n'); h = k[1] == Hex(Read(p)) ? "mch" + k[0] : null; }
      else h = Hex(Text(p));
    } catch (Exception) { h = null; }
    return memo[p] = h;
  }
  static string Rel(string p) { return p.StartsWith(root, StringComparison.OrdinalIgnoreCase) ? "@" + p.Substring(root.Length) : p; }
  static string Abs(string p) { return p[0] == '@' ? root + p.Substring(1) : p; }
  static string Swap(string s, string a, string b) { int i, n = 0; var o = new StringBuilder(); while ((i = s.IndexOf(a, n, StringComparison.OrdinalIgnoreCase)) >= 0) { o.Append(s, n, i - n).Append(b); n = i + a.Length; } return o.Append(s, n, s.Length - n).ToString(); }
  static List<string> Deps(string d) {
    var t = d.Replace("\\\r\n", "\n").Replace("\\\n", "\n"); t = t.Substring(t.IndexOf(": ") + 2);
    return t.Split('\n').Select(x => x.Trim()).Where(x => x != "").Select(x => Path.GetFullPath(x.Replace("\\ ", " "))).Distinct(StringComparer.OrdinalIgnoreCase).ToList();
  }
  static void Put(string p, byte[] b) { var t = p + "." + Process.GetCurrentProcess().Id + ".tmp"; File.WriteAllBytes(t, b); if (File.Exists(p)) File.Delete(p); File.Move(t, p); }
  static int Run(string prog, string args, out bool quiet) {
    var i = new ProcessStartInfo(Path.GetFullPath(prog), args) { UseShellExecute = false, RedirectStandardOutput = true, RedirectStandardError = true, StandardOutputEncoding = E, StandardErrorEncoding = E };
    using (var p = Process.Start(i)) {
      var err = p.StandardError.ReadToEndAsync(); var o = p.StandardOutput.ReadToEnd(); p.WaitForExit(); var e = err.Result;
      quiet = o.Trim() == "" && e.Trim() == "";
      using (var s = Console.OpenStandardOutput()) { var b = E.GetBytes(o); s.Write(b, 0, b.Length); } using (var s = Console.OpenStandardError()) { var b = E.GetBytes(e); s.Write(b, 0, b.Length); }
      return p.ExitCode; }
  }
  static void Log(string s) { try { File.AppendAllText(Path.Combine(dir, "log.txt"), DateTime.Now.ToString("s") + " " + s + " " + (int)(DateTime.UtcNow - start).TotalMilliseconds + "\n"); } catch (IOException) { } }
  // True for build\<version>\src and what is below it.
  static bool IsBuildDir(string p) { var t = p.Replace('/', '\\').Split('\\'); return t.Length >= 3 && t[0].ToLowerInvariant() == "build" && t[2].ToLowerInvariant() == "src"; }
  static int Main(string[] a) {
    start = DateTime.UtcNow; root = Directory.GetCurrentDirectory(); dir = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "ocache");
    var raw = Environment.CommandLine; int n = raw[0] == '"' ? raw.IndexOf('"', 1) + 1 : raw.IndexOf(' '); raw = raw.Substring(n).TrimStart(); n = raw.IndexOf(' ');
    string prog = raw.Substring(0, n), args = raw.Substring(n + 1); bool quiet;
    int c = Array.LastIndexOf(a, "-c"), o = Array.LastIndexOf(a, "-o"); bool pch = a.Contains("-precompile");
    if (Environment.GetEnvironmentVariable("OCACHE_OFF") == "1" || c < 0 || o < 0) return Run(prog, args, out quiet);
    string src = a[c + 1], stem = Path.GetFileNameWithoutExtension(src), outDir = a[o + 1];
    // Trials of match.py write to a temporary folder: not worth keeping.
    if (!pch && !IsBuildDir(outDir)) return Run(prog, args, out quiet);
    string obj = Path.Combine(outDir, stem + ".o"), dep = Path.Combine(outDir, stem + ".d"); string mw = a.First(x => x.EndsWith("mwcceppc.exe", StringComparison.OrdinalIgnoreCase));
    string key = Hex(E.GetBytes("2\n" + Swap(prog + " " + args, root, "@") + "\n" + new FileInfo(mw).Length + "\n" + Hex(Text(src))));
    if (pch) {
      int r = Run(prog, args, out quiet); string m = Path.Combine(outDir, a[Array.IndexOf(a, "-precompile") + 1]); File.Delete(m + ".key");
      if (r == 0 && File.Exists(dep) && File.Exists(m)) { var l = Deps(Encoding.Default.GetString(Read(dep))); if (l.All(x => HashOf(x) != null && File.GetLastWriteTimeUtc(x) < start)) File.WriteAllText(m + ".key", Hex(E.GetBytes(key + string.Join("\n", l.Select(x => Rel(x) + HashOf(x)).ToArray()))) + "\n" + Hex(Read(m))); }
      return r; }
    string kd = Path.Combine(dir, key.Substring(0, 2), key); string hit = null;
    try { if (Directory.Exists(kd)) foreach (var f in new DirectoryInfo(kd).GetFiles("*.m").OrderByDescending(x => x.LastWriteTimeUtc)) {
        if (File.ReadLines(f.FullName).All(l => { int t = l.IndexOf('\t'); return HashOf(Abs(l.Substring(t + 1))) == l.Substring(0, t); })) { hit = f.FullName.Substring(0, f.FullName.Length - 2); break; } }
      if (hit != null) { var ob = Read(hit + ".o"); var db = Encoding.Default.GetBytes(Encoding.Default.GetString(Read(hit + ".d")).Replace("@@ROOT@@", root));
        if (Environment.GetEnvironmentVariable("OCACHE_VERIFY") == "1") { int r = Run(prog, args, out quiet); bool same = r == 0 && Read(obj).SequenceEqual(ob) && Deps(Encoding.Default.GetString(Read(dep))).SequenceEqual(Deps(Encoding.Default.GetString(db)), StringComparer.OrdinalIgnoreCase); Log((same ? "VERIFIED " : "WRONG ") + src); return r; }
        Directory.CreateDirectory(outDir); Put(obj, ob); Put(dep, db); File.SetLastWriteTimeUtc(hit + ".m", DateTime.UtcNow); Log("HIT " + src); return 0; } }
    catch (Exception e) { if (!(e is IOException || e is UnauthorizedAccessException)) throw; Log("READ-ERROR " + src); }
    int rc = Run(prog, args, out quiet);
    if (rc == 0 && quiet && File.Exists(obj) && File.Exists(dep)) try {
      memo.Clear(); var ds = Encoding.Default.GetString(Read(dep)); var l = Deps(ds);
      // A file that changed during the compile must not be stored with its new content.
      if (l.All(x => HashOf(x) != null && File.GetLastWriteTimeUtc(x) < start)) {
        var m = E.GetBytes(string.Join("\n", l.Select(x => HashOf(x) + "\t" + Rel(x)).ToArray())); Directory.CreateDirectory(kd); var b = Path.Combine(kd, Hex(m));
        Put(b + ".o", Read(obj)); Put(b + ".d", Encoding.Default.GetBytes(Swap(ds, root, "@@ROOT@@"))); Put(b + ".m", m); Log("STORED " + src); } else Log("NOT-STORED " + src); }
      catch (Exception e) { if (!(e is IOException || e is UnauthorizedAccessException)) throw; Log("WRITE-ERROR " + src); }
    return rc; } }
