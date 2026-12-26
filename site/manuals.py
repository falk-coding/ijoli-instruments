# Bygger manualerna på sidan ur samma text som den inbyggda hjälpen: machines/*/guide/*.txt och shared/guide/together.txt.
# Ändra texten där, aldrig i public/manuals/. PDF: node pdf.js (körs efter den här).
import os,re,html,shutil,hashlib
ROOT=os.path.dirname(os.path.abspath(__file__))+'/'
e=html.escape
def nice(t): return re.sub(r'\bmdl4\b','MDL4',t)
def rich(t):
    t=e(nice(t),False)
    t=re.sub(r'\*\*(.+?)\*\*',r'<b>\1</b>',t)
    return re.sub(r'\{(.+?)\}',r'<b class="p">\1</b>',t)
def slug(t): return re.sub(r'[^a-z0-9]+','-',t.lower()).strip('-')
def topics(path):
    out=[]; g=''
    for l in open(path,encoding='utf-8').read().split('\n'):
        if l.startswith('= '): g=l[2:].strip()
        elif l.startswith('# '): out.append([g,l[2:].strip(),[]])
        elif l.startswith('tags:') or l.startswith('//'): pass
        elif out: out[-1][2].append(l.strip())
    return out
def body(lines):
    o=[]; kind=None
    def close():
        nonlocal kind
        if kind: o.append(f'</{kind}>'); kind=None
    for l in lines:
        m=re.match(r'(- |\d+\. )(.*)',l)
        if m:
            k='ul' if m[1]=='- ' else 'ol'
            if kind!=k: close(); o.append(f'<{k}>'); kind=k
            o.append(f'<li>{rich(m[2])}</li>')
        else:
            close()
            if l: o.append(f'<p>{rich(l)}</p>')
    close(); return ''.join(o)
def controls(mid):
    g={}
    for l in open(f'{ROOT}../machines/{mid}/guide/controls.txt',encoding='utf-8'):
        f=l.rstrip('\n').split('|')
        if len(f)==4 and not l.startswith('//'): g.setdefault(f[2].strip(),[]).append((f[1].strip(),f[3].strip()))
    return g
