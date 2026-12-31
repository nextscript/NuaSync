"""Deletes the first cable with the bin button (cancel first, then confirm) and checks the engine state. Renaming: rename_test.cpp.
Usage: python cable_card.py <bin dir> <work dir> <out dir>"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__)); src = open(os.path.join(here, 'choose_cable.py'), encoding='utf-8').read().split('\ntry:')[0]; exec(src.split('"""', 2)[2])
PRE = 'card'
def click(h, x, y):
    lp = (y - 31) << 16 | (x - 8)
    for m in (0x201, 0x202): u.PostMessageW(h, m, 1 if m != 0x202 else 0, lp)
    time.sleep(.6)
try:
    p = spawn(os.path.join(BIN, 'NuaSync.exe'), '--pipe', PIPE, '--config', os.path.join(WORK, 'shot.ini')); time.sleep(3); c = Client(); c.wait(lambda s: s['cables']); a = c.state['available'][1]
    c.call(cmd='cableSet', cable=c.state['cables'][0]['id'], renderId=a['renderId'], captureId=a['captureId'], enabled=True); check('Kabel aktiv', c.wait(lambda s: s['cables'][0]['status'] == 'active'))
    h = window(); u.SetWindowPos(h, 0, 0, 0, 1440, 880, 0x16); time.sleep(1)
    shot(h, 'card')
    n = len(c.state['cables']); click(h, 1355, 128); d = popup(h); check('Muelleimer fragt nach', d); shot(d, 'ask'); u.PostMessageW(d, 0x100, 0x1B, 1); time.sleep(.6)
    check('Abbrechen loescht nichts', len(c.state['cables']) == n and popup(h) is None)
    click(h, 1355, 128); d = popup(h); key(d, 0x0D); check('Bestaetigen loescht das Kabel', c.wait(lambda s: len(s['cables']) == n - 1), [x['name'] for x in c.state['cables']]); time.sleep(.5); shot(h, 'off')
    u.PostMessageW(h, 0x10, 0, 0); check('Ende', p.wait(8) == 0)
except Exception as ex: check('Testlauf', False, repr(ex))
finally:
    for q in procs:
        if q.poll() is None: q.kill()
    for x in engines(): os.kill(x, 9)
print(sum(not r['ok'] for r in results), 'Fehler')
