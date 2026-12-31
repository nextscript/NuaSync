"""Opens the cable list on the first card, picks the second entry (VB-Matrix 1 on the test machine) and checks the engine state.
Usage: python choose_cable.py <bin dir> <work dir> <out dir>"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__)); exec(open(os.path.join(here, 'run_ui.py'), encoding='utf-8').read().split('\ntry:')[0].replace('"""UI with', 'r"""UI with', 1))
PRE = 'choose'
def popup(main):
    found = []
    @ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
    def cb(h, _):
        pid = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(pid))
        if pid.value == p.pid and u.IsWindowVisible(h) and h != main: found.append(h)
        return True
    u.EnumWindows(cb, 0); return found[0] if found else None
def key(h, vk): u.PostMessageW(h, 0x100, vk, 1); u.PostMessageW(h, 0x101, vk, 0xC0000001 - (1 << 32)); time.sleep(.3)
try:
    p = spawn(os.path.join(BIN, 'NuaSync.exe'), '--pipe', PIPE, '--config', os.path.join(WORK, 'shot.ini')); time.sleep(3); c = Client(); c.wait(lambda s: s['cables'])
    n = len(c.state['available']); check('Liste enthaelt vorhandene Kabel', n > 1, [a['renderName'] for a in c.state['available']])
    h = window(); u.SetWindowPos(h, 0, 0, 0, 1440, 880, 0x16); time.sleep(1); shot(h, 'before')
    x, y = 1180 - 8, 160 - 31; u.PostMessageW(h, 0x201, 1, y << 16 | x); u.PostMessageW(h, 0x202, 0, y << 16 | x); time.sleep(1)
    d = popup(h); check('Liste klappt auf', d); shot(d, 'list')
    key(d, 0x28); key(d, 0x28); key(d, 0x0D)
    want = c.state['available'][1]
    check('Gewaehltes Kabel ist aktiv', c.wait(lambda s: s['cables'][0]['status'] == 'active') and c.state['cables'][0]['renderId'] == want['renderId'] and c.state['cables'][0]['captureId'] == want['captureId'], (c.state['cables'][0].get('renderName'), c.state['cables'][0].get('captureName'))); time.sleep(1); shot(h, 'after')
    u.PostMessageW(h, 0x10, 0, 0); check('Ende', p.wait(8) == 0)
except Exception as ex: check('Testlauf', False, repr(ex))
finally:
    for q in procs:
        if q.poll() is None: q.kill()
    for x in engines(): os.kill(x, 9)
print(sum(not r['ok'] for r in results), 'Fehler')
