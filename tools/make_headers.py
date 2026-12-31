"""Draws the header picture of each plugin from its docs/header.json, and the one of the main README.

  python3 tools/make_headers.py            all
  python3 tools/make_headers.py insights   one

Needs Google Chrome (CHROME= to point elsewhere) and a network connection for the fonts.
"""
import json, os, subprocess, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHROME = os.environ.get('CHROME', '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome')
MAIN = ['home', 'insights', 'flashcards', 'ticket', 'reading-goal']
CSS = '''@import url("https://fonts.googleapis.com/css2?family=Fraunces:opsz,wght@9..144,700&family=Zen+Maru+Gothic:wght@500&display=block");
*{box-sizing:border-box;margin:0}
body{width:1600px;height:680px;overflow:hidden;position:relative;font-family:"Zen Maru Gothic"}
h1,h2{font-family:Fraunces,serif;font-weight:700}
h1{font-size:76px;line-height:1.04;letter-spacing:-.02em}
p{font-size:31px;line-height:1.4;font-weight:500;margin-top:22px}
.text{position:absolute;left:60px;top:0;width:440px;height:680px;display:flex;flex-direction:column;justify-content:center}
.reader{position:absolute;background:#fbfaf6;border-radius:26px;padding:13px 13px 46px}
.reader img{display:block;width:100%;border-radius:5px;outline:1px solid rgba(0,0,0,.16)}
.reader:after{content:"";position:absolute;left:50%;bottom:20px;width:62px;height:6px;margin-left:-31px;border-radius:3px;background:rgba(0,0,0,.13)}
.panel{position:absolute;top:0;width:320px;height:680px}
.panel h2{position:absolute;top:44px;width:100%;text-align:center;font-size:38px}'''


def reader(img, left, top, width, ink):
    return (f'<div class="reader" style="left:{left}px;top:{top}px;width:{width}px;'
            f'box-shadow:0 2px 0 {ink}30,0 26px 44px -16px {ink}80"><img src="{img.as_uri()}"></div>')


def load(name):
    docs = ROOT / 'plugins' / name / 'docs'
    return docs, json.loads((docs / 'header.json').read_text('utf-8'))


def plugin(name):
    docs, h = load(name)
    shots, ink = [docs / 'img' / s for s in h['screens']], h['ink']
    if len(shots) == 1:  # one screen: large, cut off at the top
        body = reader(shots[0], 800, -405, 620, ink)
    else:
        step = 368
        x0 = 1548 - 336 - step * (len(shots) - 1) - (110 if len(shots) == 2 else 0)
        body = ''.join(reader(s, x0 + i * step, 22 if i % 2 else 72, 336, ink) for i, s in enumerate(shots))
    return docs / 'img' / 'header.png', f'''<body style="background:{h['paper']};color:{ink}">
<div class="text"><h1>{h['title']}</h1><p>{h['line']}</p></div>{body}'''


def main_header():
    body = ''
    for i, name in enumerate(MAIN):
        docs, h = load(name)
        body += (f'<div class="panel" style="left:{i * 320}px;background:{h["paper"]};color:{h["ink"]}"><h2>{h["title"].replace("<br>", " ")}</h2>'
                 + reader(docs / 'img' / h.get('main', h['screens'][0]), 24, 134, 272, h['ink']) + '</div>')
    return ROOT / 'docs' / 'img' / 'header.png', '<body>' + body


def draw(out, body):
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as t:
        page = Path(t) / 'h.html'
        page.write_text(f'<!doctype html><meta charset="utf-8"><style>{CSS}</style>{body}', 'utf-8')
        subprocess.run([CHROME, '--headless', '--disable-gpu', '--hide-scrollbars', '--allow-file-access-from-files',
                        '--virtual-time-budget=8000', '--window-size=1600,680', f'--screenshot={out}', page.as_uri()],
                       check=True, stderr=subprocess.DEVNULL)
    print(out.relative_to(ROOT))


names = sys.argv[1:] or sorted(p.parent.parent.name for p in ROOT.glob('plugins/*/docs/header.json'))
for n in names:
    draw(*plugin(n))
if not sys.argv[1:]:
    draw(*main_header())
