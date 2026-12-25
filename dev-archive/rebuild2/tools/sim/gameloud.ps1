# gameloud.ps1 -- how loud ONE program is, moment by moment (2026-12-25, RE8-226). Reads the level number Windows keeps for that
# program's own sound (IAudioMeterInformation of its audio session): nothing is recorded, no other program is looked at.
#   powershell -NoProfile -ExecutionPolicy Bypass -File gameloud.ps1 -Id <process id> -Secs 60 -Out <file>
# The file: one line per look, "HH:mm:ss.fff <level 0..1>" (local time, the same clock as the mod's log). Ends by itself after Secs,
# or as soon as <file>.stop exists.
param([int]$Id, [double]$Secs = 60, [string]$Out)
Add-Type -TypeDefinition @'
using System; using System.IO; using System.Runtime.InteropServices; using System.Collections.Generic; using System.Threading;
[ComImport, Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")] class DevEnum {}
[ComImport, Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface IDevEnum { [PreserveSig] int EnumAudioEndpoints(int flow, int mask, out IDevColl c); }
[ComImport, Guid("0BD7A1BE-7A1A-44DB-8397-CC5392387B5E"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface IDevColl { [PreserveSig] int GetCount(out int n); [PreserveSig] int Item(int i, out IDev d); }
[ComImport, Guid("D666063F-1587-4E43-81F1-B948E807363F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface IDev { [PreserveSig] int Activate(ref Guid iid, int ctx, IntPtr p, [MarshalAs(UnmanagedType.IUnknown)] out object o); }
[ComImport, Guid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface IMgr { [PreserveSig] int a(); [PreserveSig] int b(); [PreserveSig] int GetSessionEnumerator(out ISessEnum e); }
[ComImport, Guid("E2F5BB11-0570-40CA-ACDD-3AA01277DEE8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface ISessEnum { [PreserveSig] int GetCount(out int n); [PreserveSig] int GetSession(int i, [MarshalAs(UnmanagedType.IUnknown)] out object s); }
[ComImport, Guid("BFB7FF88-7239-4FC9-8FA2-07C950BE9C6D"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface ISess { [PreserveSig] int s1(); [PreserveSig] int s2(); [PreserveSig] int s3(); [PreserveSig] int s4(); [PreserveSig] int s5(); [PreserveSig] int s6();
  [PreserveSig] int s7(); [PreserveSig] int s8(); [PreserveSig] int s9(); [PreserveSig] int s10(); [PreserveSig] int s11(); [PreserveSig] int GetProcessId(out int id); }
[ComImport, Guid("C02216F6-8C67-4B5B-9D00-D008E73E0064"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface IMeter { [PreserveSig] int GetPeakValue(out float p); }
public static class Loud {
  [DllImport("winmm.dll")] static extern int timeBeginPeriod(int ms);
  static List<IMeter> Find(int id) {
    var r = new List<IMeter>(); IDevColl c; int n; ((IDevEnum)(object)new DevEnum()).EnumAudioEndpoints(0, 1, out c); c.GetCount(out n);
    for (int i = 0; i < n; ++i) { IDev d; c.Item(i, out d); var g = new Guid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F"); object o; if (d.Activate(ref g, 23, IntPtr.Zero, out o) != 0) continue;
      ISessEnum e; if (((IMgr)o).GetSessionEnumerator(out e) != 0) continue; int m; e.GetCount(out m);
      for (int k = 0; k < m; ++k) { object s; if (e.GetSession(k, out s) != 0) continue; int p; ((ISess)s).GetProcessId(out p); if (p == id) r.Add((IMeter)s); } }
    return r; }
  public static int Run(int id, double secs, string file) {
    timeBeginPeriod(1); var ms = Find(id); if (ms.Count == 0) return 0; var end = DateTime.Now.AddSeconds(secs);
    using (var w = new StreamWriter(file)) while (DateTime.Now < end && !File.Exists(file + ".stop")) {
      float top = 0; foreach (var m in ms) { float p; if (m.GetPeakValue(out p) == 0 && p > top) top = p; }
      w.WriteLine(DateTime.Now.ToString("HH:mm:ss.fff") + " " + top.ToString("0.0000", System.Globalization.CultureInfo.InvariantCulture)); Thread.Sleep(5); }
    return ms.Count; } }
'@
$n = [Loud]::Run($Id, $Secs, $Out)
if ($n -eq 0) { Write-Output "NO SOUND SESSION of process $Id" } else { Write-Output "listened to $n sound session(s) of process $Id" }
