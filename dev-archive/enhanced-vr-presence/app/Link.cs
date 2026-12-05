// Link.cs -- Enhanced VR Presence: the files this window shares with the game (Visceral RE8, native/src/puppet.h) and with
// the OpenXR Simulator. No other connection: the same route as the five poser apps.
//
//   <game>\reframework\data\visceral_re8\
//     evp.json          WRITTEN HERE, whole, twice a second and at every change: puppet, fly, lg, move, step, cmd, cmd_seq.
//                       The mod lets go of everything 2 s after the last rewrite, so a closed or crashed window never
//                       leaves a puppet hand or a flying camera behind.
//     evp_state.json    READ HERE: written by the mod four times a second: the gun, the magazine, the hands, the camera.
//     tracks.json       WRITTEN HERE (only what is missing is added): the moves' first and last frame, per gun number.
//   %LOCALAPPDATA%\OpenXR-Simulator\
//     head_pose_command.json   WRITTEN HERE: where the simulator's head is (the fly camera); the simulator takes the file away
//     runtime_status.json      READ HERE once: where the head is before the first flight
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Threading;

class GameState {
    public bool Alive;                 // the state file is fresh: the game is in play with the mod in
    public int Gun;
    public bool Puppet, Fly, Hands, Lg;
    public double Step;
    public int Steps, Mag, Dock;
    public double[] GunW, LHandW, CamW, HmdRoom;   // 7 numbers each (x y z, then the turn x y z w), or null
}

