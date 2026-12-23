# Bygger manualerna på sidan ur samma text som den inbyggda hjälpen: machines/*/guide/*.txt och shared/guide/together.txt.
# Ändra texten där, aldrig i public/manuals/. PDF: node pdf.js (körs efter den här).
import os,re,html,shutil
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
BETA=[t for t in TOG if t[1]=='Beta and licence']; assert BETA
INSTALL='''<section class="t" id="install"><h3>Install</h3>
<p><b>Mac.</b> macOS 11 or later, Apple silicon or Intel. VST3 and AU.</p><ol><li>Unzip the file and double-click <b>Install.command</b>.</li><li>If macOS stops it, open System Settings, Privacy &amp; Security, and choose Open Anyway.</li><li>Restart your DAW and look under Falk Instruments.</li></ol>
<p><b>Windows.</b> 64-bit Windows. VST3.</p><ol><li>Unzip everything and double-click <b>Install.bat</b>.</li><li>If Windows protects your PC, click More info and Run anyway. Then accept the administrator prompt.</li><li>Restart your DAW and look under Falk Instruments.</li></ol></section>'''
CSS='''@font-face{font-family:Mich;src:url(../f/Michroma-Regular.ttf);font-display:swap}
@font-face{font-family:Heros;src:url(../f/texgyreheros-regular.otf);font-display:swap}
@font-face{font-family:HerosCn;src:url(../f/texgyreheroscn-bold.otf);font-display:swap}
*{box-sizing:border-box;min-width:0}html{scroll-behavior:smooth;scroll-padding-top:20px}
body{margin:0;background:#d9dbd5;color:#121413;font:17px/1.55 Heros,Helvetica,Arial,sans-serif;overflow-x:clip}
a{color:inherit;text-underline-offset:3px}img{max-width:100%;display:block}
h1,h2,h3,h4{font-family:HerosCn,"Arial Narrow",sans-serif;line-height:1.1;margin:0;text-wrap:balance}
.w{max-width:1240px;margin:auto;padding-inline:max(16px,4vw)}
header{background:#121413;color:#eceae2}header .w{max-width:none;padding-inline:max(16px,2vw);display:flex;align-items:center;gap:22px;min-height:64px}
header .b{font:16px Mich,sans-serif;text-decoration:none;white-space:nowrap;display:flex;align-items:center;gap:12px;min-height:44px}header .b img{height:36px;filter:brightness(1.25)}
header nav{display:flex;gap:4px;overflow-x:auto;margin-left:auto;scrollbar-width:none}
header nav a{flex:none;font:13px Mich,sans-serif;text-decoration:none;padding:14px 9px;white-space:nowrap;border-bottom:3px solid transparent}header nav a:hover,header nav a[aria-current]{border-color:currentColor}
.top{background:var(--c);color:var(--i)}.top .w{display:grid;grid-template-columns:minmax(0,5fr) minmax(0,7fr);gap:clamp(24px,5vw,72px);align-items:center;padding-block:clamp(32px,4vw,56px)}
.top h1{font:clamp(32px,4.4vw,58px)/1.1 Mich,sans-serif}.top p{font-size:21px;line-height:1.35;margin:12px 0 24px}.top img{border-radius:6px;box-shadow:0 2px 0 #0006,0 16px 34px #0007;width:100%}
.go{display:inline-flex;align-items:center;min-height:48px;padding:0 20px;border-radius:5px;background:var(--i);color:var(--c);text-decoration:none;font:19px HerosCn,sans-serif}
.lk{display:inline-flex;align-items:center;min-height:48px;padding:0 8px}.two{display:flex;flex-wrap:wrap;gap:12px}
.doc{display:grid;grid-template-columns:minmax(0,270px) minmax(0,1fr);gap:clamp(24px,5vw,80px);padding-block:clamp(32px,4vw,60px)}
.toc{position:sticky;top:24px;align-self:start;max-height:calc(100vh - 48px);overflow:auto;font-size:15px;line-height:1.35}
.toc div{margin-bottom:20px}.toc b{display:block;font:17px HerosCn,sans-serif;margin:0 0 4px}.toc a{display:block;padding:5px 0;text-decoration:none}.toc a:hover{text-decoration:underline}
.txt{max-width:720px}.txt h2{font-size:clamp(30px,3.4vw,42px);margin:64px 0 26px;padding-top:20px;border-top:2px solid}.txt h2:first-child{margin-top:0;padding-top:0;border:0}
.t{margin:0 0 38px}.t h3{font-size:25px;margin-bottom:8px}.t p{margin:8px 0}.t ol,.t ul{margin:8px 0;padding-left:24px}.t li{margin:5px 0;padding-left:4px}
b{font-weight:400;font-family:HerosCn,sans-serif;letter-spacing:.01em}.p{border-bottom:1px solid #1214137a}
.t dl{margin:10px 0 0;border-top:1px solid #12141355}.t dl div{display:grid;grid-template-columns:minmax(0,190px) minmax(0,1fr);gap:4px 20px;padding:9px 0;border-bottom:1px solid #12141330}dt{font-family:HerosCn,sans-serif;font-size:16px}dd{margin:0}
.list{display:grid;gap:3px;padding-block:0 clamp(40px,6vw,84px)}.it{display:grid;grid-template-columns:200px minmax(0,1fr) auto;gap:14px 28px;align-items:center;background:var(--c);color:var(--i);padding:16px 22px;border-radius:5px}
.it .n{font:24px Mich,sans-serif;text-decoration:none}.head{padding-block:clamp(36px,5vw,72px) 30px}.head h1{font-size:clamp(42px,6vw,76px)}.head p{font-size:19px;max-width:58ch;margin:16px 0 0}
footer{background:#121413;color:#eceae2}footer .w{padding-block:34px;display:flex;flex-wrap:wrap;gap:14px 32px;font-size:15px}
a:focus-visible{outline:3px solid #ffab4a;outline-offset:3px}
@media(max-width:820px){header .w{flex-wrap:wrap;gap:0 20px;padding-top:6px}header nav{margin:0;width:100%}header nav a{padding:10px 9px}.top .w,.doc{grid-template-columns:minmax(0,1fr)}.toc{position:static;max-height:none;columns:2;column-gap:24px}.toc div{break-inside:avoid;margin-bottom:14px}.toc a{padding:8px 0}.it{grid-template-columns:minmax(0,1fr)}.t dl div{grid-template-columns:minmax(0,1fr)}}
@media(prefers-reduced-motion:reduce){html{scroll-behavior:auto}}
@media print{@page{size:A4}body{background:#fff;font-size:10.5pt;line-height:1.45}header,footer,.two{display:none}.w{padding:0}.top{border-radius:4px;-webkit-print-color-adjust:exact;print-color-adjust:exact}.top .w{padding:22px 24px;grid-template-columns:1fr}.top p{margin:8px 0 0;font-size:13pt}.top img{box-shadow:none;width:auto;max-height:105mm}
.doc{display:block;padding-top:22px}.toc{position:static;max-height:none;columns:4;column-gap:18px;font-size:8.5pt;break-inside:avoid;break-after:page}.toc div{break-inside:avoid;margin-bottom:12px}.toc a{padding:2px 0}.txt{max-width:none}.txt h2{font-size:23pt;margin:26px 0 16px;padding-top:12px;break-after:avoid}.t{margin-bottom:20px;break-inside:avoid}.t.long{break-inside:auto}.t h3{font-size:14.5pt;break-after:avoid}.t dl div{break-inside:avoid;padding:5px 0;grid-template-columns:160px 1fr}}
'''
def shell(title,desc,path,main,M,cur,up):
    nav=''.join(f'<a href="{up}#{m["id"]}">{m["n"]}</a>' for m in M)+f'<a href="{up}manuals/" aria-current="page">Manuals</a>'
    return f'''<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>{title}</title><meta name="description" content="{e(desc)}"><link rel="canonical" href="https://falkinstruments.com/{path}"><link rel="icon" href="{up}i/icon.png"><link rel="stylesheet" href="{up}manuals/manual.css"></head><body>
<header><div class="w"><a class="b" href="{up}"><img src="{up}i/logo.png" alt="">Falk Instruments</a><nav aria-label="Machines">{nav}</nav></div></header>
<main>{main}</main><footer><div class="w"><span>Falk Instruments</span><a href="{up}manuals/">Manuals</a><span>VST3 for Mac and Windows, AU for Mac</span></div></footer></body></html>'''
def page(name,line,img,ver,groups,M,cur,pdf,bg,ink):
    toc=''.join(f'<div><b>{e(g)}</b>'+''.join(f'<a href="#{i}">{e(nice(t))}</a>' for i,t,_ in ts)+'</div>' for g,ts in groups)
    txt=''.join(f'<h2>{e(g)}</h2>'+''.join(h for _,_,h in ts) for g,ts in groups)
    ids=[i for _,ts in groups for i,_,_ in ts]; assert len(ids)==len(set(ids)),ids
    pic=f'<img src="../../i/{img}.webp" alt="The {name} panel">' if img else ''
    return shell(f'{name} manual - Falk Instruments',f'Manual for {name}. {line}',f'manuals/{cur}/',f'<div class="top" style="--c:{bg};--i:{ink}"><div class="w"><div><h1>{name}</h1><p>{e(line)}</p><div class="two"><a class="go" href="../{pdf}">Download as PDF</a>'+(f'<a class="lk" href="../../#{cur}">See and hear the {name}</a>' if img else '')+f'</div></div>{pic}</div></div><div class="w doc"><nav class="toc" aria-label="Contents">{toc}</nav><div class="txt">{txt}</div></div>',M,cur,'../../')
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
        wrong=[x for x in G if x[0].startswith('When')]; G=[x for x in G if x not in wrong]+[('Every control',C)]+wrong+[('Beta and licence',sect(BETA))]
        write(m['id'],page(m['n'],m['line'],m.get('pic',m['id']),None,G,M,m['id'],m['n']+'-manual.pdf',m['bg'],m['ink'])); lk[m['id']]=how
    tg=sect([t for t in TOG if t[1]!='Beta and licence'])
    write('together',page('Playing together','How to build a track with AD-6, SH-812, MDL4 and LS-40.',None,None,[('Playing together',tg)],M,'together','Playing-together.pdf','#121413','#eceae2'))
    row=lambda n,href,line,pdf,bg,ink:f'<div class="it" style="--c:{bg};--i:{ink}"><a class="n" href="{href}/">{n}</a><span>{e(line)}</span><span class="two"><a class="go" href="{href}/">Read</a><a class="lk" href="{pdf}">PDF</a></span></div>'
    idx='<div class="w head"><h1>Manuals</h1><p>One for each machine, and one about using them together. The same help is built into every plugin: click the Falk logo at the top right of the panel.</p></div><div class="w list">'+''.join(row(m['n'],m['id'],m['line'],m['n']+'-manual.pdf',m['bg'],m['ink']) for m in M)+row('Together','together','Same chords, same song form and one boss in the bass.','Playing-together.pdf','#121413','#eceae2')+'</div>'
    open(out+'index.html','w').write(shell('Manuals - Falk Instruments','Manuals for all seven Falk Instruments plugins, to read here or as PDF.','manuals/',idx,M,None,'../'))
    return lk