GROUP={'START HERE':'Start here','HOW DO I ...':'How do I ...','WHEN SOMETHING IS WRONG':'When something is wrong','SOMETHING IS WRONG':'When something is wrong','ALL FOUR TOGETHER':'Playing together'}
TOG=topics(ROOT+'../shared/guide/together.txt')
BETA=[t for t in TOG if t[1]=='Beta and license']; assert BETA
INSTALL='''<section class="t" id="install"><h3>Install</h3>
<p><b>Mac.</b> macOS 11 or later, Apple silicon or Intel. VST3 and AU.</p><ol><li>Unzip the file and double-click <b>Install.command</b>.</li><li>If macOS stops it, open System Settings, Privacy &amp; Security, and choose Open Anyway.</li><li>Restart your DAW and look under ijoli instruments.</li></ol>
<p><b>Windows.</b> 64-bit Windows. VST3.</p><ol><li>Unzip everything and double-click <b>Install.bat</b>.</li><li>If Windows protects your PC, click More info and Run anyway. Then accept the administrator prompt.</li><li>Restart your DAW and look under ijoli instruments.</li></ol></section>'''
CSS='''@font-face{font-family:Skylt;src:url(../f/syncopate.woff2);font-display:swap}
@font-face{font-family:Barlow;font-weight:400;src:url(../f/barlow-400.woff2);font-display:swap}
@font-face{font-family:Barlow;font-weight:600;src:url(../f/barlow-600.woff2);font-display:swap}
*{box-sizing:border-box;min-width:0}html{scroll-behavior:smooth}
body{margin:0;background-color:#2b2421;color:#121413;font:17px/1.55 Barlow,sans-serif;overflow-x:clip}
a{color:inherit;text-underline-offset:3px}img{max-width:100%;display:block}
h1,h2,h3,h4{font-family:Skylt,sans-serif;line-height:1.1;margin:0;text-wrap:balance;font-weight:400}h3,h4{font-family:Barlow,sans-serif;font-weight:600}
.w{max-width:1240px;margin:auto;padding-inline:max(16px,4vw)}
.top{color:var(--i)}.top .w{display:grid;grid-template-columns:minmax(0,5fr) minmax(0,7fr);gap:clamp(24px,5vw,72px);align-items:center;padding-block:clamp(32px,4vw,56px)}
.top h1{font:clamp(32px,4.4vw,58px)/1.1 Skylt,sans-serif}.top p{font-size:21px;line-height:1.35;margin:12px 0 24px}.top img{border-radius:7px;box-shadow:0 2px 0 #0006,0 16px 34px #0007;width:100%}
.go{display:inline-flex;align-items:center;min-height:48px;padding:0 20px;border-radius:5px;background:var(--i);color:var(--c);text-decoration:none;font:14px Skylt,sans-serif}
.lk{display:inline-flex;align-items:center;min-height:48px;padding:0 8px}.two{display:flex;flex-wrap:wrap;gap:12px}
.doc{display:grid;grid-template-columns:minmax(0,270px) minmax(0,1fr);gap:clamp(24px,5vw,80px);padding-block:clamp(32px,4vw,60px)}
.toc{position:sticky;top:96px;align-self:start;max-height:calc(100vh - 120px);overflow:auto;font-size:15px;line-height:1.35}
.toc div{margin-bottom:20px}.toc b{display:block;font:600 17px Barlow,sans-serif;margin:0 0 4px}.toc a{display:block;padding:5px 0;text-decoration:none}.toc a:hover{text-decoration:underline}
.txt{max-width:720px}.txt h2{font-size:clamp(20px,2.2vw,28px);margin:64px 0 26px;padding-top:20px;border-top:2px solid}.txt h2:first-child{margin-top:0;padding-top:0;border:0}
.t{margin:0 0 38px}.t h3{font-size:25px;margin-bottom:8px}.t p{margin:8px 0}.t ol,.t ul{margin:8px 0;padding-left:24px}.t li{margin:5px 0;padding-left:4px}
b{font-weight:600}.p{border-bottom:1px solid #1214137a}
.t dl{margin:10px 0 0;border-top:1px solid #12141355}.t dl div{display:grid;grid-template-columns:minmax(0,190px) minmax(0,1fr);gap:4px 20px;padding:9px 0;border-bottom:1px solid #12141330}dt{font-weight:600}dd{margin:0}
.list{display:grid;grid-auto-rows:1fr;grid-template-columns:repeat(2,minmax(0,1fr));gap:clamp(16px,2vw,26px);padding-block:0 clamp(48px,6vw,90px)}
.it{position:relative;display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);min-height:236px;background-color:var(--c);color:var(--i);border-radius:9px;overflow:hidden;box-shadow:0 0 0 1px #0009,0 5px 8px #0009,0 18px 34px #0007;transition:transform .2s}
.it:after{content:"";position:absolute;inset:0;border-radius:inherit;pointer-events:none;box-shadow:inset 0 1px 0 #ffffff66,inset 1px 0 0 #ffffff22,inset 0 -2px 1px #0007;background:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'%3E%3Cdefs%3E%3CradialGradient id='g' cx='.35' cy='.28'%3E%3Cstop stop-color='%23dcdad2'/%3E%3Cstop offset='.6' stop-color='%23858279'/%3E%3Cstop offset='1' stop-color='%23403e3a'/%3E%3C/radialGradient%3E%3C/defs%3E%3Ccircle cx='8' cy='8.7' r='7' fill='%23000' opacity='.45'/%3E%3Ccircle cx='8' cy='8' r='6.6' fill='url(%23g)'/%3E%3Cpath d='M2.4 8h11.2' stroke='%23262421' stroke-width='1.8' transform='rotate(35 8 8)'/%3E%3C/svg%3E") 9px 9px,url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'%3E%3Cdefs%3E%3CradialGradient id='g' cx='.35' cy='.28'%3E%3Cstop stop-color='%23dcdad2'/%3E%3Cstop offset='.6' stop-color='%23858279'/%3E%3Cstop offset='1' stop-color='%23403e3a'/%3E%3C/radialGradient%3E%3C/defs%3E%3Ccircle cx='8' cy='8.7' r='7' fill='%23000' opacity='.45'/%3E%3Ccircle cx='8' cy='8' r='6.6' fill='url(%23g)'/%3E%3Cpath d='M2.4 8h11.2' stroke='%23262421' stroke-width='1.8' transform='rotate(-20 8 8)'/%3E%3C/svg%3E") calc(100% - 9px) 9px,url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'%3E%3Cdefs%3E%3CradialGradient id='g' cx='.35' cy='.28'%3E%3Cstop stop-color='%23dcdad2'/%3E%3Cstop offset='.6' stop-color='%23858279'/%3E%3Cstop offset='1' stop-color='%23403e3a'/%3E%3C/radialGradient%3E%3C/defs%3E%3Ccircle cx='8' cy='8.7' r='7' fill='%23000' opacity='.45'/%3E%3Ccircle cx='8' cy='8' r='6.6' fill='url(%23g)'/%3E%3Cpath d='M2.4 8h11.2' stroke='%23262421' stroke-width='1.8' transform='rotate(70 8 8)'/%3E%3C/svg%3E") 9px calc(100% - 9px),url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'%3E%3Cdefs%3E%3CradialGradient id='g' cx='.35' cy='.28'%3E%3Cstop stop-color='%23dcdad2'/%3E%3Cstop offset='.6' stop-color='%23858279'/%3E%3Cstop offset='1' stop-color='%23403e3a'/%3E%3C/radialGradient%3E%3C/defs%3E%3Ccircle cx='8' cy='8.7' r='7' fill='%23000' opacity='.45'/%3E%3Ccircle cx='8' cy='8' r='6.6' fill='url(%23g)'/%3E%3Cpath d='M2.4 8h11.2' stroke='%23262421' stroke-width='1.8' transform='rotate(8 8 8)'/%3E%3C/svg%3E") calc(100% - 9px) calc(100% - 9px);background-size:15px;background-repeat:no-repeat}
.it:hover{transform:translateY(-5px)}
.it .x{padding:34px 0 32px 34px;display:flex;flex-direction:column;align-items:start}
.it .n{font:clamp(23px,2.1vw,29px)/1.1 Skylt,sans-serif;text-decoration:none;white-space:nowrap}.it p{margin:10px 0 22px;font-size:16px;line-height:1.4}.it .two{margin-top:auto;flex-wrap:nowrap}
.it .v{position:relative;z-index:1;overflow:hidden}.it .v img{position:absolute;left:26px;top:34px;height:235px;width:auto;max-width:none;border-radius:5px;box-shadow:0 1px 0 #fff3,0 10px 22px #000a}.it .v img+img{left:78px;top:98px}
.head{color:#efe8da;padding-block:clamp(36px,5vw,68px) clamp(26px,3vw,40px)}.head h1{font-size:clamp(29px,3.8vw,52px);letter-spacing:-.03em}.head p{font-size:19px;max-width:58ch;margin:16px 0 0;color:#d8cfbf}
.sheet{padding-bottom:clamp(32px,5vw,72px)}.sheet .doc{background:#dfe0d9;border-radius:9px;box-shadow:0 1px 0 #fff8 inset,0 6px 10px #0007,0 22px 44px #0006;padding-inline:clamp(20px,4vw,60px)}
footer{background:#121413;color:#eceae2}footer .w{padding-block:34px;display:flex;flex-wrap:wrap;gap:14px 32px;font-size:15px}
a:focus-visible{outline:3px solid #ffab4a;outline-offset:3px}
@media(max-width:820px){.top .w,.doc{grid-template-columns:minmax(0,1fr)}.toc{position:static;max-height:none;columns:2;column-gap:24px}.toc div{break-inside:avoid;margin-bottom:14px}.toc a{padding:8px 0}.list{grid-template-columns:minmax(0,1fr)}.sheet{padding-inline:8px}.t dl div{grid-template-columns:minmax(0,1fr)}}
@media(max-width:480px){.it{min-height:214px;grid-template-columns:minmax(0,1.2fr) minmax(0,1fr)}.it .x{padding:32px 0 28px 26px}.it .v img{left:16px;height:200px}.it .v img+img{left:52px;top:92px}.it .n{font-size:23px}.it p{font-size:15px}.it .go{padding:0 16px}}
@media(max-width:359px){.it .x{padding-left:22px}.it .n{font-size:19px}.it p{font-size:14px}}
@media(prefers-reduced-motion:reduce){html{scroll-behavior:auto}.it{transition:none}}
@media print{@page{size:A4}body{background:#fff!important;font-size:10.5pt;line-height:1.45}header,footer,.two{display:none}.w{padding:0}.top{background:var(--c);border-radius:4px;-webkit-print-color-adjust:exact;print-color-adjust:exact}.top .w{padding:22px 24px;grid-template-columns:1fr}.top p{margin:8px 0 0;font-size:13pt}.top img{box-shadow:none;width:auto;max-height:105mm}
.sheet{padding:0}.sheet .doc{display:block;padding:22px 0 0;background:none;box-shadow:none}.toc{position:static;max-height:none;columns:4;column-gap:18px;font-size:8.5pt;break-inside:avoid;break-after:page}.toc div{break-inside:avoid;margin-bottom:12px}.toc a{padding:2px 0}.txt{max-width:none}.txt h2{font-size:23pt;margin:26px 0 16px;padding-top:12px;break-after:avoid}.t{margin-bottom:20px;break-inside:avoid}.t.long{break-inside:auto}.t h3{font-size:14.5pt;break-after:avoid}.t dl div{break-inside:avoid;padding:5px 0;grid-template-columns:160px 1fr}}
'''
SC="https://on.soundcloud.com/myeSOHmXooA2dLzMg9"   # SoundCloud-adressen. Tom = ingen länk visas.
YT="https://www.youtube.com/playlist?list=PLXS4C1xgNR-s"   # spellistan med alla låtar
# (SoundCloud, YouTube) per sida i spelaren: 1 lugna, 2 techno
PL=[("https://on.soundcloud.com/FLFyO5LqRlhjog68WI","https://www.youtube.com/playlist?list=PLZYmdnxr953w"),
    ("https://on.soundcloud.com/MvYawFOlkoFPPBTlGj","https://www.youtube.com/playlist?list=PLZpgNQexCQlg")]
