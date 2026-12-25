#!/usr/bin/env python3
"""YouTube videos where our own panels play the song: one machine at a time in the frame, with a slow camera.
Run from the repo root: python3 site/brand/panels.py <demo program> <folder with "Title.flac" and "Title.jpg"> <work folder> <out folder> [Title ...]
The panels are filmed by site/recorder (FILM=...), each machine playing its own part of the score in site/demos. AD-6 shows the drums that are heard."""
import sys,os,subprocess,tempfile,re,numpy as np
from concurrent.futures import ThreadPoolExecutor
from PIL import Image,ImageDraw
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import video as V
# id, first bar of each machine (the last one stays to the end). Number after the name = which track of that machine, FXm = the master, FXp = the pumping insert.
CUTS={'Desolate and slow':('seven','0 MDL4|2 VO-84|4 LS-40|6 AD-6|8 KL-27|10 SH-812|12 AD-6|14 FXm'),
'Restless and melancholic':('seven-1','0 LS-40|1 VO-84|3 KL-27|5 SH-812|7 AD-6|9 MDL4|11 AD-6|14 FXm'),
'Dark and hypnotic':('seven-7','0 LS-40|1 VO-84|3 SH-812|5 KL-27|7 AD-6|9 MDL4|11 SH-812 2|13 AD-6|15 FXm'),
'Mournful and drifting':('seven-8','0 MDL4|2 VO-84|4 AD-6|6 KL-27|8 LS-40|10 SH-812|12 AD-6|14 FXm'),
'Cold and vast':('pulse-1','0 LS-40|1 VO-84|3 SH-812|5 AD-6|7 KL-27|9 VO-84|11 MDL4|13 AD-6|15 SH-812 2|18 FXm'),
'Weightless and pulsing':('pulse-3','0 MDL4|1 VO-84|3 KL-27|5 SH-812|7 AD-6|10 FXp|13 VO-84|15 LS-40|17 AD-6|20 FXm'),
'Deep and brooding':('pulse-5','0 LS-40|1 VO-84|3 SH-812|5 AD-6|7 SH-812 2|10 VO-84|12 FXp|15 MDL4|17 AD-6|20 FXm'),
'Fragile and uneasy':('pulse-9','0 SH-812|1 VO-84|3 LS-40|5 AD-6|8 VO-84|10 MDL4|12 SH-812 2|15 LS-40|17 AD-6|20 FXm'),
# page 2, techno: 32 bars, break 16-20, drop at 20
'Rolling sixteenths':('tech-1','0 AD-6|3 SH-812|6 FXp|8 SH-812 2|11 AD-6|14 KL-27|16 VO-84|18 MDL4|20 AD-6|22 SH-812|25 KL-27|27 AD-6|29 SH-812|32 FXm'),
'Pumping reese':('tech-2','0 SH-812|2 AD-6|5 FXp|8 KL-27|11 AD-6|14 SH-812 2|16 VO-84|18 MDL4|20 FXp|22 AD-6|24 SH-812|26 KL-27|28 AD-6|30 SH-812|32 FXm'),
'Acid grinder':('tech-3','0 SH-812|3 AD-6|6 FXp|8 SH-812|11 AD-6|13 KL-27|15 SH-812|16 VO-84|18 MDL4|20 AD-6|22 SH-812|25 KL-27|27 AD-6|29 SH-812|32 FXm'),
'Octave engine':('tech-5','0 AD-6|3 SH-812|6 LS-40|8 SH-812 2|11 AD-6|14 KL-27|16 VO-84|18 LS-40|20 SH-812|22 AD-6|25 FXp|27 KL-27|29 SH-812|32 FXm'),
'Sub and iron':('tech-6','0 SH-812|2 AD-6|5 FXp|8 KL-27|11 AD-6|14 KL-27 2|16 VO-84|18 MDL4|20 KL-27|22 AD-6|24 SH-812|27 FXp|29 AD-6|32 FXm'),
'Dirty half step':('tech-7','0 AD-6|2 SH-812|5 FXp|8 AD-6|11 SH-812|13 KL-27|15 SH-812 2|16 VO-84|18 MDL4|20 SH-812|22 AD-6|25 KL-27|27 SH-812|30 AD-6|32 FXm'),
'Growling triplets':('tech-9','0 SH-812|3 AD-6|6 FXp|8 KL-27|11 SH-812|14 SH-812 2|16 VO-84|18 MDL4|20 AD-6|22 SH-812|25 SH-812 2|27 KL-27|29 AD-6|32 FXm'),
'Full machine':('tech-10','0 SH-812|2 AD-6|5 LS-40|7 FXp|8 SH-812 2|11 AD-6|13 KL-27|15 SH-812|16 VO-84|18 LS-40|19 MDL4|20 AD-6|22 SH-812 2|24 SH-812|26 KL-27|28 AD-6|30 FXp|32 FXm')}
DRUM={36:('kick','Kick'),38:('snare','Snare'),39:('clap','Clap'),37:('rim','Rim'),42:('chh','Closed hat'),46:('ohh','Open hat'),49:('cym','Cymbal'),41:('tomL','Tom low'),45:('tomM','Tom mid'),48:('tomH','Tom high')}
# Camera squares: centre x, centre y, side. x in panel widths, y and side in panel heights. Every second visit uses the second move.
CAM={'AD-6':[((.36,.78,.52),(.40,.5,1)),((.62,.5,1),(.34,.80,.46))],'VO-84':[((.35,.5,1),(.30,.33,.60)),((.30,.30,.56),(.36,.5,1))],
'SH-812':[((.68,.5,1),(.36,.5,1)),((.36,.70,.60),(.40,.5,1))],'KL-27':[((.34,.5,1),(.66,.5,1)),((.40,.40,.6),(.5,.5,1))],
'LS-40':[((.29,.5,1),(.71,.5,1)),((.18,.72,.56),(.29,.5,1))],'MDL4':[((.71,.5,1),(.29,.5,1)),((.3,.3,.6),(.4,.5,1))],'FX-1':[((.29,.5,1),(.71,.5,1)),((.70,.70,.6),(.70,.5,1))]}
def score(i):
    head=[];tr=[]
    for l in open(f'site/demos/{i}.txt',encoding='utf8'):
        w=l.split()
        if not w or w[0][0]=='#': continue
        if w[0] in('track','master','insert'): tr.append([w[0],w[1].split('/')[-1][:-5].upper(),[l]])
        elif tr: tr[-1][2].append(l)
        else: head.append(l)
    return head,tr
