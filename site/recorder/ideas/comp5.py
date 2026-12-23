import json,os
import comp3,comp4
from comp4 import *
from comp4 import st
A5=json.load(open('adj5.json')) if os.path.exists('adj5.json') else {}
class W(comp4.U):
    def __init__(s,*a,**k): s.roles=[]; s.role='bed'; super().__init__(*a,**k)
    def tr(s,v,p,lu):
        k=len(s.names); r=s.role if v!='LS-40' else 'choir'; s.role='pad'; s.roles.append(r)
        return comp3.T.tr(s,v,p,lu+A5.get(str(s.n),{}).get(str(k),0))
    def r(s,x): s.role=x; return s
    def dr(s,role,kit,pats,rev=10,rumble=0,**k):   # pats: (ljud, mönster i 16-delar, [(från,till)], styrka)
        s.r(role).tr('AD-6',kit,-18); t=s.t%12
        for v in 'Kick,Snare,Clap,Rim,Closed hat,Open hat,Cymbal,Tom low,Tom mid,Tom high'.split(','): s.set(**{v+' Sequencer':'Off'})
        q={'Rumble Amount':f'{rumble} %','Rumble Decay':'50 %','Rumble Tone':'170 Hz','Rumble Drive':'45 %','Rumble Duck':'85 %','Kick Tune':st(48,{t},27,39),'Kick Decay':'36 %','Kick Click':'32 %','Kick Cutoff':'6000 Hz',
           'Closed hat Decay':'22 %','Closed hat Cutoff':'13000 Hz','Snare Decay':'34 %','Snare Snappy':'55 %','Snare Cutoff':'8000 Hz','Rim Cutoff':'7000 Hz','Tom low Tune':st(85,{t},33,48),'Tom mid Tune':st(125,{t,(t+7)%12},40,54)}
        q.update(k); s.set(**q); N=dict(k=36,s=38,r=37,h=42,l=41,m=45)
        for w,p,ab,v in pats:
            for a,b in ab:
                i=0
                while a*4+i/4<b*4-.01:
                    c=p[i%len(p)]
                    if c!='.': s.nt(a*4+i/4+(.022 if i%2 else 0),.1,v*int(c)/9,N[w])
                    i+=1
        s.o+=[f'insert {V}FX-1.vst3','preset "Start - Clean"']; s.pc=False; s.set(**{'Reverb On':'On','Reverb Size':'55 %','Reverb Dark':'55 %','Reverb Mix':f'{rev} %'}); return s
    def film5(s,a=0,lo=55,p='Dark Pad',cut='1.3 kHz'): return s.r('pad').film_(-20,a,lo,p,cut).pump('50 %')
    def stab(s,hits,bar,a,b,lo=57,p='Muted Keys',cut='1.1 kHz',ln=.9):
        s.r('stab').ep(-21,hits,bar,a,b,lo,p,cut,ln); s.o+=[f'insert {V}FX-1.vst3','preset "Start - Clean"']; s.pc=False; s.set(**{'Reverb On':'On','Reverb Size':'75 %','Reverb Dark':'60 %','Reverb Mix':'32 %'}); return s
    def line(s,a,b,idx,step=.25,cut=(.40,.52),res='20 %',lo=36): return s.r('bass').acid(-22,a,b,idx,lo,step,cut,res).set(**{'Filter Env':'12 %','Filter Decay':'300 ms'})
    def pl(s,a,b,step,idx,lo=57,v='strings',hold=3):
        s.r('poly'); (s.strings if v=='strings' else s.wire)(-22,'2600'); return s.poly(a,b,step,idx,lo,hold=hold)
    def voice(s,L,p='Wire - TV In The Next Room',cut=2300): return s.r('voice').tv(L,-28,p,cut)
    def end(s):
        s.o+=[f'master {V}FX-1.vst3','preset "Start - Clean"']; s.pc=False
        s.set(**{'Drive On':'On','Drive':'12 %','Filter On':'On','Cutoff':'13000','Resonance':'0 %','Reverb On':'Off'})
        open(f's5/{s.n}.txt','w').write('\n'.join(s.o)+'\n')
