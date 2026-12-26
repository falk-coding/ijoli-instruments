// Covers for the playlists "The machines", "The machines: Slow and dark" and "The machines: Techno". All seven machines in each one: standing, lying down, chopped into steps.
// Run: node brand/playlists.js <out folder>. Gives a square (2000x2000) and a wide one (1920x1080) of each.
const {chromium}=require('playwright'),fs=require('fs'),path=require('path');
const H=__dirname,I=path.join(H,'../public/i'),out=path.resolve(process.argv[2]),b=f=>fs.readFileSync(f).toString('base64');
const M=['ad-6','kl-27','sh-812','vo-84','ls-40','fx-1','mdl4'],logo=fs.readFileSync(path.join(H,'logo.svg'),'utf8');
const box=(m,x,y,w,h,size,pos,d=0,s='')=>`<div class="p ${m}" style="left:${x}px;top:${y}px;width:${w}px;height:${h}px;background-size:${size};background-position:${pos};${s}"><i style="opacity:${d}"></i></div>`;
const L={
 // seven towers side by side
 'The machines':{t:['THE','MACHINES'],bg:'#0c0a09',f:(W,H)=>{const w=W/7,k=W/H>1.2?1:.92;return `<div style="position:absolute;inset:-8% -14%;transform:rotate(-6deg)">`+M.map((m,i)=>box(m,i*W*1.28/7,0,W*1.28/7-10,H*1.18,`auto ${H*1.18*k*1.0}px`,`${[0,20,12,30,0,62,48][i]}% 0`,[.06,0,.08,0,.05,0,.1][i],'border-radius:8px;box-shadow:-14px 0 34px #000b,inset 2px 0 0 #fff2;')).join('')+'</div>';}},
 // layers that sink into the dark
 'Slow and dark':{t:['SLOW','AND DARK'],o:1,bg:'#080a0a',f:(W,H)=>{const o=['ls-40','ad-6','fx-1','kl-27','sh-812','vo-84','mdl4'],h=H/6.2;return `<div style="position:absolute;inset:0;background:linear-gradient(#c3ccc5 0,#75807a 9%,#1a1f1d 40%,#080a0a)"></div>`+o.map((m,i)=>{const w=W*(.62+i*.105);return box(m,W*.97-w+i*W*.02,H*.1+i*h*.83,w,h*1.25,`${Math.max(w,W*.8)}px auto`,`40% ${[18,8,20,12,16,70,40][i]}%`,.1+i*.115,'border-radius:7px 7px 0 0;box-shadow:0 -10px 30px #000a,inset 0 2px 0 #fff4;');}).join('');}},
 // sixteen steps wide, the kick is lit
 'Techno':{t:['TECHNO'],o:1,bg:'#060505',f:(W,H)=>{const n=8,c=W/n,r=Math.ceil(H/c);let s='';for(let y=0;y<r;y++)for(let x=0;x<n;x++){const on=y%2?(x*3+y)%8===5||(x*3+y)%8===0:x%4===0;const m=M[(x*2+y*3)%7];
   s+=on?`<div class="on" style="left:${x*c+6}px;top:${y*c+6}px;width:${c-12}px;height:${c-12}px"></div>`:box(m,x*c+6,y*c+6,c-12,c-12,`auto ${c*3.1}px`,`${(x*37+y*19)%100}% ${(x*23+y*41)%100}%`,[.02,.2,.1,.26][(x+2*y)%4],'border-radius:8px;box-shadow:inset 0 3px 0 #fff3,inset 0 -4px 0 #0009;');}
   return s;}}
};
(async()=>{fs.mkdirSync(out,{recursive:true});const br=await chromium.launch();await Promise.all(Object.entries(L).flatMap(([n,l])=>[[2000,2000,'kvadrat'],[1920,1080,'bred']].map(async([W,H2,k])=>{
 const wide=W/H2>1.2,fs1=(wide?{2:150,1:210}:{2:216,1:290})[l.t.length]*(n==='The machines'?1.08:1)*(l.t.some(x=>x.length>7)&&!wide?.98:1),m=wide?96:120,pg=await br.newPage({viewport:{width:W,height:H2}});
 await pg.setContent(`<style>@font-face{font-family:S;src:url(data:font/woff2;base64,${b(path.join(H,'../public/f/syncopate.woff2'))})}*{margin:0;box-sizing:border-box}body{width:${W}px;height:${H2}px;overflow:hidden;background:${l.bg};position:relative}
.p{position:absolute;background-repeat:no-repeat;overflow:hidden}.p i{position:absolute;inset:0;background:#000}${M.map(x=>`.${x}{background-image:url(data:image/webp;base64,${b(path.join(I,x+'.webp'))})}`).join('')}
.on{position:absolute;border-radius:8px;background:radial-gradient(#ffb04a,#f08a1c 70%,#c9650d);box-shadow:0 0 ${W/28}px #ff8a1a99,inset 0 3px 0 #ffe0a8}
.d{position:absolute;inset:0;background:linear-gradient(#0000 ${wide?30:38}%,${l.bg}d0 ${wide?80:74}%,${l.bg} 100%),radial-gradient(${W*.45}px ${W*.24}px at 0 0,${l.bg}f2 20%,#0000)}
.g{position:absolute;left:${m}px;top:${m}px}.g svg{height:${wide?120:180}px;filter:drop-shadow(0 0 5px #ff8a1a99) drop-shadow(0 0 18px #ff8a1acc)}
h1{position:absolute;left:${m-8}px;bottom:${m}px;font:700 ${fs1}px/1.08 S;letter-spacing:-.02em;color:#f3ece0;white-space:nowrap;text-shadow:0 5px 34px #000,0 0 90px #000}h1 *{display:block;width:max-content}
h1 small{font-size:${wide?52:78}px;letter-spacing:.02em;color:#ffab4a;margin:0 0 ${wide?20:30}px 6px}</style>${l.f(W,H2)}<div class=d></div><div class=g>${logo}</div><h1>${l.o?'<small>THE MACHINES</small>':''}${l.t.map(x=>`<span>${x}</span>`).join('')}</h1>`);
 await pg.evaluate(()=>document.fonts.ready);await pg.waitForTimeout(200);console.log(n,k,W,'text to',await pg.evaluate(()=>Math.round(Math.max(...[...document.querySelectorAll('h1 *')].map(e=>e.getBoundingClientRect().right)))));
 await pg.screenshot({path:path.join(out,`${n==='The machines'?n:'The machines, '+n}, ${wide?'YouTube':'SoundCloud'}.jpg`),type:'jpeg',quality:92});})));await br.close();})();
