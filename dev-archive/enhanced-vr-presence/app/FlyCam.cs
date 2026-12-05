// FlyCam.cs -- Enhanced VR Presence: the fly camera. It is the OpenXR Simulator's head, flown through its command file,
// while the mod's fly switch keeps the body where it is (Visceral RE8, native/src/puppet.h; proven 2026-12-05: the camera
// 90 cm away and all round a hand at 20 cm, hands and gun still, body 0.0 cm).
//
// The head lives in the ROOM (metres; yaw: 0 looks down -Z, positive turns left; pitch: positive looks up; measured
// 2026-12-05). The game's things live in the WORLD. The room sits in the world turned about the up axis and moved; both
// are read off one reading of the mod's state file (the camera in the world against the headset in the room).
//
// The head never jumps: every tick it goes toward where it is wanted by at most MAX_STEP_M and MAX_TURN_DEG.
using System;

class FlyCam {
    public const double MAX_STEP_M = 0.03, MAX_TURN_DEG = 3.0;       // per tick (60 a second): 1.8 m/s, 180 deg/s
    public const double SPEED_MPS = 0.6, SLOW_MPS = 0.08, LOOK_DEG_PER_PIXEL = 0.18, PITCH_MAX = 85.0;
    public const double ORBIT_STEP_DEG = 2.0;

    public double X, Y = 1.7, Z, Yaw, Pitch;        // where the head is (as last sent)
    double wx, wy = 1.7, wz, wyaw, wpitch;          // where it is wanted
    double[] home;                                  // where it was when flying started
    public bool Flying { get; private set; }
    // the room in the world: world = origin + turn(mapYaw) * room
    double mapYaw, ox, oy, oz;
    public bool Mapped { get; private set; }
    // an orbit under way: degrees still to go round the centre (room)
    double orbitLeft, cx, cy, cz;

    public void Start(double[] headNow) {
        if (headNow != null) { X = headNow[0]; Y = headNow[1]; Z = headNow[2]; Yaw = headNow[3]; Pitch = headNow[4]; }
        wx = X; wy = Y; wz = Z; wyaw = Yaw; wpitch = Pitch;
        home = new[] { X, Y, Z, Yaw, Pitch };
        Flying = true; Mapped = false; orbitLeft = 0;
    }
    public void Stop() { Flying = false; }
    public void GoHome() { if (home == null) return; orbitLeft = 0; wx = home[0]; wy = home[1]; wz = home[2]; wyaw = home[3]; wpitch = home[4]; }
    public bool AtHome { get { return home == null || (Dist(X, Y, Z, home[0], home[1], home[2]) < 0.002 && Math.Abs(Wrap(Yaw - home[3])) < 0.2 && Math.Abs(Pitch - home[4]) < 0.2); } }

    static double Dist(double ax, double ay, double az, double bx, double by, double bz) { return Math.Sqrt((ax - bx) * (ax - bx) + (ay - by) * (ay - by) + (az - bz) * (az - bz)); }
    static double Wrap(double deg) { while (deg > 180) deg -= 360; while (deg < -180) deg += 360; return deg; }
    static double Rad(double deg) { return deg * Math.PI / 180.0; }

    // the map, from one reading with the head standing still: the camera's turn in the world against the headset's in the room
    public void Map(double[] camW, double[] hmdRoom) {
        if (camW == null || hmdRoom == null) return;
        double camYaw = YawOf(camW[3], camW[4], camW[5], camW[6]), hmdYaw = YawOf(hmdRoom[3], hmdRoom[4], hmdRoom[5], hmdRoom[6]);
        mapYaw = camYaw - hmdYaw;
        double c = Math.Cos(mapYaw), s = Math.Sin(mapYaw);
        // a turn by mapYaw about the up axis: x' = c x + s z, z' = -s x + c z
        ox = camW[0] - (c * hmdRoom[0] + s * hmdRoom[2]);
        oz = camW[2] - (-s * hmdRoom[0] + c * hmdRoom[2]);
        oy = camW[1] - hmdRoom[1];
        Mapped = true;
    }
    // the turn about the up axis of a quaternion (x y z w), radians
    static double YawOf(double x, double y, double z, double w) { return Math.Atan2(2.0 * (w * y + x * z), 1.0 - 2.0 * (y * y + x * x)); }

