import sys,numpy as np
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
FS=44160;B=76800;R=4800;NN='C C# D D# E F F# G G# A A# B'.split(); nm=lambda m:f'{NN[m%12]}{m//12-1}'
def cq(z,lo=33,hi=100,step=.5,cyc=24,hop=1200,wmax=9600):
    ms=np.arange(lo,hi,step); n=len(z)//hop; P=np.pad(z,(20000,20000)); out=np.zeros((len(ms),n))
    for i,m in enumerate(ms):
        f=440*2**((m-69)/12); W=int(min(cyc*FS/f,wmax)); w=np.hanning(W)*np.exp(-2j*np.pi*f*np.arange(W)/FS)*2/W
        out[i]=abs(np.lib.stride_tricks.sliding_window_view(P,W)[20000+np.arange(n)*hop+hop//2-W//2]@w)
    return ms,out
def page(fn,rows,lo=33,hi=100,rng=38,w=20,h=5.2,**k):
    fig,ax=plt.subplots(len(rows),1,figsize=(w,h*len(rows)))
    for a,(name,z) in zip(np.atleast_1d(ax),rows):
        ms,o=cq(z,lo,hi,**k); L=20*np.log10(o+1e-5)+np.linspace(0,14,len(ms))[:,None]; v=np.percentile(L,99.7)
        a.imshow(L,origin='lower',aspect='auto',cmap='magma',vmax=v,vmin=v-rng,extent=[0,len(z)/R,lo,hi],interpolation='nearest')
        a.set_yticks(np.arange(lo,hi,2)+.25); a.set_yticklabels([nm(m) for m in range(lo,hi,2)],fontsize=7); a.set_xticks(range(0,int(len(z)/R)+1,4)); a.grid(alpha=.25); a.set_title(name)
    plt.tight_layout(); plt.savefig(fn,dpi=62); plt.close()
