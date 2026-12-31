"""module.py OUT.mod: Bad Apple as a module of 4 channels.  Voice on 0 (left) and 1 (right), the band on 2 (right) and 3 (left).
A bar is 32 rows of 3 ticks. The first pattern is the film's silence: 58 rows of one tick and 6 of three, 76 ticks = 1.3768 s."""
import struct,sys
from grid import *
from scipy.signal import resample
PAL=3546895; rng=np.random.default_rng(1); m=song().mean(1).astype(np.float64); voice=np.load(TMP+'voice.npy').astype(float); rest=np.load(TMP+'rest.npy').astype(float); voice[int(31.7*B):]*=1.2      # there the way it is taken out leaves a fifth behind
INS=[]                                                     # name, wave, loop start or None, gain
def rs(z,per):                                             # to the rate of this period
    n=int(round(len(z)*PAL/per/FS)); q=np.fft.rfft(z); f=np.arange(len(q))/len(z)*FS*per/PAL; return resample(np.fft.irfft(q/np.sinc(np.minimum(f,.5)),len(z)),n)     # Paula holds each value: 3.9 dB less at the top, put back here
def cut(src,b,n,per,pad=2400): z=bar(src,b,n,pad,pad); z=z+(10**(-1.7/20)-1)*band(z,90,250,2)*(src is m and b>=64); y=rs(z,per); a=pad*PAL/per/FS; k=int(round(a)); return y[k:k+int(round(n*B*PAL/per/FS))]
def fade(y,a=0,b=0):
    y=y.copy()
    if a: y[:a]*=np.linspace(0,1,a)
    if b: y[-b:]*=np.linspace(1,0,b)
    return y
