// Site icon from logo.svg, same lit look as the header. Run: node brand/icon.js
const {chromium}=require('playwright'),fs=require('fs'),path=require('path'),P=path.join(__dirname,'../public/');(async()=>{const b=await chromium.launch(),s=fs.readFileSync(path.join(__dirname,'logo.svg'),'utf8');
for(const [f,z] of [['i/icon-lit.png',512],['i/icon.png',180],['apple-touch-icon.png',180]]){const p=await b.newPage({viewport:{width:z,height:z}});
await p.setContent(`<style>body{margin:0;height:100vh;background:#121413;display:grid;place-items:center}svg{height:${z*.64}px;filter:drop-shadow(0 0 ${z*.012}px #ff8a1a99) drop-shadow(0 0 ${z*.05}px #ff8a1a99)}</style>${s}`);await p.screenshot({path:P+f});}
await b.close()})();
