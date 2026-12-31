"""pics.py OUT.png BAR,BAR.. [BARS [LO HI]]: the song above the module, in half tones"""
import sys; from see import *; from grid import *
M=np.load(TMP+'mod.npy',mmap_mode='r'); m=song().mean(1); a=[float(v) for v in sys.argv[2].split(',')]; n=float(sys.argv[3]) if len(sys.argv)>3 else 4; lo,hi=(int(v) for v in sys.argv[4:6]) if len(sys.argv)>5 else (28,112)
at=lambda b:60800+int(round(b*B))+(800 if b>=103.7 else 0)
page(sys.argv[1],[q for b in a for q in ((f'song, bars {b:g}-{b+n:g}',bar(m,b,n)),('module',np.array(M[at(b):at(b)+int(n*B)])))],lo,hi,40,h=4.6)
