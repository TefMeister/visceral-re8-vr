"""evpdrive.py -- drives the Enhanced VR Presence window from outside for a test (2026-12-09, RE8-113 V1): finds its controls by
their words, clicks them by a message to that control (never the real mouse or keyboard, never the window brought forward),
takes a picture of the window, and stands in for Window View's controller block (Local\\FlatToVR_WindowView_v2) so the
kit's buttons (LT section, LS move, A, RS tune, B, X undo, Y redo) can be pressed with nobody in the headset.

    import evpdrive as E
    E.window()                     the app's main window handle (0 = not open)
    E.controls()                   [(hwnd, class, text)] of every control in it
    E.click("FIRE")                a BM_CLICK to the first control whose text starts with the words (exact first, then starts)
    E.shot("out.png")              a picture of the whole window (PrintWindow, full content)
    with E.FakePad() as p:         the stand-in block, CONTROL mode on; p.rs(x, y), p.ls(x, y), p.press("X"), p.release()
"""
import ctypes, mmap, struct, sys, time
from ctypes import wintypes

u, g = ctypes.windll.user32, ctypes.windll.gdi32
try: u.SetProcessDPIAware()
except Exception: pass
TITLE = "Enhanced V"   # 2026-12-21: the app is titled "Enhanced Virtual Presence" now; both start so
BM_CLICK = 0x00F5
EnumProc = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)

def text_of(h):
    n = u.GetWindowTextLengthW(h)
    b = ctypes.create_unicode_buffer(n + 1)
    u.GetWindowTextW(h, b, n + 1)
    return b.value

def class_of(h):
    b = ctypes.create_unicode_buffer(128)
    u.GetClassNameW(h, b, 128)
    return b.value

def window():
    found = []
    def cb(h, l):
        if u.IsWindowVisible(h) and text_of(h).startswith(TITLE): found.append(h)
        return True
    u.EnumWindows(EnumProc(cb), 0)
    return found[0] if found else 0

def controls(top=None):
    top = top or window()
    out = []
    def cb(h, l):
        out.append((h, class_of(h), text_of(h)))
        return True
    if top: u.EnumChildWindows(top, EnumProc(cb), 0)
    return out

def find(words, visible=True):
    cs = [c for c in controls() if (not visible or u.IsWindowVisible(c[0]))]
    for h, k, t in cs:
        if t == words: return h
    for h, k, t in cs:
        if t.startswith(words): return h
    for h, k, t in cs:
        if words in t: return h
    return 0

def click(words):
    h = find(words)
    if not h: raise RuntimeError("no control with the words %r" % words)
    u.PostMessageW(h, BM_CLICK, 0, 0)
    return h

def point(words, x=6, y=6):
    """a left click posted to that control as Window View's pointer posts it (WM_LBUTTONDOWN / UP): the kit's ClickWatch
    sees it, so this window becomes the one the controller's buttons reach (the yellow strip)"""
    h = find(words)
    if not h: raise RuntimeError("no control with the words %r" % words)
    lp = (y << 16) | (x & 0xFFFF)
    u.PostMessageW(h, 0x0201, 1, lp); time.sleep(0.05); u.PostMessageW(h, 0x0202, 0, lp)
    return h

def visible(words):
    h = find(words, visible=False)
    return bool(h) and bool(u.IsWindowVisible(h))

class BIH(ctypes.Structure):
    _fields_ = [("biSize", ctypes.c_uint32), ("biWidth", ctypes.c_int32), ("biHeight", ctypes.c_int32), ("biPlanes", ctypes.c_uint16),
                ("biBitCount", ctypes.c_uint16), ("biCompression", ctypes.c_uint32), ("biSizeImage", ctypes.c_uint32),
                ("a", ctypes.c_int32), ("b", ctypes.c_int32), ("c", ctypes.c_uint32), ("d", ctypes.c_uint32)]

def shot(path):
    from PIL import Image
    h = window()
    r = wintypes.RECT(); u.GetWindowRect(h, ctypes.byref(r))
    w, ht = r.right - r.left, r.bottom - r.top
    dc = u.GetWindowDC(h); mdc = g.CreateCompatibleDC(dc); bmp = g.CreateCompatibleBitmap(dc, w, ht)
    g.SelectObject(mdc, bmp)
    u.PrintWindow(h, mdc, 2)
    bi = BIH(); bi.biSize = ctypes.sizeof(BIH); bi.biWidth = w; bi.biHeight = -ht; bi.biPlanes = 1; bi.biBitCount = 32
    buf = ctypes.create_string_buffer(w * ht * 4)
    g.GetDIBits(mdc, bmp, 0, ht, buf, ctypes.byref(bi), 0)
    g.DeleteObject(bmp); g.DeleteDC(mdc); u.ReleaseDC(h, dc)
    Image.frombuffer("RGBA", (w, ht), buf, "raw", "BGRA", 0, 1).convert("RGB").save(path)
    return w, ht

# Window View's shared block (window-view-vr shared.h; the kit's Nudge.cs / NudgeNav.cs read these places)
HEADER, CTRL_MODE, SQUEEZE_R, STICK_Y, BUTTONS, SQUEEZE_L, LSTICK_Y, BUTTON_CLAIM, STICK_X, LSTICK_X = 644, 536, 576, 580, 584, 620, 624, 628, 636, 640
BITS = {"A": 1, "Y": 2, "B": 4, "X": 8}

class FakePad:
    def __enter__(self):
        # the block may already be there (Window View's layer makes it inside the game, also on the simulator, where its
        # controller actions are not attached: pointer_ready 0, so it writes none of these fields): only the fields below
        # are written, never the rest of the block, and they are put back to "off" at the end
        self.m = mmap.mmap(-1, HEADER, tagname="Local\\FlatToVR_WindowView_v2")
        self.release()
        self.put(CTRL_MODE, "i", 1)
        return self
    def __exit__(self, *a):
        self.release(); self.put(CTRL_MODE, "i", 0)
        self.m.close()
    def put(self, at, fmt, v):
        self.m[at:at + struct.calcsize(fmt)] = struct.pack(fmt, v)
    def rs(self, x, y=0.0): self.put(STICK_X, "f", x); self.put(STICK_Y, "f", y)
    def ls(self, x, y=0.0): self.put(LSTICK_X, "f", x); self.put(LSTICK_Y, "f", y)
    def press(self, name): self.put(BUTTONS, "i", BITS[name])
    def release(self): self.put(BUTTONS, "i", 0); self.rs(0, 0); self.ls(0, 0)
    def tap_rs(self, x, y=0.0, secs=0.12): self.rs(x, y); time.sleep(secs); self.rs(0, 0); time.sleep(0.15)
    def tap(self, name, secs=0.12): self.press(name); time.sleep(secs); self.put(BUTTONS, "i", 0); time.sleep(0.15)

if __name__ == "__main__":
    for h, k, t in controls():
        if t: print(hex(h), k[:30], repr(t[:70]), "" if u.IsWindowVisible(h) else "(hidden)")
