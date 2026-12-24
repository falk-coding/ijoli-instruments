// Covers for the eight songs: our own panels, only the machines that play in each song (see demos/*.txt). Run: node covers.js [id ...]. BIG=<folder> gives 2000 px PNG files instead (for SoundCloud).
const {chromium}=require('playwright'),fs=require('fs'),path=require('path'),{execFileSync}=require('child_process');
const I=path.join(__dirname,'public/i'),R={'ad-6':1.34,'fx-1':1.577,'kl-27':1.506,'ls-40':1.724,'mdl4':1.724,'sh-812':2.066,'vo-84':1.429};
const src={};for(const k in R)src[k]='data:image/webp;base64,'+fs.readFileSync(path.join(I,k+'.webp')).toString('base64');
// p = one panel: machine, centre x/y, width (all in px of a 1000 px square), transform, darkness 0..1, extra css
const p=(m,x,y,w,t='',d=0,s='')=>{const h=w/R[m];return `<div class="p ${m}" style="left:${x-w/2}px;top:${y-h/2}px;width:${w}px;height:${h}px;transform:${t};${s}"><i style="opacity:${d}"></i></div>`;};
const strip=(m,x,y,w,h,pos='50% 50%',z='',d=0,s='')=>`<div class="p ${m}" style="left:${x}px;top:${y}px;width:${w}px;height:${h}px;background-size:${z||'cover'};background-position:${pos};${s}"><i style="opacity:${d}"></i></div>`;
const C={
 // alone and far away on a wide dark floor
 'seven':['#1b1d1d','radial-gradient(130% 75% at 28% 5%,#aab2ad 0,#69716d 38%,#2f3432 78%)',()=>{
  const r=[['ls-40',95,170],['kl-27',245,140],['vo-84',368,115],['mdl4',505,165],['fx-1',640,115],['sh-812',782,175],['ad-6',918,105]];
  return `<div style="position:absolute;inset:690px 0 0;background:linear-gradient(#141616,#262a28)"></div>`+r.map(([m,x,w])=>p(m,x,690-w/R[m]/2,w)+p(m,x,692+w/R[m]/2,w,'scaleY(-1)',.72,'box-shadow:none;')).join('');}],
 // nothing lies still
 'seven-1':['#26302c','linear-gradient(135deg,#46564e,#1a211e)',()=>p('ls-40',190,190,520,'rotate(-17deg)',.2)+p('vo-84',800,180,480,'rotate(13deg)',.15)+p('fx-1',850,560,470,'rotate(-21deg)',.12)+p('ad-6',150,600,440,'rotate(19deg)',.1)+p('mdl4',330,880,560,'rotate(-9deg)',.05)+p('sh-812',790,880,600,'rotate(8deg)')+p('kl-27',500,500,560,'rotate(-5deg)')],
 // a tunnel of machines
 'seven-7':['#000','#000',()=>['ls-40','sh-812','fx-1','vo-84','kl-27','ad-6','mdl4'].map((m,i)=>{const s=1080*Math.pow(.735,i);return strip(m,500-s/2,500-s/2,s,s,'0% 0%','auto 100%',.06*i,`transform:rotate(${i*4.5}deg);box-shadow:0 0 ${s*.09}px ${s*.03}px #000;`);}).join('')],
 // drifting apart, down and away
 'seven-8':['#2b2624','linear-gradient(200deg,#6d6357,#2a2522 55%,#141110)',()=>[['sh-812',845,95,250,.55],['vo-84',690,190,275,.45],['fx-1',850,345,320,.36],['ls-40',560,380,375,.26],['mdl4',700,590,440,.16],['ad-6',300,610,430,.08],['kl-27',430,850,640,0]].map(([m,x,y,w,d],i)=>p(m,x,y,w,`rotate(${[9,-7,5,-6,4,-5,3][i]}deg)`,d)).join('')],
 // towers in cold light
 'pulse-1':['#1c2731','linear-gradient(#a9bbc4,#5c7180 45%,#23303b)',()=>[['ls-40',0,360,160,'0 0',.3],['fx-1',146,150,170,'0 0',.1],['kl-27',300,330,150,'0 0',.12],['sh-812',430,40,180,'0 0',0],['vo-84',592,280,150,'0 0',.2],['mdl4',726,170,150,'100% 0',.1],['ad-6',858,400,150,'0 0',.2]].map(([m,x,y,w,b,d])=>strip(m,x,y,w,1010-y,b,'auto 1010px',d,'box-shadow:-10px 0 30px #0008;')).join('')+'<div style="position:absolute;inset:0;background:linear-gradient(transparent 60%,#1c2731e6)"></div>'],
 // hanging in the air, swelling like the pulse
 'pulse-3':['#0e0f0f','radial-gradient(60% 60% at 50% 50%,#4c4037,#0e0d0c)',()=>['ls-40','fx-1','vo-84','kl-27','sh-812','mdl4','ad-6'].map((m,i)=>{const w=[330,560,760,900,760,560,330][i];return strip(m,500-w/2,54+i*130,w,112,'50% 34%',Math.max(w,760)+'px auto',[.4,.22,.08,0,.08,.22,.4][i],'border-radius:56px;box-shadow:0 26px 30px -8px #000b,inset 0 2px 0 #fff3;');}).join('')],
 // steps down into the dark (no KL-27)
 'pulse-5':['#0b0908','linear-gradient(#a8604c,#3a1d16 45%,#0b0807)',()=>['fx-1','ls-40','vo-84','mdl4','ad-6','sh-812'].map((m,i)=>{const w=1000-i*125;return strip(m,500-w/2,-20+i*172,w,172,'50% 0',w+'px auto',[0,.05,.16,.28,.42,.58][i],`z-index:${9-i};border-radius:0 0 9px 9px;box-shadow:0 14px 0 -1px #0a0807,0 34px 40px 6px #000;`);}).join('')],
 // a house of cards (no KL-27)
 'pulse-9':['#8f9793','linear-gradient(#b9bfba,#7b837f 74%,#4d5451 74%,#6b726e)',()=>{const q=(m,x,y,a,d)=>{const w=300;return strip(m,x-w/2,y-70,w,140,'30% 20%','520px auto',d,`transform:rotate(${a}deg);box-shadow:10px 14px 24px #0008;`);};
  return q('ad-6',232,630,-66,0)+q('vo-84',372,630,66,.18)+q('mdl4',632,630,-66,0)+q('ls-40',772,630,66,.18)+q('fx-1',424,352,-59,0)+q('sh-812',582,352,60,.18);}]
};
for(const [k,[g,f]] of Object.entries(require('./covers-clips')({p,S:strip,R})))C[k]=['#111',g,f];
const only=process.argv.slice(2); // node covers.js k-15 m-3 = just these
(async()=>{const b=await chromium.launch(),g=await b.newPage({viewport:{width:1000,height:1000},deviceScaleFactor:process.env.BIG?2:1}),T=require('os').tmpdir();
for(const [k,[bg,grad,f]] of Object.entries(C)){ if(only.length&&!only.some(o=>k===o||(o.endsWith('*')&&k.startsWith(o.slice(0,-1)))))continue;
 await g.setContent(`<style>*{margin:0;box-sizing:border-box}body{width:1000px;height:1000px;overflow:hidden;background:${grad.startsWith('#')?grad:grad+','+bg};position:relative}.p{position:absolute;border-radius:9px;background-size:100% 100%;background-repeat:no-repeat;box-shadow:0 3px 0 #0006,0 26px 44px #000a;overflow:hidden}.p i{position:absolute;inset:0;background:#000}${Object.keys(R).map(m=>`.${m}{background-image:url(${src[m]})}`).join('')}</style>${f()}`);
 await g.waitForTimeout(120);const t=path.join(T,k+'.png');await g.screenshot({path:t});
 if(process.env.BIG){fs.copyFileSync(t,path.join(process.env.BIG,k+'.png'));continue;}
 execFileSync('python3',['-c','import sys;from PIL import Image;i=Image.open(sys.argv[1]).convert("RGB");i.resize((640,640),3).save(sys.argv[2],quality=84);i.resize((96,96),3).save(sys.argv[3],quality=84);i.resize((512,512),3).save(sys.argv[3][:-7]+".jpg",quality=84)',t,path.join(I,'c',k+'.webp'),path.join(I,'c',k+'-s.webp')]);}
await b.close()})();