YTC="https://www.youtube.com/@ijoliinstruments"             # kanalen, i sidfoten
MAIL='instruments@ijoli.se'   # tas emot av Cloudflare Email Routing, skickas via Resend
def sc(): return f'<a href="mailto:{MAIL}">{MAIL}</a>'+(f'<a href="{SC}" target="_blank" rel="noopener">SoundCloud</a>' if SC else "")+(f'<a href="{YTC}" target="_blank" rel="me noopener">YouTube</a>' if YTC else "")
# huvudet och menyn, samma på startsidan och i manualerna (menu.css, menu.js)
V=hashlib.sha256(b''.join(open(ROOT+f,'rb').read() for f in ('menu.css','menu.js','manuals.py'))).hexdigest()[:8]
for f in ('menu.css','menu.js'): shutil.copy(ROOT+f,ROOT+'public/'+f)
def head(M,up,man):
    nav=''.join(f'<a href="{up}#{m["id"]}" data-m="{m["id"]}" style="--i:{m["ink"]}">{m["n"]}<span>{m["kind"]}</span></a>' for m in M)+f'<a href="{up}manuals/"{" aria-current=page" if man else ""}>Manuals<span>To read here or as PDF</span></a>'
    return f'<header class="top0"><div class="in"><a class="b" href="{up or "#start"}"><img src="{up}i/logo.png" alt="">ijoli instruments</a><button class="mb" type="button" aria-expanded="false" aria-controls="nav">Menu</button><nav id="nav" aria-label="Machines">{nav}</nav></div></header>'
