import json,itertools
V='build/VST3/'
# (baston, toner) räknat från tonikan
C={'i':(0,[0,7,3,2]),'i7':(0,[0,7,3,10]),'im':(0,[0,7,3,0]),'i/7':(11,[0,7,3,11]),'i/b7':(10,[0,7,3,10]),'vi0':(9,[0,7,3,9]),'VI':(8,[0,7,3,8]),'VI/i':(0,[0,8,3,7]),
   'VI#11':(8,[0,8,3,2]),'i/5':(7,[0,7,3,2]),'v':(7,[2,7,5,10]),'v/i':(0,[2,7,5,10]),'V':(7,[2,7,5,11]),'Vb9':(7,[2,8,5,11]),'iv':(5,[0,8,5,7]),'iv7':(5,[0,8,5,3]),'iv6':(5,[0,8,5,2]),
   'iv/i':(0,[0,8,5,3]),'bII':(1,[0,8,5,1]),'bII/i':(0,[0,8,5,1]),'ii0':(2,[0,8,5,2]),'ii0/i':(0,[0,8,5,2]),'i5':(0,[0,7,2,0]),'iM':(0,[0,7,2,11])}
def near(pc,lo): return lo+(pc-lo)%12
def lead(prev,pcs):   # minsta rörelse, uppåt kostar mer, aldrig dubbla toner
    best=None
    u=list(dict.fromkeys(pcs)); sets=[pcs] if len(u)==4 else [u+[x] for x in u]
    for pm in (p for q in sets for p in itertools.permutations(q)):
        v=[];c=0
        for a,p in zip(prev,pm):
            o=min((a+((p-a)%12),a+((p-a)%12)-12),key=lambda n:(abs(n-a)*(1.6 if n>a else 1))); d=o-a; c+=abs(d)**1.4*(1.6 if d>0 else 1); v.append(o)
        if len(set(v))<len(set(pcs)): c+=50
        if best is None or c<best[0]: best=(c,v)
    return best[1]
