// MainWindow.cs -- Enhanced VR Presence, step 1 (the proof, 2026-12-05): a BARE window. One move ("Magazine insert" for
// the LEMI) on a slider, puppet mode on and off, and the fly camera. Nothing in it moves by itself (the family rule:
// no animations in a helper window); it is made for the monitor, mouse and keyboard, no headset worn.
//
// Tefa, 2026-12-05: "button press puts the player hands on the very first frame of the animation - for example the very
// bottom of the mag insert where every next frame pushes it further into the chamber. and the slider ends with the
// animation's last frame and i can move through the animation frame by frame or by moving the slider".
using System;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Windows.Forms;

class MainWindow : Form {
    const int TICK_MS = 16, SAY_EVERY_TICKS = 25, READ_EVERY_TICKS = 12;   // the fly camera 60 times a second; the file twice; the state five times
    readonly Link link = new Link();
    readonly FlyCam cam = new FlyCam();
    readonly Timer timer = new Timer();
    GameState state = new GameState();
    int ticks;
    bool leaving;                       // FLY is going off: the camera flies home first, then the switch goes off

    SkinLabel status, frameLabel, flyHelp;
    SkinCheckBox puppetBox, flyBox;
    SkinButton moveButton, firstButton, lastButton, backButton, onButton, letGoButton;
    SkinButton lookGun, lookHand, orbitLeft, orbitRight, homeButton, arrangeButton;
    FancySlider slider;
    SkinPanel pad;
    Point padLast;
    bool padDown;

