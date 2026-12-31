"""A cable whose output receives nothing must be reported on its card; a working one must not.
Usage: python no_sound.py <bin dir> <work dir> <out dir>   (VB-Matrix: In 4 not connected to Out 4, In 2 connected to Out 2)"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__)); exec(open(os.path.join(here, 'run_ui.py'), encoding='utf-8').read().split('\ntry:')[0].replace('"""UI with', 'r"""UI with', 1))
PRE = 'nosound'
try:
    tone('m', 640, secs=50); p = spawn(os.path.join(BIN, 'NuaSync.exe'), '--pipe', PIPE, '--config', os.path.join(WORK, 'shot.ini')); time.sleep(3); c = Client(); c.wait(lambda s: c.app(app('m')).get('active'), 15)
    k = c.state['cables'][0]['id']; av = {a['renderName'].split(' (')[0]: a for a in c.state['available']}; c.call(cmd='route', apps=[app('m')], target=k); h = window(); u.SetWindowPos(h, 0, 0, 0, 1440, 880, 0x16)
    for name, want in (('VBMatrix In 4', 'blocked'), ('VBMatrix In 2', 'ok'), ('VBMatrix In 4', 'blocked')):
        a = av[name]; t = time.time(); assert c.call(cmd='cableSet', cable=k, renderId=a['renderId'], captureId=a['captureId'], enabled=True)['ok']
        check(name + ' -> ' + want, c.wait(lambda s: s['cables'][0]['through'] == want and s['cables'][0]['renderId'] == a['renderId'], 15), '%.1f s' % (time.time() - t)); time.sleep(.7); shot(h, name[-1])
    u.PostMessageW(h, 0x10, 0, 0); check('Ende', p.wait(8) == 0)
except Exception as ex: check('Testlauf', False, repr(ex))
finally:
    for q in procs:
        if q.poll() is None: q.kill()
    for x in engines(): os.kill(x, 9)
print(sum(not r['ok'] for r in results), 'Fehler')
