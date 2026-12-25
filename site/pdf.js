// Manualerna som PDF. Kör efter gen.py: node pdf.js
const {chromium}=require('playwright'),fs=require('fs'),path=require('path'),http=require('http');const R=path.join(__dirname,'public'),M=R+'/manuals';
const T={html:'text/html',css:'text/css',webp:'image/webp',png:'image/png'};
const s=http.createServer((q,r)=>{let f=path.join(R,decodeURI(q.url.split('?')[0]));if(f.endsWith('/'))f+='index.html';if(!fs.existsSync(f)){r.writeHead(404);return r.end()}r.writeHead(200,{'content-type':T[f.split('.').pop()]||'application/octet-stream'});r.end(fs.readFileSync(f))}).listen(0,async()=>{
const b=await chromium.launch(),U=`http://localhost:${s.address().port}/manuals/`;
await Promise.all(fs.readdirSync(M,{withFileTypes:true}).filter(d=>d.isDirectory()).map(async d=>{const p=await b.newPage();await p.goto(U+d.name+'/');await p.evaluate(()=>document.fonts.ready);
await p.evaluate(()=>{const i=document.querySelector('.top img');if(!i)return;const c=document.createElement('canvas');c.width=i.naturalWidth;c.height=i.naturalHeight;c.getContext('2d').drawImage(i,0,0);i.src=c.toDataURL('image/jpeg',.88);return i.decode()});   // JPEG gör filen tio gånger mindre
const out=await p.getAttribute('.go','href'),n=await p.textContent('h1');
// utskriftens färger och marginaler styrs av @media print i manual.css
await p.pdf({path:M+'/'+path.basename(out),format:'A4',printBackground:true,displayHeaderFooter:true,headerTemplate:'<span></span>',footerTemplate:`<div style="font:8px Helvetica;width:100%;padding:0 16mm;display:flex;justify-content:space-between;color:#555"><span>${n} &middot; ijoli instruments</span><span class="pageNumber"></span></div>`,margin:{top:'14mm',bottom:'17mm',left:'16mm',right:'16mm'}});await p.close();}));
await b.close();s.close();});
