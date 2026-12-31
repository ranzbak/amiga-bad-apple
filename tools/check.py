"""check.py play badapple.dat film60.gray [step] : compares our pictures, each step-th, with the film at 640x480, per part of the film; fails above the limits.
mean: of the differences, of 255. off: % of the pixels that differ by more than 48. missing: the pixels of the largest spot that differs by more than 48 from all of the film's nine pixels around it, so
that an edge which is a pixel away does not count. unrest: how much our pixels change from one picture to the next where the film's change by 4 at most (only if step is 1)"""
import os
import subprocess
import sys

import numpy as np
from scipy import ndimage

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from original import H, RATE, W, nearest, parts, pictures

MEAN, OFF, MISSING = 5.0, 0.5, 100              # limits for one picture; the worst ones (docs/data.md) were looked at
FILM = 0.6                                      # and for the mean of the film

play, dat, grey = sys.argv[1:4]
step = int(sys.argv[4]) if len(sys.argv) > 4 else 1
film = pictures(grey)
count = int.from_bytes(open(dat, 'rb').read(8)[4:], 'big')
numbers = np.arange(0, count, step)
p = subprocess.Popen([play, dat, '0', str(len(numbers)), str(step)], stdout=subprocess.PIPE)
mean, off, missing, unrest = np.zeros((4, len(numbers)))
before = None
for i, n in enumerate(numbers):
    a, b = film[nearest(n)].astype(np.int16), np.frombuffer(p.stdout.read(W * H), np.uint8).reshape(H, W).astype(np.int16)
    d = np.abs(a - b)
    mean[i], off[i] = d.mean(), 100 * (d > 48).mean()
    if off[i]:
        far = (b > ndimage.maximum_filter(a, 3) + 48) | (b < ndimage.minimum_filter(a, 3) - 48)
        if far.any():
            missing[i] = np.bincount(ndimage.label(far)[0].ravel())[1:].max()
    if before is not None and step == 1:
        still = np.abs(a - before[0]) <= 4
        unrest[i] = np.abs(b - before[1])[still].mean() if still.any() else 0
    before = a, b
print('part                            seconds        mean  worst      off  worst   missing worst  at second   unrest')
for a, b, name in parts(count):
    s = slice(-(-a // step), -(-b // step))
    if s.start < s.stop:
        w = s.start + missing[s].argmax()
        print('%-30s %5.1f-%5.1f %8.2f %6.2f %8.3f %6.2f %15d %10.2f %8.2f' % (name, a / RATE, b / RATE, mean[s].mean(), mean[s].max(), off[s].mean(), off[s].max(), missing[w], numbers[w] / RATE, unrest[s].mean()))
print('whole film: %d pictures, mean %.3f, off %.3f %%, unrest %.3f; pictures with mean over 1.5: %d, off over 0.5 %%: %d, missing over 50: %d' % (len(numbers), mean.mean(), off.mean(), unrest.mean(), (mean > 1.5).sum(), (off > .5).sum(), (missing > 50).sum()))
for what, x in ('mean', mean), ('off', off), ('missing', missing):
    print('worst by %s: ' % what + ', '.join('%d (%.2f s) %.2f' % (numbers[i], numbers[i] / RATE, x[i]) for i in x.argsort()[::-1][:12]))
bad = np.where((mean > MEAN) | (off > OFF) | (missing > MISSING))[0]
for i in bad:
    print('picture %d: mean %.2f, off %.2f %%, missing %d' % (numbers[i], mean[i], off[i], missing[i]))
if len(bad) or mean.mean() > FILM:
    sys.exit('FAILED')
print('ok')
