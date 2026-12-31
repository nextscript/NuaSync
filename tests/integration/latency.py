"""Delay of the mirrored copy against the original (device time stamps, noise cross-correlation), per cable device, and of the master.
Usage: python latency.py <bin dir> <work dir> <json report> [seconds per device]"""
import json, os, statistics, subprocess, sys, time
out = os.path.abspath(sys.argv[3]); hold = float(sys.argv[4]) if len(sys.argv) > 4 else 3
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'run_integration.py'), encoding='utf-8').read().split('\nnear = ')[0])
CABLES = [('VAudio', K1R, K1C, K1R), ('VAudio Aufnahmeseite', K1R, K1C, K1C), ('VB-Matrix Aufnahmeseite', 'VBMatrix In 2', 'VBMatrix Out 2', 'VBMatrix Out 2'), ('S/PDIF', K2R, K2C, K2R)]
try:
    os.makedirs(WORK, exist_ok=True); cfg = os.path.join(WORK, 'lat.ini')
    for f in (cfg, cfg + '.bak'):
        if os.path.exists(f): os.remove(f)
    exe = os.path.join(WORK, 'n', 'tone_n.exe'); os.makedirs(os.path.dirname(exe), exist_ok=True); shutil.copy(TONE, exe); spawn(exe, 'noise', SRC, '0.003', '150')
    spawn(os.path.join(BIN, 'NuaSyncEngine.exe'), '--config', cfg, '--pipe', PIPE); c = Client(); assert c.wait(lambda s: c.app(app('n')).get('active'), 15)
    dev = lambda n: next(d['id'] for d in c.state['devices'] if n in d['name'] or n == d['id']); k, _, m = [x['id'] for x in c.state['cables']]; res = {}
    def run(name, ep):
        v = [json.loads(subprocess.run([TONE, 'latency', SRC, '1.8', ep], capture_output=True, text=True).stdout) for _ in range(4)]; d = c.call(cmd='diagnostics')['report']
        res[name] = dict(ms=[x['latency_ms'] for x in v], correlation=min(x['correlation'] for x in v), underruns=[l['underruns'] for l in d['links']], reserve=[l['reserveFrames'] for l in d['links']], glitches=[r['glitches'] for r in d['renders']], output=[(r['periodFrames'], r['levelFrames']) for r in d['renders']], capture=[(x.get('key'), round(x.get('ageMs', x.get('packetAgeMs', 0)), 1)) for x in d['captures']], delay=[round(r['delayMs'], 1) for r in d['renders']]); print(name, res[name], flush=True)
    last = None
    for name, r, cap, ep in CABLES:
        if r != last: assert c.call(cmd='cableSet', cable=k, renderId=dev(r), captureId=dev(cap), enabled=True)['ok']; c.call(cmd='route', apps=[app('n')], target=k); assert c.wait(lambda s: c.app(app('n')).get('status') == 'mirrorActive'); time.sleep(hold); last = r
        run(name, ep)
    c.call(cmd='cableSet', cable=k, renderId=dev(K1R), captureId=dev(K1C), masterSend=True); assert c.call(cmd='cableSet', cable=m, renderId=dev(MR), captureId=dev(MC), enabled=True)['ok']; time.sleep(hold + 2); run('Master (VAudio -> HDMI)', MR)
    json.dump(res, open(out, 'w'), indent=1)
finally:
    for p in procs:
        if p.poll() is None: p.kill()
