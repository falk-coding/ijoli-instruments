# Maskinernas lack som sömlösa plattor: public/i/t/*.webp. Körs bara om en färg eller ett material ändras (kräver numpy, scipy, pillow).
import numpy as np
from scipy.ndimage import gaussian_filter as G
from scipy.spatial import cKDTree
from PIL import Image
import os
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'public/i/t/'); r=np.random.default_rng(4); N=768
def n(s,sx=None): z=G(r.standard_normal((N,N)),(s,sx or s),mode='wrap'); return z/z.std()
def lit(h,k):   # ljus uppifrån vänster
    gy=(np.roll(h,-1,0)-np.roll(h,1,0))/2; gx=(np.roll(h,-1,1)-np.roll(h,1,1))/2; l=np.clip((gx+gy*1.2)*k,-1,1); return l-l.mean()
def save(name,hexc,light,amt,mul=1.):
    c=np.array([int(hexc[i:i+2],16) for i in (1,3,5)],float); g=1+.012*r.standard_normal((N,N))
    a=c[None,None]*(g*mul)[...,None]+(light*amt)[...,None]; Image.fromarray(np.clip(a,0,255).astype('uint8')).save(OUT+name+'.webp',quality=62,method=6)
def hammer(): return lit(np.tanh(n(5.5)*1.4)+.4*n(2.5),2.2)
save('ad-6','#939c99',hammer(),17); save('sh-812','#4b4843',lit(n(1.6),1),9); save('mdl4','#2b2421',lit(-np.abs(n(3.2))*1.3+.3*n(1.6),1.3),17)
save('kl-27','#3a4a43',hammer(),13); save('vo-84','#6c3225',hammer(),14); save('fx-1','#3b4651',hammer(),13)
# LS-40: krackelerad emalj, svaga sprickor så att texten går att läsa
p=r.uniform(0,N,(90,2)); p=np.concatenate([p+[i*N,j*N] for i in(-1,0,1) for j in(-1,0,1)]); yy,xx=np.mgrid[0:N,0:N]
d=cKDTree(p).query(np.stack([yy+9*n(18),xx+9*n(18)],-1).reshape(-1,2),k=2)[0]; e=(d[:,1]-d[:,0]).reshape(N,N)
save('ls-40','#c9bd98',lit(n(30),6),5,1-.2*np.exp(-(e/1.2)**2))
