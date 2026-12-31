"""costs.py play badapple.dat clocks.txt : what each picture costs, per part of the film.
The engine's clocks are the spans' measured ones (src/engine.c, count), and the writes. The CPU's are simulated for the pictures of clocks.txt (tools/bench/bench.sh; a picture and its clocks a line); for the others
they are a sum over the counts of src/film.h, each times a weight that suits those best. After Garden's (e242b08)
costs.py play badapple.dat cpuclocks.txt cpu : the same for the way without the engine. The clocks are then for drawing, too, and beside the counts there are the writes to the card; cpuclocks.txt is what CPU=1 bench.sh prints.
costs.py playaga badapple.dat clocks_aga.txt : the same for AGA; in place of the engine there is the way to chip RAM: the longs that are written.
How much is written hangs on what the buffer held: so for these two whether a picture is within 1/50 s is worked out for a show of 50 pictures a second, whether it is within 1/25 s and all else for one of 25"""
import os
import subprocess
import sys

import numpy as np
from scipy.optimize import nnls

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from original import RATE, parts

AGA = 'playaga' in sys.argv[1]
NAMES = 'cells pixels'.split() * AGA + 'corners lines ramps moves spans'.split()
CLOCK = 113.44e6
WRITES = 24                                 # the registers of a span: measured with Garden
SLOWER = 1.22                               # the board against the simulator, for the CPU's part: measured with Masagin and Garden

LONG = 96                                   # a long to chip RAM: 4.7 MB/s, the lower end of what the board gives while a screen is shown (Masagin's 8 planes: 77; 7.03 MB/s, or 65, without a screen)

play, dat, clocks = sys.argv[1:4]
count = int.from_bytes(open(dat, 'rb').read(8)[4:], 'big')
table = lambda step, what: np.array([l.split() for l in subprocess.run([play, dat, '0', str(-(-count // step)), str(step), what], capture_output=True, text=True, check=True).stdout.splitlines()], float)
if len(sys.argv) > 4:
    lines = [l.split() for l in open(clocks) if '|' not in l and l.split()[-4:-2] == ['picture', '1']]
    known, real = np.array([l[:7] for l in lines], float), np.array([l[-2] if l[-1] == '0' else l[-1] for l in lines], float)
    of = lambda a: np.column_stack([a[:, 1:], np.ones(len(a))])
    weights = nnls(of(known) / real[:, None], np.ones(len(real)))[0]
    off = of(known) @ weights / real - 1
    print('%d pictures simulated; the sum of counts is off by %.0f %% of them in the middle, %.0f %% at most' % (len(real), 100 * np.median(abs(off)), 100 * abs(off).max()))
    print('clocks for each: ' + ', '.join('%s %.1f' % x for x in zip(['write'] + NAMES + ['picture'], weights)))
    fast, slow = [SLOWER * of(a) @ weights for a in (table(1, 'cpu'), table(2, 'cpu'))]
    print('\nmillions of clocks on the board, estimated: 50 %, 95 %, worst\npart                              seconds      25 a second       worst at    % within 1/50 s   1/25 s')
    for start, end, name in parts(count) + [(0, count, 'whole film')]:
        x = slow[start // 2:end // 2]
        print('%-30s %5.1f-%5.1f   %6.2f %6.2f %6.2f %9d %16.1f %8.1f' % (name, start / RATE, end / RATE, *np.percentile(x, (50, 95)) / 1e6, x.max() / 1e6, 2 * (start // 2 + x.argmax()), 100 * (fast[start:end] <= CLOCK / 50).mean(), 100 * (x <= CLOCK / 25).mean()))
    print('\ndearest: ' + ', '.join('%d %.2f' % (2 * p, slow[p] / 1e6) for p in slow.argsort()[::-1][:12]))
    late = np.where(slow > CLOCK / 25)[0]
    print('over 1/25 s: ' + ', '.join('%.1f-%.1f s (%d)' % (g[0] / 25, g[-1] / 25, len(g)) for g in np.split(late, np.where(np.diff(late) > 12)[0] + 1) if len(g)))
    sys.exit()
a = table(1, 'costs')
engine, counts = LONG * a[:, 1] if AGA else a[:, 1] + WRITES * a[:, 2], np.column_stack([a[:, 2 if AGA else 4:], np.ones(len(a))])
known = {int(p): float(c) for p, c in (l.split() for l in open(clocks) if l[0] != '#')}
at, real = np.array(list(known)), np.array(list(known.values()))
by = 1 / real
weights = nnls(counts[at] * by[:, None], real * by)[0]
cpu = counts @ weights
off = cpu[at] / real - 1
print('CPU: %d pictures simulated; the sum of counts is off by %.0f %% of them in the middle, %.0f %% at most' % (len(at), 100 * np.median(abs(off)), 100 * abs(off).max()))
print('clocks for each: ' + ', '.join('%s %.0f' % x for x in zip(NAMES + ['picture'], weights)))
cpu[at] = real
quick = both = engine + SLOWER * cpu
if AGA:
    engine = LONG * table(2, 'costs')[:, 1].repeat(2)[:count]
    both = engine + SLOWER * cpu
print('\nmillions of clocks: 50 %%, 95 %%, worst\npart                              seconds         %s            CPU, simulated     both, CPU x 1.22   worst at    %% within 1/50 s   1/25 s' % ('to chip RAM' if AGA else '     engine'))
for start, end, name in parts(count) + [(0, count, 'whole film')]:
    s = slice(start, end)
    print('%-30s %5.1f-%5.1f' % (name, start / RATE, end / RATE) + ''.join('   %6.2f %6.2f %6.2f' % (*np.percentile(x[s], (50, 95)) / 1e6, x[s].max() / 1e6) for x in (engine, cpu, both))
          + ' %9d %16.1f %8.1f' % (start + both[s].argmax(), 100 * (quick[s] <= CLOCK / 50).mean(), 100 * (both[s] <= CLOCK / 25).mean()))
print('\ndearest: ' + ', '.join('%d%s %.2f' % (p, '' if p in known else ' (fitted)', both[p] / 1e6) for p in both.argsort()[::-1][:12]))
print('CPU alone, simulated: %.1f %% of the pictures within 1.5 M clocks, the most %.2f M' % (100 * (cpu <= 1.5e6).mean(), cpu.max() / 1e6))
late = np.where(both > CLOCK / 25)[0]
print('over 1/25 s: %d' % len(late) + ''.join(', %.1f-%.1f s (%d)' % (g[0] / RATE, g[-1] / RATE, len(g)) for g in np.split(late, np.where(np.diff(late) > 12)[0] + 1) if len(g)))
