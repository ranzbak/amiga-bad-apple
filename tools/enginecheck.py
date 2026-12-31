"""enginecheck.py render68k.elf engine.so badapple.dat [first step] : the 68k code of the 3D engine's pictures, in the Unicorn emulator, against the PC's.
Both draw the same pictures by the model of the engine (tools/honig/model.c), one with what the 68k writes to its registers. The pictures must be the same to the pixel, and while the engine works nothing but
its registers may be written: each store goes to the memory then, and the next job waits for it.
And the 68k code of src/cpu.c has to draw the same pictures, into three buffers in turn, each over one that is two pictures older. Needs the python module unicorn. After Garden's (e242b08)"""
import ctypes as C
import struct
import sys

from unicorn import Uc, UcError, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_PROT_ALL, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ
from unicorn.m68k_const import UC_CPU_M68K_M68040, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC

W, H, RATE = 640, 480, 50
RAM, SIZE = 0x40000000, 2 << 20                                 # what the engine sees; the card is where it begins
TEXTURE = 1 << 20
STACK, END = 0xf00000, 0xf02000                                 # below them the program
DAT, MEMORY, CPU_MEMORY = 0x1000000, 0x1f00000, 0x1e00000       # memory that it does not see
CARD = 0x50000000                                               # the CPU's three buffers
elf = open(sys.argv[1], 'rb').read()
dat = open(sys.argv[3], 'rb').read()
word = lambda b, o, n=4: int.from_bytes(b[o:o + n], 'big')


class Mag(C.Structure):                                         # tools/honig/model.h
    _fields_ = [('reg', C.c_uint32 * 12), ('half', C.c_uint16 * 6), ('run', C.c_uint32 * 5), ('light', C.c_uint16), ('size', C.c_int),
                ('mem', C.c_void_p), ('base', C.c_uint32), ('bytes', C.c_uint32), ('pixel', C.c_void_p), ('arg', C.c_void_p)]


so = C.CDLL(sys.argv[2])
so.mag_write.argtypes = [C.c_void_p, C.c_uint32, C.c_uint32, C.c_int]
raw = [C.create_string_buffer(SIZE + 4096) for _ in 'ab']
pc, m68 = [(C.addressof(b) + 4095) & ~4095 for b in raw]
so.engine_picture.argtypes = [C.c_float, C.c_uint32, C.c_int]
so.engine_open.argtypes = [C.c_char_p, C.c_uint32, C.c_void_p, C.c_void_p]
C.c_void_p.in_dll(so, 'seen_mem').value = pc
memory = C.create_string_buffer(1 << 20)
count = so.engine_open(dat, len(dat), C.addressof(memory) + 15 & ~15, pc + TEXTURE)
assert count

uc = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
uc.ctl_set_cpu_model(UC_CPU_M68K_M68040)
uc.mem_map(0, 0x1000000)
uc.mem_map(DAT, 0x1000000)
uc.mem_map(CARD, 2 << 20)
uc.mem_map_ptr(RAM, SIZE, UC_PROT_ALL, m68)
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
mag = Mag(mem=m68, base=RAM, bytes=SIZE)
writes, stores, busy, crooked = [0], [0], [False], []


def register(uc, access, a, size, v, _):
    if not 0xdff250 <= a < 0xdff290 or size not in (2, 4) or a % size:
        crooked.append((hex(a), size))
        return
    writes[0] += 1
    busy[0] = True
    so.mag_write(C.byref(mag), a, v & (1 << 8 * size) - 1, size)


def store(uc, access, a, size, v, _):
    if busy[0] and not (0xdff000 <= a < 0xe00000 or STACK - 4096 <= a < STACK):
        stores[0] += 1


def look(uc, access, a, size, v, _):                            # it finds the engine idle
    if a == 0xdff264:
        busy[0] = False


def call(name, *a):
    sp = STACK - 4 * len(a) - 4
    uc.mem_write(sp, struct.pack('>%dI' % (len(a) + 1), END, *(x & 0xffffffff for x in a)))
    uc.reg_write(UC_M68K_REG_A7, sp)
    try:
        uc.emu_start(sym[name], END)
    except UcError as e:
        sys.exit('%s: %s at %x' % (name, e, uc.reg_read(UC_M68K_REG_PC)))
    return uc.reg_read(UC_M68K_REG_D0)


uc.hook_add(UC_HOOK_MEM_WRITE, register, begin=0xdff000, end=0xdfffff)
uc.hook_add(UC_HOOK_MEM_WRITE, store)
uc.hook_add(UC_HOOK_MEM_READ, look, begin=0xdff000, end=0xdfffff)
uc.mem_write(DAT, dat)
assert call('engine_open', DAT, len(dat), MEMORY, RAM + TEXTURE) == count == call('cpu_open', DAT, len(dat), CPU_MEMORY)

fail = False
first, step = (int(x) for x in sys.argv[4:6]) if len(sys.argv) > 5 else (0, 97)
n = most = 0
for p in range(first, count, step):
    t = p / RATE
    so.engine_picture(t, RAM, W * 2)
    so.engine_run()
    writes[0] = stores[0] = 0
    call('engine_picture', word(struct.pack('>f', t), 0), RAM, W * 2)
    ended = call('engine_run')
    a, b = C.string_at(pc, W * H * 2), C.string_at(m68, W * H * 2)
    off = 0 if a == b else sum(a[i:i + 2] != b[i:i + 2] for i in range(0, len(a), 2))
    card = CARD + n % 3 * W * H * 2
    for q in max(p - 2, 0), p:
        call('cpu_picture', word(struct.pack('>f', q / RATE), 0), card, W * 2, n % 3)
    if uc.mem_read(card, W * H * 2) != a:
        fail = True
        print('%d: the CPU draws something else: WRONG' % p)
    n += 1
    most = max(most, writes[0])
    if off or stores[0] or not ended:
        fail = True
        print('%d: %d pixels off, %d stores beside the registers%s: WRONG' % (p, off, stores[0], '' if ended else ', not ended'))
if crooked:
    print('writes that are none to a register:', crooked[:5])
print('%d pictures of the 68k%s; at most %d register writes in one' % (n, '' if fail else ', all the same to the pixel, by the engine and by the CPU, and nothing stored while the engine works', most))
sys.exit(bool(fail or crooked))
