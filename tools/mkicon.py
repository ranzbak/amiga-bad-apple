#!/usr/bin/env python3
"""mkicon.py DIR: DIR/BadApple.info, a Workbench tool icon in the four standard colours, with a second image for selected, and DIR/Drawer.info. From Garden (e242b08); the apple is our own."""
import struct, sys
W, H = 64, 54
GREY, BLACK, WHITE, BLUE = range(4)

def picture(selected):          # a black apple on white; selected: a white one on black
    ground, apple = (BLACK, WHITE) if selected else (WHITE, BLACK)
    im = [[ground]*W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            dx = abs(x+.5-W/2)
            body = ((dx-7)/13)**2+((y-31)/16)**2 < 1 or dx < 7 and 21 < y < 45
            bite = (x-52)**2+(y-28)**2 < 60
            stalk = 8 <= y < 21 and abs(x+.5-W/2-(21-y)*.3) < 1.5
            leaf = (x-41)**2+(y-5)**2 < 64 and (x-36)**2+(y-14)**2 < 64
            if body and not bite or stalk or leaf: im[y][x] = apple
    return im

def image(im):
    o = struct.pack('>5hLBBL', 0, 0, W, H, 2, 1, 3, 0, 0)
    for p in range(2):
        for row in im: o += int(''.join(str(v >> p & 1) for v in row), 2).to_bytes(W//8, 'big')
    return o

NOWHERE = 0x80000000                                            # Workbench picks the place
gadget = struct.pack('>L4h3H5LHL', 0, 0, 0, W, H+1, 6, 3, 1, 1, 1, 0, 0, 0, 0, 1)
def icon(name, kind, drawer=0, window=b'', end=b''):
    obj = struct.pack('>HH', 0xE310, 1)+gadget+struct.pack('>BB7L', kind, 0, 0, 0, NOWHERE, NOWHERE, drawer, 0, 16384)
    assert len(obj) == 78
    open(sys.argv[1]+'/'+name, 'wb').write(obj+window+image(picture(False))+image(picture(True))+end)
icon('BadApple.info', 3)                                          # the tool
window = struct.pack('>4hBB7L4hH2L', 60, 40, 260, 130, 255, 255, 0, 0x0240027F, 0, 0, 0, 0, 0, 90, 40, -1, -1, 1, 0, 0)
assert len(window) == 56
icon('Drawer.info', 2, 1, window, bytes(6))                     # its drawer in the archive
