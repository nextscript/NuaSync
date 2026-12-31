"""Starts NuaSync.exe with its own pipe/config, clicks through the pages and captures only that window (PrintWindow).
Usage: python screenshot.py <bin dir> <work dir> <out dir> <prefix> [scale] [theme] [language] [WxH]"""
import ctypes, os, subprocess, sys, time
from ctypes import wintypes as w
from PIL import Image
ctypes.windll.shcore.SetProcessDpiAwareness(2)
u, g = ctypes.windll.user32, ctypes.windll.gdi32
for f, r, a in ((u.GetWindowDC, w.HDC, [w.HWND]), (g.CreateCompatibleDC, w.HDC, [w.HDC]), (g.CreateCompatibleBitmap, w.HBITMAP, [w.HDC, ctypes.c_int, ctypes.c_int]), (g.SelectObject, w.HGDIOBJ, [w.HDC, w.HGDIOBJ]), (u.PrintWindow, w.BOOL, [w.HWND, w.HDC, w.UINT]), (u.PostMessageW, w.BOOL, [w.HWND, w.UINT, w.WPARAM, w.LPARAM]), (g.GetDIBits, ctypes.c_int, [w.HDC, w.HBITMAP, w.UINT, w.UINT, ctypes.c_void_p, ctypes.c_void_p, w.UINT]), (g.DeleteObject, w.BOOL, [w.HGDIOBJ]), (g.DeleteDC, w.BOOL, [w.HDC]), (u.ReleaseDC, ctypes.c_int, [w.HWND, w.HDC])): f.restype, f.argtypes = r, a
BIN, WORK, OUT, PRE = [os.path.abspath(x) for x in sys.argv[1:4]] + [sys.argv[4]]
scale, theme, lang, size = (sys.argv[5:] + ['1', 'dark', 'de', '1440x880'][len(sys.argv) - 5:])[:4]
os.makedirs(WORK, exist_ok=True); os.makedirs(OUT, exist_ok=True)
open(os.path.join(WORK, 'ui.ini'), 'w').write('[General]\ntheme=%s\nlanguage=%s\n' % (theme, lang))
pipe = 'NuaSync.Shot.%d' % os.getpid()
p = subprocess.Popen([os.path.join(BIN, 'NuaSync.exe'), '--pipe', pipe, '--config', os.path.join(WORK, 'shot.ini')], env=dict(os.environ, QT_SCALE_FACTOR=scale), creationflags=0x4000)
def window():
    found = []
    @ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
    def cb(h, _):
        pid = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(pid)); t = ctypes.create_unicode_buffer(64); u.GetWindowTextW(h, t, 64)
        if pid.value == p.pid and u.IsWindowVisible(h) and t.value == 'NuaSync': found.append(h)
        return True
    u.EnumWindows(cb, 0); return found[0] if found else None
def shot(h, name):
    r = w.RECT(); u.GetWindowRect(h, ctypes.byref(r)); W, H = r.right - r.left, r.bottom - r.top
    dc = u.GetWindowDC(h); m = g.CreateCompatibleDC(dc); b = g.CreateCompatibleBitmap(dc, W, H); old = g.SelectObject(m, b); u.PrintWindow(h, m, 2); g.SelectObject(m, old)
    hdr = (ctypes.c_uint32 * 10)(40, W, (1 << 32) - H, 1 | 32 << 16); buf = ctypes.create_string_buffer(W * H * 4); g.GetDIBits(m, b, 0, H, buf, hdr, 0)
    Image.frombuffer('RGB', (W, H), buf, 'raw', 'BGRX', 0, 1).save(os.path.join(OUT, '%s-%s.png' % (PRE, name))); g.DeleteObject(b); g.DeleteDC(m); u.ReleaseDC(h, dc); print(name, W, H)
try:
    h = None
    for _ in range(100):
        h = window()
        if h: break
        time.sleep(.1)
    s = float(scale); W, H = [int(int(x) * s) for x in size.split('x')]; u.SetWindowPos(h, 0, 0, 0, W, H, 0x16); time.sleep(4)
    shot(h, 'first')
    for i, n in enumerate(('routing', 'settings', 'diagnostics')):
        x, y = int(100 * s), int((92 + 52 * i) * s); lp = y << 16 | x
        u.PostMessageW(h, 0x201, 1, lp); u.PostMessageW(h, 0x202, 0, lp); time.sleep(.7); shot(h, n)
    u.PostMessageW(h, 0x10, 0, 0); print('exit', p.wait(8))
finally:
    if p.poll() is None: p.kill()