    [DllImport("user32.dll")] static extern short GetAsyncKeyState(int key);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr hwnd, IntPtr after, int x, int y, int w, int h, uint flags);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr hwnd, out RECT r);
    delegate bool EnumProc(IntPtr hwnd, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr l);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint pid);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr hwnd);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr hwnd, System.Text.StringBuilder name, int max);
    [StructLayout(LayoutKind.Sequential)] struct RECT { public int L, T, R, B; }
    const uint SWP_NOSIZE = 1, SWP_NOZORDER = 4, SWP_NOACTIVATE = 0x10;

    // --quiet: the window opens without taking the keyboard from whatever is in front (the tests; a helper never steals focus)
    readonly bool quiet;
    protected override bool ShowWithoutActivation { get { return quiet; } }

    public MainWindow(string gameArg, bool quiet) {
        this.quiet = quiet;
        Text = "Enhanced VR Presence";
        BackColor = Look.Back; ForeColor = Look.Ink;
        Font = new Font("Segoe UI", 11f);
        ClientSize = new Size(1180, 430);
        StartPosition = FormStartPosition.Manual;
        var area = Screen.PrimaryScreen.WorkingArea;
        Location = new Point(area.Right - Width - 8, area.Top + 8);
        KeyPreview = true;
        Backdrop.Init(this, System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "evp.ico"), Look.Back);
        link.Use(Link.LooksLikeVillage(gameArg) ? gameArg : Link.FindVillage());
        Build();
        link.EnsureTracks();
        link.Say();
        timer.Interval = TICK_MS;
        timer.Tick += (s, e) => Tick();
        timer.Start();
        FormClosing += (s, e) => CloseDown();
    }

    SkinButton Button(string text, int x, int y, int w, int h, Action click, Control parent) {
        var b = new SkinButton { Text = text, Location = new Point(x, y), Size = new Size(w, h), FlatStyle = FlatStyle.Flat, BackColor = Look.ButtonBack, ForeColor = Look.Ink };
        b.FlatAppearance.BorderColor = Color.FromArgb(90, 96, 120);
        b.Click += (s, e) => click();
        parent.Controls.Add(b);
        return b;
    }
    SkinLabel Label(string text, int x, int y, int w, int h, Color ink, Control parent) {
        var l = new SkinLabel { Text = text, Location = new Point(x, y), Size = new Size(w, h), ForeColor = ink };
        parent.Controls.Add(l);
        return l;
    }

    void Build() {
        var root = new SkinPanel { Dock = DockStyle.Fill };
        Controls.Add(root);
        status = Label("", 16, 10, 1150, 26, Look.Dim, root);

        // ---- left: the move and its slider (the timeline) ----
        var moves = new SkinPanel { Location = new Point(12, 44), Size = new Size(700, 374), Tint = Look.BoxTint };
        root.Controls.Add(moves);
        Label("MOVES  (LEMI)", 14, 10, 300, 24, Look.Ink, moves).Font = new Font(Font, FontStyle.Bold);
        puppetBox = new SkinCheckBox { Text = "PUPPET: the left hand is placed by the move", Location = new Point(14, 42), Size = new Size(420, 28), ForeColor = Look.Ink, BackColor = Color.Transparent };
        puppetBox.CheckedChanged += (s, e) => SetPuppet(puppetBox.Checked);
        moves.Controls.Add(puppetBox);
        moveButton = Button("Magazine insert", 14, 84, 220, 54, StartMove, moves);
        letGoButton = Button("LET GO", 250, 84, 150, 54, LetGo, moves);
        Label("The button puts the magazine in the left hand at the mouth of the well. LET GO seats it and gives the hand back.", 414, 84, 276, 60, Look.Dim, moves).Font = new Font("Segoe UI", 8.5f);

        firstButton = Button("FIRST", 14, 168, 100, 46, () => SetStep(0), moves);
        backButton = Button("◀  step back", 124, 168, 150, 46, () => SetStep(link.Step - 1), moves);
        onButton = Button("step on  ▶", 284, 168, 150, 46, () => SetStep(link.Step + 1), moves);
        lastButton = Button("LAST", 444, 168, 100, 46, () => SetStep(Link.STEPS), moves);
        frameLabel = Label("frame 0 / 60", 560, 178, 130, 28, Look.Ink, moves);
        slider = new FancySlider { Location = new Point(10, 232), Size = new Size(680, 44), Minimum = 0, Maximum = Link.STEPS, SmallChange = 1, LargeChange = 5 };
        slider.LeftText = "AT THE MOUTH"; slider.RightText = "SEATED";
        slider.ValueChanged += (s, e) => { if (slider.Value != link.Step) SetStep(slider.Value); };
        moves.Controls.Add(slider);
        Label("Mouse wheel or the arrow keys on the slider move one frame.", 14, 296, 600, 22, Look.Dim, moves).Font = new Font("Segoe UI", 8.5f);
        arrangeButton = Button("Game left, app right", 14, 326, 220, 36, Arrange, moves);

        // ---- right: the fly camera ----
        var fly = new SkinPanel { Location = new Point(722, 44), Size = new Size(446, 374), Tint = Look.BoxTint };
        root.Controls.Add(fly);
        Label("FLY CAMERA", 14, 10, 200, 24, Look.Ink, fly).Font = new Font(Font, FontStyle.Bold);
        flyBox = new SkinCheckBox { Text = "FLY: the camera leaves the head", Location = new Point(14, 42), Size = new Size(320, 28), ForeColor = Look.Ink, BackColor = Color.Transparent };
        flyBox.CheckedChanged += (s, e) => SetFly(flyBox.Checked);
        fly.Controls.Add(flyBox);
        pad = new SkinPanel { Location = new Point(14, 80), Size = new Size(240, 180), Tint = Color.FromArgb(190, 18, 20, 27), Cursor = Cursors.SizeAll };
        pad.MouseDown += (s, e) => { padDown = true; padLast = e.Location; pad.Capture = true; pad.Focus(); };
        pad.MouseUp += (s, e) => { padDown = false; pad.Capture = false; };
        pad.MouseMove += (s, e) => { if (!padDown || !cam.Flying || leaving) return; cam.Look(e.X - padLast.X, e.Y - padLast.Y); padLast = e.Location; };
        fly.Controls.Add(pad);
        var padText = Label("HOLD THE MOUSE HERE\nAND DRAG TO LOOK", 20, 70, 200, 44, Look.Dim, pad);
        padText.TextAlign = ContentAlignment.MiddleCenter; padText.Font = new Font("Segoe UI", 8.5f);
        padText.MouseDown += (s, e) => { padDown = true; padLast = pad.PointToClient(padText.PointToScreen(e.Location)); pad.Capture = true; };
        flyHelp = Label("W A S D   move\nQ  E      down / up\nShift     slow\n(keys work while this\nwindow is in front)", 266, 80, 172, 110, Look.Dim, fly);
        flyHelp.Font = new Font("Consolas", 9f);
        lookGun = Button("Look at the gun", 266, 196, 168, 30, () => LookAt(true), fly);
        lookHand = Button("Look at the left hand", 266, 230, 168, 30, () => LookAt(false), fly);
        orbitLeft = Button("◀  round", 14, 272, 116, 40, () => cam.Orbit(-30), fly);
        orbitRight = Button("round  ▶", 138, 272, 116, 40, () => cam.Orbit(30), fly);
        homeButton = Button("Back into the head", 266, 272, 168, 40, () => cam.GoHome(), fly);
        Label("Looking at the gun or the hand puts the camera 20 cm from it. \"Round\" goes a twelfth of the way round it.", 14, 320, 420, 44, Look.Dim, fly).Font = new Font("Segoe UI", 8.5f);
        Refresh2();
    }

    // ---- what the buttons do --------------------------------------------------------------------------------------------
    void SetPuppet(bool on) {
        if (!on && link.Puppet && link.Move != "") { LetGo(); return; }
        link.Puppet = on;
        if (!on) { link.Lg = false; link.Move = ""; }
        link.Say();
        Refresh2();
    }
    void StartMove() {
        link.Puppet = true; link.Lg = true; link.Move = "mag-insert"; link.Step = 0;
        link.Say();
        link.Command("take");
        Refresh2();
    }
    void LetGo() {
        if (link.Move != "") link.Command("letgo");
        // the mod seats the magazine on the command; the hand is given back on the next rewrite of the file
        letGoAt = ticks + 20;
        Refresh2();
    }
    int letGoAt = -1;
    void SetStep(int step) {
        link.Step = Math.Max(0, Math.Min(Link.STEPS, step));
        link.Say();
        Refresh2();
    }
    void SetFly(bool on) {
        if (on) {
            cam.Start(Link.HeadNow());
            leaving = false;
            link.Fly = true;
            link.Say();
        } else if (cam.Flying) {
            leaving = true;             // home first: with the switch off a head that is away would walk the body after it
            cam.GoHome();
        }
        Refresh2();
    }
    void LookAt(bool gun) {
        var target = gun ? state.GunW : state.LHandW;
        if (target == null) return;
        if (!cam.Mapped) cam.Map(state.CamW, state.HmdRoom);
        cam.LookAt(target, 0.20);
    }
    // the game's own window to the left edge, this window right of it, the simulator's preview under this window. Nothing
    // is resized and nothing is brought to the front.
    void Arrange() {
        var area = Screen.PrimaryScreen.WorkingArea;
        var pids = new System.Collections.Generic.HashSet<uint>();
        foreach (var p in System.Diagnostics.Process.GetProcessesByName("re8")) pids.Add((uint)p.Id);
        var game = IntPtr.Zero; var others = new System.Collections.Generic.List<IntPtr>();
        EnumWindows((h, l) => {
            uint pid; GetWindowThreadProcessId(h, out pid);
            if (!pids.Contains(pid) || !IsWindowVisible(h)) return true;
            var name = new System.Text.StringBuilder(64); GetClassName(h, name, 64);
            if (name.ToString() == "via") game = h; else others.Add(h);      // "via" is the RE Engine's own window class
            return true;
        }, IntPtr.Zero);
        int gameRight = area.Left;
        RECT r;
        if (game != IntPtr.Zero && GetWindowRect(game, out r)) {
            SetWindowPos(game, IntPtr.Zero, area.Left, area.Top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            gameRight = area.Left + (r.R - r.L);
        }
        int x = Math.Max(area.Left, Math.Min(gameRight, area.Right - Width));
        Location = new Point(x, area.Top);
        foreach (var h in others) SetWindowPos(h, IntPtr.Zero, x, area.Top + Height, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }

    // ---- the tick -------------------------------------------------------------------------------------------------------
    static bool Down(Keys k) { return (GetAsyncKeyState((int)k) & 0x8000) != 0; }
    void Tick() {
        ticks++;
        if (cam.Flying) {
            if (!leaving && GetForegroundWindow() == Handle && !slider.Focused) {
                int f = (Down(Keys.W) ? 1 : 0) - (Down(Keys.S) ? 1 : 0), r = (Down(Keys.D) ? 1 : 0) - (Down(Keys.A) ? 1 : 0), u = (Down(Keys.E) ? 1 : 0) - (Down(Keys.Q) ? 1 : 0);
                cam.Move(f, r, u, Down(Keys.ShiftKey), TICK_MS / 1000.0);
            }
            cam.Tick();
            if (leaving && cam.AtHome) { leaving = false; cam.Stop(); link.Fly = false; link.Say(); Refresh2(); }
        }
        if (letGoAt >= 0 && ticks >= letGoAt) {
            letGoAt = -1;
            link.Puppet = false; link.Lg = false; link.Move = ""; link.Cmd = "";
            link.Say();
            Refresh2();
        }
        if (ticks % SAY_EVERY_TICKS == 0) link.Say();           // "the app is still here"
        if (ticks % READ_EVERY_TICKS == 0) {
            if (link.GameFolder == null) link.Use(Link.FindVillage());
            state = link.Read();
            if (cam.Flying && !cam.Mapped && !leaving && state.Fly) cam.Map(state.CamW, state.HmdRoom);
            Refresh2();
        }
    }

    static readonly string[] MAG = { "seated", "released, on the hand", "in the left hand", "falling", "out of the gun", "going in" };
    void Refresh2() {
        if (status == null) return;
        string s;
        if (link.GameFolder == null) s = "Village was not found on this PC.";
        else if (!state.Alive) s = "Village is not in play with the mod (start the game; this window waits).";
        else if (state.Gun == 0) s = "In play, no gun in hand: take the LEMI out.";
        else s = "In play, gun " + state.Gun + (state.Gun == 3046 ? " (LEMI)" : " (step 1 knows the LEMI only)") + "   |   magazine: " + MAG[Math.Max(0, Math.Min(5, state.Mag % 10))] +
                 "   |   puppet " + (state.Puppet ? "ON" : "off") + "   |   fly " + (state.Fly ? "ON" : "off");
        if (status.Text != s) status.Text = s;
        status.ForeColor = state.Alive && state.Gun == 3046 ? Look.Good : Look.Warn;
        bool ready = state.Alive && state.Gun == 3046, moving = link.Puppet && link.Move != "";
        moveButton.Enabled = ready && !moving;
        letGoButton.Enabled = moving;
        firstButton.Enabled = backButton.Enabled = onButton.Enabled = lastButton.Enabled = slider.Enabled = moving;
        moveButton.BackColor = moving ? Look.Lit : Look.ButtonBack;
        if (puppetBox.Checked != link.Puppet) puppetBox.Checked = link.Puppet;
        if (slider.Value != link.Step) slider.Value = link.Step;
        string f = "frame " + link.Step + " / " + Link.STEPS;
        if (frameLabel.Text != f) frameLabel.Text = f;
        bool flying = cam.Flying && !leaving;
        if (flyBox.Checked != (cam.Flying && !leaving) && !leaving) flyBox.Checked = flying;
        flyBox.Enabled = state.Alive && !leaving;
        lookGun.Enabled = flying && state.GunW != null;
        lookHand.Enabled = flying && state.LHandW != null;
        orbitLeft.Enabled = orbitRight.Enabled = homeButton.Enabled = flying;
    }

    // closing: the camera home, the magazine seated, everything off (and if this window dies instead, the mod lets go by
    // itself 2 s later)
    void CloseDown() {
        timer.Stop();
        if (link.Move != "") link.Command("letgo");
        if (cam.Flying) {
            cam.GoHome();
            for (int i = 0; i < 200 && !cam.AtHome; i++) { cam.Tick(); System.Threading.Thread.Sleep(10); }
        }
        System.Threading.Thread.Sleep(150);
        link.Puppet = false; link.Fly = false; link.Lg = false; link.Move = ""; link.Cmd = "";
        link.Say();
    }

    protected override bool ProcessCmdKey(ref Message msg, Keys keyData) {
        // W A S D Q E fly the camera; they must not click the button that happens to have the focus
        if (cam.Flying && (keyData == Keys.W || keyData == Keys.A || keyData == Keys.S || keyData == Keys.D || keyData == Keys.Q || keyData == Keys.E)) return true;
        return base.ProcessCmdKey(ref msg, keyData);
    }
}
