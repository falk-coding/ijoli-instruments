// Delningsbilden (public/i/share.jpg) ur startsidan. Kör efter gen.py när maskinerna eller rubriken ändras: node share.js
const {chromium}=require('playwright'),path=require('path');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1200,height:630}});
await p.goto('file://'+path.join(__dirname,'public/index.html'));await p.addStyleTag({content:'.top0,.all{display:none!important}.hero{min-height:630px;padding-top:34px!important}.hero .t{align-items:center}.hero h1{font-size:66px}'});
await p.evaluate(()=>Promise.all([document.fonts.ready,...[...document.images].map(i=>i.decode().catch(()=>0))]));await p.screenshot({path:path.join(__dirname,'public/i/share.jpg'),type:'jpeg',quality:88});await b.close()})();
