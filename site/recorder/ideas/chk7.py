import numpy as np,sys,json
from scipy.io import wavfile
from scipy.signal import find_peaks
from multiprocessing import Pool
import clips7; from tune import aw
O=clips7.go()
def one(a):
    m,n=a; s=O[m][n-1]
    try: sr,x=wavfile.read(f'k/{m}-{n}.wav')
    except Exception: return m,n,s.title,None
    x=x.astype(float).mean(1)/2**31; e=int(s.beats*60/s.bpm*sr); y=x[:e]; w=sr//2
    R=20*np.log10(np.array([np.sqrt((y[i:i+w]**2).mean()) for i in range(0,len(y)-w,w)])+1e-7); sil=run=0
    for v in R: run=run+1 if v<R.max()-34 else 0; sil=max(sil,run)
    F=np.abs(np.fft.rfft(y*np.hanning(len(y))))**2; f=np.fft.rfftfreq(len(y),1/sr); bd=[round(10*np.log10(F[(f>=a)&(f<b)].sum()/F.sum()+1e-9)) for a,b in((20,60),(60,120),(120,300),(300,1000),(1000,4000),(4000,16000))]
    pcs={(s.t+p)%12 for p in(0,2,3,5,7,8,10)}|{(s.t+p)%12 for _,_,c in s.ch for p in clips7.C[c][1]}; ok=tot=0
    if m in('SH-812','mdl4','LS-40','KL-27'):
        N=1<<17
        for i in range(0,len(y)-N,N//2):
            G=np.abs(np.fft.rfft(y[i:i+N]*np.hanning(N))); g=np.fft.rfftfreq(N,1/sr); G*=aw(np.maximum(g,1)); G[(g<60)|(g>1500)]=0
            pk,_=find_peaks(G,height=G.max()*.05,distance=13)
            for q,p in zip(g[pk],G[pk]**2):
                k=69+12*np.log2(q/440); tot+=p; hit=abs(k-round(k))<.3 and round(k)%12 in pcs
                for h in(3,5,7): u=69+12*np.log2(q/h/440); hit=hit or(abs(u-round(u))<.12 and round(u)%12 in pcs)
                ok+=p*hit
    return m,n,s.title,(round(ok/tot,2) if tot else 1,sil/2,bd,round(float(np.max(R)-np.median(R))),round(20*np.log10(np.abs(x).max()+1e-9)),round(len(x)/sr,1))
if __name__=='__main__':
    ms=sys.argv[1:]; r=Pool(4).map(one,[(m,n) for m in ms for n in range(1,len(O[m])+1)])
    json.dump(r,open('chk7.json','w'))
    for m,n,t,v in r:
        if v is None: print(m,n,t,'SAKNAS'); continue
        a,sil,bd,cr,pk,d=v; low=10*np.log10(10**(bd[0]/10)+10**(bd[1]/10)); hi=max(bd[4],bd[5])
        fl=[('TON' if a<.75 else ''),('TYST' if sil>=2 and m not in('VO-84','FX-1') else ''),('BAS' if low>-1.2 and m!='AD-6' or low>-.8 else ''),('LJUS' if hi>-7 else ''),('OJÄMN' if cr>12 else '')]
        if any(fl): print(m,n,t,' '.join(x for x in fl if x),a,sil,bd,cr,d)