class Link {
    public const double STALE_SEC = 3.0;
    public string GameFolder { get; private set; }
    public string DataDir { get { return GameFolder == null ? null : Path.Combine(GameFolder, "reframework", "data", "visceral_re8"); } }
    public static string SimDir { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "OpenXR-Simulator"); } }

    // what the window says to the mod
    public bool Puppet, Fly, Lg;
    public string Move = "", Cmd = "";
    public int Step, CmdSeq;

    public void Use(string folder) { GameFolder = folder; }

    public static bool LooksLikeVillage(string folder) {
        return folder != null && File.Exists(Path.Combine(folder, "re8.exe")) && Directory.Exists(Path.Combine(folder, "reframework"));
    }

    // the running game first, then Steam's usual places on every drive
    public static string FindVillage() {
        foreach (var p in Process.GetProcessesByName("re8")) {
            try { string d = Path.GetDirectoryName(p.MainModule.FileName); if (LooksLikeVillage(d)) return d; } catch (Exception) { }
        }
        const string TAIL = @"steamapps\common\Resident Evil Village BIOHAZARD VILLAGE";
        foreach (var drive in DriveInfo.GetDrives()) {
            if (drive.DriveType != DriveType.Fixed) continue;
            foreach (string head in new[] { "Steam", "SteamLibrary", @"Program Files (x86)\Steam", @"Games\Steam" }) {
                string d = Path.Combine(drive.Name, head, TAIL);
                if (LooksLikeVillage(d)) return d;
            }
        }
        return null;
    }

    // a file written whole to a side file and swapped in, so the reader never sees half of it
    static bool Swap(string path, string text) {
        string side = path + ".evp-new";
        try {
            File.WriteAllText(side, text);
            for (int i = 0; i < 40; i++) {
                try {
                    if (File.Exists(path)) File.Replace(side, path, null); else File.Move(side, path);
                    return true;
                } catch (IOException) { Thread.Sleep(3); } catch (UnauthorizedAccessException) { Thread.Sleep(3); }
            }
        } catch (IOException) { } catch (UnauthorizedAccessException) { }
        return false;
    }

    public void Say() {
        if (DataDir == null || !Directory.Exists(DataDir)) return;
        var d = new Dictionary<string, object> {
            {"puppet", Puppet}, {"fly", Fly}, {"lg", Lg}, {"move", Move}, {"step", (double)Step}, {"cmd", Cmd}, {"cmd_seq", (double)CmdSeq},
        };
        Swap(Path.Combine(DataDir, "evp.json"), Json.Write(d));
    }

    public void Command(string cmd) { Cmd = cmd; CmdSeq++; Say(); }

    static double[] Seven(object v) {
        var a = Json.Arr(v);
        if (a == null || a.Count < 7) return null;
        var r = new double[7];
        for (int i = 0; i < 7; i++) r[i] = Json.Num(a[i], double.NaN);
        return r;
    }

    public GameState Read() {
        var s = new GameState();
        if (DataDir == null) return s;
        string path = Path.Combine(DataDir, "evp_state.json");
        try {
            if (!File.Exists(path) || (DateTime.UtcNow - File.GetLastWriteTimeUtc(path)).TotalSeconds > STALE_SEC) return s;
            var d = Json.Obj(Json.Parse(File.ReadAllText(path)));
            if (d == null) return s;
            Func<string, object> get = k => { object v; return d.TryGetValue(k, out v) ? v : null; };
            s.Alive = true;
            s.Gun = (int)Json.Num(get("gun"), 0);
            s.Puppet = Json.Bool(get("puppet")); s.Fly = Json.Bool(get("fly")); s.Hands = Json.Bool(get("hands")); s.Lg = Json.Bool(get("lg"));
            s.Step = Json.Num(get("step"), 0); s.Steps = (int)Json.Num(get("steps"), 0);
            s.Mag = (int)Json.Num(get("mag"), 0); s.Dock = (int)Json.Num(get("dock"), 0);
            s.GunW = Seven(get("gun_w")); s.LHandW = Seven(get("lhand_w")); s.CamW = Seven(get("cam_w")); s.HmdRoom = Seven(get("hmd_room"));
        } catch (IOException) { } catch (FormatException) { } catch (UnauthorizedAccessException) { }
        return s;
    }

    // tracks.json: add the LEMI's magazine insert when the file has none (Tefa tunes it later; nothing there is overwritten)
    public const int STEPS = 60;
    public void EnsureTracks() {
        if (DataDir == null || !Directory.Exists(DataDir)) return;
        string path = Path.Combine(DataDir, "tracks.json");
        Dictionary<string, object> all = null;
        try { if (File.Exists(path)) all = Json.Obj(Json.Parse(File.ReadAllText(path))); } catch (IOException) { } catch (FormatException) { }
        if (all == null) all = new Dictionary<string, object>();
        object g;
        var gun = all.TryGetValue("3046", out g) ? Json.Obj(g) : null;
        if (gun == null) { gun = new Dictionary<string, object>(); all["3046"] = gun; }
        if (gun.ContainsKey("mag-insert")) return;
        // the magazine's place from its seat, metres, in the gun's own axes: first frame = at the mouth of the well (straight
        // down the grip: the direction of the LEMI's "well" zone in zones.json, one magazine length), last frame = seated
        gun["mag-insert"] = new Dictionary<string, object> {
            {"steps", (double)STEPS},
            {"start", new List<object> { -0.001, -0.115, -0.023 }},
            {"end", new List<object> { 0.0, 0.0, 0.0 }},
        };
        Swap(path, Json.Write(all));
    }

    // ---- the simulator's head -------------------------------------------------------------------------------------------
    public static void Head(double x, double y, double z, double yawDeg, double pitchDeg) {
        var inv = CultureInfo.InvariantCulture;
        string text = string.Format(inv, "{{\"x\": {0:0.#####}, \"y\": {1:0.#####}, \"z\": {2:0.#####}, \"yaw\": {3:0.######}, \"pitch\": {4:0.######}, \"roll\": 0.0}}",
                                    x, y, z, yawDeg * Math.PI / 180.0, pitchDeg * Math.PI / 180.0);
        try { Directory.CreateDirectory(SimDir); } catch (IOException) { }
        Swap(Path.Combine(SimDir, "head_pose_command.json"), text);
    }

    // where the simulator's head is now: x y z, yaw and pitch in degrees; null when it does not say
    public static double[] HeadNow() {
        try {
            var d = Json.Obj(Json.Parse(File.ReadAllText(Path.Combine(SimDir, "runtime_status.json"))));
            var h = Json.Obj(d["head_tracking"]);
            var p = Json.Obj(h["position"]);
            return new[] { Json.Num(p["x"], 0), Json.Num(p["y"], 1.7), Json.Num(p["z"], 0), Json.Num(h["yaw"], 0) * 180.0 / Math.PI, Json.Num(h["pitch"], 0) * 180.0 / Math.PI };
        } catch (Exception) { return null; }
    }
}
