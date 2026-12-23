import os,json,math,sys
import comp3,comp5
from comp5 import *
from comp5 import st
from comp4 import C
_=None
DROP=set(tuple(x) for x in json.load(open('drop7.json'))) if os.path.exists('drop7.json') else set()
OUT={}
KL='60 %'
class Q(comp5.W):
    def __init__(s,m,title,bpm,t,ch,tail=3.5,scale=None):
        s.m=m;s.title=title;s.bpm=bpm;s.t=t;s.tail=tail;s.roles=[];s.role='x';s.names=[];s.o=[];s.film=False;s.pc=False;s.n=0;s.ch=[];b=0
        for l,c in ch: s.ch.append((b*4,l*4,c)); b+=l
        s.beats=b*4;s.bars=b;s.v={}
        for lo in range(36,70):
            seq=[];pv=None
            for a,l,c in s.ch:
                ps=[(t+x)%12 for x in C[c][1]]; pv=[near(p,lo) for p in ps] if pv is None else lead(pv,ps); seq.append(pv)
            s.v[lo]=seq
        s.o=[f'bpm {bpm}',f'beats {s.beats}',f'tail {tail}']
    def tr(s,v,p,lu): return comp3.T.tr(s,v,p,lu)
    def fx(s,preset='Start - Clean',**k):
        s.o+=[f'insert {V}FX-1.vst3',f'preset "{preset}"']; s.pc=False; return s.set(**k) if k else s
    def lp(s,c='6000'): return s.fx(**{'Filter On':'On','Cutoff':c,'Resonance':'0 %'})
    def room(s,mix=22,size=70,dark=60,c='6500'): return s.fx(**{'Filter On':'On','Cutoff':c,'Resonance':'0 %','Reverb On':'On','Reverb Size':f'{size} %','Reverb Dark':f'{dark} %','Reverb Mix':f'{mix} %'})
    def echo(s,t='3/16',mix=26,fb=45,rev=20,c='5500'): return s.fx(**{'Filter On':'On','Cutoff':c,'Resonance':'0 %','Echo On':'On','Echo Time':t,'Echo Feedback':f'{fb} %','Echo Dark':'60 %','Echo Wow':'8 %','Echo Mix':f'{mix} %','Reverb On':'On','Reverb Size':'70 %','Reverb Dark':'60 %','Reverb Mix':f'{rev} %'})
    def hold(s,ns,v=.8):
        for n in ns: s.nt(0,s.beats-.05,v,n)
        return s
    def end(s):
        k=(s.m,s.title)
        if k in DROP: return
        L=OUT.setdefault(s.m,[]); L.append(s); s.n=len(L)
        if s.n<=50 or os.environ.get('ALL'): open(f'k/{s.m}-{s.n}.txt','w').write('\n'.join(s.o)+'\n')
def bars(bpm,want=14): return max(4,2*round(want*bpm/480))
MIN=['i','VI/i','iv/i','i/b7','im','ii0/i','VI','iv7','v/i','i/5','VI#11','iv9']
PR=[('i','VI'),('i','iv/i'),('i','i/b7','VI'),('i','VI/i'),('im','ii0/i','im'),('i','v/i'),('i','iv7'),('i','VI#11','i/5'),('i','iv9'),('i','i/7','i/b7','vi0'),('i','bII/i'),('i7','iv6')]
def prog(k,b):
    p=PR[k%len(PR)]; q=b//len(p); r=[q]*len(p); r[-1]+=b-q*len(p); return list(zip(r,p))
