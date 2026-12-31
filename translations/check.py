"""Checks all translations: every text present, same placeholders and line breaks as the German source.
After changing texts in the program: python check.py --update (runs lupdate, keeps existing translations), then fill in what is reported."""
import glob, os, re, subprocess, sys, xml.etree.ElementTree as ET
sys.stdout.reconfigure(encoding='utf-8'); here = os.path.dirname(os.path.abspath(__file__)); files = sorted(glob.glob(os.path.join(here, 'nuasync_*.ts'))); bad = 0
if '--update' in sys.argv:
    for f in files:
        lang = os.path.basename(f)[8:-3]; subprocess.run(['lupdate', '-silent', '../src/ui', '../src/routing/model.cpp', '-locations', 'none', '-source-language', 'de', '-target-language', lang, '-no-obsolete', '-ts', os.path.basename(f)], cwd=here, check=True, stderr=subprocess.DEVNULL)
for f in files:
    n = 0
    for m in ET.parse(f).getroot().iter('message'):
        s, e = m.find('source').text, m.find('translation'); t = e.text or ''; n += 1
        marks = lambda x: sorted(re.findall(r'%[1-9](?!\d)', x))
        why = 'missing' if e.get('type') or not t else 'placeholders' if marks(s) != marks(t) else 'line breaks' if s.count('\n') != t.count('\n') else None
        if why: bad += 1; print(os.path.basename(f), why, repr(s))
    print(os.path.basename(f), n, 'texts')
print(len(files) + 1, 'languages,', bad, 'errors'); sys.exit(bool(bad) or len(files) != 12)
