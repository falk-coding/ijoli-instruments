#!/usr/bin/env python3
# Ten sketches, 20 s each: straight kick and a grinding bass line. Writes <out folder>/1.txt … 10.txt.
import math,sys,os
V='build/VST3/'; _=None
def tune(hz,pcs,lo,hi):
    m=69+12*math.log2(hz/440); return min((n-m for n in range(lo,hi) if n%12 in pcs),key=abs)
def ev(a,b,p,o=0):
    r=[];x=a+o
    while x<b-.01: r.append(x); x+=p
    return r
class T:
    def __init__(s,n,bpm,t): s.n=n; s.t=t; s.bpm=bpm; s.beats=48; s.o=[f'bpm {bpm}',f'beats {s.beats}','tail 2']
    def tr(s,v,p,lu,**k): s.o+=[f'track {V}{v}.vst3',f'preset "{p}"',f'lufs {lu}']; return s.set(**k)
    def fx(s,p,**k): s.o+=[f'insert {V}FX-1.vst3',f'preset "{p}"']; return s.set(**k)
    def set(s,**k):
        for a,b in k.items(): s.o.append(f'set "{a.replace("_"," ")}" '+(f'= {b:.4f}' if isinstance(b,float) else f'"{b}"'))
        return s
    def nt(s,x,l,v,n):
        if x<s.beats-.05: s.o.append(f'note {x:.5f} {l:.5f} {v:.3f} {n}')
    def auto(s,p,a,b,x,y): s.o.append(f'auto "{p}" {a} {b} {x} {y}'); return s
    def pump(s,a=70,**k): return s.fx('Pump - On The Floor',Pump=f'{a} %',**k)
    def seq(s,pat,root,a=0,b=48,step=.25,gate=.7,v=.8,acc=(0,),slide=()):   # pat: halvtoner från grundtonen, None = paus. Börjar om med mönstrets egen längd.
        k=0; x=a
        while x<b-.01:
            c=pat[k%len(pat)]; j=k%len(pat)
            if c is not None:
                for q in (c if isinstance(c,tuple) else (c,)): s.nt(x,step*(1.15 if j in slide else gate),min(1,v*(1.2 if j in acc else .84)),root+q)
            k+=1; x+=step
        return s
    def bass(s,p,lu,cut,res=20,env=25,dec=170,drive=55,rel=80,**k):
        return s.tr('SH-812',p,lu,**{'Analog Drift':'8 %','LFO > Pitch':'0','Delay Mix':'0 %','Reverb Mix':'0 %','Chorus':'Off','Seq Mode':'Off','Cutoff':cut,'Resonance':f'{res} %','Filter Env':f'{env} %','Filter Decay':f'{dec} ms','Drive':f'{drive} %','Amp Release':f'{rel} ms',**k})
    def drums(s,e,lu=-13.5,kit='Pinhole',rumble=0,drive=62,body=78,verb=9,**k):
        t=s.t%12; kt=tune(48,{t},24,38); f=48*2**(kt/12)
        s.tr('AD-6',kit,lu)
        for v in 'Kick,Snare,Clap,Rim,Closed hat,Open hat,Cymbal,Tom low,Tom mid,Tom high'.split(','): s.set(**{v+' Sequencer':'Off'})
        q={'Rumble Amount':f'{rumble} %','Rumble Decay':'62 %','Rumble Tone':'140 Hz','Rumble Drive':'45 %','Rumble Duck':'78 %','Kick Tune':f'{kt:.2f} st','Kick Drive':f'{drive} %','Kick Sweep':'42 %','Kick Cutoff':'7000 Hz','Kick Decay':'48 %','Kick Click':'26 %','Kick Level':'85 %',
           'Tom high Tune':f'{12*math.log2(2*f/175):.2f} st','Tom high Decay':'28 %','Tom high Sweep':'42 %','Tom high Noise':'5 %','Tom high Drive':'85 %','Tom high Cutoff':'2800 Hz','Tom high Level':f'{body} %','Tom high Pan':'0 %',
           'Tom low Tune':f'{tune(85,{t},33,48):.2f} st','Tom mid Tune':f'{tune(125,{t,(s.t+7)%12},40,54):.2f} st','Tom low Drive':'55 %','Tom mid Drive':'55 %','Tom low Cutoff':'2500 Hz','Tom mid Cutoff':'3000 Hz',
           'Closed hat Cutoff':'11000 Hz','Open hat Cutoff':'10000 Hz','Clap Cutoff':'6500 Hz','Clap Drive':'25 %','Rim Cutoff':'6000 Hz','Rim Drive':'25 %','Snare Cutoff':'6000 Hz','Closed hat Level':'70 %','Open hat Level':'62 %','Closed hat Pan':'12 %','Rim Pan':'-25 %'}
        q.update(k); s.set(**q); G=dict(k=36,s=38,c=39,r=37,h=42,o=46,y=49,l=41,m=45)
        for w,xs,v in e:
            for x in xs:
                s.nt(x,.1,v*(1 if x%1==0 or w!='h' else .86),G[w])
                if w=='k': s.nt(x,.1,v,48)
        return s.fx('Start - Clean',**{'Reverb On':'On','Reverb Size':'35 %','Reverb Dark':'55 %','Reverb Mix':f'{verb} %'})
    def drone(s,p='Deep - Hull Pressure',lu=-27,ch=(0,7,12,15),cut=1500.,pump=60):
        s.tr('mdl4',p,lu,Transition='Direct',**{'Wind':.05,'Rain':0.,'Sea':0.,'Crickets':0.,'Pulse level':0.,'Drone sub':0.,'Drone level':.2,'Reverb':.6,'Size':.6,'Darkness':.6}); s.o.append(f'chord 0 47.9 0.75 '+' '.join(str(s.t%12+48+c) for c in ch)); return s.pump(pump,**{'Filter On':'On','Filter Type':'High pass','Cutoff':'170 Hz','Resonance':'0 %'})
    def metal(s,p,lu,pat,root,a,verb=.25,**k):
        s.tr('KL-27',p,lu,**{'Hands':'Off','Echo':.12,'Reverb':verb,**k}); return s.seq(pat,root,a,48,gate=.5,v=.7)
    def loop(s,p,lu,pat,root,a,cut,step=.25,echo=22,gate=.5,**k):   # hypnotisk slinga med eko
        s.tr('SH-812',p,lu,**{'Analog Drift':'8 %','LFO > Pitch':'0','Delay Mix':'0 %','Seq Mode':'Off','Reverb Mix':'12 %','Cutoff':cut,**k}); s.seq(pat,root,a,48,step,gate,.7)
        return s.fx('Synth - Hypnotic Echo',**{'Echo Mix':f'{echo} %'})
    def say(s,x,key,lu=-23,p='Wire - TV In The Next Room',cut=2600):
        s.tr('VO-84',p,lu,Double=0.); s.nt(x,8,.9,key); return s.fx('Start - Clean',**{'Filter On':'On','Cutoff':str(cut),'Resonance':'0 %','Reverb On':'On','Reverb Size':'70 %','Reverb Dark':'60 %','Reverb Mix':'38 %'})
    def choir(s,lu=-28,ch=(0,7)):
        s.tr('LS-40','Choir - Far Congregation',lu,Drone=0.,Weather=0.,Coexist=0.,Mystery=0.); 
        for c in ch: s.nt(0,47.8,.8,s.t%12+48+c)
        return s.pump(75,**{'Filter On':'On','Filter Type':'High pass','Cutoff':'170 Hz','Resonance':'0 %'})
    def end(s,out):
        s.o+=[f'master {V}FX-1.vst3','preset "Start - Clean"']; s.set(**{'Drive On':'On','Drive':'16 %'}); open(f'{out}/{s.n}.txt','w').write('\n'.join(s.o)+'\n')