EV='Cathedral - Evensong';OR='Cathedral - Organ Loft';CR='Cathedral - Crypt';HU='Deep - Hull Pressure';BA='Still - Bare Room';ON='Still - One Tone';ST='Cathedral - Stone Nave';WA='Dawn - Warm Stone';WALL='Evil - Through The Wall';HER='Dream - Memory Of Her'
class T:
    def __init__(s,n,bpm,t,ch,bed,cut=5500,tail=6):
        s.n=n;s.t=t;s.o=[f'bpm {bpm}'];s.ch=[];b=0;s.film=False
        for l,c in ch: s.ch.append((b*4,l*4,c)); b+=l
        s.beats=b*4; s.o+=[f'beats {s.beats}',f'tail {tail}']; s.cut=cut; s.names=[]; s.bpm=bpm; s.pc=False
        s.v={}
        for lo in range(40,68):
            seq=[];pv=None
            for a,l,c in s.ch:
                ps=[(t+x)%12 for x in C[c][1]]; pv=[near(p,lo) for p in ps] if pv is None else lead(pv,ps); seq.append(pv)
            s.v[lo]=seq
        p,lu,kw=bed; s.tr('mdl4',p,lu); s.set(Transition='Direct',**{'Echo time':'1/4','Feedback':'25','Echo':'8','Wind':'0','Rain':'0','Sea':'0','Crickets':'0','Pulse level':'0','Reverb':'62','Size':'66','Darkness':'68','Drone level':'30','Drone sub':'15'}); s.set(**kw)
        for (a,l,c),vs in zip(s.ch,s.v[53]): s.o.append(f'chord {a} {l-.04} 0.75 '+' '.join(map(str,sorted({near((t+C[c][0])%12,36)}|set(vs)))))
    raw={'Cutoff','Decay'}
    def i(s,x):
        for k,(a,l,c) in enumerate(s.ch):
            if x<a+l-1e-6: return k
        return len(s.ch)-1
    def tr(s,v,p,lu): s.pc=v in('mdl4','KL-27','LS-40','VO-84'); s.o+=[f'track {V}{v}.vst3',f'preset "{p}"',f'lufs {lu}']; s.names.append(f'{v}:{p}'); return s
    def set(s,**k):
        for a,b in k.items(): s.o.append(f'set "{a}" '+(f'= {float(b)/100:.4f}' if s.pc and b.isdigit() and a not in s.raw else f'"{b}"'))
        return s
    def nt(s,x,l,v,n): s.o.append(f'note {x:.5f} {l:.5f} {v:.3f} {n}')
    def choir(s,lu=-30):
        s.tr('LS-40','Choir - Far Congregation',lu); s.set(Weather='0',Coexist='0',Mystery='0',Drone='0',Cutoff='1800')
        for i,p in((1,0),(2,12)): s.set(**{f'Layer {i} source':'CHOIR',f'Layer {i} pitch':f'{p} st'})
        s.set(**{'Layer 3 on':'Off','Layer 4 on':'Off'}); s.nt(0,s.beats-.1,.8,near(s.t%12,54)); return s
    def sh(s,p,lu,**k): s.tr('SH-812',p,lu); s.set(**{'Analog Drift':'8 %','LFO > Pitch':'0','Glide':'0 ms','Delay Mix':'0 %'}); s.set(**k); return s
    def strings(s,lu,cut='2000',dec='9',hard='42'): s.tr('KL-27','Strings - Night Harp',lu); s.set(Hands='Off',Echo='0',Beating='8',Noise='2',Hardness=hard,Reverb='42',Size='75',Damping='6',Cutoff=cut,Decay=dec); return s
    def wire(s,lu,cut='1700',dec='9',hard='38'): s.tr('KL-27','Strings - Hammered Wire',lu); s.set(Hands='Off',Echo='0',Beating='8',Noise='2',Hardness=hard,Reverb='42',Size='75',Damping='6',Cutoff=cut,Decay=dec); return s
    def keys(s,lu,p='Muted Keys',cut='650 Hz'): return s.sh(p,lu,**{'Cutoff':cut,'Resonance':'5 %','Amp Decay':'6 s','Amp Release':'3 s','Filter Decay':'3 s','Reverb Mix':'28 %'})
    def poly(s,a,b,step,idx,lo,v=.6,hold=6):
        N=[];k=0;x=a*4
        while x<b*4-.01:
            c=idx[k%len(idx)]
            if c is not None: N.append([x,v*(.8+.2*((k*7)%5)/4)*min(1,.5+.5*(x-a*4)/12),s.v[lo][s.i(x)][c%4]+12*(c//4)])
            k+=1;x+=step
        for j,(x,g,n) in enumerate(N):   # klinga länge, men inte in i nästa ackord om tonen inte hör dit
            e=min([x+hold]+[y for y,_,m in N[j+1:] if m==n and y>x]); q=s.i(x); end=s.ch[q][0]+s.ch[q][1]
            if e>end and q+1<len(s.ch) and (n-s.t)%12 not in C[s.ch[q+1][2]][1]: e=end
            s.nt(x,max(.1,e-x-.02),g,n)
        return s
    def mat(s,lu=-25,a=0,cut='210 Hz',lo=31):   # malande basmatta: 0 resonans, låg cutoff, aldrig paus
        s.sh('Deep Saw Bass',lu,**{'Cutoff':cut,'Resonance':'0 %','Filter Env':'0 %','Osc2 Fine':'9','Unison Detune':'15 %','Amp Attack':'900 ms','Amp Release':'1.5 s','Amp Sustain':'100 %','LFO > Filter':'7 %','LFO Rate':'0.15','Drive':'65 %'})
        pn=None;st=None
        for x,l,c in s.ch:
            if x+l<=a*4: continue
            x=max(x,a*4); n=near((s.t+C[c][0])%12,lo)
            if n!=pn:
                if pn is not None: s.nt(st,x-st-.02,.8,pn)
                pn=n;st=x
        s.nt(st,s.beats-st-.1,.8,pn); return s
    def film_(s,lu=-20,a=0,lo=57,p='Analog Strings',cut='1.1 kHz'):   # sorglig pad: förhållningar som löses upp nedåt
        s.film=True; s.sh(p,lu,**{'Cutoff':cut,'Resonance':'0 %','Amp Attack':'1.4 s','Amp Release':'3.5 s','Amp Sustain':'90 %','Reverb Mix':'45 %'}); q=s.v[lo]; ev=[]
        for j in range(4):
            cur=None
            for k,(x,l,c) in enumerate(s.ch):
                if x+l<=a*4: continue
                x2=max(x,a*4); n=q[k][j]
                if cur and cur[1]==n: continue
                if cur:
                    d=cur[1]-n; y=x2+(min(4,l/2) if 0<d<=2 else 0); ev.append((cur[0],y-cur[0]-.03,cur[1])); cur=(y,n)
                else: cur=(x2,n)
            ev.append((cur[0],s.beats-cur[0]-.1,cur[1]))
        seen=set()
        for x,l,n in sorted(ev):
            if (round(x,2),n) not in seen: seen.add((round(x,2),n)); s.nt(x,l,.62,n)
        return s
    def drums(s,lu,ev,kit='Fog Signal',**k):   # ev: (ljud, [slag], styrka) över hela stycket
        s.tr('AD-6',kit,lu+(3 if s.n in(2,3,4,6,9,10,18) else 1.5))
        for v in 'Kick,Snare,Clap,Rim,Closed hat,Open hat,Cymbal,Tom low,Tom mid,Tom high'.split(','): s.set(**{v+' Sequencer':'Off'})
        s.set(**{'Rumble Amount':'0 %','Kick Cutoff':'3000 Hz','Kick Decay':'55 %','Kick Click':'12 %','Closed hat Cutoff':'7000 Hz','Rim Cutoff':'5000 Hz','Tom low Cutoff':'2500 Hz','Tom mid Cutoff':'3000 Hz','Tom low Decay':'65 %','Tom mid Decay':'55 %','Snare Cutoff':'4000 Hz','Clap Cutoff':'4000 Hz','Cymbal Cutoff':'6000 Hz'}); s.set(**k)
        N=dict(k=36,s=38,c=39,r=37,h=42,o=46,y=49,l=41,m=45,t=48)
        for w,xs,v in ev:
            for j,x in enumerate(xs):
                if x<s.beats-.5: s.nt(x,.1,v*(1 if j%3==0 else .82),N[w])
        s.o+=[f'insert {V}FX-1.vst3','preset "Start - Clean"']; s.pc=False; s.set(**{'Reverb On':'On','Reverb Size':'70 %','Reverb Dark':'55 %','Reverb Mix':'16 %'}); return s
    def tv(s,L,lu=-29,p='Wire - TV In The Next Room',cut=1500):   # en film i rummet bredvid
        s.tr('VO-84',p,lu+{2:6,3:-2,6:11,10:5,12:9,14:3,16:4,17:-3,18:1}.get(s.n,0)); s.set(**{'Reverb':'80','Size':'90','Double':'0'})
        for bar,key in L: s.nt(bar*4,8,.85,key)
        s.o+=[f'insert {V}FX-1.vst3','preset "Start - Clean"']; s.pc=False; s.set(**{'Filter On':'On','Cutoff':str(cut),'Resonance':'0 %','Reverb On':'On','Reverb Size':'88 %','Reverb Dark':'60 %','Reverb Mix':'72 %'}); return s
    def end(s):
        s.o+=[f'master {V}FX-1.vst3','preset "Start - Clean"']; s.pc=False
        s.set(**{'Drive On':'On','Drive':'10 %','Filter On':'On','Cutoff':str(s.cut),'Resonance':'0 %','Reverb On':'On','Reverb Size':'65 %','Reverb Dark':'75 %','Reverb Mix':'10 %'})
        open(f's3/{s.n}.txt','w').write('\n'.join(s.o)+'\n')
_=None
def ev(a,b,p,o=0):   # var p:e slag från takt a till b
    r=[];x=a*4+o
    while x<b*4-.01: r.append(x);x+=p
    return r
EV='Cathedral - Evensong';OR='Cathedral - Organ Loft';CR='Cathedral - Crypt';HU='Deep - Hull Pressure';BA='Still - Bare Room';ON='Still - One Tone';ST='Cathedral - Stone Nave';WA='Dawn - Warm Stone'
WALL='Evil - Through The Wall';HER='Dream - Memory Of Her'
def go():
    # A: syskon till 20 (3, 4, 5 och 7 samtidigt)
    s=T(1,85,38,[(5,'i'),(4,'VI/i'),(5,'im')],(EV,-22,{'Cutoff':'1300'})).strings(-21).poly(1,14,.75,[0,_,1,2,_],57).keys(-23).poly(3,14,1.25,[2,_,3],50).wire(-25).poly(5,14,1.75,[1,0],45)
    s.mat(-26,1).choir().drums(-19,[('k',ev(4,14,8),.85),('l',ev(5,14,7,1),.6),('r',ev(6,14,5,.5),.4)]).tv([(1,36),(6,39),(10,43)]).end()
    s=T(2,80,36,[(4,'i'),(3,'i/7'),(3,'i/b7'),(3,'vi0'),(2,'VI')],(OR,-23,{'Cutoff':'1200'})).film_(-20,0).strings(-23).poly(2,15,1.25,[0,2,_,1],57).mat(-26).choir(-32).drums(-20,[('k',ev(3,15,6),.8),('m',ev(5,15,7.5,2),.5)]).tv([(2,41),(8,36)],-30,HER).end()
    s=T(3,88,40,[(6,'i'),(4,'ii0/i'),(5,'im')],(EV,-22,{'Cutoff':'1200'})).wire(-21).poly(1,15,.75,[0,1,_,2],52).strings(-23).poly(2,15,1.25,[3,_,1,_],59).keys(-26,'Warm Tine Keys').poly(5,15,1.75,[2,1,_],57)
    s.mat(-25,2).drums(-18,[('k',ev(4,15,5),.85),('s',ev(7,15,16,4),.35),('h',ev(6,15,1.75,.5),.3)]).choir().tv([(0.5,43),(5,37),(11,39)]).end()
    s=T(4,76,33,[(4,'i'),(4,'VI#11'),(3,'iv'),(3,'i')],(CR,-23,{})).film_(-19,0,55).keys(-23).poly(1,14,1.5,[0,_,2,1,_],57).mat(-26).choir(-32).drums(-19,[('k',ev(3,14,8),.9),('k',ev(3,14,8,3.5),.5),('l',ev(6,14,12,6),.6)]).tv([(2,38),(8,41)],-30).end()
    # B: syskon till 16 (ett enda ackord) men med slagverk
    s=T(5,75,35,[(14,'i')],(OR,-22,{'Cutoff':'1000'})).wire(-20).poly(1,14,1.75,[0,2,_,3,1,_,2],54).strings(-24).poly(4,14,1.25,[1,_,0,_],47).mat(-25,2).choir(-29)
    s.drums(-18,[('k',ev(3,14,8),.9),('r',ev(4,14,3.5,1),.45),('l',ev(5,14,10,2.5),.6),('h',ev(8,14,1.25,.5),.25)]).tv([(1,42),(6,36),(10,39)]).end()
    s=T(6,82,37,[(14,'im')],(ON,-23,{'Cutoff':'1200'})).film_(-21,3,56).strings(-20).poly(1,14,1.25,[0,_,2,_,1,3,_],56).wire(-24).poly(3,14,2/3,[0,_,_,1,_],44).mat(-25).drums(-19,[('k',ev(4,14,5),.85),('m',ev(6,14,7,3),.5),('r',ev(5,14,5/3),.28)]).choir().tv([(2,43),(9,38)],-29,WALL).end()
    s=T(7,90,41,[(15,'i7')],(HU,-22,{})).keys(-20).poly(1,15,1.75,[0,1,_,2,3,_],53).strings(-24).poly(3,15,.75,[2,_,_,1,_,_,_],60).mat(-24).choir(-30).drums(-17,[('k',ev(4,15,7),.9),('l',ev(5,15,7,2.5),.6),('h',ev(7,15,.75,.25),.22),('c',ev(8,15,14,4),.35)]).tv([(1,39),(7,41),(11,36)]).end()
    # C: syskon till 1 (tre mot fyra, VI)
    s=T(8,80,33,[(5,'i'),(5,'VI'),(4,'i/5')],(CR,-23,{})).strings(-20).poly(1,14,.75,[0,2,1,_,3,1,2,_],57).film_(-21,5,57).mat(-26).drums(-18,[('k',ev(3,14,6),.85),('r',ev(4,14,3,1.5),.45),('l',ev(8,14,12,4.5),.6)]).choir(-31).tv([(2,36),(7,43)]).end()
    s=T(9,84,42,[(4,'i'),(4,'VI'),(3,'iv7'),(4,'i')],(ST,-23,{'Cutoff':'1200'})).wire(-20).poly(1,15,.75,[0,_,1,2,_,3],54).keys(-24,'Soft Keys').poly(4,15,1,[2,_,1],52).mat(-25,1).choir(-31).drums(-18,[('k',ev(3,15,8),.9),('k',ev(3,15,8,4.5),.55),('m',ev(5,15,3,2),.35),('h',ev(8,15,1.5,.75),.26)]).tv([(1,38),(6,37),(11,41)]).end()
    s=T(10,78,39,[(4,'i'),(4,'v/i'),(4,'VI'),(3,'i/5')],(BA,-23,{'Cutoff':'1200'})).film_(-19,0,56).strings(-23).poly(2,15,1.5,[1,2,_,0,_],58).mat(-26).choir(-32).drums(-20,[('k',ev(4,15,8),.85),('l',ev(5,15,9,3),.6)]).tv([(1.5,41),(8,39)],-30,HER).end()
    # D: syskon till 8 (frygisk drönare, pukor)
    s=T(11,78,38,[(5,'i5'),(4,'bII/i'),(5,'im')],(HU,-21,{})).strings(-21).poly(2,14,1.25,[0,2,_,1],50).mat(-24).choir(-29).drums(-17,[('l',ev(1,14,4),.8),('m',ev(3,14,3,1),.45),('k',ev(5,14,8),.9),('t',ev(7,14,5,2.5),.35)]).tv([(1,42),(6,43),(10,38)]).end()
    s=T(12,86,36,[(5,'i'),(4,'bII/i'),(3,'iv/i'),(3,'im')],(CR,-22,{})).film_(-20,2,55).wire(-23).poly(2,15,1.75,[1,_,0,2],48).mat(-24).drums(-18,[('l',ev(2,15,5),.75),('k',ev(4,15,10),.95),('r',ev(6,15,2.5,.75),.35)]).choir(-31).tv([(0.5,39),(7,36)],-29,WALL).end()
    s=T(13,72+3,40,[(5,'iM'),(5,'VI/i'),(4,'i5')],(HU,-21,{'Cutoff':'1500'})).keys(-22,'Warm Tine Keys').poly(1,14,2.5,[3,2,1,_],57,hold=9).strings(-24).poly(4,14,.75,[0,_,_,1,_],52).mat(-24).choir(-29).drums(-18,[('l',ev(2,14,7),.8),('k',ev(2,14,14,3.5),.9),('y',[36],.3)]).tv([(2,37),(9,43)]).end()
    # E: nya ackord
    s=T(14,82,38,[(3,'i'),(3,'V'),(3,'i/b7'),(3,'ii0'),(3,'im')],(EV,-23,{'Cutoff':'1300'})).film_(-19,0,57,'Dark Pad').strings(-23).poly(3,15,1.25,[0,1,_,2],56).mat(-26).choir(-33).drums(-19,[('k',ev(3,15,6),.85),('l',ev(6,15,12,4),.6)]).tv([(1,36),(9,41)],-30).end()
    s=T(15,92,35,[(4,'i'),(4,'iv6'),(4,'Vb9'),(4,'i')],(OR,-23,{'Cutoff':'1200'})).wire(-20).poly(1,16,1.25,[0,_,1,2,_,3,_],54).keys(-24).poly(4,16,.75,[1,_,_,0],47).mat(-25).drums(-17,[('k',ev(4,16,8),.9),('k',ev(4,16,8,2.75),.5),('s',ev(6,16,8,4),.4),('h',ev(6,16,1.25),.26)]).choir(-32).tv([(1,43),(6,42),(12,38)]).end()
    s=T(16,75,41,[(4,'VI#11'),(4,'i/5'),(3,'iv'),(3,'i')],(BA,-22,{'Cutoff':'1200'})).film_(-19,0,55,'Dark Pad','1.1 kHz').wire(-24).poly(2,14,1.75,[2,_,1,0,_],53).mat(-26).choir(-32).drums(-20,[('k',ev(4,14,12),.9),('l',ev(5,14,12,2),.65),('r',ev(6,14,5),.3)]).tv([(2,41),(8,37)],-30,HER).end()
    s=T(17,96,33,[(6,'i7'),(5,'ii0/i'),(5,'im')],(ON,-23,{'Cutoff':'1100'})).keys(-20,'Harp Pluck','800 Hz').poly(1,16,.75,[0,_,2,_,_,1,_],57).strings(-24).poly(4,16,1.25,[3,_,_,1],52).mat(-23).choir(-31).drums(-16,[('k',ev(4,16,4),.85),('r',ev(5,16,3.5,1.5),.42),('h',ev(8,16,1,.5),.24),('c',ev(8,16,16,12),.38)]).tv([(1,39),(8,43)],-28).end()
    s=T(18,79,37,[(4,'i'),(4,'v'),(4,'iv'),(3,'i')],(ST,-23,{'Cutoff':'1200'})).film_(-19,0,56).keys(-25,'Soft Keys').poly(2,15,1.25,[2,1,_,0,_],56).mat(-26).choir(-33).drums(-19,[('k',ev(4,15,8),.85),('m',ev(5,15,5,1),.4),('l',ev(8,15,14,6),.65)]).tv([(1,38),(6,36),(11,43)],-30).end()
    s=T(19,87,36,[(5,'i'),(5,'VI/i'),(5,'im')],(EV,-23,{'Cutoff':'1200'})).strings(-21).poly(1,15,.75,[0,_,1,_,2],55).wire(-23).poly(2,15,1.25,[1,_,2],48).keys(-25).poly(6,15,1.75,[3,_,0],55).mat(-24).drums(-17,[('k',ev(3,15,7),.9),('l',ev(5,15,5,2.5),.55),('r',ev(6,15,3,.75),.38)]).choir(-31).tv([(2,42),(10,39)]).end()
    s=T(20,85,38,[(5,'i'),(4,'VI/i'),(3,'iv/i'),(4,'im')],(EV,-22,{'Cutoff':'1300'})).strings(-21).poly(1,16,.75,[0,_,1,2,_],57).keys(-24).poly(3,16,1.25,[2,_,3],50).film_(-20,5,57).wire(-26).poly(5,16,1.75,[1,0],45).mat(-25,1).choir(-31).drums(-17,[('k',ev(4,16,8),.9),('l',ev(5,16,7,1),.65),('r',ev(6,16,5,.5),.42),('m',ev(9,16,3,2),.35)]).tv([(1,36),(7,41),(12,43)]).end()
if __name__=='__main__': go()
