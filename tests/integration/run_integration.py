"""End-to-end test of the real engine with real WASAPI streams.
Uses existing, idle virtual endpoints as "external cable" and very quiet tones (0.003 = -50 dBFS).
Nothing persistent is changed. Usage: python run_integration.py <bin dir> <work dir> [json report]"""
import json, os, shutil, struct, subprocess, sys, threading, time, platform
BIN, WORK = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
# Endpoints of the test machine; all must be idle and must support WASAPI loopback for measuring.
# K1 is a real software cable whose recording side is a mono mix: (1 + 0.5) / 2 = 0.75 of the left channel.
CFG = dict(SRC='Digital Audio (S/PDIF)', K1R='Speaker (e2eSoft', K1C='Microphone (e2eSoft', K2R='SPDIF-Out (Sound', K2C='VBMatrix Out 8',
           MR='{0.0.0.00000000}.{5e5b137e-7975-4cef-ac6d-ed61aa854989}', MC='VBMatrix Out 6', MON='{0.0.0.00000000}.{d2b7d858-5ee1-41f5-86db-f80fbc45cd93}')
CFG.update(json.loads(os.environ.get('NUASYNC_IT_ENDPOINTS', '{}'))); globals().update(CFG); MONO = 0.75
AMP = 0.003; TONE = os.path.join(BIN, 'nuasync_tone.exe'); PIPE = 'NuaSync.Test.%d' % os.getpid()
results, procs = [], []
def check(name, ok, info=''): results.append(dict(test=name, ok=bool(ok), info=str(info))); print('PASS' if ok else 'FAIL', name, info, flush=True)
def spawn(*a):
    p = subprocess.Popen(list(a), creationflags=0x00004000 | 0x08000000); procs.append(p); return p      # below normal, no window
def tone(tag, hz, ep=SRC, secs=170):
    exe = os.path.join(WORK, tag, 'tone_%s.exe' % tag)
    if not os.path.exists(exe): os.makedirs(os.path.dirname(exe), exist_ok=True); shutil.copy(TONE, exe)
    return spawn(exe, 'play', ep, str(hz), str(AMP), str(secs))
def app(tag): return os.path.join(WORK, tag, 'tone_%s.exe' % tag).lower()
def measure(eps, hz=(440, 660, 880), secs=2.6):
    ps = [subprocess.Popen([TONE, 'measure', e, str(secs)] + [str(h) for h in hz], stdout=subprocess.PIPE, text=True, creationflags=0x08000000) for e in eps]
    return [{k: (v if k == 'frames' else v[0] / AMP) for k, v in json.loads(p.communicate()[0]).items()} for p in ps]
class Client:
    def __init__(s, hello=True):
        for _ in range(100):
            try: s.f = open(r'\\.\pipe\\'[:-1] + PIPE, 'r+b', buffering=0); break
            except OSError: time.sleep(0.1)
        s.state = None; s.n = 0
        if hello: assert s.call(cmd='hello', version=1)['ok']
    def raw(s, b): s.f.write(b)
    def rd(s, n):
        b = b''
        while len(b) < n:
            c = s.f.read(n - len(b))
            if not c: raise EOFError
            b += c
        return b
    def msg(s):
        m = json.loads(s.rd(struct.unpack('<I', s.rd(4))[0]))
        if m['type'] == 'state': s.state = m
        return m
    def call(s, **m):
        m['id'] = s.n; s.n += 1; j = json.dumps(m).encode(); s.raw(struct.pack('<I', len(j)) + j)
        while True:
            r = s.msg()
            if r['type'] == 'reply' and r['id'] == m['id']: return r
    def wait(s, pred, secs=9):
        end = time.time() + secs
        while time.time() < end:
            s.msg()
            if s.state and pred(s.state): return True
        return False
    def app(s, a): return next((x for x in s.state['apps'] if x['id'] == a), {})
    def cable(s, i): return next(x for x in s.state['cables'] if x['id'] == i)
