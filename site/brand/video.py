#!/usr/bin/env python3
"""YouTube videos, 1920 x 1080: cover, title and a display lit by the music.
Run: python3 brand/video.py <folder with "Title.flac" and "Title.jpg"> <out folder> [Title ...] [--still]"""
import sys,os,json,subprocess,tempfile,base64,numpy as np
H=os.path.dirname(os.path.abspath(__file__)); PUB=H+'/../public/'
A='AD-6 SH-812 MDL4 LS-40 KL-27 VO-84 FX-1'; B='AD-6 SH-812 MDL4 LS-40 VO-84 FX-1'
C='AD-6 SH-812 MDL4 KL-27 VO-84 FX-1'   # page 2, techno
SONGS={'Desolate and slow':(75,A),'Restless and melancholic':(85,A),'Dark and hypnotic':(90,A),'Mournful and drifting':(80,A),'Cold and vast':(100,A),'Weightless and pulsing':(108,A),'Deep and brooding':(110,B),'Fragile and uneasy':(108,B),
 'Rolling sixteenths':(130,C),'Pumping reese':(126,C),'Acid grinder':(130,C),'Octave engine':(128,'AD-6 SH-812 LS-40 KL-27 VO-84 FX-1'),'Sub and iron':(124,C),'Dirty half step':(130,C),'Growling triplets':(128,C),'Full machine':(130,A)}
FPS=30; X,Y,N,SW,SEG,SH=944,500,42,20,14,20   # display: left, top, bars, slot width, segments, segment height
def b64(f): return base64.b64encode(open(f,'rb').read()).decode()
def page(cover,title,bpm,ms,on):
    segs=''.join(f'<i style="left:{X+i*SW+3}px;top:{Y+j*SH+3}px;width:{SW-6}px;height:{SH-6}px"></i>' for i in range(N) for j in range(SEG))
    seg='background:#ffac26;box-shadow:0 0 7px #ff8a1a99' if on else 'background:#2b1c0e'
    return f'''<style>@font-face{{font-family:Skylt;src:url(data:font/woff2;base64,{b64(PUB+'f/syncopate.woff2')})}}@font-face{{font-family:Barlow;src:url(data:font/woff2;base64,{b64(PUB+'f/barlow-600.woff2')})}}
body{{margin:0;width:1920px;height:1080px;overflow:hidden;background:url(data:image/webp;base64,{b64(PUB+'i/t/mdl4.webp')}) 0 0/512px;color:#efe8da;position:relative}}
.v{{position:absolute;inset:0;background:radial-gradient(90% 100% at 35% 30%,#0000,#0009)}}
.c{{position:absolute;left:100px;top:160px;width:760px;height:760px;border-radius:8px;background:url(data:image/jpeg;base64,{b64(cover)}) 0 0/100%;box-shadow:0 0 0 2px #000,0 30px 70px #000b}}
.h{{position:absolute;left:{X}px;top:166px;display:flex;align-items:center;gap:22px;font:27px Skylt}}.h svg{{height:62px;filter:drop-shadow(0 0 3px #ff8a1a99) drop-shadow(0 0 9px #ff8a1acc)}}
.t{{position:absolute;left:{X}px;bottom:694px;width:900px;font:54px/1.12 Skylt;text-wrap:balance}}.b{{position:absolute;left:{X}px;top:404px;font:36px Barlow;opacity:.75}}
.d{{position:absolute;left:{X-16}px;top:{Y-16}px;width:{N*SW+32}px;height:{SEG*SH+32}px;background:#120b06;border-radius:6px;box-shadow:inset 0 3px 12px #000,0 0 0 2px #000,0 2px 0 2px #fff2}}
i{{position:absolute;border-radius:2px;{seg}}}
.m{{position:absolute;left:{X}px;top:846px;font:18px Skylt;display:flex;gap:24px;opacity:.85}}.u{{position:absolute;left:{X}px;top:890px;font:28px Barlow;color:#ffac26}}</style>
<div class="v"></div><div class="c"></div><div class="h">{open(H+'/logo.svg').read()}ijoli instruments</div><div class="t">{title}</div><div class="b">{bpm} BPM</div><div class="d"></div>{segs}<div class="m">{''.join(f'<span>{m}</span>' for m in ms.split())}</div><div class="u">instruments.ijoli.se</div>'''
def shots(src,t):
    d=tempfile.mkdtemp(); bpm,ms=SONGS[t]
    for n in (0,1): open(f'{d}/{n}.html','w').write(page(f'{src}/{t}.jpg',t,bpm,ms,n))
    js="const {chromium}=require('playwright');(async()=>{const b=await chromium.launch();for(const n of [0,1]){const p=await b.newPage({viewport:{width:1920,height:1080}});await p.goto('file://'+process.argv[1]+'/'+n+'.html');await p.evaluate(()=>document.fonts.ready);await p.waitForTimeout(300);await p.screenshot({path:process.argv[1]+'/'+n+'.png'})}await b.close()})()"
    subprocess.run(['node','-e',js,d],check=True)
    from PIL import Image
    return [np.array(Image.open(f'{d}/{n}.png').convert('RGB')) for n in (0,1)]
def levels(f):
    x=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',f,'-ac','1','-ar','48000','-f','f32le','-'],capture_output=True).stdout,'f4')
    n=int(len(x)/48000*FPS); W=4096; pad=np.pad(x,(W//2,W)); w=np.hanning(W); fr=np.fft.rfftfreq(W,1/48000)
    e=np.geomspace(32,6000,N+1); c=np.sqrt(e[1:]*e[:-1]); out=np.zeros((n,N))
    for k in range(n):
        s=np.abs(np.fft.rfft(pad[k*48000//FPS:][:W]*w)); lo=np.interp(c,fr,s)
        out[k]=[max(lo[i],s[(fr>=e[i])&(fr<e[i+1])].max(initial=0)) for i in range(N)]
    db=20*np.log10(out+1e-6)+4.8*np.log2(c/100); top=np.percentile(db,99.7); v=np.clip((db-top+40)/40,0,1)
    for k in range(1,n): v[k]=np.maximum(v[k],v[k-1]-.045)          # falls slowly, like an old meter
    return v,len(x)/48000
def draw(off,on,v):
    f=off.copy()
    for i,h in enumerate(np.round(v*SEG).astype(int)):
        if h: y=Y+(SEG-h)*SH; x=X+i*SW; f[y:Y+SEG*SH,x:x+SW]=on[y:Y+SEG*SH,x:x+SW]
    return f
def one(src,out,t,still):
    off,on=shots(src,t); v,d=levels(f'{src}/{t}.flac')
    if still:
        from PIL import Image; Image.fromarray(draw(off,on,v[int(len(v)*.55)])).save(f'{out}/{t}.png'); return
    p=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','1920x1080','-r',str(FPS),'-i','-','-i',f'{src}/{t}.flac','-map','0:v','-map','1:a','-vf','scale=out_color_matrix=bt709:out_range=tv','-c:v','libx264','-preset','slow','-crf','21.5','-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-g','300','-c:a','aac','-b:a','320k','-movflags','+faststart','-metadata',f'title={t}','-metadata','artist=ijoli instruments',f'{out}/{t}.mp4'],stdin=subprocess.PIPE)
    for r in v: p.stdin.write(draw(off,on,r).tobytes())
    p.stdin.close(); assert p.wait()==0; print(t,round(d,1),flush=True)
if __name__=='__main__':
    a=[x for x in sys.argv[1:] if x!='--still']; os.makedirs(a[1],exist_ok=True)
    for t in a[2:] or SONGS: one(a[0],a[1],t,'--still' in sys.argv)