    public double[] ToRoom(double[] world) {
        double c = Math.Cos(mapYaw), s = Math.Sin(mapYaw), x = world[0] - ox, z = world[2] - oz;
        return new[] { c * x - s * z, world[1] - oy, s * x + c * z };
    }

    // ---- flying by hand -------------------------------------------------------------------------------------------------
    public void Look(int dxPixels, int dyPixels) {
        orbitLeft = 0;
        wyaw = Wrap(wyaw - dxPixels * LOOK_DEG_PER_PIXEL);
        wpitch = Math.Max(-PITCH_MAX, Math.Min(PITCH_MAX, wpitch - dyPixels * LOOK_DEG_PER_PIXEL));
    }
    // forward / right / up: -1, 0 or 1 each; dt seconds
    public void Move(int forward, int right, int up, bool slow, double dt) {
        if (forward == 0 && right == 0 && up == 0) return;
        orbitLeft = 0;
        double v = (slow ? SLOW_MPS : SPEED_MPS) * dt, yaw = Rad(wyaw), pitch = Rad(wpitch);
        // ahead: (-sin yaw cos pitch, sin pitch, -cos yaw cos pitch); to the right: (cos yaw, 0, -sin yaw)
        wx += v * (forward * -Math.Sin(yaw) * Math.Cos(pitch) + right * Math.Cos(yaw));
        wy += v * (forward * Math.Sin(pitch) + up);
        wz += v * (forward * -Math.Cos(yaw) * Math.Cos(pitch) + right * -Math.Sin(yaw));
    }

    // ---- flying by button ------------------------------------------------------------------------------------------------
    void Aim(double tx, double ty, double tz) {
        double dx = tx - wx, dy = ty - wy, dz = tz - wz, len = Math.Sqrt(dx * dx + dy * dy + dz * dz);
        if (len < 1e-4) return;
        wyaw = Math.Atan2(-dx, -dz) * 180.0 / Math.PI;
        wpitch = Math.Asin(Math.Max(-1.0, Math.Min(1.0, dy / len))) * 180.0 / Math.PI;
    }
    // look at a thing of the world from `metres` away, coming from where the camera is now (from the left when it is too near to tell)
    public void LookAt(double[] world, double metres) {
        if (!Mapped || world == null) return;
        var t = ToRoom(world);
        cx = t[0]; cy = t[1]; cz = t[2];
        double dx = wx - cx, dz = wz - cz, len = Math.Sqrt(dx * dx + dz * dz);
        if (len < 0.02) { dx = -1; dz = 0; len = 1; }
        wx = cx + dx / len * metres; wz = cz + dz / len * metres; wy = cy + 0.04;
        orbitLeft = 0;
        Aim(cx, cy, cz);
    }
    // go round the thing last looked at, by degrees (positive = to the left as seen from above), keeping the distance
    public void Orbit(double degrees) { orbitLeft += degrees; }

    // one tick: true when the head moved (the file was written)
    public bool Tick() {
        if (!Flying) return false;
        if (Math.Abs(orbitLeft) > 0.01) {
            double step = Math.Max(-ORBIT_STEP_DEG, Math.Min(ORBIT_STEP_DEG, orbitLeft)), a = Rad(step);
            orbitLeft -= step;
            double dx = wx - cx, dz = wz - cz, c = Math.Cos(a), s = Math.Sin(a);
            wx = cx + c * dx + s * dz; wz = cz - s * dx + c * dz;
            Aim(cx, cy, cz);
            X = wx; Y = wy; Z = wz; Yaw = wyaw; Pitch = wpitch;       // along the arc itself, never a short cut through the middle
            Link.Head(X, Y, Z, Yaw, Pitch);
            return true;
        }
        double d = Dist(X, Y, Z, wx, wy, wz), dyaw = Wrap(wyaw - Yaw), dpitch = wpitch - Pitch;
        if (d < 1e-5 && Math.Abs(dyaw) < 1e-3 && Math.Abs(dpitch) < 1e-3) return false;
        double k = d > MAX_STEP_M ? MAX_STEP_M / d : 1.0;
        X += (wx - X) * k; Y += (wy - Y) * k; Z += (wz - Z) * k;
        Yaw = Wrap(Yaw + Math.Max(-MAX_TURN_DEG, Math.Min(MAX_TURN_DEG, dyaw)));
        Pitch += Math.Max(-MAX_TURN_DEG, Math.Min(MAX_TURN_DEG, dpitch));
        Link.Head(X, Y, Z, Yaw, Pitch);
        return true;
    }
}
