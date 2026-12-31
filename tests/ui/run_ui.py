"""UI with real routing: screenshot of an active state, engine crash recovery, persistence, engine ends with the UI.
Usage: python run_ui.py <bin dir> <work dir> <out dir>"""
import os, subprocess, sys, time
here = os.path.dirname(os.path.abspath(__file__)); BINARG, WORKARG, OUT = [os.path.abspath(x) for x in sys.argv[1:4]]
argv = sys.argv; sys.argv = [argv[0], BINARG, WORKARG, OUT, 'x']
exec(open(os.path.join(here, 'screenshot.py'), encoding='utf-8').read().split("BIN, WORK, OUT, PRE")[0]); shotsrc = open(os.path.join(here, 'screenshot.py'), encoding='utf-8').read()
PRE = 'active'; exec('def window' + shotsrc.split('def window')[1].split('\ntry:')[0])
exec(open(os.path.join(here, '..', 'integration', 'run_integration.py'), encoding='utf-8').read().split('\nnear = ')[0])
OUT = os.path.abspath(argv[3]); os.makedirs(OUT, exist_ok=True); os.makedirs(WORK, exist_ok=True)
for f in ('ui.ini', 'shot.ini', 'shot.ini.bak'):
    if os.path.exists(os.path.join(WORK, f)): os.remove(os.path.join(WORK, f))
open(os.path.join(WORK, 'ui.ini'), 'w').write('[General]\nlanguage=de\n')
def engines(): return [int(x) for x in subprocess.run(['powershell', '-NoProfile', '-Command', "Get-CimInstance Win32_Process -Filter \"Name='NuaSyncEngine.exe'\" | Where-Object CommandLine -like '*%s*' | ForEach-Object ProcessId" % PIPE], capture_output=True, text=True).stdout.split()]
try:
    for t, h in (('musik', 440), ('chat', 660), ('spiel', 880)): tone(t, h, secs=60)
    p = spawn(os.path.join(BIN, 'NuaSync.exe'), '--pipe', PIPE, '--config', os.path.join(WORK, 'shot.ini')); time.sleep(2); c = Client()
    apps = [app(x) for x in ('musik', 'chat', 'spiel')]; c.wait(lambda s: all(c.app(a).get('active') for a in apps)); dev = lambda n: next(d['id'] for d in c.state['devices'] if n in d['name']); k, k2, m = [x['id'] for x in c.state['cables']]
    for x, i in ((k, 2), (k2, 3), (m, 4)): c.call(cmd='cableSet', cable=x, renderId=dev('VBMatrix In %d' % i), captureId=dev('VBMatrix Out %d' % i), enabled=True)
    c.call(cmd='cableSet', cable=k, masterSend=True); c.call(cmd='cableSet', cable=k2, autoGaming=True, masterSend=True); c.call(cmd='route', apps=apps[:2], target=k); c.call(cmd='markGame', app=apps[2], mode='allow')
    check('Routing in der UI', c.wait(lambda s: all(c.app(a)['status'] == 'mirrorActive' for a in apps))); time.sleep(1); h = window(); r = w.RECT(); u.SetWindowPos(h, 0, 0, 0, 1440, 880, 0x16); time.sleep(1); shot(h, 'routing')
    lp = (92 + 52) << 16 | 100; u.PostMessageW(h, 0x201, 1, lp); u.PostMessageW(h, 0x202, 0, lp); time.sleep(.6); shot(h, 'settings')
    e = engines(); check('Genau eine Engine', len(e) == 1, e); os.kill(e[0], 9); time.sleep(5); e2 = engines(); check('Engine nach Absturz neu gestartet', len(e2) == 1 and e2 != e, e2)
    c = Client(); check('Regeln und Kabel nach Absturz wiederhergestellt', c.wait(lambda s: all(c.app(a).get('status') == 'mirrorActive' for a in apps)), [c.app(a).get('status') for a in apps]); del c
    second = subprocess.run([os.path.join(BIN, 'NuaSync.exe'), '--pipe', PIPE], timeout=10); check('Zweiter Start oeffnet kein zweites Fenster', second.returncode == 0 and p.poll() is None)
    u.PostMessageW(h, 0x10, 0, 0); check('U02 Schliessen beendet UI', p.wait(8) == 0); time.sleep(2); check('U02 Engine endet mit der UI (ohne Tray)', not engines())
except Exception as ex: check('Testlauf', False, repr(ex))
finally:
    for q in procs:
        if q.poll() is None: q.kill()
    for x in engines(): os.kill(x, 9)
print(sum(not r['ok'] for r in results), 'Fehler')
