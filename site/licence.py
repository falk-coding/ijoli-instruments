"""The page where the buyer sees and removes computers, and gets the answer for a computer without internet: public/license/. Built by gen.py."""
import os
import manuals
CSS='''.lw{max-width:760px;padding-block:clamp(24px,4vw,44px) clamp(30px,5vw,56px)}.lw h2{font-size:28px;margin:0 0 8px}.lw p{margin:8px 0;max-width:62ch}.lw section+section{margin-top:38px;padding-top:30px;border-top:1px solid #12141355}
.sheet .doc.one{display:block}.lw label{display:block;font:19px HerosCn,sans-serif;margin-bottom:8px}
.lw textarea{display:block;width:100%;box-sizing:border-box;min-height:112px;padding:14px;font:15px/1.45 ui-monospace,Menlo,Consolas,monospace;color:#ffb257;background:#1b0f05;border:2px solid #0a0705;border-radius:5px;box-shadow:inset 0 2px 8px #000;resize:vertical;overflow-wrap:anywhere}
.lw textarea::placeholder{color:#ffb25799}.lw textarea:focus-visible,.lw button:focus-visible{outline:3px solid #a34d00;outline-offset:3px}
.lw button{font:18px HerosCn,sans-serif;min-height:48px;padding:0 20px;border:0;border-radius:5px;background:#1d201f;color:#eceae2;cursor:pointer}.lw button:hover{background:#343937}.lw button[disabled]{opacity:.5;cursor:default}
.lw .go2{margin-top:14px}#say{min-height:1.5em;margin:16px 0 0;font-size:18px}#say.bad{color:#8c1d10}
#pcs{list-style:none;margin:14px 0 0;padding:0}#pcs li{display:flex;align-items:center;gap:8px 18px;padding:12px 0;border-top:1px solid #12141355}#pcs b{font-size:20px}#pcs span{flex:1;min-width:0}#pcs button{min-height:44px;background:none;color:#121413;box-shadow:inset 0 0 0 2px #121413}#pcs button:hover{background:#12141318}
#out[hidden]{display:none}#out{margin-top:20px}'''
JS=r'''const $=i=>document.getElementById(i),say=(t,bad)=>{$('say').textContent=t;$('say').className=bad?'bad':''};let lic='';
const ask=async(p,q)=>{try{const r=await fetch('../api/licence/'+p,{method:'POST',headers:{'content-type':'application/json'},body:JSON.stringify(q)});return await r.json()}catch{return{ok:false,message:'No answer. Check the internet and try again.'}}};
const day=t=>new Date(t).toLocaleDateString('en-GB',{day:'numeric',month:'long',year:'numeric'});
const show=r=>{const n=r.computers.length;$('pcs').replaceChildren(...r.computers.map(c=>{const li=document.createElement('li'),b=document.createElement('b'),s=document.createElement('span'),x=document.createElement('button');
b.textContent=c.code.slice(0,4).toUpperCase();s.textContent=c.system+', activated '+day(c.since);x.type='button';x.textContent='Remove';x.setAttribute('aria-label','Remove '+b.textContent);x.disabled=!r.removals;
x.onclick=async()=>{if(!confirm('Remove '+b.textContent+'? The machines on it lock within about a month. You can remove '+r.removals+' more this year.'))return;x.disabled=true;const a=await ask('remove',{licence:lic,code:c.code});if(a.ok){show(a);say('Removed. '+left(a))}else{x.disabled=false;say(a.message,1)}};li.append(b,s,x);return li}))};
const left=r=>{const n=r.max-r.computers.length;return n?'There is room for '+n+' more computer'+(n>1?'s.':'.'):'All '+r.max+' computers are in use.'};
$('f').onsubmit=async e=>{e.preventDefault();const t=$('t').value.replace(/[^\w.+/=-]/g,'');$('out').hidden=true;$('pcs').replaceChildren();if(!t)return say('Paste your license first.',1);
const [l,code,system]=t.split('.');lic=l;$('b').disabled=true;say('Checking ...');const r=await ask(code?'activate':'computers',code?{licence:l,code,system}:{licence:l});$('b').disabled=false;if(!r.ok)return say(r.message,1);
show(r);if(code){$('a').value=r.activation;$('out').hidden=false;say('Activated. Copy the answer below to the computer without internet.')}else say(r.computers.length?left(r):'No computers yet. Paste the license in one of the machines to start.')};
$('c').onclick=async()=>{try{await navigator.clipboard.writeText($('a').value);$('c').textContent='Copied'}catch{$('a').select()}setTimeout(()=>$('c').textContent='Copy the answer',2000)};'''
MAIN='''<div class="w head"><h1>Your computers</h1><p>A license is for three computers. See which ones you use, or remove one you have stopped using.</p></div>
<div class="w sheet"><div class="doc one"><div class="lw">
<section><form id="f"><label for="t">Your license</label><textarea id="t" placeholder="IJOLI-..." spellcheck="false" autocomplete="off" autocapitalize="off"></textarea><button class="go2" id="b">Show my computers</button></form>
<p id="say" role="status"></p><ul id="pcs"></ul>
<div id="out" hidden><label for="a">Answer</label><textarea id="a" readonly></textarea><button class="go2" id="c" type="button">Copy the answer</button><p>In the plugin: click the ijoli logo, then LICENSE and PASTE.</p></div></section>
<section><h2>Which computer is which?</h2><p>Click the ijoli logo in any machine, then LICENSE. The four characters after "This computer" are the same as in the list.</p></section>
<section><h2>No internet in the studio?</h2><p>Paste your license in the plugin and press COPY REQUEST. Bring the text here, paste it in the box above and take the answer back.</p></section>
<section><h2>What is stored</h2><p>A code for each computer, whether it is a Mac or Windows, and the date. About once a month a machine with internet asks if the license still applies. The code cannot be turned back into anything about you or your computer. Your name and email are in the license itself and are not stored by this page.</p></section>
<section><h2>Need help?</h2><p>Write to <a href="mailto:instruments@ijoli.se">instruments@ijoli.se</a>. Never send your whole license to anyone else.</p></section>
</div></div></div>'''
def build(M):
    out=manuals.ROOT+'public/license/'; os.makedirs(out,exist_ok=True)
    h=manuals.shell('Your computers - ijoli instruments','See and remove the computers your ijoli instruments license is used on.','license/',MAIN,M,None,'../',False)
    h=h.replace('</head>','<meta name="robots" content="noindex"><style>'+CSS+'</style></head>').replace('</body>','<script>'+JS+'</script></body>')
    open(out+'index.html','w').write(h)
