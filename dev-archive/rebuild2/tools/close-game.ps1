# close-game.ps1 -- rebuild 2: ask Village to close the way its window's X does (WM_CLOSE), then wait until the
# process has really left (about 12 s; KNOWN.md of the route folder). Never ends the process by force.
# Tefa, 2026-11-26 (/ms): "from now on please close the game yourself when you need it closed, i'll still start it".
#   powershell -NoProfile -ExecutionPolicy Bypass -File close-game.ps1        exit 0 = closed (or was not running), 1 = still there after the wait
#
# 2026-12-25 (RE8-271, F-661 / F-500): THE GAME'S OWN WINDOW IS ASKED, never "the process's main window". With the pretend headset the process
# has two windows, and Windows calls the headset's preview the main one. Closing that ended the VR session in a running game: REFramework gave
# the game a window of 0 x 0, the game crashed on it, and that crash was the "close" (118 of 118 since 2026-12-05). The game's window is the one of
# the class "via"; with a real headset a search by class once found none (2026-11-29), so the main window is still asked when it is not the preview.
# The last line says how the process ended: "clean" or "CRASHED".
param([string]$Name = "re8", [int]$WaitSeconds = 60)
$PREVIEW = "OpenXR Simulator"
Add-Type -TypeDefinition @"
using System; using System.Text; using System.Runtime.InteropServices;
public static class GameWindows {
    delegate bool Each(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumWindows(Each e, IntPtr l);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
    public static string ClassOf(IntPtr h) { var s = new StringBuilder(256); GetClassName(h, s, 256); return s.ToString(); }
    public static IntPtr Find(int process, string cls) {
        IntPtr found = IntPtr.Zero;
        EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p);
            if (p == (uint)process && IsWindowVisible(h) && ClassOf(h) == cls) { found = h; return false; } return true; }, IntPtr.Zero);
        return found;
    }
}
"@
$p = Get-Process -Name $Name -ErrorAction SilentlyContinue | Select-Object -First 1
if ($null -eq $p) { Write-Output "not running"; exit 0 }
$null = $p.Handle                       # kept open, or the exit code cannot be read afterwards
$w = [GameWindows]::Find($p.Id, "via")
if ($w -eq [IntPtr]::Zero) {
    $w = $p.MainWindowHandle
    if ($w -eq [IntPtr]::Zero) { Write-Output "running but no window to ask; left alone"; exit 1 }
    if ([GameWindows]::ClassOf($w) -eq $PREVIEW) { Write-Output "only the pretend headset's preview is there, not the game's window; left alone"; exit 1 }
}
[void][GameWindows]::PostMessage($w, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)      # WM_CLOSE
if (-not $p.WaitForExit($WaitSeconds * 1000)) { Write-Output "asked to close, still running after $WaitSeconds s; left alone"; exit 1 }
if ($p.ExitCode -eq 0) { Write-Output "closed: clean" }
else { Write-Output ("closed: CRASHED or ended by something else on the way out (exit code {0}, 0x{0:X8})" -f $p.ExitCode) }
exit 0
