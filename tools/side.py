"""side.py play badapple.dat film60.gray film.mp4 out.mp4 rate : the film on the left, ours on the right, with sound. rate 60: all of the film's pictures, and ours for as long as the board shows each.
rate 50: as the board shows it, and the film's pictures that it is made from. aga after the rate: play is playaga, with pictures of 320x240, and each pixel is
shown as four"""
import os
import subprocess
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from original import H, RATE, W, nearest, pictures

play, dat, grey, mp4, out = sys.argv[1:6]
rate, large = int(sys.argv[6]), 2 if sys.argv[7:] else 1
film = pictures(grey)
count = int.from_bytes(open(dat, 'rb').read(8)[4:], 'big')
ours = subprocess.Popen([play, dat, '0', str(count), '1'], stdout=subprocess.PIPE)
video = subprocess.Popen(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'gray', '-s', '%dx%d' % (2 * W, H), '-r', str(rate), '-i', '-', '-i', mp4, '-map', '0:v', '-map', '1:a',
                          '-c:v', 'libx264', '-threads', '1', '-preset', 'veryfast', '-crf', '18', '-pix_fmt', 'yuv420p', '-c:a', 'copy', '-shortest', out], stdin=subprocess.PIPE)
at, b = -1, None
for i in range(len(film) if rate == 60 else count):
    n = min(int(i * RATE / rate + 1e-6), count - 1)
    while at < n:
        b, at = np.frombuffer(ours.stdout.read(W * H // large ** 2), np.uint8).reshape(H // large, W // large).repeat(large, 0).repeat(large, 1), at + 1
    video.stdin.write(np.concatenate([film[i] if rate == 60 else film[nearest(n)], b], 1).tobytes())
video.stdin.close()
sys.exit(video.wait())