def pick(tr,want):
    if want=='FXm': return [t for t in tr if t[0]=='master'][0]
    if want=='FXp': return [t for t in tr if t[0]=='insert' and 'Pump' in ''.join(t[2])][0]
    n,_,k=want.partition(' '); return [t for t in tr if t[0]=='track' and t[1]==n][int(k or 1)-1]
def blank(f):   # the panel sometimes isn't drawn in time: grey or black areas
    w,h=map(int,subprocess.run(['ffprobe','-v','error','-show_entries','stream=width,height','-of','csv=p=0',f],capture_output=True,text=True).stdout.strip().split(','))
    x=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',f,'-vf','fps=3,scale=160:120,format=gray','-f','rawvideo','-'],capture_output=True).stdout,'u1').reshape(-1,120,160)
    return len(x)==0 or any((q[60:].std()<4 or q[:60].std()<4 or q[:,110:].std()<4) for q in x)
def film(demo,work,name,head,t,bpm,a,b,scale=None):
    f=f'{work}/{name}.mkv'
    if os.path.exists(f): return f
    ls=['track '+t[2][0].split(' ',1)[1].split()[0]+'\n']+[l for l in t[2][1:] if l.split()[0] not in('mute','lufs')]; env=dict(os.environ,FILM=f,FILM_TRACK='0',FILM_FROM=str(a*240/bpm),FILM_TO=str(b*240/bpm),FILM_SCALE=str(scale or (1.5 if t[1] in('AD-6','SH-812') else 1.8)))
    if t[1]=='SH-812': env['FILM_PROP']='uiShowKeys=1'
    if t[1]=='AD-6':
        g={d[0]:[0]*32 for d in DRUM.values()}
        for l in ls:
            w=l.split()
            if w[0]=='note' and a*4<=float(w[1])<b*4-1e-6:
                if abs(float(w[1])*4-round(float(w[1])*4))>.02: continue   # triplets have no step of their own
                for x in w[4:]: g[DRUM[int(x)][0]][round(float(w[1])*4)%32]=round(float(w[3])*100)
        ls=[l for l in ls if l.split()[0] not in('note','chord') and not re.match(r'set ".* (Sequencer|Steps)"',l)]
        ls+=[f'set "{n} {p}\n' for _,n in DRUM.values() for p in('Sequencer" "On"','Steps" "32"')]
        env['FILM_PROP']='pattern='+';'.join(k+':'+' '.join(map(str,v)) for k,v in g.items())+';'
    # Bara fram till där klippet slutar: resten av låten behövs inte.
    s=f'{work}/{name}.txt'; open(s,'w',encoding='utf8').write(''.join(l for l in head if l.split()[0] in('bpm','start','song'))+f'beats {b*4}\ntail 1\n'+''.join(ls))
    for go in range(3):
        r=subprocess.run(['timeout','240','xvfb-run','-a','-s','-screen 0 3600x3000x24' if scale else '-screen 0 2400x1800x24',demo,s,f'{work}/{name}.wav'],env=env,capture_output=True,text=True)
        if r.returncode==0 and 'SAKNAS' not in r.stdout+r.stderr and os.path.exists(f) and not blank(f): return f
    raise SystemExit(f'{name}: {r.returncode} {(r.stdout+r.stderr)[-400:]}')
def plan(t,d):
    i,c=CUTS[t]; head,tr=score(i); bpm=V.SONGS[t][0]; bar=240/bpm; c=[x.split(' ',1) for x in c.split('|')]; out=[]; seen={}
    for k,(a,w) in enumerate(c):
        a=float(a); b=float(c[k+1][0]) if k+1<len(c) else d/bar; x=pick(tr,w); v=seen[x[1]]=seen.get(x[1],-1)+1
        parts=[(p,min(p+2,b)) for p in np.arange(a,b,2)] if x[1]=='AD-6' else [(a,b)]
        out.append((x,a,b,v%2,[(f'{i}-{k}-{int(p[0]*10)}',*p) for p in parts]))
    return head,bpm,out
