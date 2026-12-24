// Banner for SoundCloud (2480 x 520) from our own panels. Run: node brand/banner.js out.jpg
const {chromium}=require('playwright'),fs=require('fs'),path=require('path'),I=path.join(__dirname,'../public/i/');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:2480,height:520}});
const u=m=>'data:image/webp;base64,'+fs.readFileSync(I+m+'.webp').toString('base64');
// machine, left, top, width, crop x, crop y (px in the 2000 px panel)
const L=[['ls-40',-10,70,380,0,0],['kl-27',352,150,372,0,0],['vo-84',706,36,372,0,0],['sh-812',1060,110,384,0,0],['fx-1',1426,24,372,0,0],['mdl4',1780,130,372,0,0],['ad-6',2134,60,372,0,0]];
await p.setContent(`<style>body{margin:0;width:2480px;height:520px;overflow:hidden;position:relative;background:linear-gradient(#59615d,#2b2f2e 60%,#1a1c1b)}div{position:absolute;border-radius:9px 9px 0 0;box-shadow:0 0 34px #000b,0 -1px 0 #fff3}</style>${L.map(([m,x,y,w,cx,cy])=>`<div style="left:${x}px;top:${y}px;width:${w}px;height:${540-y}px;background:url(${u(m)}) -${cx}px -${cy}px/1500px"></div>`).join('')}<div style="inset:0;box-shadow:none;background:linear-gradient(#0000 55%,#0009)"></div>`);
await p.waitForTimeout(800);await p.screenshot({path:process.argv[2],type:'jpeg',quality:92});await b.close()})();
