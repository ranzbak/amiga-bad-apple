"""notes.py: half tone by half tone, a 16th at a time: how alike song and module are over time, how far off the level is, and what is missing"""
from see import *; from cmp import *
print('bars      likeness, level off (mean abs dB), missing (over 8 dB too quiet), extra (over 8 dB too loud); by thirds of the range')
for b in range(0,124,4):
    x,y=(cq(z,33,105,1,hop=2400,wmax=4800)[1] for z in (bar(m,b,4),mbar(b,4))); f=np.percentile(x,99.5,axis=1)[:,None]*10**(-30/20)+3e-4; X,Y=20*np.log10(x+f),20*np.log10(y+f); d=Y-X; out=[]
    for u,v in ((0,24),(24,48),(48,72)): a,c=X[u:v].ravel(),Y[u:v].ravel(); on=(x>4*f)[u:v]; q=d[u:v][on]; out.append(f'{np.corrcoef(a,c)[0,1]:.2f} {abs(q).mean():4.1f} {np.mean(q<-8):4.0%} {np.mean(d[u:v][(y>4*f)[u:v]]>8):4.0%}')
    print(f'{b:3d}-{b+3:3d}  ','  |  '.join(out))