near = lambda x, t, tol=0.04: abs(x - t) <= tol
try:
    os.makedirs(WORK, exist_ok=True); cfg = os.path.join(WORK, 'test.ini')
    for f in (cfg, cfg + '.bak'):
        if os.path.exists(f): os.remove(f)
    for t, h in (('a', 440), ('b', 660), ('c', 880)): tone(t, h)
    engine = spawn(os.path.join(BIN, 'NuaSyncEngine.exe'), '--config', cfg, '--pipe', PIPE)
    c = Client(); c.wait(lambda s: s['apps'] and s['devices']); A, B, C = app('a'), app('b'), app('c')
    check('P01 Quellen sichtbar', c.wait(lambda s: all(c.app(x).get('active') for x in (A, B, C))))
    dev = lambda n: next(d['id'] for d in c.state['devices'] if n in d['name'] or n == d['id'])
    ids = [x['id'] for x in c.state['cables']]; K1, K2, M = ids
    check('Unverbundenes Kabel wird so gemeldet', c.cable(K1)['status'] == 'notConnected', c.cable(K1)['status'])
    r = c.call(cmd='route', apps=[A], target=K1); c.wait(lambda s: c.app(A).get('cable') == K1); check('R03 fehlendes Kabel -> kein Erfolg', c.app(A)['status'] == 'cableUnavailable', c.app(A)['status'])
    for k, rn, cn in ((K1, K1R, K1C), (K2, K2R, K2C), (M, MR, MC)): assert c.call(cmd='cableSet', cable=k, renderId=dev(rn), captureId=dev(cn), enabled=True)['ok']
    check('Doppelte Endpunkt-Nutzung abgelehnt', c.call(cmd='cableSet', cable=K2, renderId=dev(K1R), captureId=dev(K2C)).get('code') == 'feedback')
    r = c.call(cmd='route', apps=[A, B, 'c:\\gibt\\es\\nicht.exe'], target=K1); check('R09 Bulk mit Teilfehler', [x['ok'] for x in r['results']] == [True, True, False])
    c.call(cmd='route', apps=[C], target=K2)
    check('R05 Mirror aktiv', c.wait(lambda s: all(c.app(x)['status'] == 'mirrorActive' for x in (A, B, C))), [c.app(x).get('status') for x in (A, B, C)])
    c.call(cmd='cableSet', cable=K1, masterSend=True); time.sleep(1.5)
    k1, k2, m = measure([K1R, K2R, MR]); os.environ['TONE_WINDOW'] = '24000'; lk, = measure([K1R]); del os.environ['TONE_WINDOW']
    d = c.call(cmd='diagnostics')['report']; print('INFO 0,5-s-Fenster', lk, [(l['key'][:16], l['underruns'], l['overflowFrames'], l['skippedFrames'], round(l['ratio'], 6)) for l in d['links']], [(r['glitches'], r['reopens']) for r in d['renders']])
    check('R01 Kabel1 = nur A+B', near(k1['440'], 1) and near(k1['660'], 1) and k1['880'] < .01, k1)
    check('R02 Kabel2 = nur C', near(k2['880'], 1) and k2['440'] < .01 and k2['660'] < .01, k2)
    check('M01 Master = Kabel1 ohne Kabel2', near(m['440'], MONO) and near(m['660'], MONO) and m['880'] < .01, m)
    c.call(cmd='cableSet', cable=M, mute=True); c.call(cmd='source', app=A, gainDb=-6.0206); time.sleep(.8); k1, m = measure([K1R, MR])
    check('M02 Master-Mute wirkt nur auf Master', near(k1['660'], 1) and max(m['440'], m['660']) < .01, m); check('Quellen-Gain -6 dB', near(k1['440'], .5, .03), k1['440'])
    c.call(cmd='cableSet', cable=M, mute=False); c.call(cmd='cableSet', cable=K1, mute=True); time.sleep(.8); k1, m, s = measure([K1R, MR, SRC])
    check('M03 Kabel-Mute wirkt auf Master-Send', max(k1['440'], m['440'], m['660']) < .01, m); check('Original bleibt unveraendert', near(s['440'], 1) and near(s['880'], 1), s)
    c.call(cmd='cableSet', cable=K1, mute=False); c.call(cmd='source', app=A, gainDb=0)
    check('Kabel mit Durchgang erkannt, ohne Durchgang gemeldet', c.wait(lambda s: c.cable(K1)['through'] == 'ok' and c.cable(K2)['through'] == 'blocked', 15), (c.cable(K1)['through'], c.cable(K2)['through']))
    check('M04 Master als eigene Quelle abgelehnt', c.call(cmd='cableSet', cable=M, masterSend=True).get('code') == 'feedback')
    check('Mithoeren auf Kabel abgelehnt', c.call(cmd='cableSet', cable=K1, monitorDevice=dev(K2R)).get('code') == 'feedback')
    c.call(cmd='cableSet', cable=K1, monitor=True, monitorDevice=dev(MON)); c.wait(lambda s: c.cable(K1)['monitorStatus'] == 'on'); time.sleep(1.2); mon, = measure([MON])
    check('R06 Mithoeren ein', near(mon['440'], MONO) and near(mon['660'], MONO) and mon['880'] < .01, mon)
    c.call(cmd='cableSet', cable=K1, monitorDevice=dev(SRC)); check('R07 kein doppeltes Mithoeren bei Mirror', c.wait(lambda s: c.cable(K1)['monitorStatus'] == 'suppressed'))
    c.call(cmd='cableSet', cable=K1, monitor=False); time.sleep(.6); mon, k1 = measure([MON, K1R]); check('R06 Mithoeren aus, Kabel laeuft weiter', mon['440'] < .01 and near(k1['440'], 1), mon)
    # Direct: an app that plays into the cable itself must not be captured a second time
    tone('d', 550, K1R); D = app('d'); c.wait(lambda s: c.app(D).get('active')); c.call(cmd='route', apps=[D], target=K1)
    check('Direct erkannt', c.wait(lambda s: c.app(D).get('status') == 'directActive'), c.app(D).get('status')); time.sleep(.8); k1, m = measure([K1R, MR], (440, 550))
    check('Direct + Mirror ohne Dopplung', near(k1['550'], 1) and near(k1['440'], 1) and near(m['550'], MONO), (k1, m))
    c.call(cmd='source', app=B, backend=2); check('R04 Direct-Fallback verlangt manuelle Zuweisung', c.wait(lambda s: c.app(B)['status'] == 'manualRequired'), c.app(B)['status']); c.call(cmd='source', app=B, backend=0)
    # Gaming automatic
    check('G06 vorbereiten', c.call(cmd='cableSet', cable=K1, autoGaming=True)['ok']); check('G06 zweites Ziel braucht Bestaetigung', c.call(cmd='cableSet', cable=K2, autoGaming=True).get('code') == 'gamingTargetExists')
    check('G06 Zielwechsel', c.call(cmd='cableSet', cable=K2, autoGaming=True, replaceGaming=True)['ok'])
    c.call(cmd='route', apps=[A], target=''); c.call(cmd='markGame', app=A, mode='allow'); check('G01/G05 Spiel automatisch zugewiesen', c.wait(lambda s: c.app(A)['cable'] == K2 and c.app(A)['origin'] == 'gaming' and c.app(A)['status'] == 'mirrorActive'), c.app(A).get('status'))
    c.call(cmd='blacklist', cable=K2, app=A, add=True); check('G02 Blacklist greift', c.wait(lambda s: c.app(A)['cable'] == '' and c.app(A)['blacklisted'])); time.sleep(.6); k2, = measure([K2R]); check('G02 Signal wirklich entfernt', k2['440'] < .01 and near(k2['880'], 1), k2)
    check('Blacklist-Konflikt gemeldet', c.call(cmd='route', apps=[A], target=K2).get('code') == 'blacklisted')
    c.call(cmd='route', apps=[A], target=K1); check('G03 manuell vor Automatik', c.wait(lambda s: c.app(A)['cable'] == K1 and c.app(A)['origin'] == 'manual')); c.call(cmd='undo'); check('Undo', c.wait(lambda s: c.app(A)['cable'] == ''))
    # App restart
    procs[2].kill(); procs[2].wait(); check('Programmende', c.wait(lambda s: c.app(C).get('status') == 'notRunning')); tone('c', 880)
    check('R08 Neustart wird wieder geroutet', c.wait(lambda s: c.app(C).get('status') == 'mirrorActive')); time.sleep(.8); k2, = measure([K2R]); check('R08 Signal wieder da', near(k2['880'], 1), k2)
    check('Loeschen nur mit Bestaetigung', c.call(cmd='cableRemove', cable=K2).get('code') == 'hasAssignments')
    d = c.call(cmd='diagnostics')['report']; check('Keine Aussetzer im Lauf', all(l['overflowFrames'] == 0 for l in d['links']) and all(r['reopens'] == 0 for r in d['renders']), [(l['key'][:14], l['underruns'], round(l['ratio'], 6)) for l in d['links']])
    # IPC robustness
    def rejected(b, hello):
        x = Client(hello); x.raw(b)
        try:
            for _ in range(200): x.msg()
            return False
        except (EOFError, OSError): return True
    j = b'{"cmd":"shutdown","id":1}'
    check('S02 Befehl ohne Hello abgewiesen', rejected(struct.pack('<I', len(j)) + j, False)); check('S02 zu grosse Nachricht', rejected(struct.pack('<I', 0x7fffffff), True)); check('S02 ungueltiges JSON', rejected(struct.pack('<I', 4) + b'{{{{', True))
    check('S02 unbekannter Befehl', c.call(cmd='exec', path='calc.exe').get('code') == 'unknownCommand'); check('Engine lebt noch', engine.poll() is None)
    c.call(cmd='shutdown'); code = engine.wait(10); check('Sauberes Ende', code == 0, code)
except Exception as e: check('Testlauf', False, repr(e))
finally:
    for p in procs:
        if p.poll() is None: p.kill()
bad = [r for r in results if not r['ok']]; print('%d Tests, %d Fehler' % (len(results), len(bad)))
if len(sys.argv) > 3: json.dump(dict(date=time.strftime('%Y-%m-%d %H:%M'), os=platform.platform(), results=results), open(sys.argv[3], 'w', encoding='utf-8'), indent=1, ensure_ascii=False)
sys.exit(bool(bad))
