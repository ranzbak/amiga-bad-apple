"""agacheck.py renderaga68k.elf aga.so badapple.dat step : the 68k code of the pictures for AGA, in the Unicorn emulator, against the PC's, to the bit.
The 68k has three buffers in turn, as in the program, and gets the film out of order: from each step-th picture on three, with one left out, then a jump to anywhere. So it writes only what its buffer does not
show yet; the PC draws each picture into a black buffer. And the PC against itself: all of the film in order, each picture and then each second one, in three buffers and in a black one. That finds
different cells which have the same number in was. Needs the python module unicorn. After Garden's (e242b08) and tools/enginecheck.py"""
import ctypes as C
import random
import struct
import sys

import numpy as np
from unicorn import Uc, UcError, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import UC_CPU_M68K_M68040, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC

CELLS, H = 10, 240
STACK, END = 0xf00000, 0xf02000                                 # below them the program
DAT, MEMORY, BUFFERS, PLANES = 0x1000000, 0x1c00000, 0x1c80000, 0x1d00000
PITCH = 12                                                      # longs from row to row: more than a row has, as on some screens
elf = open(sys.argv[1], 'rb').read()
dat = open(sys.argv[3], 'rb').read()
step = int(sys.argv[4])
word = lambda b, o, n=4: int.from_bytes(b[o:o + n], 'big')
so = C.CDLL(sys.argv[2])
DEPTH = C.c_int.in_dll(so, 'aga_depth').value


class Buffer(C.Structure):                                      # src/aga.h
    _fields_ = [('plane', C.c_void_p * DEPTH), ('pitch', C.c_int), ('longs', C.c_int), ('was', C.c_uint32 * (CELLS * H))]


uc = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
uc.ctl_set_cpu_model(UC_CPU_M68K_M68040)
uc.mem_map(0, 0x1000000)
uc.mem_map(DAT, 0x1000000)
for i in range(word(elf, 44, 2)):                               # the ELF's segments
    t, off, va, _, size = (word(elf, word(elf, 28) + 32 * i + 4 * k) for k in range(5))
    if t == 1:
        uc.mem_write(va, elf[off:off + size])
sections = [[word(elf, word(elf, 32) + 40 * i + 4 * k) for k in range(10)] for i in range(word(elf, 48, 2))]
sym = {}
for s in sections:
    if s[1] == 2:
        names = elf[sections[s[6]][4]:]
        for o in range(s[4], s[4] + s[5], 16):
            n = word(elf, o)
            sym[names[n:names.index(b'\0', n)].decode()] = word(elf, o + 4)


def call(name, *a):
    sp = STACK - 4 * len(a) - 4
    uc.mem_write(sp, struct.pack('>%dI' % (len(a) + 1), END, *a))
    uc.reg_write(UC_M68K_REG_A7, sp)
    try:
        uc.emu_start(sym[name], END)
    except UcError as e:
        sys.exit('%s: %s at %x' % (name, e, uc.reg_read(UC_M68K_REG_PC)))
    return uc.reg_read(UC_M68K_REG_D0)


uc.mem_write(DAT, dat)
memory = C.create_string_buffer(1 << 20)
count = so.aga_open(dat, len(dat), C.c_void_p(C.addressof(memory) + 15 & ~15))
assert count and call('aga_open', DAT, len(dat), MEMORY) == count
SIZE = PITCH * 4 * H                                            # of a plane
uc.mem_write(PLANES, b'\x55' * (3 * DEPTH * SIZE))
for b in range(3):
    uc.mem_write(BUFFERS + 0x4000 * b, struct.pack('>%dI' % (DEPTH + 1), *(PLANES + (DEPTH * b + k) * SIZE for k in range(DEPTH)), PITCH))
    call('aga_buffer', BUFFERS + 0x4000 * b)


def buffer():
    b, planes = Buffer(pitch=CELLS), np.zeros((DEPTH, H, CELLS), np.uint32)
    for k in range(DEPTH):
        b.plane[k] = planes[k].ctypes.data
    so.aga_buffer(C.byref(b))
    return b, planes


black, planes = buffer()
wrong = 0
for by in 1, 2:
    three = [buffer() for _ in range(3)]
    for i, number in enumerate(range(0, count, by)):
        so.aga_buffer(C.byref(black))
        so.aga_picture(number, C.byref(black))
        so.aga_picture(number, C.byref(three[i % 3][0]))
        if (three[i % 3][1] != planes).any():
            wrong += 1
            print('%d, on the PC: what the buffer held is still there: WRONG' % number)

places = list(range(0, count - 3, step))
random.Random(1).shuffle(places)
n = 0
for p in places:
    for number in p, p + 1, p + 3:
        b = n % 3
        n += 1
        so.aga_buffer(C.byref(black))
        so.aga_picture(number, C.byref(black))
        call('aga_picture', number, BUFFERS + 0x4000 * b)
        ours = np.frombuffer(uc.mem_read(PLANES + DEPTH * b * SIZE, DEPTH * SIZE), '>u4').reshape(DEPTH, H, PITCH)
        off = (ours[:, :, :CELLS] != planes).sum() + (ours[:, :, CELLS:] != 0x55555555).sum()
        if off:
            wrong += 1
            print('%d: %d longs off: WRONG' % (number, off))
print('%d pictures of the 68k for AGA, in %d planes, and the film in order%s' % (n, DEPTH, '' if wrong else ': all the same to the bit'))
sys.exit(wrong > 0)