def shell(title,desc,path,main,M,cur,up,man=True):
    skin=cur if any(m['id']==cur for m in M) else 'mdl4'
    return f'''<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>{title}</title><meta name="description" content="{e(desc)}"><link rel="canonical" href="https://instruments.ijoli.se/{path}"><link rel="icon" type="image/png" sizes="512x512" href="{up}i/icon-lit.png"><link rel="apple-touch-icon" href="{up}i/icon-lit.png"><meta name="theme-color" content="#121413"><link rel="stylesheet" href="{up}menu.css?v={V}"><link rel="stylesheet" href="{up}manuals/manual.css?v={V}"></head><body data-m="{skin}">
{head(M,up,man)}
<main>{main}</main><footer><div class="w"><span>ijoli instruments</span><a href="{up}manuals/">Manuals</a>{sc()}<span>VST3 for Mac and Windows, AU for Mac</span></div></footer><script src="{up}menu.js?v={V}"></script></body></html>'''
def page(name,line,img,ver,groups,M,cur,pdf,bg,ink):
    toc=''.join(f'<div><b>{e(g)}</b>'+''.join(f'<a href="#{i}">{e(nice(t))}</a>' for i,t,_ in ts)+'</div>' for g,ts in groups)
    txt=''.join(f'<h2>{e(g)}</h2>'+''.join(h for _,_,h in ts) for g,ts in groups)
    ids=[i for _,ts in groups for i,_,_ in ts]; assert len(ids)==len(set(ids)),ids
    pic=f'<img src="../../i/{img}.webp" alt="The {name} panel">' if img else ''
    return shell(f'{name} manual - ijoli instruments',f'Manual for {name}. {line}',f'manuals/{cur}/',f'<div class="top" style="--c:{bg};--i:{ink}"><div class="w"><div><h1>{name}</h1><p>{e(line)}</p><div class="two"><a class="go" href="../{pdf}">Download as PDF</a>'+(f'<a class="lk" href="../../#{cur}">See and hear the {name}</a>' if img else '')+f'</div></div>{pic}</div></div><div class="w sheet"><div class="doc"><nav class="toc" aria-label="Contents">{toc}</nav><div class="txt">{txt}</div></div></div>',M,cur,'../../')