def ins(name,y,loop=None): y=np.asarray(y,float); y=np.clip(y,-.95,.95) if name[:4] in ('riff','dark') else y; y=y[:len(y)//2*2]; INS.append((name,y,loop)); return len(INS)
def join(*p):                                              # parts in one sample, each from a multiple of 256: effect 9 starts them
    out=np.zeros(0); at=[]
    for y in p: out=np.r_[out,np.zeros(-len(out)%256)]; at.append(len(out)//256); out=np.r_[out,y]
    return out,at
# ---------------------------------------------------- the band: whole bars, the drums in them
PB=180
def least(bars,n=1,off_=0):                                # the same bar from many places, each spot of the spectrum from where the voice is least; the bass from the first
    from scipy.signal import stft,istft
    from scipy.ndimage import gaussian_filter
    Z=[];V=[]
    for b in bars:
        z=bar(rest,b+off_,n,4800,4800); w=bar(m,b+off_,n,4800,4800)-z; Z.append(stft(z,FS,nperseg=1024,noverlap=768)[2]); V.append(gaussian_filter(abs(stft(w,FS,nperseg=1024,noverlap=768)[2])**2,1.5))
    Z,V=np.array(Z),np.array(V); P=gaussian_filter(np.median(abs(Z)**2,0),1.5); W=(V+.01*P)**-6.; W/=W.sum(0); f=np.arange(513)*FS/1024
    W/=np.sqrt((W**2).sum(0)); W[:,f<250]=0; W[0,f<250]=1; y=istft((Z*W).sum(0),FS,nperseg=1024,noverlap=768)[1]; return np.clip(y[4800:4800+int(n*B)],-1.05,1.05)
def sq(z,per=PB): return rs(np.r_[z,np.zeros(4800)],per)[:int(round(len(z)*PAL/per/FS))]
e=lambda y: fade(y,0,40)
late=lambda y: np.r_[np.zeros(8),y[:-8]]                    # see HALF
y,M1C=join(late(e(cut(m,66,1,PB))),e(cut(m,64,.5,PB))); M1=ins('riff E flat',y)
y,M2B=join(e(cut(m,65,1,PB)),e(sq(least((95,39),.5,.5))),e(cut(m,63.5,.5,PB))); M2X=ins('riff E flat, to G flat',y)     # with it: a roll, and the half bar that ends a part
y,M2A=join(e(cut(m,67,1,PB)),e(sq(least((35,91,43,99),.5,.5))),e(cut(m,71.5,.5,PB))); M2Y=ins('riff E flat, to A flat',y)
y,BBC=join(late(e(sq(least((30,26,36,82,86,92))))),e(sq(least((32,88),.5)))); BB=ins('riff B',y)
y,CSA=join(e(sq(least((33,37,89,93)))),e(sq(least((19,27,75,83),.5,.5))),e(sq(least((23,79),.5,.5)))); CS=ins('riff D flat',y)
PD=219; y,D1C=join(e(cut(m,10,1,PD)),e(cut(m,8,.5,PD))); D1=ins('riff E flat, dark',y)
D2X=ins('dark, to G flat',e(cut(m,9,1,PD))); D2Y=ins('dark, to A flat',e(cut(m,11,1,PD)))
HALF,HALFD=67,55                                           # half a bar, 17152 for 17135 bytes, so those two begin 8 bytes late: 0.4 ms late, then 0.5 early; the dark ones 14080 for 14083
# ---------------------------------------------------- the opening and the end
k=np.median([bar(m,b+.25)[:19200] for b in range(1,7)],0); KICK=ins('kick',fade(sq(k[:16800]),0,1500))
u=np.arange(240)/240
def again(name,rows): y=k[:16800].copy(); y[:240]+=k[rows*4800:rows*4800+240]*(1-u); return ins(name,fade(sq(y),0,1500))
KICK2,KICK3=again('kick after a kick',1),again('kick, 2 after a kick',2)      # with the end of the one before, which it cuts off
KC=ins('kick and crash',fade(cut(m,0,.25,PB),0,200))
PH=226; op=np.median([bar(m,b,1) for b in (2,3,4,5)],0); kk=np.zeros(B+9600)
for q in range(4): kk[q*19200:][:16800]+=k[:16800]*np.r_[np.ones(15000),np.linspace(1,0,1800)]
HAT=ins('hats and bongo',fade(rs(np.r_[band(op-kk[:B],160)[:57600],np.zeros(4800)],PH)[:int(57600*PAL/PH/FS)],100,300))
z=band(bar(m,7+5.1/16,2.8/16),900)                         # from the swell of bar 7
def loopit(z,xf):                                          # the end runs over into the start; the bass is in step there, the rest is not
    k=np.arange(xf)/xf; n=len(z)-xf; y=z[:n].copy(); lo=band(z,None,170); hi=z-lo; y[:xf]=lo[:xf]*k+lo[n:]*(1-k)+hi[:xf]*np.sqrt(k)+hi[n:]*np.sqrt(1-k); return y
NO=ins('noise',rs(loopit(z[:len(z)//2*2],3000),PB),0)
PE=226; z=bar(m,121.5,2.4); lo=int(B); z=z[:lo+9600]; z=loopit(z,9600); END=ins('last chord',1.35*rs(z,PE),0)
# ---------------------------------------------------- the pads of the parts without drums, with their bass: loops
PP=240
def pad(name,b,n,f): 
    z=bar(rest,b,n)[3000:-1500]; per=FS/f; xf=int(round(round(9000/per)*per)); n=int((len(z)-xf)//per*per)+xf; y=loopit(z[:n],xf); lo=band(np.r_[y,y,y],None,170)[len(y):][:len(y)]; k=np.where((lo[:-1]<0)&(lo[1:]>=0))[0]; k=k[abs(y[k]).argmin()] if len(k) else 0      # it starts where the bass crosses zero
    return ins(name,1.25*rs(np.roll(y,-k),PP),0)      # 1.25: left and right are not in step
hz=lambda note:440*2**((note-69)/12)
AB=pad('pad B, thin',52,1,hz(35)); AD=pad('pad E flat, thin',54,1.3,hz(39)); FB=pad('pad B, full',60,1,hz(35)); FD=pad('pad E flat, full',58,1.6,hz(39))
# ---------------------------------------------------- the voice
e4=np.convolve(band(voice,300,5000)**2,np.ones(1200)/1200,'same')
VO=[]                                                      # sample, row in the 64 bars of voice, rows, period
def sing(a,b,per,parts):
    most=int((131070-256)/(PAL/per)*FS/ROW); r=a; left=parts
    while r<b:
        if b-r<=most: q=b
        else:                                              # the quietest row from which the rest still fits
            lo=max(r+1,b-most*(left-1)); hi=r+most; assert lo<=hi,(lo,hi); q=min(range(lo,hi+1),key=lambda j:e4[j*ROW-300:j*ROW+300].mean())
        i0,i1=r*ROW,q*ROW; pre=4800; z=np.r_[np.zeros(max(0,pre-i0)),voice[max(0,i0-pre):i1+4800]]; z=np.r_[z,np.zeros(max(0,i1+4800-len(voice)))]
        y=rs(z,per); c=int(round(pre*PAL/per/FS)); y=y[c:c+int((i1-i0)*PAL/per/FS)+(200 if q<b else 0)]
        if r==a: y=fade(y,60)
        if q==b: y=fade(y,0,300)
        VO.append((ins(f'voice {len(VO)+1}',y),r,q-r,per)); left-=1; r=q
sing(0,31*32+23,302,5); sing(31*32+23,47*32+20,285,3); sing(48*32+8,48*32+16*33,285,3)      # rows of voice.npy: bars 16-63, then 103.5-119
# ==================================================== the song
N=126*32; song_=[[[0,0,0,0] for _ in range(N)] for _ in range(4)]
top=max(abs(y).max() for _,y,_ in INS); VOL=[64*abs(y).max()/top for _,y,_ in INS]
def put(c,b,r,i=0,per=0,vol=None,at=0):                    # r: rows of 1/32
    k=int(round(b*32+r)); s=song_[c][k]
    if i: s[0],s[1]=per,i
    if at: s[2],s[3]=9,at
    if vol is not None:
        assert not at; s[2],s[3]=0xC,int(round(min(64,vol)))
both=lambda *a,**k:(put(2,*a,**k),put(3,*a,**k))
def band_(b,i,at=None,half=None,g=1.):                     # one bar of the band; at: the part for its first half, half: for its second
    p,h=(PD,HALFD) if i in (D1,D2X,D2Y) else (PB,HALF); both(b,0,i,p,at=at or 0)
    if at or half: both(b,16,i,p,at=half or h)
for b in range(8):                                         # the opening
    for r in ((0,4,8,12) if b==7 else (0,4,8,12,13,14,15) if b%2==0 else (0,4,8,12,14)):
        for c in (0,1): put(c,b,r*2,KC if b==0 and r==0 else KICK if r in (4,8,12) else KICK2 if b%2==0 and r or b%2 and r==0 else KICK3,PB)
    put(2,b,0,HAT,PH)
def fall(c,b,r,v):                                         # to nothing in a row and a half: slides on the ticks
    k=int(b*32+r); x=int(np.ceil(v/4)); song_[c][k][2:]=[0xA,min(15,x)]; song_[c][k+1][2:]=[0xA,min(15,x)]; song_[c][k+2][2:]=[0xC,0]
for c in (0,1): fall(c,7,27,43)
fall(2,7,27,19)
def dark(b0):
    for b in (b0,b0+2,b0+4,b0+6): band_(b,D1,at=D1C[1] if b==b0 else None)
    band_(b0+1,D2X); band_(b0+5,D2X); band_(b0+3,D2Y)
dark(8); band_(15,D2Y); both(15,16,M2Y,PB,at=M2A[2])
for p in (16,72):
    band_(p,D1,at=D1C[1]) if p==16 else band_(p,M1,at=M1C[1])
    for b in range(p,p+16):
        q=b%4; dk=p==16 and b<p+8
        if b!=p: 
            if q==0: band_(b,D1 if dk else M1,at=M1C[1] if b==p+8 else None)
            if q==1: band_(b,D2X if dk else M2X)
            if q==2: band_(b,BB)
            if q==3: band_(b,CS,half=CSA[2] if b==p+7 else CSA[1] if b!=p+15 else None)
    for b in range(p+16,p+32):
        q=b%4
        if q==0: band_(b,BB,at=BBC[1] if b in (p+16,p+24) else None)
        if q==1: band_(b,CS)
        if q==2: band_(b,M1)
        if q==3: band_(b,M2Y,half=M2A[1]) if b not in (p+23,p+31) else (band_(b,M2Y,half=M2A[1]),both(b,16,M2X,PB,at=M2B[2 if b==103 else 1]))
both(63,16,M2X,PB,at=M2B[2])
for b in range(64,72): band_(b,M1,at=M1C[1] if b==64 else None) if b%2==0 else band_(b,M2X if b%4==1 else M2Y,half=M2A[2] if b==71 else None)
def apart(s,ahead=0):                                      # where the left one starts in the loop, so that only the bass is the same as on the right
    y=INS[s-1][1]; f=np.fft.rfft(y); w=np.fft.rfftfreq(len(y),PP/PAL); c=np.fft.irfft(abs(np.where(w<150,f,0))**2,len(y)); a=np.arange(1,min(255,(len(y)-2)//256)+1); d=(a*256-int(ahead))%len(y)
    q=c[d]/c[0]-1e3*((d<len(y)*.2)|(d>len(y)*.8)); j=int(q.argmax()); print('apart',s,a[j],round(float(q[j]),2)); return int(a[j])
semi=lambda per,n:int(round(per/2**(n/12)))
for p,up,vs in ((48,0,((AB,AD),(FB,FD))),(104,1,((FB,FD),(AB,AD)))):
    for b in range(p,p+16):
        if b==63: continue
        i,j=vs[(b-p)//8]; q=b%4
        if q==3: continue
        s,n=((i,0),(i,2),(j,0))[q]; per=semi(PP,n+up)
        put(2,b,0,s,per); put(3,b,0,s,per,at=apart(s))
    for b in (p,p+8) if p==104 else (p,): s=vs[(b-p)//8][0]; per=semi(PP,up); put(3,b,0,KC,PB); put(3,b,8,s,per,at=apart(s,8*ROW/FS*PAL/per))
both(63,0,vol=0)
for i,r,n,per in VO:
    b=r/32; b=b+16 if b<48 else b+55.5
    for d in (0,56) if b<47.7 else (0,):
        for c in (0,1): put(c,b+d,0,i,per)
for c in (0,1): put(c,120,0,KC,PB)
put(2,120,0,END,PE); put(3,120,0,END,PE,at=40); both(124,0,vol=1); both(124,8,vol=0)        # its echo
# ---- noise where a channel is free: as loud as the song's own, row by row
hi=band(m,7000,9700); yn=INS[NO-1][1]; nl=np.sqrt((sosfiltfilt(butter(4,[7000,9700],'band',fs=PAL/PB,output='sos'),np.tile(yn,3))**2).mean())
def noise(c,a,e,g=1.3):
    first=True
    for k in range(int(a*32),int(e*32),2):
        z=hi[int(off(k/32)+k*ROW):][:2*ROW]; v=np.sqrt(np.percentile(np.square(z).reshape(-1,240).mean(1),40)); v=g*v/nl*VOL[NO-1]
        if first: put(c,k/32,0,NO,PB,vol=v); first=False
        elif v<1: put(c,k/32,0,vol=0); break
        else: put(c,k/32,0,vol=v)
noise(3,8/32,1.5); noise(3,6.4,7.84,2.); fall(3,7,27,30)
for c in (0,1): noise(c,120.25,121.5)
# ---- volumes: what has none gets its own by the instrument
pats,order=[],[]
def cell(p,i,e,x): return struct.pack('>HBB',(i&0xF0)<<8|p,(i&15)<<4|e,x)
lead=[[[0,0,0,0] for _ in range(64)] for _ in range(4)]; lead[0][0]=[0,0,0xF,1]; lead[0][58]=[0,0,0xF,3]; lead[1][0]=[0,0,0xF,138]
S=[lead[c]+song_[c] for c in range(4)]; assert len(S[0])%64==0,len(S[0])
for q in range(0,len(S[0]),64):
    b=b''.join(cell(*S[c][k]) for k in range(q,q+64) for c in range(4))
    if b not in pats: pats.append(b)
    order.append(pats.index(b))
out=bytearray(b'Bad Apple!!'.ljust(20,b'\0')); data=b''; assert len(INS)<=31 and len(order)<=128,(len(INS),len(order))
TXT=['','music: ZUN','Alstroemeria Records','feat. nomico']; tot={}
for j in range(31):
    if j<len(INS):
        n,y,l=INS[j]; w=np.clip(np.round(y*(126/abs(y).max())+rng.uniform(-.4,.4,len(y))),-127,127).astype(np.int8)
        if l is None: w[-2:]=0
        if n[:5]!='voice' and l is None: w[:2]=0            # where a sample without a loop rests when it is over
        assert len(w)<131072,n; data+=w.tobytes(); out+=n.encode().ljust(22,b'\0')[:22]+struct.pack('>HBBHH',len(w)//2,0,max(1,round(VOL[j])),(l or 0)//2,(len(w)-l)//2 if l is not None else 1); print(f'{j+1:2d} {n:24s} {len(w):6d} bytes  volume {VOL[j]:4.1f}'); g='voice' if n[:5]=='voice' else 'riff' if n[:4] in('riff','dark') else 'pads' if n[:3]=='pad' else 'opening and end'; tot[g]=tot.get(g,0)+len(w)
    else: out+=(TXT[j-len(INS)] if j-len(INS)<len(TXT) else '').encode().ljust(22,b'\0')+struct.pack('>HBBHH',0,0,0,0,1)
out+=bytes([len(order),127])+bytes(order).ljust(128,b'\0')+(b'M!K!' if len(pats)>64 else b'M.K.')+b''.join(pats)+data
open(sys.argv[1],'wb').write(out); print(len(out),'bytes,',len(pats),'patterns,',len(order),'positions,',len(INS),'samples;',tot,'; full scale is',round(top,2))
