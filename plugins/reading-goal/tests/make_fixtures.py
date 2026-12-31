# -*- coding: utf-8 -*-
"""Makes the storage folders of the screen tests: make_fixtures.py [out] [today as YYYY-MM-DD]
The tests' clock stands at Monday, 24 November 2025, 16:00 UTC."""
import sys, os, struct, json, zipfile, datetime, shutil
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fixtures')
D = datetime.date; E = D(1970, 1, 1)
TODAY = D.fromisoformat(sys.argv[2]) if len(sys.argv) > 2 else D(2025, 11, 24)
day = lambda d: (d - E).days
T = day(TODAY)
BOOKS = [('/books/kokoro.epub', 'こころ', '夏目漱石', 43, 240), ('/books/verwandlung.epub', 'Die Verwandlung', 'Franz Kafka', 81, 90),
         ('/books/jekyll.epub', 'Dr Jekyll and Mr Hyde', 'R. L. Stevenson', 30, 140), ('/books/neko.epub', '吾輩は猫である', '夏目漱石', 6, 600),
         ('/books/long.epub', 'A Very Long Title That Does Not Fit on One Line at All', 'Somebody', -1, 300), ('/books/done.epub', 'Momo', 'Michael Ende', 100, 280)]
def root(name):
    p = os.path.join(OUT, name); shutil.rmtree(p, ignore_errors=True); os.makedirs(p); return p
def put(p, name, data):
    f = os.path.join(p, name); os.makedirs(os.path.dirname(f), exist_ok=True); open(f, 'wb').write(data)
def shelf(p, books=BOOKS):
    put(p, '.dessen/shelf.tsv', ''.join('%s\t%s\t%s\t%d\n' % b[:4] for b in books).encode())
    for path, _, _, _, pages in books:
        f = p + path; os.makedirs(os.path.dirname(f), exist_ok=True)
        with zipfile.ZipFile(f, 'w', zipfile.ZIP_DEFLATED) as z:
            for i in range(10):
                z.writestr(zipfile.ZipInfo('OEBPS/c%d.xhtml' % i), b' ' * (pages * 150))
def line(path, title, start, to, **more):
    o = dict(doc='0', start=start, secs=900, tz=0, **{'from': 0, 'to': to}); o['title'] = title; o['path'] = path; o.update(more)
    return json.dumps(o, ensure_ascii=False, separators=(',', ':')) + '\n'
def at(d, h=12): return d * 86400 + h * 3600
def goal(b, since, finish, base, mask=127):
    p, t = b[0].encode(), b[1].encode()[:80]
    return struct.pack('<IIIHHBBBB256s80s', at(since, 0), since, finish, base, b[4], mask, len(p), len(t), 0, p, t)
def save(p, goals=(), recs=(), earned=(), missed=(), settled=T - 1, celebrated=0, name='save-b.bin', offset=0):
    day0 = T - 140 - (T - 140 + 3) % 7
    bits = lambda ds: sum(1 << (d - day0) for d in ds).to_bytes(128, 'little')
    b = struct.pack('<IIIIIII', 1, settled, offset, day0, celebrated, 0, len(goals)) + struct.pack('<I', len(recs)) + bits(earned) + bits(missed)
    b += b''.join(goals).ljust(356 * 6, b'\0') + b''.join(struct.pack('<BBH', s, len(t.encode()[:16]), d) for s, t, d in recs).ljust(1000, b'\0')
    b += b''.join(t.encode()[:16].ljust(16, b'\0') for s, t, d in recs)
    h = 0x811c9dc5; body = b[4:4]; whole = struct.pack('<II', 0x31474452, 1)
    rest = b[4:]  # after seq
    for c in rest: h = ((h ^ c) * 0x01000193) & 0xffffffff
    put(p, 'app/' + name, whole + struct.pack('<I', h) + rest)
LOG = '.crosspoint/reading_sessions.jsonl'
K, V, J, N = BOOKS[:4]
recs = [(s, t, T - 200 + 13 * i) for i, (s, t) in enumerate([(3, 'Dune'), (12, 'Emma'), (40, '雪国'), (45, 'Momo'), (52, '門'), (60, 'Ulysses'), (81, 'Tintin'), (98, '坊っちゃん'), (130, 'Persuasion'), (150, '草枕'), (190, 'Heidi'), (206, 'Siddhartha'), (241, '春琴抄'), (42, 'こころ')])]
goals = [goal(K, T - 5, T + 17, 4000), goal(V, T - 9, T + 5, 8100), goal(J, T - 3, T + 21, 3000), goal(N, T - 3, T + 33, 600)]
past = [T - k for k in range(1, 24) if k not in (5, 9)]

p = root('new'); shelf(p)                                       # nothing yet
p = root('empty-shelf'); put(p, '.dessen/shelf.tsv', b'')
p = root('reading'); shelf(p); save(p, goals, recs, past, [T - 5, T - 9]) # half of today's pages read in the first book
put(p, LOG, (line(K[0], K[1], at(T - 1), 4000) + line(K[0], K[1], at(T, 9), 4170) + '{"est":1,"shift":2}\n').encode())
p = root('one'); shelf(p); save(p, goals[:1], recs[:1], past, [T - 5])
p = root('reached'); shelf(p); save(p, goals[:2], recs, past, [T - 5, T - 9]) # by title only, and by path
put(p, LOG, (line('/moved/kokoro.epub', K[1], at(T, 9), 4400) + line(V[0], V[1], at(T, 10), 8600)).encode())
p = root('finished'); shelf(p, [(K[0], K[1], K[2], 100, 240)] + BOOKS[1:]); save(p, goals, recs, past, [T - 5, T - 9])
p = root('away'); shelf(p); save(p, goals[:1], [], past[20:], [], settled=T - 40) # not opened for 40 days, read on two of them
put(p, LOG, (''.join(line(K[0], K[1], at(T - 60 + i), 100) for i in range(60)) + line(K[0], K[1], at(T - 3), 4300) + line(K[0], K[1], at(T - 2), 4700)).encode())
p = root('late'); shelf(p); save(p, [goal(K, T - 30, T - 2, 4000), goal(J, T - 3, T, 3000, 126)], recs[:2], past, [])
p = root('no-length'); shelf(p); save(p, [goal((K[0], K[1], 0, 0, 0), T - 3, T + 17, 4300)], [])
p = root('six'); shelf(p); save(p, [goal(b, T - 3, T + 17, 1000) for b in BOOKS[:5]] + [goal(BOOKS[4], T - 3, T + 9, 500)], [(i, 'Book', T - 1) for i in range(249)], past)
p = root('broken'); shelf(p); put(p, 'app/save-a.bin', b'RDG1' + b'x' * 5000)