def strip(src,t,name):
    d=tempfile.mkdtemp(); bpm,ms=V.SONGS[t]
    h=V.page(f'{src}/{t}.jpg',t,bpm,ms,0).replace(f'<span>{name}</span>',f'<span style="color:#ffac26;text-shadow:0 0 10px #ff8a1a">{name}</span>').replace('</style>','.m{opacity:1!important}.m span{color:#efe8da99}</style>')
    open(d+'/a.html','w').write(h)
    subprocess.run(['node','-e',"const {chromium}=require('playwright');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:1920,height:1080}});await p.goto('file://'+process.argv[1]+'/a.html');await p.evaluate(()=>document.fonts.ready);await p.waitForTimeout(300);await p.screenshot({path:process.argv[1]+'/a.png'});await b.close()})()",d],check=True)
    return np.array(Image.open(d+'/a.png').convert('RGB'))[836:884]
def frames(f,bg):
    w,h=map(int,subprocess.run(['ffprobe','-v','error','-show_entries','stream=width,height','-of','csv=p=0',f],capture_output=True,text=True).stdout.strip().split(','))
    p=subprocess.Popen(['ffmpeg','-v','error','-i',f,'-pix_fmt','rgb24','-f','rawvideo','-'],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL)
    last=None
    while len(x:=p.stdout.read(w*h*3))==w*h*3: last=np.frombuffer(x,'u1').reshape(h,w,3); yield last
    while True: yield last
def one(src,work,out,t):
    off,on=V.shots(src,t); v,d=V.levels(f'{src}/{t}.flac'); head,bpm,cl=plan(t,d); bar=240/bpm; names={x[0][1] for x in cl}; st={n:strip(src,t,n) for n in names}
    m=Image.new('L',(1520,1520),0); ImageDraw.Draw(m).rounded_rectangle((0,0,1519,1519),16,fill=255); mask=np.array(m.resize((760,760),Image.LANCZOS))[...,None]/255.; back=off[160:920,100:860]*(1-mask)
    N=len(v); p=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','1920x1080','-r','30','-i','-','-i',f'{src}/{t}.flac','-map','0:v','-map','1:a','-vf',f'fade=t=out:st={N/30-1.2:.2f}:d=1.2,scale=out_color_matrix=bt709:out_range=tv','-c:v','libx264','-preset','medium','-crf','19','-threads','2','-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-c:a','aac','-b:a','320k','-movflags','+faststart','-metadata',f'title={t}','-metadata','artist=ijoli instruments',f'{out}/{t}.mp4'],stdin=subprocess.PIPE)
    n=0
    for x,a,b,var,parts in cl:
        n0,n1=round(a*bar*30),min(N,round(b*bar*30)); c0,c1=CAM[x[1]][var]; src_f=None; k=-1
        while n<n1:
            j=sum(1 for q in parts[1:] if n>=round(q[1]*bar*30))
            if j!=k: k=j; src_f=frames(f'{work}/{parts[j][0]}.mkv',None)
            im=next(src_f); H,W=im.shape[:2]; u=(n-n0)/max(1,n1-n0-1); u=u*u*(3-2*u); cx,cy,q=[p0+(p1-p0)*u for p0,p1 in zip(c0,c1)]
            q=min(q*H,H,W)-2; X=min(max(cx*W-q/2,1),W-q-1); Y=min(max(cy*H-q/2,1),H-q-1)
            sm=np.array(Image.fromarray(im).resize((760,760),Image.LANCZOS,box=(X,Y,X+q,Y+q)))
            fr=V.draw(off,on,v[n]); fr[836:884]=st[x[1]]; fr[160:920,100:860]=(sm*mask+back).astype('u1'); p.stdin.write(fr.tobytes()); n+=1
    p.stdin.close(); assert p.wait()==0; print(t,round(d,1),flush=True)
if __name__=='__main__':
    demo,src,work,out=map(os.path.abspath,sys.argv[1:5]); T=sys.argv[5:] or list(CUTS); [os.makedirs(x,exist_ok=True) for x in(work,out)]
    jobs=[]
    for t in T:
        d=float(subprocess.run(['ffprobe','-v','error','-show_entries','format=duration','-of','csv=p=0',f'{src}/{t}.flac'],capture_output=True,text=True).stdout); head,bpm,cl=plan(t,d)
        jobs+=[(demo,work,n,head,x,bpm,a,b) for x,_,_,_,ps in cl for n,a,b in ps]
    print(len(jobs),'clips',flush=True)
    with ThreadPoolExecutor(4) as e: list(e.map(lambda j:film(*j),jobs))
    print('filmed',flush=True)
    if len(T)>1: 
        with ThreadPoolExecutor(3) as e: assert not any(e.map(lambda t:subprocess.run([sys.executable,__file__,*sys.argv[1:5],t]).returncode,T))
    else: one(src,work,out,T[0])
