"""Takes the pictures for the showcase pages in all languages: the real program with real routing of three quiet demo tones.
The search field is set to "demo", so no other program of this PC is visible.
Usage: python showcase.py <bin dir> <work dir> <out dir> [language ...]   (VB-Matrix 2 and VAudio must be free)"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__)); argv = sys.argv; sys.argv = argv[:4]
exec(open(os.path.join(here, 'run_ui.py'), encoding='utf-8').read().split('\ntry:')[0].split('"""', 2)[2])
ROOT = OUT; LANGS = argv[4:] or 'en de es fr it nl pl pt_BR el tr ru ja zh_CN'.split()
def demo(name, hz):
    exe = os.path.join(WORK, name, name + '.exe'); os.makedirs(os.path.dirname(exe), exist_ok=True); shutil.copy(TONE, exe); spawn(exe, 'play', SRC, str(hz), '0.003', '400'); return exe.lower()
def click(h, x, y): lp = (y - 31) << 16 | (x - 8); u.PostMessageW(h, 0x201, 1, lp); u.PostMessageW(h, 0x202, 0, lp); time.sleep(.5)
try:
    music, voice, game = demo('demo-music', 440), demo('demo-voice', 660), demo('demo-game', 880); PRE = 'x'
    cfg = os.path.join(WORK, 'show.ini'); ui = os.path.join(WORK, 'ui.ini')
    for f in (cfg, cfg + '.bak'):
        if os.path.exists(f): os.remove(f)
    spawn(os.path.join(BIN, 'NuaSyncEngine.exe'), '--pipe', PIPE, '--config', cfg); c = Client(); assert c.wait(lambda s: all(c.app(a).get('active') for a in (music, voice, game)), 20)
    dev = lambda n: next(d['id'] for d in c.state['devices'] if n in d['name']); k, k2, m = [x['id'] for x in c.state['cables']]; c.call(cmd='options', backgroundEngine=True)
    for x, r, p in ((k, 'VBMatrix In 2', 'VBMatrix Out 2'), (k2, 'Speaker (e2eSoft', 'Microphone (e2eSoft')): assert c.call(cmd='cableSet', cable=x, renderId=dev(r), captureId=dev(p), enabled=True)['ok']
    c.call(cmd='cableSet', cable=k, masterSend=True); c.call(cmd='cableSet', cable=k2, autoGaming=True, masterSend=True); c.call(cmd='route', apps=[music, voice], target=k); c.call(cmd='markGame', app=game, mode='allow')
    assert c.wait(lambda s: all(c.app(a)['status'] == 'mirrorActive' for a in (music, voice, game))); names = 'de'
    for lang in LANGS:
        open(ui, 'w').write('[General]\nlanguage=%s\nnameLanguage=%s\n' % (lang, names)); names = lang; OUT = os.path.join(ROOT, lang); os.makedirs(OUT, exist_ok=True)
        p = spawn(os.path.join(BIN, 'NuaSync.exe'), '--pipe', PIPE, '--config', cfg); h = None
        while not h: time.sleep(.1); h = window()
        u.SetWindowPos(h, 0, 0, 0, 1440, 880, 0x16); time.sleep(1.5); click(h, 450, 119)
        for ch in 'demo': u.PostMessageW(h, 0x102, ord(ch), 1)
        time.sleep(.8); shot(h, 'routing'); click(h, 110, 181); shot(h, 'settings'); u.PostMessageW(h, 0x10, 0, 0); check(lang, p.wait(8) == 0, [x['name'] for x in c.state['cables']])
        for n in ('routing', 'settings'):
            s = os.path.join(OUT, 'x-%s.png' % n); i = Image.open(s).convert('RGB'); i.crop((8, 0, i.width - 8, i.height - 8)).save(os.path.join(OUT, n + '.png'), optimize=True); os.remove(s)
except Exception as ex: check('Testlauf', False, repr(ex))
finally:
    for q in procs:
        if q.poll() is None: q.kill()
    for x in engines(): os.kill(x, 9)
print(sum(not r['ok'] for r in results), 'Fehler')
