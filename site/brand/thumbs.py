#!/usr/bin/env python3
"""YouTube thumbnails (1920x1080): one machine per song, close up, with a title that reads at stamp size.
python3 brand/thumbs.py <folder with panel pictures, "<first word of title>.png"> <out folder>. The lower right corner is left empty: YouTube puts the length there."""
import sys,os,subprocess,base64
H=os.path.dirname(os.path.abspath(__file__)); P=os.path.join(H,'..','public')
b=lambda f:base64.b64encode(open(f,'rb').read()).decode()
# title in lines, focus point in the panel (0-1), width of the panel in px, tilt
T={'Desolate and slow':(['DESOLATE','AND SLOW'],.84,.36,2500,-5),'Restless and melancholic':(['RESTLESS AND','MELANCHOLIC'],.79,.34,2700,6),
'Dark and hypnotic':(['DARK AND','HYPNOTIC'],.39,.79,3200,-6),'Mournful and drifting':(['MOURNFUL','AND DRIFTING'],.84,.36,2700,5),
'Cold and vast':(['COLD','AND VAST'],.82,.46,2500,6),'Weightless and pulsing':(['WEIGHTLESS','AND PULSING'],.42,.86,3400,-7),
'Deep and brooding':(['DEEP AND','BROODING'],.24,.42,2500,-5),'Fragile and uneasy':(['FRAGILE','AND UNEASY'],.17,.74,3000,5),
# page 2, techno
'Rolling sixteenths':(['ROLLING','SIXTEENTHS'],.45,.79,2900,7),'Pumping reese':(['PUMPING','REESE'],.66,.78,3300,-6),'Acid grinder':(['ACID','GRINDER'],.45,.38,4600,-9),
'Octave engine':(['OCTAVE','ENGINE'],.30,.42,2900,-6),'Sub and iron':(['SUB AND','IRON'],.17,.42,3200,6),'Dirty half step':(['DIRTY','HALF STEP'],.24,.66,3000,9),
'Growling triplets':(['GROWLING','TRIPLETS'],.42,.56,3000,-7),'Full machine':(['FULL','MACHINE'],.55,.45,1750,-8)}
def page(src,t):
    L,x,y,w,a=T[t]; cx,cy=1400,470
    return f'''<style>@font-face{{font-family:S;src:url(data:font/woff2;base64,{b(P+"/f/syncopate.woff2")})}}
body{{margin:0;width:1920px;height:1080px;overflow:hidden;background:#0e0b0a;position:relative}}
.p{{position:absolute;left:{cx}px;top:{cy}px;transform-origin:0 0;transform:perspective(2600px) rotateY(-14deg) rotateZ({a}deg)}} .p img{{width:{w}px;display:block;transform:translate({-x*100}%,{-y*100}%);filter:contrast(1.08) saturate(1.15) brightness(1.08)}}
.d{{position:absolute;inset:0;background:linear-gradient(90deg,#0e0b0a 0,#0e0b0af5 30%,#0e0b0ab0 48%,#0e0b0a30 66%,#0e0b0a00 78%),radial-gradient(1300px 900px at 1400px 460px,#0000 45%,#0e0b0acc 100%)}}
.i{{position:absolute;left:96px;top:92px}}.i svg{{height:120px;filter:drop-shadow(0 0 4px #ff8a1a99) drop-shadow(0 0 14px #ff8a1acc)}}
h1{{position:absolute;left:88px;bottom:96px;margin:0;font:700 136px/1.08 S;letter-spacing:-.02em;color:#f3ece0;white-space:nowrap;text-shadow:0 4px 30px #000,0 0 80px #000}}
h1 span{{display:block;width:max-content}}</style>
<div class=p><img src="data:image/png;base64,{b(f"{src}/{t.split()[0]}.png")}"></div><div class=d></div><div class=i>{open(H+'/logo.svg').read()}</div><h1>{"".join(f"<span>{l}</span>" for l in L)}</h1>'''
if __name__=='__main__':
    src,out=sys.argv[1:3]; T={k:v for k,v in T.items() if os.path.exists(f'{src}/{k.split()[0]}.png')}; os.makedirs(out,exist_ok=True)
    for t in T: open(f'{out}/{t}.html','w').write('<!doctype html><meta charset=utf8>'+page(src,t))
    subprocess.run(['node','-e',"""const {chromium}=require('playwright'),fs=require('fs');(async()=>{const o=process.argv[1],b=await chromium.launch();await Promise.all(fs.readdirSync(o).filter(f=>f.endsWith('.html')).map(async f=>{const p=await b.newPage({viewport:{width:1920,height:1080}});await p.goto('file://'+o+'/'+encodeURIComponent(f));await p.evaluate(()=>document.fonts.ready);const r=await p.evaluate(()=>Math.max(...[...document.querySelectorAll('h1 span')].map(e=>e.getBoundingClientRect().right)));console.log(f,Math.round(r));await p.screenshot({path:o+'/'+f.replace('.html','.jpg'),type:'jpeg',quality:93});fs.unlinkSync(o+'/'+f)}));await b.close()})()""",os.path.abspath(out)],check=True)
