"""A02: 8 sources on 4 cables plus master. Reports CPU, underruns, drift ratio and latency.
Usage: python soak.py <bin dir> <work dir> <seconds> <json report>"""
import json, os, platform, subprocess, sys, time
secs = int(sys.argv[3]); out = os.path.abspath(sys.argv[4]); argv = sys.argv; sys.argv = argv[:3]
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'run_integration.py'), encoding='utf-8').read().split('\nnear = ')[0]; exec(src)
AMP = 0.001
R = ['Speaker (e2eSoft', 'SPDIF-Out (Sound', '{0.0.0.00000000}.{5e5b137e-7975-4cef-ac6d-ed61aa854989}', '{0.0.0.00000000}.{d2b7d858-5ee1-41f5-86db-f80fbc45cd93}']; C = ['Microphone (e2eSoft', 'VBMatrix Out 8', 'VBMatrix Out 6', 'VBMatrix Out 5']; MR2, MC2 = 'VBMatrix In 7', 'VBMatrix Out 7'
rep = dict(start=time.strftime('%Y-%m-%d %H:%M'), os=platform.platform(), threads=os.cpu_count(), seconds=secs, samples=[])
try:
    os.makedirs(WORK, exist_ok=True); cfg = os.path.join(WORK, 'soak.ini')
    for f in (cfg, cfg + '.bak'):
        if os.path.exists(f): os.remove(f)
    hz = [300 + 110 * i for i in range(8)]; tags = ['s%d' % i for i in range(8)]
    for t, h in zip(tags, hz): tone(t, h, secs=secs + 90)
    spawn(os.path.join(BIN, 'NuaSyncEngine.exe'), '--config', cfg, '--pipe', PIPE); c = Client()
    assert c.wait(lambda s: all(c.app(app(t)).get('active') for t in tags), 20), 'sources'
    dev = lambda n: next(d['id'] for d in c.state['devices'] if n in d['name'] or n == d['id'])
    for n in ('Kabel C', 'Kabel D'): assert c.call(cmd='cableAdd', name=n)['ok']
    c.wait(lambda s: len(s['cables']) == 5); ks = [x['id'] for x in c.state['cables'] if not x['isMaster']]; m = next(x['id'] for x in c.state['cables'] if x['isMaster'])
    for k, r, p in list(zip(ks, R, C)) + [(m, MR2, MC2)]: a = c.call(cmd='cableSet', cable=k, renderId=dev(r), captureId=dev(p), enabled=True); assert a['ok'], a
    c.call(cmd='cableSet', cable=ks[0], masterSend=True)
    for i, t in enumerate(tags): assert c.call(cmd='route', apps=[app(t)], target=ks[i // 2])['ok']
    assert c.wait(lambda s: all(c.app(app(t))['status'] == 'mirrorActive' for t in tags), 15), 'mirror'
    time.sleep(3); base = c.call(cmd='diagnostics')['report']; t0 = time.time(); last = base; lt = t0
    def drain(until):
        while time.time() < until: c.msg()          # meters arrive ~20/s
    step = max(20, secs / 30)
    while time.time() - t0 < secs:
        drain(min(t0 + secs, time.time() + step)); d = c.call(cmd='diagnostics')['report']; now = time.time()
        s = dict(t=round(now - t0), cpu_percent_of_one_core=round((d['cpuTimeMs'] - last['cpuTimeMs']) / (now - lt) / 10, 2), underruns=sum(l['underruns'] for l in d['links']) - sum(l['underruns'] for l in base['links']), overflow=sum(l['overflowFrames'] for l in d['links']) - sum(l['overflowFrames'] for l in base['links']), glitches=sum(r['glitches'] for r in d['renders']) - sum(r['glitches'] for r in base['renders']), glitches_per_device={r['device'][-14:-1]: r['glitches'] for r in d['renders']}, reopens=sum(r['reopens'] for r in d['renders']) + sum(r['reopens'] for r in d['captures']), discontinuities=sum(r['discontinuities'] for r in d['captures']) - sum(r['discontinuities'] for r in base['captures']), queued_ms=[round(l['queuedFrames'] / 48, 1) for l in d['links']])
        rep['samples'].append(s); last, lt = d, now; print(s, flush=True); json.dump(rep, open(out, 'w'), indent=1)
    rep['reserve_frames'] = [l['reserveFrames'] for l in last['links']]; rep['output_period_level'] = [(r['periodFrames'], r['levelFrames']) for r in last['renders']]; rep['total_since_start'] = dict(underruns=sum(l['underruns'] for l in last['links']), glitches=sum(r['glitches'] for r in last['renders']), reopens=sum(r['reopens'] for r in last['renders']))
    rep['levels'] = measure(R[1:], hz); rep['engine_cpu_percent_total'] = round((last['cpuTimeMs'] - base['cpuTimeMs']) / (lt - t0) / 10 / os.cpu_count(), 3); rep['complete'] = True
finally:
    for p in procs:
        if p.poll() is None: p.kill()
json.dump(rep, open(out, 'w'), indent=1); print({k: v for k, v in rep.items() if k != 'samples'})
