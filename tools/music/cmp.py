"""cmp.py: the module (build/badapple.raw, by render) beside the song, bar on bar: levels by band, what is too quiet; writes mod.npy"""
import sys; from grid import *
RAW=sys.argv[1] if len(sys.argv)>1 else '../../build/badapple.raw'
y=np.fromfile(RAW,'<i2').astype(np.float32).reshape(-1,2)/32768; y=resample_poly(y,23,25,axis=0).astype(np.float32)
at=lambda b:60831+int(round(b*B))     # 31: Paula starts a note 0.7 ms after its tick
g=song(); m=g.mean(1); M=y.mean(1)
gain=np.sqrt(np.mean(m[60577:60577+120*B]**2)/np.mean(M[60831:60831+120*B]**2)); M*=gain; np.save(TMP+'mod.npy',M); np.save(TMP+'mod2.npy',y*gain)
mbar=lambda b,n=1:M[at(b):at(b)+int(n*B)]
if __name__=='__main__':
    ed=[30,90,150,250,400,650,1000,1600,2500,4000,6300,9000,14000]; print(f'gain {gain:.2f}   dB off (module less song) by band'); print(' '*9+' '.join(f'{e:5d}' for e in ed[:-1])); f=None; tot=[]
    for b in range(0,124,2):
        E=[]
        for z in (bar(m,b,2),mbar(b,2)): q=abs(np.fft.rfft(z*np.hanning(len(z))))**2; f=np.arange(len(q))*FS/len(z); E.append([q[(f>=u)&(f<w)].sum()+1e-3 for u,w in zip(ed,ed[1:])])
        d=10*np.log10(np.array(E[1])/np.array(E[0])); tot.append(d); print(f'{b:3d}-{b+1:3d}  ',' '.join(f'{v:5.1f}' for v in d))
    print('mean abs ',' '.join(f'{v:5.1f}' for v in np.abs(tot).mean(0)))
    V=np.load(TMP+'voice.npy'); print('how loud the voice is, song and module (1: as taken out), by 4 bars, and the alikeness of module and voice, 300-5000 Hz')
    for k in range(0,64,4):
        b=k+16 if k<48 else k+56; k+=.5*(k>=48); v,x,z=(band(q,300,5000) for q in (V[int(k*B):int((k+4)*B)],bar(m,b,4),mbar(b,4))); print(f'{b}: {v@x/(v@v):.2f} {v@z/(v@v):.2f} ({v@z/np.sqrt((v@v)*(z@z)):.2f}, song {v@x/np.sqrt((v@v)*(x@x)):.2f})',end='  ')
    print()