def sect(ts): return [(slug(t),t,f'<section class="t" id="{slug(t)}"><h3>{e(nice(t))}</h3>{body(b)}</section>') for _,t,b in ts]
def build(M):
    out=ROOT+'public/manuals/'; keep={f:open(out+f,'rb').read() for f in os.listdir(out) if f.endswith('.pdf')} if os.path.isdir(out) else {}
    shutil.rmtree(out,ignore_errors=True); os.makedirs(out); open(out+'manual.css','w').write(CSS)
    for f,d in keep.items(): open(out+f,'wb').write(d)
    lk={}
    def write(cur,h): os.makedirs(out+cur); open(out+cur+'/index.html','w').write(h)
    for m in M:
        T=topics(f'{ROOT}../machines/{m["id"]}/guide/guide.txt'); gs=[]
        for t in T:
            g=GROUP[t[0]]
            if not gs or gs[-1][0]!=g: gs.append((g,[]))
            gs[-1][1].append(t)
        G=[(g,sect(ts)) for g,ts in gs]; how=[(i,t) for g,ts in G if g.startswith('How') for i,t,_ in ts]
        G[0]=(G[0][0],[('install','Install',INSTALL)]+G[0][1])
        C=[(f'c-{slug(s)}',nice(s) ,f'<section class="t long" id="c-{slug(s)}"><h3>{e(nice(s))}</h3><dl>'+''.join(f'<div><dt>{e(nice(a))}</dt><dd>{rich(b)}</dd></div>' for a,b in r)+'</dl></section>') for s,r in controls(m['id']).items()]
        wrong=[x for x in G if x[0].startswith('When')]; G=[x for x in G if x not in wrong]+[('Every control',C)]+wrong+[('Beta and license',sect(BETA))]
        write(m['id'],page(m['n'],m['line'],m.get('pic',m['id']),None,G,M,m['id'],m['n']+'-manual.pdf',m['bg'],m['ink'])); lk[m['id']]=how
    tg=sect([t for t in TOG if t[1]!='Beta and license'])
    write('together',page('Playing together','How to build a track with AD-6, SH-812, MDL4 and LS-40.',None,None,[('Playing together',tg)],M,'together','Playing-together.pdf','#121413','#eceae2'))
    row=lambda n,href,line,pdf,bg,ink,pics:f'<div class="it" data-m="{href}" style="--c:{bg};--i:{ink}"><div class="x"><a class="n" href="{href}/">{n}</a><p>{e(line)}</p><div class="two"><a class="go" href="{href}/" aria-label="Read the {n} manual">Read</a><a class="lk" href="{pdf}" aria-label="{n} manual as PDF">PDF</a></div></div><a class="v" href="{href}/" tabindex="-1" aria-hidden="true">'+''.join(f'<img src="../i/{p}.webp" alt="">' for p in pics)+'</a></div>'
    idx='<div class="w head"><h1>Manuals</h1><p>One for each machine, and one about using them together. The same help is built into every plugin: click the ijoli logo at the top right of the panel.</p></div><div class="w list">'+''.join(row(m['n'],m['id'],m['line'],m['n']+'-manual.pdf',m['bg'],m['ink'],[m['id']]) for m in M)+row('Together','together','Same chords, same song form and one boss in the bass.','Playing-together.pdf','#121413','#eceae2',['sh-812','ad-6'])+'</div>'
    open(out+'index.html','w').write(shell('Manuals - ijoli instruments','Manuals for the ijoli instruments plugins, to read here or as PDF.','manuals/',idx,M,None,'../'))
    return lk
