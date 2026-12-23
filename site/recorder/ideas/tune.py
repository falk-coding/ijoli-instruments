# Hur stor del av det hörbara ligger på rätt tonhöjd? A-vägt. Rent = grundtonens deltoner eller tonklass 0/3/7/10/2 inom 18 cent.
import numpy as np,sys,re
from scipy.io import wavfile
from scipy.signal import find_peaks
from multiprocessing import Pool
def aw(f): f=f*f; return (12194**2*f*f)/((f+20.6**2)*np.sqrt((f+107.7**2)*(f+737.9**2))*(f+12194**2))
def one(a):
    k,i,n=a; sr,x=wavfile.read(f'p/{k}{i:02}.wav'); m=x.astype(float).mean(1); m/=np.abs(m).max()+1e-9
    seg=m[sr*3:sr*9] if k in('ls','mdl4') else m[int(.15*sr):int(2.6*sr)]
    f0=110. if ('Bass' in n or 'Sub' in n) or k in('ls','mdl4') else 220.
    N=1<<19; F=np.abs(np.fft.rfft(seg*np.hanning(len(seg)),N)); f=np.fft.rfftfreq(N,1/sr); F=F*aw(np.maximum(f,1)); s=(f>50)&(f<5000); F=np.where(s,F,0)
    pk,_=find_peaks(F,height=F.max()*.03,distance=int(6/(sr/N))); fp=f[pk]; e=F[pk]**2; tot=e.sum(); ok=0; root=0; bad={}
    for q,w in zip(fp,e):
        h=q/f0; c=1200*np.log2(q/f0); st=round(c/100); d=c-100*st; har=abs(1200*np.log2(h/max(1,round(h))))<18 if h>.9 else False
        if har and round(h) in(1,2,3,4,6,8,12,16): root+=w
        if har or (abs(d)<18 and st%12 in(0,3,7)): ok+=w
        else: b=(st%12,int(round(d/10)*10)); bad[b]=bad.get(b,0)+w
    cen=(f*F**2).sum()/(F**2).sum(); fl=np.exp(np.log(F[s]**2+1e-12).mean())/(F[s]**2).mean()
    top=sorted(bad.items(),key=lambda t:-t[1])[:3]
    return k,n,ok/tot,root/tot,cen,' '.join(f'{a}{b:+d}c:{w/tot:.2f}' for (a,b),w in top)
if __name__=='__main__':
    J=[(k,i,n) for k in('ls','mdl4','kl','sh') for i,n in enumerate(open(k+'.lst').read().split('\n')) if n]
    R=Pool(4).map(one,J)
    for k in('ls','mdl4','kl','sh'):
        print('==',k)
        for r in sorted((r for r in R if r[0]==k),key=lambda r:-r[2]): print(f'{r[2]:.2f} rot {r[3]:.2f} ljus {r[4]:5.0f} {r[1]:28} {r[5]}')
