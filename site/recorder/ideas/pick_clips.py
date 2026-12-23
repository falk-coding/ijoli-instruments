# slumpar 8 klipp per maskin (ett ur varje åttondel av filen) och lägger in dem på sidan
import sys,os,re,json,random,subprocess,numpy as np,contextlib,io
from concurrent.futures import ThreadPoolExecutor
H='./'; site=os.getcwd(); os.chdir(H); sys.path.insert(0,H)
import clips7,ad8
O=clips7.go(); T={m:{s.n:s.title for s in O[m][:50]} for m in O if m!='AD-6'}; T={'AD-6':{i+1:r.split('|')[0] for i,r in enumerate(ad8.R_)},**T}
SKIP={'mdl4':[14,47,48],'LS-40':[11,29],'KL-27':[16,*range(43,51)],'VO-84':[4,24,27,31],'FX-1':[41,44]}
key={'AD-6':'ad','SH-812':'sh','mdl4':'m','LS-40':'l','KL-27':'k','VO-84':'v','FX-1':'fx'}
base=lambda m,t: t.split(' on ')[0] if m=='FX-1' else re.sub(r' \d+$','',t) if m=='KL-27' else t
R=random.Random(20261223); pick={}
for m,t in T.items():
    ok=[n for n in t if n not in SKIP.get(m,[])]; sel=[]; seen=set()
    for k in range(8):
        c=[int(n) for n in ok[len(ok)*k//8:len(ok)*(k+1)//8]]; R.shuffle(c)
        n=next((n for n in c if base(m,t[n]) not in seen),c[0]); sel.append(n); seen.add(base(m,t[n]))
    f=R.choice(sel); pick[m]=[f]+[n for n in sel if n!=f]
def name(m,n):
    t=T[m][n]
    if m=='KL-27' and sum(base(m,T[m][x])==base(m,t) for x in pick[m])==1: t=base(m,t)
    return t
os.chdir(site); P=json.load(open('peaks.json'))
sh=lambda c:(lambda r:r.stdout+r.stderr)(subprocess.run(c,shell=True,capture_output=True,text=True))
def job(a):
    m,n=a; W=H+(f'p8/{n}.wav' if m=='AD-6' else f'p7/{m}-{n}.wav'); f=f'{key[m]}-{n}'; o=f'public/audio/{f}.mp3'
    sh(f'ffmpeg -v error -y -i {W} -af "areverse,silenceremove=start_periods=1:start_threshold=-70dB,areverse,volume=1dB,alimiter=limit=0.89:level=false:attack=1:release=35" -map_metadata -1 -b:a 160k {o}')
    x=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',o,'-ac','1','-f','f32le','-'],capture_output=True).stdout,'f4')
    q=np.array([np.sqrt((c**2).mean()) for c in np.array_split(x,64)]); q=(q/q.max())**.6
    s=open(H+(f'd/{n}.txt' if m=='AD-6' else f'k/{m}-{n}.txt')).read(); open(f'demos/{f}.txt','w').write(re.sub(r'.*?/host/t/v8?/','build/VST3/',s))
    return m,n,f,[round(float(sh(f'ffprobe -v error -show_entries format=duration -of csv=p=0 {o}'))),''.join('%x'%max(1,round(v*15)) for v in q)],s.count('\ntrack '),s.count('\ninsert '),re.findall(r'I:\s+(-[\d.]+)',sh(f'ffmpeg -hide_banner -nostats -i {o} -af ebur128 -f null -'))[-1]
with ThreadPoolExecutor(4) as e: res=list(e.map(job,[(m,n) for m in pick for n in pick[m]]))
g=open('gen.py').read(); old=re.findall(r"\n clips=\[(.*?)\](?=,)",g); assert len(old)==7
for o in old:
    for f in re.findall(r"\('(\w+)','",o):
        P.pop(f); os.remove(f'public/audio/{f}.mp3'); os.remove(f'demos/{f}.txt')
for (m,ns),o in zip(pick.items(),old): g=g.replace(f'clips=[{o}]','clips='+repr([(f'{key[m]}-{n}',name(m,n)) for n in ns]),1)
for m,n,f,p,tr,ins,l in res: P[f]=p; print(m,n,name(m,n),p[0],'spår',tr,'fx',ins,l)
json.dump(P,open('peaks.json','w')); open('gen.py','w').write(g)
