import numpy as np,json,os,sys
from scipy.io import wavfile
from scipy.signal import butter,sosfilt
from multiprocessing import Pool
import comp5
Ts={}; e=comp5.W.end; comp5.W.end=lambda s:Ts.__setitem__(s.n,s); comp5.go()
# band och mål (dB RMS i de fönster där ljudet spelar), jämfört med kickens 30-200 Hz
G=dict(bed=(200,2000,-17),pad=(200,2000,-8),choir=(200,2000,-17),stab=(200,3000,-6),poly=(200,3000,-7),bass=(30,300,-8),hat=(4000,14000,-13),snare=(150,8000,-8),perc=(100,8000,-9),voice=(300,3000,-10),kick=(30,200,0))
def one(n):
    t=Ts[n]; L=[l for l in open(f's5/{n}.log') if ' loud ' in l]; R=[]; B={}
    for k,r in enumerate(t.roles):
        sr,x=wavfile.read(f's5/st{n}-{k}.wav'); m=x.astype(float).mean(1); m*=10**(float(L[k].split(' peak ')[1])/20)/(np.abs(m).max()+1e-9)
        f=lambda a,b:sosfilt(butter(3,[a,b],'band',fs=sr,output='sos'),m); w=sr//4
        pw=lambda y:np.array([(y[i:i+w]**2).mean() for i in range(0,len(y)-w,w)])
        a,b,_=G[r]; p=pw(f(a,b)); R.append(10*np.log10(p[p>p.max()*.1].mean())); B[k]=(pw(f(400,3000)),r)
    ref=R[t.roles.index('kick')]; d={str(k):round(G[r][2]-(R[k]-ref),1) for k,r in enumerate(t.roles)}
    V=[p for p,r in B.values() if r=='voice'][0]; O=sum(p for p,r in B.values() if r!='voice'); on=V>V.max()*.1; vm=10*np.log10(V[on]/O[on]).mean()
    d[str(t.roles.index('voice'))]=round(-3-vm,1)
    sr,x=wavfile.read(f's5/{n}.wav'); m=x.astype(float).mean(1); s=m[int(len(m)*.72):int(len(m)*.88)]; F=np.abs(np.fft.rfft(s*np.hanning(len(s))))**2; f=np.fft.rfftfreq(len(s),1/sr)
    bd=[round(10*np.log10(F[(f>=a)&(f<c)].sum()/F.sum())) for a,c in((20,60),(60,120),(120,300),(300,1000),(1000,4000),(4000,16000))]
    return n,d,round(vm,1),bd
if __name__=='__main__':
    A=json.load(open('adj5.json')) if os.path.exists('adj5.json') else {}
    for n,d,vm,bd in Pool(4).map(one,range(1,11)):
        print(n,'röst mot resten',vm,'band',bd,'kvar',max(abs(v) for v in d.values()))
        a=A.setdefault(str(n),{})
        for k,v in d.items(): a[k]=round(a.get(k,0)+v,1)
    if 'w' in sys.argv: json.dump(A,open('adj5.json','w'))
