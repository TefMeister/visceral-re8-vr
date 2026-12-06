"""gameshot.py -- a picture of Village's own window (the RE Engine's "via" window), taken from outside with PrintWindow's
full-content mode, so the window may sit behind others (2026-12-06, for Enhanced VR Presence step 2d: where a thing of the
world lands in the window). Never brings the window forward, never touches the mouse or keyboard.

    python gameshot.py out.png        prints the picture's size and the window's client area on the screen
    import gameshot; img, rect = gameshot.grab()    a PIL image of the client area, and its (left, top, right, bottom)
"""
import ctypes, sys
from ctypes import wintypes
from PIL import Image

u, g = ctypes.windll.user32, ctypes.windll.gdi32
try: u.SetProcessDPIAware()
except Exception: pass

class BIH(ctypes.Structure):
    _fields_ = [("biSize", ctypes.c_uint32), ("biWidth", ctypes.c_int32), ("biHeight", ctypes.c_int32), ("biPlanes", ctypes.c_uint16),
                ("biBitCount", ctypes.c_uint16), ("biCompression", ctypes.c_uint32), ("biSizeImage", ctypes.c_uint32),
                ("a", ctypes.c_int32), ("b", ctypes.c_int32), ("c", ctypes.c_uint32), ("d", ctypes.c_uint32)]

def game_window():
    import subprocess
    pids = set()
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq re8.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    for line in out.splitlines():
        parts = line.strip('"').split('","')
        if len(parts) > 1 and parts[0].lower() == "re8.exe": pids.add(int(parts[1]))
    found = []
    @ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)
    def each(h, l):
        pid = wintypes.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(pid))
        if pid.value in pids and u.IsWindowVisible(h):
            name = ctypes.create_unicode_buffer(64); u.GetClassNameW(h, name, 64)
            if name.value == "via": found.append(h)
        return True
    u.EnumWindows(each, 0)
    return found[0] if found else None

def grab():
    h = game_window()
    if not h: raise SystemExit("Village's window was not found")
    r = wintypes.RECT(); u.GetWindowRect(h, ctypes.byref(r))
    w, hh = r.right - r.left, r.bottom - r.top
    dc = u.GetWindowDC(h); mdc = g.CreateCompatibleDC(dc); bmp = g.CreateCompatibleBitmap(dc, w, hh); g.SelectObject(mdc, bmp)
    u.PrintWindow(h, mdc, 2)
    bi = BIH(ctypes.sizeof(BIH), w, -hh, 1, 32, 0, 0, 0, 0, 0, 0)
    buf = ctypes.create_string_buffer(w * hh * 4)
    g.GetDIBits(mdc, bmp, 0, hh, buf, ctypes.byref(bi), 0)
    g.DeleteObject(bmp); g.DeleteDC(mdc); u.ReleaseDC(h, dc)
    img = Image.frombuffer("RGBA", (w, hh), buf, "raw", "BGRA", 0, 1).convert("RGB")
    # the client area inside the window (the picture the game draws)
    cr = wintypes.RECT(); u.GetClientRect(h, ctypes.byref(cr))
    pt = wintypes.POINT(0, 0); u.ClientToScreen(h, ctypes.byref(pt))
    ox, oy = pt.x - r.left, pt.y - r.top
    img = img.crop((ox, oy, ox + cr.right, oy + cr.bottom))
    return img, (pt.x, pt.y, pt.x + cr.right, pt.y + cr.bottom)

if __name__ == "__main__":
    img, rect = grab()
    img.save(sys.argv[1] if len(sys.argv) > 1 else "gameshot.png")
    print(img.size, rect)