# ---------------- AD-6
def ad():
    kits=[('Bunker Straight',128,18),('Steel Pulse',130,0),('Night Shift',124,16),('Late Hats',126,0),('Broken Shuffle',122,0),('Ghost Train',120,14),('Polymeter Drift',124,14),('Off-grid Toms',118,0),('Concrete Rumble',128,26),('Deep Hall Rumble',124,26),('Warehouse 4AM',130,18),('Sparse Ritual',112,14),
     ('Iron Gate',126,0),('Platform Nine',122,14),('Grey Tower',120,16),('Signal Box',124,0),('Pressure Line',128,20),('Clockwork Yard',118,0),('Night Freight',126,20),('Loose Cable',116,0),('Five Against Four',122,12),('Low Ceiling',124,18),('Slow Escalator',110,0),('Subway Draft',126,22),('Undertow',118,20),('Long Corridor',114,0),('Half Demolished',120,14),('Tide Tables',108,0),('Hydraulic',128,16),('Slow Reveal',122,16)]
    for i,(k,b,r) in enumerate(kits):
        s=Q('AD-6',k,b,33,[(bars(b),'i')],2.5).tr('AD-6',k,-18); s.set(**{'Clap Mute':'On','Kick Level':'42 %','Rumble Amount':f'{r*.45:.0f} %','Closed hat Level':'88 %','Open hat Level':'70 %','Snare Level':'90 %','Rim Level':'85 %','Tom low Level':'62 %','Tom mid Level':'70 %','Tom high Level':'74 %'}); s.room([8,14,20][i%3],60,55,'14000').end()
    H=['..9.','2.923.92','9.4.6','3.9.3.95','2392','..92..9.','.3.6','9.4','..9.2.9.','2394']; SN=['....8.......8...','....8.......8..2','............8...','....7.......7.3.','.......4....8...']
    PC=[('r','7....4....'),('l','.......8........'),('m','..........6.....6...'),('r','6..4..3'),('l','.....7......'),('m','...6...'),('r','..5'),('l','8..........')]
    B=[('Kick on the floor','9...'),('Empty platform','9.......'),('Broken pulse','9.....9...9.....'),('Three on four','9..9..9.9..9..9.'),('Slow machine','9.........7.....')]
    nm=['Two rooms down','Rim in five','Cold concrete','Seven steps','Nobody here','Wire and wood','Late train','Low tide','Grey morning','After closing','Tunnel lights','Half awake','Rain on steel','Last shift','Under the bridge','Pendulum','Dry ice','Distant yard','Black water','Final hour']
    for i,n in enumerate(nm):
        b=[118,122,126,96,124,104,128,88,120,110][i%10]; Z=bars(b); s=Q('AD-6',n,b,[33,36,38,31,34][i%5],[(Z,'i')],2.5); kk=B[i%5][1]
        s.dr('x',['Pinhole','Fog Signal','Needle Drop','Single Bulb'][i%4],[('k',kk,[(0,Z)],.95),('h',H[i%10],[(2 if i%2 else 0,Z)],.85),('s',SN[i%5],[(2,Z)],.8),(*PC[i%8],[(Z//2,Z)],.8)],[8,22,14][i%3],[0,14,0,16][i%4],**{'Kick Level':KL,'Closed hat Level':'88 %','Snare Level':'92 %','Rim Level':'88 %','Tom low Level':'60 %','Tom mid Level':'70 %'}); s.end()
# ---------------- SH-812
def shs():
    P=[('Muted Keys',.75,[0,_,2,1,_]),('Soft Keys',1.25,[2,_,1,0,_,3]),('Warm Tine Keys',.5,[0,2,1,_,3,2,_]),('Bell Keys',1.75,[1,0,_,2]),('Glass Keys',.75,[0,_,3,_,1,_,2]),('Harp Pluck',.5,[0,1,_,2,_]),('Muted Keys',1.25,[3,_,1,0,2,_,_]),('Warm Tine Keys',1.5,[2,1,_,0,3]),
       ('Soft Keys',.75,[0,1,2,_,3,_,2,1]),('Glass Keys',1.25,[1,_,0,2,_]),('Harp Pluck',.75,[2,_,_,1,0,_,_]),('Bell Keys',2.5,[3,2,1,_])]
    N=['Falling keys','Cold kitchen','Paper moon','Snow bells','Glass stairs','Threadbare','Seven doors','Unsent letter','Old projector','Frozen window','Dim corridor','Far bell']
    for i,((p,step,ix),n) in enumerate(zip(P,N)):
        b=[84,92,100,76,108,96][i%6]; s=Q('SH-812',n,b,[38,33,36,40,35,37][i%6],prog(i,bars(b))).keys(-18,p,['750 Hz','900 Hz','1.1 kHz'][i%3]); s.poly(0,s.bars,step,ix,55,.65,4); (s.echo(['3/16','1/4'][i%2],22) if i%2 else s.room(26)).end()
    F=[('Analog Strings','Last scene'),('Dark Pad','Grey harbour'),('Warm Pad','Slow goodbye'),('Touch Vibrato Strings','The empty house'),('Space Pad','No signal'),('Warm Blanket','Winter light'),('Chorus Strings','End titles'),('Glass Pad','Thin ice'),('Shimmer Pad','Faint memory'),('Two Moons Pad','Two moons'),('Soft Horns','Far shore')]
    for i,(p,n) in enumerate(F):
        b=[70,76,82][i%3]; s=Q('SH-812',n,b,[36,38,33,40,35][i%5],prog(i+3,bars(b)),5).film_(-18,0,[54,57,52][i%3],p,['900 Hz','1.2 kHz','1.6 kHz'][i%3]); s.set(**{'Amp Attack':'500 ms'}); s.room(26,80).end()
    A=[([0,_,0,_,1,_,_,0,2,_,_],'Slow burn',(.42,.62),30),([0,_,_,1,_,0,_,_,3,_,_,0,_],'Thirteen steps down',(.4,.6),24),([0,0,_,3,_,0,_],'Seven under',(.42,.58),35),([0,_,0,0,_,0,_,1],'Motorway at night',(.40,.55),15),([0,_,_,0,_,_,1,_],'Night bus',(.38,.54),20),([0,_,1,_,_,0,_,2,_],'Nine lives left',(.42,.64),40),([0,0,_,0,_,_,0,_,_,1],'Machine room',(.4,.6),45),([0,_,2,_,0,_,1,_,0,_,3],'Black corridor',(.44,.6),18)]
    for i,(ix,n,cut,r) in enumerate(A):
        b=[122,126,118,124,120,128,125,121][i]; s=Q('SH-812',n,b,[33,36,38,35][i%4],prog([5,1,10,3][i%4],bars(b))); s.acid(-18,0,s.bars,ix,38,.25,cut,f'{r} %').set(**{'Filter Env':'16 %','Filter Decay':'280 ms'}); (s.echo('3/16',18,40,12,'5000') if i%2 else s.room(14,55,55,'5000')).end()
    LD=[('Dark Lead','Half a sentence'),('Vibrato Flute','Alone on the ferry'),('Soft Sine Lead','Someone humming'),('Hollow Tri Lead','Hollow'),('Soft Horns','Fog horn'),('Classic Mono Lead','Streetlight')]
    for i,(p,n) in enumerate(LD):
        b=72+4*i; s=Q('SH-812',n,b,[38,33,36,40,35,37][i],prog(i*2,bars(b)),5).sh(p,-18,**{'Cutoff':'1.3 kHz','Resonance':'5 %','Amp Attack':'60 ms','Amp Release':'1.2 s'})
        x=0
        for j,(d,ix) in enumerate([(3,1),(1.5,2),(3.5,0),(2.5,2),(1.5,1),(4,0),(3,3),(2,1),(5,0)]*2):
            if x+d>s.beats: break
            s.nt(x,d*.94,.7,s.v[57][s.i(x)][ix]); x+=d
        s.echo('1/4',24,40,30,'4500').end()
    for i,(p,n) in enumerate([('Slow Tide Drone','Slow tide'),('Subharmonic Choir','Undertones'),('Divided Fifths Drone','Divided'),('Turbine Hall','Turbine hall'),('Gear Divider Drone','Gears below')]):
        s=Q('SH-812',n,90,[33,38,36,31,35][i],[(6,'i5')],5).sh(p,-18,**{'Cutoff':'1.1 kHz'}).hold([s_:=[45,50,48,43,47][i]]+([s_+7] if i in(0,3) else [])); s.room(30,85).end()
    for i,(p,b) in enumerate([('Far North 7',118),('Far North 9',112),('Glass Tide 7',108),('Glass Tide 16',116),('Signal Fires 5',120),('Signal Fires 7',122),('Deep Field 9',110),('Deep Field 15',124),('Hypnosis Five',126),('Four Against Three',114),('Undertone Bass',120),('Rail Yard',124),('Pressure Lead',118),('Euclid 3 of 8 Bass',122),('Clockwork Acid',126),('Rolling Minor',120)]):
        s=Q('SH-812',p,b,33,[(bars(b),'i')]).sh(p,-18).hold([45 if i%2 else 45]); s.room(18,60,60,'4500').end()
# ---------------- MDL4
def md():
    L=['Mist - Morning Fjord','Mist - Grey Light','Ice - Cornflower','Deep - Below the Surface','Dawn - After the Rain','Mist - Low Cloud','Mist - Wet Wool','Mist - Silver Birch','Mist - Slow Exhale','Ice - Glacier Mouth','Ice - Thin Air','Ice - Glass Lake','Ice - Aurora','Ice - Hoarfrost','Deep - Hull Pressure','Deep - Whale Road','Deep - Black Sand','Deep - Undertow','Dawn - First Light','Dawn - Marsh Birds','Dawn - Warm Stone','Dawn - Open Window','Night - Empty Road','Night - Sodium Lamp','Night - Last Train','Night - Moonless','Pulse - Clockwork Snow','Pulse - Seven Lanterns','Pulse - Thirteen Moons','Pulse - Wooden Rain','Pulse - Bell Tower','Pulse - Copper Wire','Pulse - Five Against Night','Cathedral - Stone Nave','Cathedral - Evensong','Cathedral - Crypt','Cathedral - Rose Window','Cathedral - Organ Loft','Break - Before the Drop','Break - Strobe Memory','Break - Concrete Choir','Still - One Tone','Still - Paper Lantern','Still - Long Distance','Still - Bare Room','Night - Cricket Field','Dub - Tape Harbour','Dub - Red Eye','Dawn - Harvest','Cathedral - Evensong#2','Cathedral - Crypt#2','Deep - Hull Pressure#2','Ice - Frost Night']
    for i,p in enumerate(L):
        b=112 if p[:5]=='Pulse' else [72,78,84][i%3]; t=p.split('#')[0]; s=Q('mdl4',p,b,[38,33,36,40,35,37,31][i%7],prog(i,bars(b)),5).tr('mdl4',t,-18)
        s.set(Transition='Direct',**{'Drone level':'16','Drone sub':'0','Pad level':'75','Cutoff':['2500 Hz','3500 Hz','4500 Hz'][i%3],'Crickets':'0','Wind':'6','Rain':'0','Sea':'0' if i%4 else '12','Echo time':'3/16','Echo':'14'})
        for (a,l,c),vs in zip(s.ch,s.v[[52,55,50][i%3]]): s.o.append(f'chord {a} {l-.04} 0.8 '+' '.join(map(str,sorted({near((s.t+C[c][0])%12,36)}|set(vs)))))
        if '#' in t+p[len(t):]: s.room(24,85)
        s.end()
# ---------------- LS-40
def ls():
    L=[x for x in open('q/list-LS-40.txt').read().split('\n') if ' - ' in x and ' = ' not in x and x!='Choir - Far Congregation' and x[:4]!='Near']
    i=0
    for n,(a,b_,c) in {'Far congregation':(0,12,1800),'Low choir':(0,-12,1500),'Choir at dusk':(0,7,1500),'Cold vespers, slow':(-12,0,2200),'Three voices':(0,12,2600),'Snow outside':(-12,-24,1200)}.items():
        s=Q('LS-40',n,72,[38,33,36,40,35,37][i],prog(i+1,6),5).tr('LS-40','Choir - Far Congregation',-18); s.set(Weather='0' if i%2 else '15',Coexist='0',Mystery='0',Drone='0',Cutoff=str(c)); s.set(**{'Layer 1 source':'CHOIR','Layer 1 pitch':f'{a} st','Layer 2 source':'CHOIR','Layer 2 pitch':f'{b_} st','Layer 3 on':'Off','Layer 4 on':'Off'})
        for k,(x,l,ch) in enumerate(s.ch): s.nt(x,l-.05,.8,s.v[54][k][0])
        s.end(); i+=1
    for i,p in enumerate(L):
        s=Q('LS-40',p,[72,78,84][i%3],[38,33,36,40,35,37,31][i%7],prog(i,[4,6][i%2]),5).tr('LS-40',p,-18)
        s.set(Coexist='0',Mystery='0',Drone='0',Attack='0.5',Cutoff=['2200','3000','3800'][i%3]); s.set(**{'Layer 1 source':'CHOIR','Layer 1 pitch':'0 st','Layer 1 level':'85','Layer 1 fine':'0 ct','Layer 1 on':'On','Layer 2 source':'CHOIR','Layer 2 pitch':['12 st','-12 st','12 st','0 st'][i%4],'Layer 2 level':['50','70','35','60'][i%4],'Layer 2 fine':'0 ct','Layer 2 on':'On','Layer 3 level':'22','Layer 4 level':'14'})
        for k,(x,l,c) in enumerate(s.ch):
            v=s.v[[52,55,49][i%3]][k]
            for n in([v[0]] if i%3==0 else sorted(set(v[:2+i%2]))): s.nt(x,l-.05,.8,n)
        s.end()
# ---------------- KL-27
def kls():
    R=[('strings',.75,[0,_,2,1,_]),('strings',1.25,[2,_,1,0,_]),('wire',1.75,[1,0,_,2]),('wire',.75,[0,1,_,2,3,_]),('strings',.5,[0,_,_,1,_,2,_]),('wire',1.25,[3,_,1,0]),('strings',1.5,[2,1,_,0,3]),('wire',2.5,[1,0,2]),('strings',.75,[3,2,1,0,_,_,_]),('wire',.5,[0,_,1,_,_,2,_,_,_]),('strings',1.75,[0,2,1]),('strings',2.5,[2,1,0,_])]
    N=['Night harp','Wire in the wind','Seven slow hammers','Rust and thread','Falling thread','Unlit stage','Attic strings','Three heavy notes','Down the stairs','Loose wire','Tower clock, far','Last string']
    for i,((v,step,ix),n) in enumerate(zip(R,N)):
        b=[78,86,94,72][i%4]; s=Q('KL-27',n,b,[38,33,36,40,35][i%5],prog(i,bars(b)),5); (s.strings if v=='strings' else s.wire)(-18,['2200','3000','3800'][i%3],'8',['42','55','34'][i%3]); s.poly(0,s.bars,step,ix,[55,50,57][i%3],.7,5); (s.echo('3/16',20) if i%2 else s.room(20)).end()
    M=[('Strings - Night Harp','Two harps'),('Strings - Hammered Wire','Wire duet')]
    for i,(p,n) in enumerate(M*11):   # två polyrytmer samtidigt i samma klipp
        b=[80,90,100,76][i%4]; s=Q('KL-27',f'{n} {i//2+1}',b,[36,38,33,35,40,31,37,34][i%8],prog(i+5,bars(b)),5); (s.wire if i%2 else s.strings)(-18,['2800','2000','3600'][i%3],'7',['40','50'][i//2%2]); s.poly(0,s.bars,[.75,1.25][i%2],[[0,_,2,_],[2,1,_],[3,_,0,_,1],[0,1,_,_,2]][i//3%4],[57,55][i%2],.6,4); s.poly(2,s.bars,[1.75,2.5,1.25,1.5,2.25,.5,1.75][i//2%7],[1,_,0],45,.75,6); s.room(24,80).end()
    PS=[x for x in open('q/list-KL-27.txt').read().split('\n') if ' - ' in x and ' = ' not in x]
    ch=[(0,7,12),(0,3,7),(0,7),(0,12,15)]
    for k in range(2):
        for i,p in enumerate(PS):
            b=[118,96,108,88,124][(i+2*k)%5]; s=Q('KL-27',p+('' if k==0 else ' (low)'),b,[33,36,38,35][(i+k)%4],[(bars(b),'i')],4).tr('KL-27',p,-18); s.set(Cutoff=['2500','3500','4500'][(i+k)%3],Echo='0',Beating='10',Noise='4',Damping='30'); s.hold([near(s.t%12,45 if k==0 else 33)+x for x in ch[(i+k)%4]]); (s.echo('3/16',18,40,14) if (i+k)%2 else s.room(18)).end()
# ---------------- VO-84
def vo():
    X='''I still leave the light on for you.|1|You never came back for the tape.|1
The last train left an hour ago.|2|There is nobody else on this platform.|2
Do you remember the sea?|1|I only remember the sound.|0
It was raining the night they closed the station.|0|It never really stopped.|0
Somebody is still transmitting.|4|From a house that is not there.|4
I called you from every city.|2|You were always asleep.|2
We are not alone in this building.|3|Turn off the music.|3
Tell her I waited.|2|Tell her the snow was beautiful.|2
This is the final broadcast.|0|Please stay where you are.|0
All systems are quiet tonight.|4|I have no one left to guard.|4
You said it would only take a minute.|1|That was eleven years ago.|1
The machine still knows my name.|2|I wish it would forget.|2
In a city without windows.|0|One man is still listening.|0
Close the door behind you.|3|It gets in with the cold.|3
I dream in someone else's voice.|5|Is that a malfunction?|5
There was a fire at the harbor.|1|Nobody asked about the piano.|1
Do not follow me down there.|2|I can hear it breathing.|2
Every winter the phone rings once.|0|He never picks it up.|0
I can hear the party through the wall.|1|I think they have forgotten me.|1
Lower the lights.|3|Let them think we have gone.|3
Memory at nine percent.|4|I would like to keep the ocean.|4
She walked into the fog.|0|And the fog kept walking.|0
Is anyone receiving this?|2|Anyone at all?|2
You look just like the photograph.|1|But the photograph is burning.|1
Midnight again.|0|It is always midnight here.|0'''.split('\n')
    PR_=['Wire - TV In The Next Room','Dream - Memory Of Her','Evil - Through The Wall','Dream - Slow Confession','Cinema - Leading Lady','Wire - Late Call','Tape - Third Generation','Evil - The Basement','Wire - Police Radio','Machine - Mainframe','Tape - Rental Copy','Cinema - Trailer Man','Machine - Self Aware','Wire - Elevator Speaker','Club - Stutter Announcer','Machine - Factory Reset','Evil - Played Backwards','Club - Warehouse PA','Tape - Eaten By The Player','Cinema - Coming Soon','Start - The Cast','Wire - Crowd Control','Club - One Word At A Time','Club - Acid Preacher']
    T3=['I leave it on every night.', 'And the clock has stopped.', 'And the cold.', 'Nobody asked why.', 'Every night at three.', 'Now it is me who cannot sleep.', 'And do not look up.', 'Tell her nothing else.', 'Help is not coming.', 'Goodnight, Doctor.', 'I still have your coat.', 'I wish we both could.', 'And no one is speaking.', 'It knows your name.', 'Please do not repair it.', 'It played for hours.', 'It sounds like you.', 'Not even tonight.', 'It is snowing in here.', 'Now we wait.', 'The rest you can delete.', 'We never found her shoes.', 'I will leave the channel open.', 'And I am running out of matches.', 'Nothing ever opens.']
    T=[l.split('|') for l in X]
    for i in range(50):
        a,ca,b,cb=T[i%25]; c=T3[i%25]; q=[(a,ca),(b,cb),(c,cb)]; q=q if i<25 else [q[2],q[0],q[1]]
        p=PR_[(i*7+i//25*3)%24]; s=Q('VO-84',q[0][0].rstrip('.?'),120,36,[(7,'i')],4).tr('VO-84',p,-18); s.o+=[f'line {j} "{x}" {y}' for j,(x,y) in enumerate(q)]
        for j,x in enumerate((.5,10,19)): s.nt(x,8.5,.9,36+j)
        k=i%5
        if k==0: s.fx(**{'Filter On':'On','Cutoff':'2200','Resonance':'0 %','Reverb On':'On','Reverb Size':'85 %','Reverb Dark':'60 %','Reverb Mix':'48 %'})
        elif k==1: s.echo('1/4',24,42,26,'3500')
        elif k==2: s.room(30,75,60,'3500')
        elif k==3: s.room(40,90,70,'2800')
        s.end()
# ---------------- FX-1
def fx():
    def src(s,k):
        B=s.bars
        if k=='beat': s.dr('x','Pinhole',[('k','9...',[(0,B)],.95),('h','2.923.92',[(0,B)],.85),('s','....8.......8...',[(0,B)],.8)],0,0,**{'Kick Level':KL,'Closed hat Level':'88 %','Snare Level':'92 %'}); s.o=s.o[:s.o.index([l for l in s.o if l.startswith('insert')][-1])]
        elif k=='broken': s.dr('x','Fog Signal',[('k','9.....9...9.....',[(0,B)],.95),('h','9.4.6',[(0,B)],.8),('s','....8.......8..3',[(0,B)],.8),('r','6..4..3',[(0,B)],.6)],0,0,**{'Kick Level':KL,'Closed hat Level':'88 %','Snare Level':'92 %','Rim Level':'85 %'}); s.o=s.o[:s.o.index([l for l in s.o if l.startswith('insert')][-1])]
        elif k=='pad': s.film_(-18,0,55,'Analog Strings','1.6 kHz').set(**{'Amp Attack':'400 ms'})
        elif k=='keys': s.keys(-18,'Muted Keys','1.1 kHz').poly(0,B,.75,[0,_,2,1,_],55,.65,3)
        elif k=='stab': s.ep(-18,[(0,(0,1,2)),(1.5,(1,2,3))],4,0,B,55,'Soft Keys','1.4 kHz',.6)
        elif k=='bass': s.acid(-18,0,B,[0,_,0,_,1,_,_,0,2,_,_],38,.25,(.44,.56),'20 %').set(**{'Filter Env':'16 %','Filter Decay':'280 ms'})
        elif k=='harp': s.strings(-18,'3200','5').poly(0,B,1.25,[2,_,1,0,_],55,.7,4)
        elif k=='voice': s.tr('VO-84','Cinema - Leading Lady',-18); s.o+=['line 0 "The last train left an hour ago." 1','line 1 "I still leave the light on for you." 1']; s.nt(.5,8,.9,36); s.nt(s.beats*.3,8,.9,37); s.nt(s.beats*.65,8,.9,36)
        elif k=='choir': s.choir(-18)
        s.pc=False; return s
    L=[('Drums - Warehouse Bus','beat'),('Drums - Warehouse Bus','broken'),('Drums - Parallel Smash','beat'),('Drums - Parallel Smash','broken'),('Drums - Broken Sampler','beat'),('Drums - Broken Sampler','keys'),('Drums - Concrete Room','broken'),('Drums - Concrete Room','beat'),('Bass - Warm Iron','bass'),('Bass - Angry Neighbour','bass'),('Bass - Warm Iron','keys'),('Pads - Slow Tide','pad'),('Pads - Slow Tide','harp'),('Pads - Breathing Fog','pad'),('Pads - Breathing Fog','keys'),('Pads - Frozen Air','pad'),('Pads - Frozen Air','voice'),('Synth - Hypnotic Echo','stab'),('Synth - Hypnotic Echo','keys'),('Synth - Seasick Tape','keys'),('Synth - Seasick Tape','pad'),('Synth - Wide Machine','harp'),('Synth - Wide Machine','stab'),('Synth - Acid Bath','bass'),('Synth - Acid Bath','stab'),('Movement - Bar Sweep','pad'),('Movement - Bar Sweep','beat'),('Movement - Sixteen Bar Opening','bass'),('Movement - Sixteen Bar Opening','pad'),('Movement - Jet Hangar','beat'),('Movement - Jet Hangar','pad'),('Movement - Six Stage','keys'),('Movement - Six Stage','stab'),('Pump - On The Floor','pad'),('Pump - On The Floor','choir'),('Pump - Double Time','pad'),('Space - Ghost Station','harp'),('Space - Ghost Station','voice'),('Space - Ghost Station','broken'),('Space - Behind The Wall','beat'),('Space - Behind The Wall','voice'),('Space - Polite Hall','keys'),('Space - Polite Hall','harp'),('Voice - Old Telephone','voice'),('Voice - Cinema Echo','voice'),('Voice - Cinema Echo','stab'),('Destroy - Meltdown','broken'),('Destroy - Meltdown','keys'),('Destroy - Meltdown','voice'),('Bass - Angry Neighbour','beat')]
    W_={'beat':'techno beat','broken':'broken beat','keys':'keys','bass':'bassline','pad':'string pad','harp':'metal harp','stab':'chords','voice':'voice','choir':'choir'}
    for i,(p,k) in enumerate(L):
        b=124 if k in('beat','bass') else [110,92,100][i%3]; B=bars(b,15); s=Q('FX-1',f'{p.split(" - ")[1]} on {W_[k]}',b,[33,38,36,35][i%4],prog(i,B),4); src(s,k); s.fx(p)
        d=max(4,B*4//8*2-B*4//8*2%4)   # torrt först, sedan effekten
        s.auto('Mix',0,d/4-.02,0,0); s.auto('Mix',d/4,d/4+.05,0,1); s.auto('Mix',d/4+.06,B,1,1); s.end()
def go():
    for f in(ad,shs,md,ls,kls,vo,fx): f()
    return OUT
if __name__=='__main__':
    import glob
    [os.remove(f) for f in glob.glob('k/*.txt')]; go(); print({k:len(v) for k,v in OUT.items()})
