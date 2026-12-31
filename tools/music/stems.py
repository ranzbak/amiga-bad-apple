"""Takes the song apart: voice.npy (64 bars: 16-47, 48-63, 104-119, on the grid) and rest.npy (the whole song without it).
Bars 72-103 are bars 16-47 again, the same singing over synths that run freely, so what both have is voice and drums.
In the parts without drums the pad stands still inside a chord and the voice moves."""
from grid import *
from scipy.signal import stft,istft,correlate
from scipy.ndimage import gaussian_filter
g=song(); m=g.mean(1).astype(np.float32); P=4800
def shift(z,d): F=np.fft.rfft(z); return np.fft.irfft(F*np.exp(-2j*np.pi*np.arange(len(F))/len(z)*d),len(z)).astype(np.float32)
def fwd(z,N,H): return stft(z,FS,nperseg=N,noverlap=N-H)[2]
def inv(Z,N,H,n): return istft(Z,FS,nperseg=N,noverlap=N-H)[1][:n]
# ---- bars 16-47: what the two takes share
x1=bar(m,16,32,P,P); x2=shift(bar(m,72,32,P,P),0.067)       # the second lies 575.933 samples behind the grid's 56 bars, not 576
S=fwd((x1+x2)/2,2048,256); D=fwd((x1-x2)/2,2048,256); sm=(1.2,2.); Ps,Pd=(gaussian_filter(abs(q)**2,sm) for q in (S,D))
C=inv(S*np.clip(1-Pd/(Ps+1e-14),0,1),2048,256,len(x1)); del S,D
# ---- the drums in it: the same beat 112 times, and the opening's kick where there is one more
beats=[C[P+b*B+q*19200:][:19200] for b in range(32) if b%8!=7 for q in range(4) if not (b%2 and q==3)]
T=np.median(beats,0).astype(np.float32); T[-400:]*=np.linspace(1,0,400); T[:1]=0
kick=np.median([bar(m,b+.25)[:9600] for b in range(1,7)],0)*10**(-2/20); kick[-1500:]*=np.linspace(1,0,1500)
dr=np.zeros_like(C); third=lambda r:int(round(r*4800))
for b in range(32):
    full=b%8!=7
    for q in range(4 if full else 3 if b==31 else 2): dr[P+b*B+q*19200:][:19200]+=T
    ex=(14,) if b%2 and b%4!=3 else (10,) if b%4==3 and full else () if full or b==31 else (8,28/3,32/3,12,40/3,44/3)
    for r in ex: i=P+b*B+third(r); dr[i:i+9600]+=kick
v1=band(C-dr,190).astype(np.float32)[P:P+32*B]; k=int(31.55*B); v1[k:]*=np.exp(-np.arange(len(v1)-k)/2400)      # after that the takes run apart, and nothing is sung
# ---- the parts without drums, sung once each
CHORD=[(0,1),(1,2),(2,4)]
def moving(a,n=16,N=4096,H=512,q=30):
    x=bar(m,a,n,N,N); X=fwd(x,N,H); E=gaussian_filter(abs(X)**2,(1.,1.5)); tt=(np.arange(X.shape[1])*H-N)/B; back=np.zeros_like(E)
    for k in range(0,n,4):
        for c,e in CHORD:
            i=np.where((tt>=(k+c if k+c else -1))&(tt<(k+e if k+e<n else n+1)))[0]; back[:,i]=np.percentile(E[:,i],q,axis=1)[:,None]*1.6
    return band(inv(X*np.clip(1-back/(E+1e-14),0,1),N,H,len(x)),215,None,6).astype(np.float32)[N:N+n*B]
v2,v3=moving(48),moving(104); k=int(15.48*B); v2[k:]*=np.linspace(1,0,1200).tolist()+[0]*(len(v2)-k-1200)      # then the riff comes back
# ---- the first word of both begins before the bar, over the band: the same half bar without it tells what the band does there
def early(b,like,start):                                   # half a bar from b, silent till start (in bars)
    N,H=1024,256; q=lambda b: bar(m,b+.49,.5,int(.49*B)+N,N-int(.49*B)); X=fwd(q(b),N,H); E=gaussian_filter(abs(X)**2,(1.,1.2)); back=np.max([gaussian_filter(abs(fwd(q(c),N,H))**2,(3.,3.)) for c in like],0)
    v=band(inv(X*np.clip(1-1.5*back/(E+1e-14),0,1),N,H,B//2+2*N),330)[N:N+B//2].astype(np.float32); return v*np.clip((np.arange(B//2)/B-start)*64,0,1).astype(np.float32)
e1=early(47.5,(71.5,39.5,95.5),.22); e2=early(103.5,(63.5,),.27); print('first words, level by 16ths:',*(' '.join(f'{db(e[k*4800:k*4800+4800]):.0f}' for k in range(8)) for e in (e1,e2)))
v1[int(31.5*B):]=v1[int(31.5*B):]+e1
voice=np.r_[v1,v2,e2,v3]; np.save(TMP+'voice.npy',voice)
rest=m.copy()
def off_(v,b,n):
    i=int(round(off(b)+b*B)); w=v.copy(); w[:200]*=np.linspace(0,1,200); w[-200:]*=np.linspace(1,0,200); rest[i:i+len(w)]-=w
off_(v1,16,32); off_(shift(v1,-.067),72,32); off_(v2,48,16); off_(v3,104,16); np.save(TMP+'rest.npy',rest); np.save(TMP+'beat.npy',np.r_[T,kick])
print('voice level by 4 bars',' '.join(f'{db(voice[k*B:(k+4)*B]):.0f}' for k in range(0,64,4)))
