#!/usr/bin/env python3
# The eight techno songs on page 2, from sketches 1, 2, 3, 5, 6, 7, 9 and 10 in tekno.py. 32 bars, never over 130 BPM (Hans, 2026-12-25).
# Bars: 0 kick and closed bass, 4 hats, 8 clap and loop, 12 everything, 16 break with one line from VO-84, 20 drop, 24 variation, 28 thinner, 32 out.
# Writes site/demos/tech-<n>.txt. Run from the repo root.
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import tekno; from tekno import T as T0,ev,_,V
B=lambda *w:[(a*4,b*4) for a,b in w]           # fönster i takter
PLAY=B((0,16),(20,32))                         # allt utom breaket
class T(T0):
    def __init__(s,n,bpm,t): super().__init__(n,bpm,t); s.beats=128; s.o=[f'bpm {bpm}','beats 128','tail 5']
    def w(s,pat,root,win,step=.25,gate=.7,v=.8,acc=(0,),slide=()):     # samma mönster i flera fönster
        for a,b in win: s.seq(pat,root,a,b,step,gate,v,acc,slide)
        return s
    def cut(s,lo,hi):    # filtret: öppnar sig, stängs i breaket, öppnar sig helt i droppet och stängs på slutet
        for a,b,x,y in((0,64,lo,hi-.05),(64,72,hi-.14,lo-.04),(72,80,lo-.04,hi-.02),(80,112,hi-.06,hi+.02),(112,128,hi,lo)): s.auto('Cutoff',a,b,round(x,3),round(y,3))
        return s
    def kit(s,hat=True,clap=2,off='o',ov=.76,hv=.36,cv=.46,extra=(),dens=.25,**k):
        kick=[x for a,b in PLAY for x in ev(a,b,1) if x not in(31,63,79,95,111,127)]+[31.5,95.5]
        e=[('k',kick,.93),(off,[x for a,b in B((4,16),(20,30)) for x in ev(a,b,1,.5)],ov),('c',[x for a,b in B((8,16),(20,28)) for x in ev(a,b,clap,1 if clap==2 else 3)],cv),('y',[32,80,96],.34)]
        if hat: e.append(('h',[x for a,b in B((8,16),(20,28)) for x in ev(a,b,dens)]+ev(72,79,.5),hv))
        # virvel som bygger upp mot droppet, tystnad på sista slaget
        for i,x in enumerate(ev(72,76,.5)+ev(76,79,.25)): e.append(('s',[x],.12+.018*i))
        e+=[('m',[30.75,31.25,62.75,63.25,94.75,95.25],.5),('l',[31,63.5,95],.55)]
        for w,p,o,v,win in extra: e.append((w,[x for a,b in win for x in ev(a,b,p,o)],v))
        return s.drums(e,**k)
    def iron(s,p,lu,pat,root,win,verb=.25,gate=.5,**k):
        s.tr('KL-27',p,lu,**{'Hands':'Off','Echo':.12,'Reverb':verb,**k}); return s.w(pat,root,win,gate=gate,v=.7)
    def hook(s,p,lu,pat,root,win,cut,step=.25,echo=22,gate=.5,**k):
        s.tr('SH-812',p,lu,**{'Analog Drift':'8 %','LFO > Pitch':'0','Delay Mix':'0 %','Seq Mode':'Off','Reverb Mix':'12 %','Cutoff':cut,**k}); s.w(pat,root,win,step,gate,.7)
        return s.fx('Synth - Hypnotic Echo',**{'Echo Mix':f'{echo} %'})
    def bed(s,p,lu,ch=(0,7,12,15)): s.drone(p,lu,ch); s.o=[x.replace('chord 0 47.9','chord 0 127.9') if x.startswith('chord') else x for x in s.o]; return s
    def sky(s,lu=-28,ch=(0,7)):
        s.choir(lu,ch); s.o=[x.replace(' 47.80000 ',' 127.80000 ') if x.startswith('note 0.00000 47.8') else x for x in s.o]; return s
    def out(s): s.end('site/demos'); os.replace(f'site/demos/{s.n}.txt',f'site/demos/tech-{s.n}.txt')
