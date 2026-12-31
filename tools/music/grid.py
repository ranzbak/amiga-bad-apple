"""The song on an exact grid: 138 beats a minute; a bar is B samples of FS, a tracker row (a 32nd) 2400, a tick 800."""
import os,subprocess,numpy as np
from scipy.signal import butter,sosfiltfilt,resample_poly
FS=44160; B=76800; ROW=2400; TICK=800
HOME=os.path.expanduser('~/.cache/badapple/'); TMP=HOME+'music/'; os.makedirs(TMP,exist_ok=True)
O=60577                                                     # the first beat, 1.3718 s into the film
# where the drums hit against that, measured (kicks.py): the recording has three small jumps
JUMP=[(0,0),(16,-320),(72,256),(103.7,1087)]
def off(b): return O+[j for a,j in JUMP if b>=a-1e-6][-1]
def song():
    f=TMP+'song.npy'
    if not os.path.exists(f):
        raw=subprocess.run(['ffmpeg','-v','error','-i',HOME+'film.mp4','-vn','-ac','2','-ar','44100','-f','f32le','-'],capture_output=True,check=True).stdout
        np.save(f,resample_poly(np.frombuffer(raw,'<f4').reshape(-1,2),736,735,axis=0).astype(np.float32))
    return np.load(f)
def bar(g,b,n=1,pre=0,post=0): i=int(round(off(b)+b*B)); return g[i-pre:i+int(round(n*B))+post]
def band(z,lo=None,hi=None,o=4): return sosfiltfilt(butter(o,[lo,hi] if lo and hi else lo or hi,'band' if lo and hi else 'high' if lo else 'low',fs=FS,output='sos'),z,axis=0)
db=lambda a: 20*np.log10(np.sqrt(np.mean(np.square(a)))+1e-9)
