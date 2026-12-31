"""checks.py [MOD]: clicks (what cuts and volume steps add over 1.5 kHz, against what else sounds there), and where the beats fall"""
import struct,sys; from grid import *
import cmp
d=open(sys.argv[1] if len(sys.argv)>1 else '../../build/badapple.mod','rb').read(); S=[];o=20
for i in range(31): n,l,f,v,ls,ll=struct.unpack('>22sHBBHH',d[o:o+30]); S.append([n.rstrip(b'\0').decode(),l*2,v,ls*2,ll*2]); o+=30
N=d[950]; od=d[952:1080]; at=1084+1024*(max(od[:N])+1)
for s in S: s.append(np.frombuffer(d[at:at+s[1]],np.int8).astype(np.float32)); at+=s[1]
assert at==len(d); ticks=[]; sp=6
for r in range(N*64):
    q=d[1084+1024*od[r//64]+16*(r%64):][:16]
    for c in range(4):
        if q[4*c+2]&15==15 and 0<q[4*c+3]<32: sp=q[4*c+3]
    ticks+=[(r,t) for t in range(sp)]
print('ticks',len(ticks),'=',round(len(ticks)*2.5/138,4),'s; the first beat',ticks.index((64,0))*2.5/138)
F=132; X=(len(ticks)+1)*TICK; hard=np.zeros((4,X),np.float32); jump=np.zeros_like(hard); EV=[]
for c in range(4):
    cur=None; vol=per=0; pos=0.; end=False
    def seg(n):
        k=(pos+np.arange(n)*(3546895/per/FS)).astype(int); s=cur; m=len(s[5])
        return (s[5][np.where(k<m,k,s[3]+(k-s[3])%s[4])] if s[4]>2 else np.where(k<m,s[5][np.minimum(k,m-1)],0))*vol
    for t,(r,u) in enumerate(ticks):
        i0=t*TICK; q=d[1084+1024*od[r//64]+16*(r%64)+4*c:][:4]; a,b=struct.unpack('>HH',q); i=(a>>12<<4)|b>>12; e=b>>8&15; x=b&255
        if u==0:
            old=seg(F) if cur else np.zeros(F); w=cur[0] if cur else '-'; nv=S[i-1][2] if i else vol
            if e==12: nv=min(x,64)
            new=bool(i and a&4095)
            if new or nv!=vol:
                vol=nv
                if new: cur=S[i-1]; per=a&4095; pos=x*256. if e==9 else 0.; assert pos<cur[1],(r,c,cur[0])
                z=seg(F); jump[c,i0:i0+F]+=(old[:30].mean()-z[:30].mean())*np.linspace(1,0,F); EV.append((c,i0,w,cur[0] if new else 'volume'))
        elif e==10 and cur: vol=max(0,min(64,vol+(x>>4 or -(x&15))))
        if cur: hard[c,i0:i0+TICK]=seg(TICK); pos+=TICK*3546895/per/FS
hp=lambda z:band(z,1500); H=[hp((hard+jump)[[0,3]].sum(0)),hp((hard+jump)[[1,2]].sum(0))]; J=[hp(j) for j in jump]; rms=lambda z:np.sqrt((z**2).mean()+1); out=[]
for c,i,w,n in EV: a=slice(max(0,i-20),i+110); k=rms(J[c][a]); out.append((20*np.log10(k/rms(H[0 if c in(0,3) else 1][a])),k,(i-60800)/B,c,w,n))
bad=sorted((o for o in out if o[0]>-6 and o[1]>25),reverse=True); print(len(out),'changes; clicks over -6 dB:',len(bad)); [print('  %5.1f dB  %6.0f  bar %7.2f  channel %d  %s -> %s'%o) for o in bad[:20]]
# ---- the hits: where each beat of the module lies against the same beat of the song
from scipy.signal import correlate
m=song().mean(1); M=cmp.M; r=[]
for q in [*np.arange(0,48,.25),*range(48,63,3),*np.arange(63.5,104,.25),*range(104,120,3)]:
    drums=q<48 or 63<q<104; n=.25 if drums else 3; lo,hi=(60,2500) if drums else (300,5000)
    a=band(cmp.bar(m,q,n),lo,hi); w=band(M[cmp.at(q)-1200:cmp.at(q)+int(n*B)+1200],lo,hi); c=correlate(w,a,'valid'); e=np.sqrt(correlate(w*w,np.ones(len(a)),'valid')*(a@a)); i=int((c/e).argmax()); r.append((q,(i-1200)/FS*1000,(c/e)[i]))
r=np.array(r); k=r[r[:,2]>.6]; print('against the song 0.7 ms later (what the player needs to start a note):',f'{len(k)} of {len(r)} beats (without drums: 3 bars of singing) alike enough to measure, over .6; off by at most {abs(k[:,1]).max():.2f} ms, mean {k[:,1].mean():+.3f} ms; by 20 bars',' '.join(f'{k[(k[:,0]>=a)&(k[:,0]<a+20),1].mean():+.2f}' for a in range(0,120,20) if ((k[:,0]>=a)&(k[:,0]<a+20)).any())); print('  the worst:',' '.join(f'{b:g}: {v:+.2f}' for b,v,_ in sorted(k,key=lambda o:-abs(o[1]))[:6]))
