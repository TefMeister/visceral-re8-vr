// Program.cs -- Enhanced VR Presence (Tefa's name, 2026-12-05): ONE desktop app for the fine work that cannot be done
// well in the headset. Step 1, the proof: the fly camera, puppet mode and one move on a slider (MainWindow.cs).
// Design: visceral-re8-vr modding-notes/2026-12-05-enhanced-vr-presence-design.md. The five poser apps are not touched.
//
//   EnhancedVRPresence.exe                   the window
//   EnhancedVRPresence.exe --game <folder>   use this game folder instead of looking for Village
//   EnhancedVRPresence.exe --quiet           open without taking the keyboard from the window in front
//   EnhancedVRPresence.exe --selftest <folder>   no window: the file rules in a stand-in game folder, prints PASS / FAIL
using System;
using System.IO;
using System.Windows.Forms;

static class Program {
    [STAThread]
    static int Main(string[] args) {
        string gameArg = null;
        bool quiet = false;
        for (int i = 0; i < args.Length; i++) {
            if (args[i] == "--game" && i + 1 < args.Length) gameArg = args[++i];
            else if (args[i] == "--quiet") quiet = true;
            else if (args[i] == "--selftest" && i + 1 < args.Length) return SelfTest(args[++i]) ? 0 : 1;
        }
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new MainWindow(gameArg, quiet));
        return 0;
    }

    // the file rules the mod depends on, in a stand-in game folder (never the real one), and the fly camera's sums
    static bool SelfTest(string folder) {
        bool ok = true;
        Action<bool, string> check = (c, what) => { Console.WriteLine((c ? "PASS " : "FAIL ") + what); if (!c) ok = false; };
        string data = Path.Combine(folder, "reframework", "data", "visceral_re8");
        Directory.CreateDirectory(data);
        File.WriteAllText(Path.Combine(folder, "re8.exe"), "stand-in");
        foreach (string f in new[] { "evp.json", "tracks.json", "evp_state.json" }) File.Delete(Path.Combine(data, f));
        var link = new Link();
        link.Use(folder);
        check(Link.LooksLikeVillage(folder), "the stand-in folder counts as the game");

        link.EnsureTracks();
        var tracks = Json.Obj(Json.Parse(File.ReadAllText(Path.Combine(data, "tracks.json"))));
        var move = Json.Obj(Json.Obj(tracks["3046"])["mag-insert"]);
        check(Json.Num(move["steps"], 0) == 60, "a missing tracks.json gets the LEMI's magazine insert, 60 steps");
        check(Json.Num(Json.Arr(move["end"])[1], 9) == 0.0 && Json.Num(Json.Arr(move["start"])[1], 0) < -0.05, "its first frame is below the seat, its last frame the seat");
        File.WriteAllText(Path.Combine(data, "tracks.json"), "{\"3046\":{\"mag-insert\":{\"steps\":60,\"start\":[0,-0.2,0],\"end\":[0,0,0]}},\"3040\":{\"x\":1}}");
        link.EnsureTracks();
        string kept = File.ReadAllText(Path.Combine(data, "tracks.json"));
        check(kept.Contains("-0.2") && kept.Contains("3040"), "a track that is there already is never written over");

        link.Puppet = true; link.Lg = true; link.Move = "mag-insert"; link.Step = 12;
        link.Command("take");
        var said = Json.Obj(Json.Parse(File.ReadAllText(Path.Combine(data, "evp.json"))));
        check(Json.Bool(said["puppet"]) && Json.Str(said["move"]) == "mag-insert" && Json.Num(said["step"], -1) == 12, "evp.json says puppet, the move and the step");
        check(Json.Str(said["cmd"]) == "take" && Json.Num(said["cmd_seq"], 0) == 1, "a command goes out with a new number");
        link.Command("letgo");
        said = Json.Obj(Json.Parse(File.ReadAllText(Path.Combine(data, "evp.json"))));
        check(Json.Num(said["cmd_seq"], 0) == 2, "the next command has the next number");

        check(!link.Read().Alive, "no state file = the game is not in play");
        File.WriteAllText(Path.Combine(data, "evp_state.json"), "{\"gun\":3046,\"puppet\":true,\"fly\":false,\"hands\":true,\"step\":12.00,\"steps\":60,\"mag\":2,\"dock\":0,\"lg\":true," +
            "\"gun_w\":[1,2,3,0,0,0,1],\"lhand_w\":null,\"cam_w\":[10,1.7,20,0,0.7071068,0,0.7071068],\"hmd_room\":[0,1.7,0,0,0,0,1]}");
        var st = link.Read();
        check(st.Alive && st.Gun == 3046 && st.Puppet && st.Mag == 2 && st.Steps == 60, "the state file is read");
        check(st.GunW != null && st.GunW[2] == 3 && st.LHandW == null, "a place the mod could not read comes back as none");
        File.WriteAllText(Path.Combine(data, "evp_state.json"), "{\"gun\":30");
        check(!link.Read().Alive, "a half-written state file is skipped, not a crash");

        // the fly camera: the room is turned 90 degrees in that stand-in world; a thing 1 m "ahead in the room" is looked at
        var cam = new FlyCam();
        cam.Start(new[] { 0.0, 1.7, 0.0, 0.0, 0.0 });
        cam.Map(st.CamW, st.HmdRoom);
        var room = cam.ToRoom(new[] { 10.0 - 1.0, 1.7, 20.0 });      // a turn of +90 degrees takes the room's -Z to the world's -X
        check(Math.Abs(room[0]) < 1e-6 && Math.Abs(room[2] + 1.0) < 1e-6, "a world place is found in the room through the map");
        cam.Stop();                                                   // (no head file is written by a stopped camera)
        Console.WriteLine(ok ? "SELFTEST OK" : "SELFTEST FAILED");
        return ok;
    }
}