K=[x for x in ev(0,48,1) if x not in(31,)]      # kicken andas ett slag före 32
KK=[x for x in ev(0,48,1) if x not in(30,31)]
OFF=lambda a:ev(a,48,1,.5)
NAMES={}
def go(out):
    def N(n,name,bpm,t): NAMES[n]=(name,bpm); return T(n,bpm,t)
    # 1 rullande sextondelar som andas mot kicken
    s=N(1,'Rolling sixteenths',130,29).bass('Fat Ladder Bass',-15,'260 Hz',18,22,150,60,**{'Mix Sub':'45 %'}).seq([_,0,0,0]*3+[_,0,3,0],41,acc=(1,5,9,13)).auto('Cutoff',0,48,0.41,0.66).pump(62)
    s.loop('Warehouse Stab',-23,[_,_,0,_,_,_,_,0,_,_,_,_,0,_,_,_],53,16,'900 Hz').drums([('k',K,.92),('o',OFF(8),0.77),('c',ev(16,48,2,1),.45),('h',ev(16,48,0.42),.2)],rumble=35).drone().end(out)
    # 2 lång reese som pumpar
    s=N(2,'Pumping reese',126,31).bass('Reese Ladder',-15,'320 Hz',10,8,400,65,140,**{'Amp Sustain':'100 %'}).seq([0,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_]*1,31,step=.25,gate=15.6).seq([_]*32+[_]*24+[1]+[_]*7,31,gate=7.4).auto('Cutoff',0,48,0.43,0.68).fx('Pump - Double Time',Pump='82 %')
    s.metal('Tubes - Hollow Pulse',-23,[0,_,_,7,_,_,0,_,_,3,_,_],55,16).drums([('k',KK,.92),('h',OFF(8),0.68),('r',ev(16,48,4,.75)+ev(16,48,4,2.5),.4),('c',ev(16,48,2,1),.4)],rumble=30).drone(lu=-28).end(out)
    # 3 syra som skruvas upp
    s=N(3,'Acid grinder',134,33).bass('Acid Line',-14.5,'300 Hz',62,45,140,60,60,Glide='45 ms',**{'Mix Sub':'30 %'}).seq([0,0,_,0,12,_,0,1,_,0,0,3,_,0,10,12],45,gate=.62,acc=(0,4,11),slide=(6,14)).auto('Cutoff',0,48,0.39,0.70).auto('Resonance',0,48,.45,.72).pump(45)
    s.drums([('k',K,.92),('o',OFF(8),0.77),('h',ev(8,48,0.42),.2),('c',ev(16,48,2,1),.45),('s',ev(28,32,.25),.3)],rumble=30).drone('Break - Warehouse Fog',-28).end(out)
    # 4 tre mot fyra, byter plats hela tiden
    s=N(4,'Three against four',132,30).bass('Rubber Bass',-15,'340 Hz',25,35,130,55,**{'Mix Sub':'45 %'}).seq([0,_,0]*4+[_,0,0,3],42,gate=.75,acc=(0,3,6,9)).auto('Cutoff',0,48,0.43,0.66).pump(55)
    s.loop('Muted Keys',-22,[12,_,_,7,_,_,15,_,_,10,_,_],54,8,'1.2 kHz',echo=26).metal('Plates - Anvil Line',-26,[_,_,0,_,_,_,_,0],54,24).drums([('k',K,.92),('h',ev(8,48,0.42),.24),('o',OFF(16),0.68),('c',ev(16,48,4,3),.42)],rumble=35).end(out)
    # 5 oktavstuds
    s=N(5,'Octave engine',128,33).bass('Octave Saw Bass',-15,'380 Hz',15,28,160,60).seq([_,_,0,_,_,_,12,_,_,_,0,_,_,0,12,_],33,gate=.85).seq([_,0,_,0,_,0,_,0,_,0,_,0,_,_,_,3],33,gate=.55,v=.6).auto('Cutoff',0,48,0.45,0.70).pump(60)
    s.loop('Glass Keys',-23,[0,_,_,_,_,3,_,_,_,_,7,_,_,_,_,10],57,16,'1.4 kHz',echo=30).drums([('k',K,.92),('o',OFF(8),0.82),('h',ev(24,48,0.42),.2),('c',ev(16,48,2,1),.45)],rumble=20).choir().end(out)
    # 6 djup sub och järn
    s=N(6,'Sub and iron',124,28).bass('Sub Monster',-15.5,'240 Hz',12,18,220,70,120,**{'Mix Sub':'50 %'}).seq([0,_,0,0,_,0,0,_,0,_,0,0,_,0,_,1],40,gate=.8,acc=(2,5,10)).auto('Cutoff',0,48,0.46,0.70).pump(65)
    s.metal('Plates - Boiler Room',-20,[_,_,0,_,_,0,_,_,_,_,0,_,0,_,_,_],52,8).metal('Bells - Broken Chime',-27,[0]+[_]*22,64,16,.5).drums([('k',KK,.94),('m',ev(8,48,4,1.75)+ev(8,48,4,3.25),.45),('o',OFF(8),.75),('h',ev(16,48,.25),.4),('c',ev(16,48,4,3),.42),('l',ev(16,48,8,7.5),.5)],rumble=55).drone('Deep - Black Sand',-27).say(32.5,38).end(out)
    # 7 frygisk, hård och smutsig
    s=N(7,'Dirty half step',138,29).bass('Dirty Drive Bass',-15,'360 Hz',28,30,120,80,50,**{'Mix Sub':'40 %'}).seq([0,0,1,0,0,0,_,0,0,1,0,0,3,0,1,0],41,gate=.6,acc=(0,2,6,9,12)).auto('Cutoff',0,48,0.43,0.72).pump(58)
    s.drums([('k',K,.95),('o',OFF(8),0.85),('h',ev(16,48,0.42),.2),('c',ev(16,48,2,1),.48),('s',ev(16,48,1,.75),.16)],rumble=40,drive=74).loop('Siren',-28,[0]+[_]*31,53,16,'900 Hz',gate=20,echo=35).drone('Break - Strobe Memory',-29).end(out)
    # 8 dubackord över mjukt malande bas
    s=N(8,'Dub pressure',125,31).bass('Soft Round Bass',-14.5,'420 Hz',22,34,260,80,110,**{'Mix Osc2':'60 %','Osc2 Wave':'Saw','Osc2 Fine':'8'}).seq([0,_,_,0,_,0,_,_,0,_,_,0,_,0,7,_]+[0,_,_,0,_,0,_,_,0,_,_,0,_,-2,-2,_],31,gate=.95,acc=(0,8)).auto('Cutoff',0,48,0.52,0.74).pump(60)
    s.loop('Dub Chord Minor Nine',-19,[_,_,_,0,_,_,_,_,_,_,0,_,_,_,_,_],55,4,'1.1 kHz',echo=42,gate=.9).drums([('k',KK,.9),('o',OFF(8),0.68),('c',ev(16,48,2,1),.4),('r',ev(16,48,4,2.75),.35),('h',ev(24,48,.5,0.42),.2)],kit='Fog Signal',rumble=40).choir(-27).end(out)
    # 9 vrålande filter i trioler
    s=N(9,'Growling triplets',136,30).bass('Growl Wobble',-15,'300 Hz',35,15,200,70,70,**{'LFO > Filter':'35 %','LFO Rate':f'{136/60*3:.3f}'},**{'Mix Sub':'40 %'}).seq([0,0,0,0,0,0,0,0,0,0,3,1],42,step=1/3,gate=.8,acc=(0,3,6,9)).auto('Cutoff',0,48,0.43,0.66).pump(60)
    s.metal('Skins - Tunnel March',-22,[0,_,0,_,_,7],54,16).drums([('k',K,.93),('o',OFF(8),0.77),('c',ev(16,48,2,1),.45),('h',ev(16,48,1/3),0.34)],rumble=30,drive=70).drone('Break - Concrete Choir',-28).say(32.5,40).end(out)
    # 10 allt på: rullande bas, ravestick, järn
    s=N(10,'Full machine',135,29).bass('Steppe Stab Bass',-15,'320 Hz',30,38,140,65,60,**{'Mix Sub':'40 %'}).seq([_,0,0,12,_,0,0,_,_,0,12,0,_,0,3,1],41,gate=.65,acc=(3,10,14)).auto('Cutoff',0,48,0.43,0.72).pump(60)
    s.loop('Peak Time Rave Stab',-20,[_,_,_,0,_,_,0,_,_,_,_,_,_,_,_,_]+[_,_,_,0,_,_,-2,_,_,_,_,_,_,_,_,_],53,16,'1.5 kHz',echo=28).metal('Plates - Anvil Line',-25,[0,_,_,0,_,_,0,_,_,_,0,_,_],53,24)
    s.drums([('k',K,.95),('o',OFF(4),0.82),('h',ev(8,48,0.42),.22),('c',ev(8,48,2,1),.48),('s',ev(29,32,.25),.35)],rumble=45,drive=70).choir(-28).say(8.5,42).end(out)
if __name__=='__main__':
    os.makedirs(sys.argv[1],exist_ok=True); go(sys.argv[1]); print('\n'.join(f'{n}|{a}|{b}' for n,(a,b) in NAMES.items()))