_=None
K='9...'; OFF='..9.'
P1=[(2,16),(20,28)]; P2=[(4,16),(20,28)]; P3=[(8,16),(20,28)]; P4=[(8,28)]
def go():
    T=W
    # 1 grundformen: mörk pad, kick, tydliga hattar
    T(1,122,38,[(8,'i'),(8,'VI/i'),(4,'iv/i'),(8,'im')],(EV,-26,{'Cutoff':'1200'})).film5().dr('kick','Pinhole',[('k',K,P1,.95)],4,22).dr('hat','Fog Signal',[('h','2.923.92',P2,.9),('h','..5.',[(16,20)],.7)],8).dr('snare','Fog Signal',[('s','....8.......8..2',P3,.75)],16).pl(8,28,.75,[0,_,2,1,_]).voice([(1,36),(16,38),(22,43)]).end()
    # 2 minimalt: rim och hatt i 5 mot kick i 4
    T(2,125,33,[(16,'i'),(4,'ii0/i'),(8,'im')],(ON,-26,{})).dr('kick','Pinhole',[('k',K,[(1,16),(20,28)],.95)],4,26).dr('hat','Fog Signal',[('h','9.4.6',P2,.85),('h','..9.',P3,.8)],8).dr('perc','Fog Signal',[('r','7....4....',P3,.7),('l','.......8........',P2,.7)],16).stab([(0,(0,1,2)),(1.5,(0,1,3))],5,4,27).choir().voice([(0.5,41),(10,39),(16,36)],WALL).end()
    # 3 sorgligast: fallande bas i ackorden
    T(3,118,36,[(7,'i'),(7,'i/b7'),(7,'VI'),(7,'i')],(OR,-26,{'Cutoff':'1100'})).film5(0,55,'Analog Strings').dr('kick','Pinhole',[('k',K,P1,.95)],4,0).dr('hat','Fog Signal',[('h','..92..9.',P2,.9),('h','4...',P3,.6)],8).dr('snare','Fog Signal',[('s','....7.......7...',P3,.75)],18).line(8,28,[0,_,_,0,_,_,0,_],cut=(.38,.46),res='8 %').pl(4,28,1.25,[2,_,1,0,_]).voice([(1,43),(16,41),(24,37)],HER).end()
    # 4 rullande basslinga, rå
    T(4,126,40,[(16,'im'),(4,'bII/i'),(8,'im')],(HU,-27,{})).dr('kick','Pinhole',[('k',K,P1,.95)],3,0).dr('hat','Fog Signal',[('h','3.9.3.95',P2,.9)],6).dr('snare','Fog Signal',[('s','.......4....8...',P3,.7),('m','..........6.....6...',P3,.7)],14).line(2,28,[0,_,0,_,1,_,_,0,2,_,_],cut=(.42,.60),res='30 %').choir().voice([(1,39),(12,42),(16,43)]).end()
    # 5 brutet ackord i 3 mot 4
    T(5,120,41,[(8,'i'),(8,'VI#11'),(4,'iv9'),(8,'i')],(BA,-26,{'Cutoff':'1200'})).film5(8,56).stab([(0,(0,1,2)),(.75,(3,))],3,0,28).dr('kick','Fog Signal',[('k',K,P2,.95)],4,24).dr('hat','Fog Signal',[('h','..9...92',[(6,16),(20,28)],.9)],8).dr('snare','Fog Signal',[('s','....8..2....8...',P3,.7)],18).voice([(1.5,38),(16,36),(23,41)],HER).end()
    # 6 nästan bara trummor och röst
    T(6,128,35,[(16,'im'),(12,'im')],(CR,-27,{})).dr('kick','Pinhole',[('k','9...9...9...9.5.',P1,.95)],3,28).dr('hat','Fog Signal',[('h','2392',P2,.9)],6).dr('snare','Fog Signal',[('s','....8.......8...',P3,.75)],12).dr('perc','Fog Signal',[('r','6..4..3',P3,.65),('l','.....7......',P3,.75)],16).choir().voice([(1,36),(7,40),(13,42),(18,38),(24,43)]).end()
    # 7 strängar i 5 och 7
    T(7,123,37,[(10,'i'),(6,'iv/i'),(4,'ii0/i'),(8,'im')],(ST,-26,{'Cutoff':'1100'})).pl(1,28,1.25,[0,2,_,1],57).pl(8,28,1.75,[1,_,0],50,'wire').dr('kick','Pinhole',[('k',K,P2,.95)],4,24).dr('hat','Fog Signal',[('h','..9.2.9.',P2,.9),('h','.3',P3,.7)],8).dr('snare','Fog Signal',[('s','............8...',P3,.75)],20).film5(12,55).voice([(2,42),(16,39)],WALL).end()
    # 8 hypnotisk slinga med långsam öppning
    T(8,124,39,[(16,'i'),(4,'v/i'),(8,'i')],(ON,-26,{'Cutoff':'1000'})).film5(0,57,'Warm Pad').line(4,28,[0,_,_,1,_,0,_,_,3,_,_,0,_],cut=(.40,.58),res='24 %').dr('kick','Pinhole',[('k',K,P1,.95)],4,0).dr('hat','Fog Signal',[('h','..9.',P2,.9),('h','4.2',P3,.7)],8).dr('snare','Fog Signal',[('s','....7.......7.3.',P3,.7)],14).voice([(1,37),(16,41),(22,36)]).end()
    # 9 mollackord på baktakt
    T(9,121,34,[(8,'i'),(8,'VI/i'),(4,'iv/i'),(8,'i')],(EV,-27,{'Cutoff':'1000'})).stab([(.5,(0,1,2)),(2.25,(1,2,3))],4,2,28,57,'Soft Keys','1.2 kHz',.6).dr('kick','Fog Signal',[('k',K,P1,.95)],4,26).dr('hat','Fog Signal',[('h','3.9.3.9.3.9.3592',P2,.9)],8).dr('snare','Fog Signal',[('s','....8.......8...',P3,.75)],16).pl(12,28,.75,[2,_,_,0,_,1,_],60).choir().voice([(0.5,40),(10,43),(16,38)],HER).end()
    # 10 allt på en gång, mörkast
    T(10,127,38,[(8,'i'),(8,'iv/i'),(4,'bII/i'),(8,'im')],(CR,-26,{})).film5(0,55).line(8,28,[0,_,0,0,_,0,_,1],cut=(.40,.56),res='18 %').dr('kick','Pinhole',[('k',K,P1,.95)],3,0).dr('hat','Fog Signal',[('h','2394',P2,.9)],7).dr('snare','Fog Signal',[('s','....8.......8..3',P3,.75)],14).pl(4,28,1.25,[0,_,1,_,2]).voice([(1,43),(9,36),(16,39),(23,42)]).end()
if __name__=='__main__': go()
