#!/usr/bin/env python3
# Finishes the page 2 songs. tekno_master.py <folder with 1.wav …> <folder with tech-N.png> <out folder>: FLAC + JPG per title (-10.5 LUFS, SoundCloud and video), MP3 (-16 LUFS like the other songs) and peaks.json for the site. Run from the repo root.
import sys,subprocess as sp,json,numpy as np
from concurrent.futures import ThreadPoolExecutor
SONGS={1:'Rolling sixteenths',2:'Pumping reese',3:'Acid grinder',5:'Octave engine',6:'Sub and iron',7:'Dirty half step',9:'Growling triplets',10:'Full machine'}
def lufs(f):
    e=sp.run(['ffmpeg','-nostats','-i',f,'-af','ebur128=peak=true','-f','null','-'],capture_output=True,text=True).stderr.split('Summary')[1]; g=lambda k:float(e.split(k)[1].split()[0]); return g('I:'),g('Peak:')
def dur(f): return float(sp.run(['ffprobe','-v','error','-show_entries','format=duration','-of','csv=p=0',f],capture_output=True,text=True).stdout)
def go(k):
    n,t=k; a,b,out=sys.argv[1:4]; w=f'{a}/{n}.wav'; f=f'{out}/{t}.flac'; d=dur(w); g=0
    for _ in range(5):
        sp.run(['ffmpeg','-v','error','-y','-i',w,'-af',f'highpass=f=28,lowshelf=f=55:g=-1.5,highshelf=f=4500:g=4,volume={g:.2f}dB,alimiter=limit=0.84:level=false:attack=4:release=80,afade=t=out:st={d-4:.2f}:d=4','-ar','48000','-sample_fmt','s32',f],check=True); i,p=lufs(f)
        if abs(i+10.5)<.15: break
        g+=-10.5-i
    sp.run(['ffmpeg','-v','error','-y','-i',f'{b}/tech-{n}.png','-q:v','2',f'{out}/{t}.jpg'],check=True)
    m=f'site/public/audio/tech-{n}.mp3'; sp.run(['ffmpeg','-v','error','-y','-i',f,'-af',f'volume={-16-i:.2f}dB','-map_metadata','-1','-b:a','160k',m],check=True)
    x=np.frombuffer(sp.run(['ffmpeg','-v','error','-i',m,'-ac','1','-ar','22050','-f','f32le','-'],capture_output=True).stdout,'f4'); r=np.array([np.sqrt((q**2).mean()) for q in np.array_split(x,120)]); h=''.join('%x'%max(1,round(v/r.max()*15)) for v in r)
    return f'tech-{n}',round(dur(m),1),h,f'{t}: {i:.1f} LUFS, peak {p:.1f}, {d:.1f} s; mp3 {lufs(m)}'
with ThreadPoolExecutor(4) as e: R=list(e.map(go,SONGS.items()))
P=json.load(open('site/peaks.json')); old=type(P['seven'][0])
for k,d,h,l in R: P[k]=[old(round(d)) if old is int else d,h]; print(l)
json.dump(P,open('site/peaks.json','w'))
