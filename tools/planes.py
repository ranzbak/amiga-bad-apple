"""planes.py badapple.dat film60.gray sheet.png : how many planes AGA should have. For 1 to 5: the greys that suit the film best, how near its pictures then are to the film made as small, and the KB that go to
chip RAM for one, over the whole film at 50 pictures a second with three buffers. And a sheet: the film, and each number of planes, side by side"""
import os
import subprocess
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from original import nearest, pictures

W, H, MOST = 320, 240, 5
SHEET = 505, 1040, 2090, 2805, 3154, 5522, 6970, 7607, 10529           # broom and stars, bottle, cup, crystal wings, tree, moon, smears, yin and yang
dat, grey, sheet = sys.argv[1:]
film = pictures(grey)
count = int.from_bytes(open(dat, 'rb').read(8)[4:], 'big')


def small(n):
    a = film[nearest(n)].astype(np.uint16)
    return (a[::2, ::2] + a[1::2, ::2] + a[::2, 1::2] + a[1::2, 1::2] + 2 >> 2).astype(np.uint8)


def greys(planes, seen):
    """black, white, and between them those that make the squared error least. An error in the dark is seen more: it counts by how much of the light there is"""
    v = np.arange(256.)
    w = seen / (v + 16)
    a, b, c = (np.concatenate([[0], np.cumsum(w * v ** k)]) for k in (0, 1, 2))
    far = np.full((256, 256), np.inf)                           # far[i][j]: the error of the greys from i to j, if i and j are in the palette
    for i in range(256):
        for j in range(i + 1, 256):
            m = (i + j) // 2 + 1                                # the nearest of the two, as src/aga.c finds it
            e = lambda p, q, x: (c[q] - c[p]) - 2 * x * (b[q] - b[p]) + x * x * (a[q] - a[p])
            far[i, j] = e(i, m, i) + e(m, j + 1, j)
    best, back = far[0], []
    for _ in range((1 << planes) - 2):
        t = best[:, None] + far
        back.append(t.argmin(0))
        best = t.min(0)
    at = [255]
    for b_ in back[::-1]:
        at.append(int(b_[at[-1]]))
    return [0] + at[::-1]


seen = sum(np.bincount(small(n).ravel(), minlength=256) for n in range(0, count, 11)).astype(float)
play = []
for p in range(1, MOST + 1):
    g = ','.join(map(str, greys(p, seen)))
    exe = 'build/playaga%d' % p
    subprocess.run(['gcc', '-O2', '-DHOST', '-DDEPTH=%d' % p, '-DGREYS=' + g, '-w', '-o', exe, 'tools/playaga.c', 'src/aga.c'], check=True)
    longs = np.array([l.split()[1] for l in subprocess.run([exe, dat, '0', str(count), '1', 'costs'], capture_output=True, text=True, check=True).stdout.splitlines()], float)
    play.append((g, longs * 4 / 1024, subprocess.Popen([exe, dat, '0', str(count), '1'], stdout=subprocess.PIPE)))
far, big, rows = np.zeros((MOST, count)), np.zeros((MOST, count)), []
for n in range(count):
    a, row = small(n), []
    for i, (_, _, pipe) in enumerate(play):
        b = np.frombuffer(pipe.stdout.read(W * H), np.uint8).reshape(H, W)
        d = np.maximum(a, b) - np.minimum(a, b)
        far[i, n], big[i, n] = d.mean(), 100 * (d > 48).mean()
        row.append(b)
    if n in SHEET:
        rows.append(np.concatenate([a] + row, 1))
Image.fromarray(np.concatenate(rows)).save(sheet)
print('planes   mean difference: film, worst picture   off by more than 48   KB to chip RAM a picture: mean, 95 %, most   greys')
for i, (g, kb, _) in enumerate(play):
    print('%6d %22.3f %14.2f %19.3f %% %27.1f %6.1f %6.1f   %s' % (i + 1, far[i].mean(), far[i].max(), big[i].mean(), kb.mean(), np.percentile(kb, 95), kb.max(), g))