LOOP=B((8,16),(20,30)); LATE=B((12,16),(20,28)); BRK=B((14,20),(24,30)); FULL=B((0,16),(18,19.75),(20,32))
S1=B((0,16),(18,19.75),(20,24),(28,32)); S2=B((24,28))        # basens grundmönster och variation
def go():
    s=T(1,130,29).bass('Fat Ladder Bass',-15,'260 Hz',18,22,150,60,**{'Mix Sub':'45 %'}).w([_,0,0,0]*3+[_,0,3,0],41,S1,acc=(1,5,9,13)).w([_,0,0,3]+[_,0,0,0]+[_,0,5,3]+[_,0,3,0],41,S2,acc=(1,5,9,13)).cut(.41,.64).pump(62)
    s.hook('Warehouse Stab',-22,[_,_,0,_,_,_,_,0,_,_,_,_,0,_,_,_],53,LOOP,'900 Hz').iron('Bars - Glass Bottles',-25,[0,_,_,7,_,_,_,3,_,_,12,_],65,BRK).kit(rumble=35).bed('Deep - Hull Pressure',-26).say(65,43,-17.5); s.out()
    s=T(2,126,31).bass('Reese Ladder',-15,'320 Hz',10,8,400,65,140,**{'Amp Sustain':'100 %'}).w([0]+[_]*15,31,S1,gate=15.6).w([0]+[_]*15+[1]+[_]*7+[3]+[_]*7,31,S2,gate=7.6).cut(.43,.66).fx('Pump - Double Time',Pump='82 %')
    s.iron('Tubes - Hollow Pulse',-22,[0,_,_,7,_,_,0,_,_,3,_,_],55,LOOP).hook('Muted Keys',-23,[0,_,_,_,_,7,_,_,_,_,10,_,_,_,_,3],55,BRK,'1.1 kHz',echo=30).kit(off='h',ov=.8,hat=False,extra=[('r',4,.75,.42,LOOP),('r',4,2.5,.42,LOOP),('o',2,.5,.5,LATE)],rumble=30).bed('Deep - Hull Pressure',-27).say(65,37,-17.5); s.out()
    s=T(3,130,33).bass('Acid Line',-14.5,'300 Hz',62,45,140,60,60,Glide='45 ms',**{'Mix Sub':'30 %'}).w([0,0,_,0,12,_,0,1,_,0,0,3,_,0,10,12],45,S1,gate=.62,acc=(0,4,11),slide=(6,14)).w([0,0,_,0,12,_,0,1,_,0,0,3,_,12,10,15],45,S2,gate=.62,acc=(0,4,11,15),slide=(6,14)).cut(.39,.68)
    for a,b,x,y in((0,64,.45,.70),(64,80,.70,.76),(80,112,.60,.74),(112,128,.7,.4)): s.auto('Resonance',a,b,x,y)
    s.pump(45).iron('Skins - Tunnel March',-23,[0,_,_,0,_,_,7,_],57,LATE).kit(rumble=30).bed('Break - Warehouse Fog',-27).say(65,41,-17.5); s.out()
    s=T(5,128,33).bass('Octave Saw Bass',-15,'380 Hz',15,28,160,60).w([_,_,0,_,_,_,12,_,_,_,0,_,_,0,12,_],33,FULL,gate=.85).w([_,0,_,0,_,0,_,0,_,0,_,0,_,_,_,3],33,S1,gate=.55,v=.6).w([_,0,_,3,_,0,_,0,_,5,_,3,_,_,_,3],33,S2,gate=.55,v=.6).cut(.45,.68).pump(60)
    s.hook('Glass Keys',-22,[0,_,_,_,_,3,_,_,_,_,7,_,_,_,_,10],57,B((8,20),(20,30)),'1.4 kHz',echo=30).iron('Bars - Hypnotic Seven',-25,[_,_,0,_,_,3,_],69,BRK).kit(rumble=20).sky(-27).say(65,36,-17.5); s.out()
    s=T(6,124,28).bass('Sub Monster',-15.5,'240 Hz',12,18,220,70,120,**{'Mix Sub':'50 %'}).w([0,_,0,0,_,0,0,_,0,_,0,0,_,0,_,1],40,S1,gate=.8,acc=(2,5,10)).w([0,_,0,0,_,0,3,_,0,_,0,0,_,5,3,1],40,S2,gate=.8,acc=(2,6,10,13)).cut(.46,.68).pump(65)
    s.iron('Plates - Boiler Room',-20,[_,_,0,_,_,0,_,_,_,_,0,_,0,_,_,_],52,LOOP).iron('Bells - Broken Chime',-26,[0]+[_]*22,64,B((8,20),(20,30)),.5).kit(clap=4,ov=.75,extra=[('m',4,1.75,.45,LOOP),('m',4,3.25,.45,LOOP),('l',8,7.5,.5,LATE)],rumble=55).bed('Deep - Black Sand',-26).say(65,38,-17.5); s.out()
    s=T(7,130,29).bass('Dirty Drive Bass',-15,'360 Hz',28,30,120,80,50,**{'Mix Sub':'40 %'}).w([0,0,1,0,0,0,_,0,0,1,0,0,3,0,1,0],41,S1,gate=.6,acc=(0,2,6,9,12)).w([0,0,1,0,0,3,_,0,0,1,0,0,5,3,1,0],41,S2,gate=.6,acc=(0,2,5,9,12)).cut(.43,.70).pump(58)
    s.hook('Siren',-27,[0]+[_]*31,53,B((14,20),(24,28)),'900 Hz',gate=20,echo=35).iron('Plates - Rusty Gate',-24,[_,_,_,0,_,_,_,_,_,0,_,_],53,LATE).kit(extra=[('s',1,.75,.16,LOOP)],rumble=40,drive=74).bed('Break - Strobe Memory',-28).say(65,39,-17.5); s.out()
    s=T(9,128,30).bass('Growl Wobble',-15,'300 Hz',35,15,200,70,70,**{'LFO > Filter':'35 %','LFO Rate':f'{128/60*3:.3f}','Mix Sub':'40 %'}).w([0]*10+[3,1],42,S1,step=1/3,gate=.8,acc=(0,3,6,9)).w([0,0,0,3,0,0,0,0,0,5,3,1],42,S2,step=1/3,gate=.8,acc=(0,3,6,9)).cut(.43,.64).pump(60)
    s.iron('Skins - Tunnel March',-22,[0,_,0,_,_,7],54,LOOP).hook('Thumb Piano',-24,[0,_,3,_,7,_,_,10,_],66,BRK,'1.8 kHz',step=1/3,echo=26).kit(dens=1/3,rumble=30,drive=70).bed('Break - Concrete Choir',-27).say(65,40,-17.5); s.out()
    s=T(10,130,29).bass('Steppe Stab Bass',-15,'320 Hz',30,38,140,65,60,**{'Mix Sub':'40 %'}).w([_,0,0,12,_,0,0,_,_,0,12,0,_,0,3,1],41,S1,gate=.65,acc=(3,10,14)).w([_,0,0,12,_,0,3,_,_,0,12,0,_,5,3,1],41,S2,gate=.65,acc=(3,6,10,14)).cut(.43,.70).pump(60)
    s.hook('Peak Time Rave Stab',-20,[_,_,_,0,_,_,0,_,_,_,_,_,_,_,_,_]+[_,_,_,0,_,_,-2,_,_,_,_,_,_,_,_,_],53,LOOP,'1.5 kHz',echo=28).iron('Plates - Anvil Line',-24,[0,_,_,0,_,_,0,_,_,_,0,_,_],53,LATE).kit(rumble=45,drive=70).bed('Pulse - Copper Wire',-29).sky(-28).say(65,42,-17.5); s.out()
if __name__=='__main__': go()
