import json,os,math
import comp3
from comp3 import *
from comp3 import C,V,near,ev
ADJ=json.load(open('adj4.json')) if os.path.exists('adj4.json') else {}
C.update({'i11':(0,[0,7,3,5]),'VImaj':(8,[0,7,3,10]),'iv9':(5,[0,8,3,7]),'v7':(7,[2,7,5,10]),'i6b':(0,[0,8,3,7]),'iv/b6':(8,[0,8,5,3]),'i9':(0,[2,7,3,10]),'II':(2,[2,9,6,0])})
def st(hz,pcs,lo,hi):   # stäm en trumma till närmaste ton i tonarten
    m=69+12*math.log2(hz/440); c=[n-m for n in range(lo,hi) if n%12 in pcs]; return f'{min(c,key=abs):.2f} st'
class U(comp3.T):
    def tr(s,v,p,lu):
        if v=='VO-84': lu+=ADJ.get(str(s.n),{}).get('v',0)
        if v=='AD-6': lu+=ADJ.get(str(s.n),{}).get('d',0)
        four=s.n in(2,3,5,11,12,14) or s.n>=15
        if v=='AD-6' and four: lu-=3.5 if s.n>=15 else 2.5
        elif p=='Deep Saw Bass': lu-=4 if four else 2
        elif p=='Acid Line': lu+=5
        elif v in('SH-812','KL-27'): lu+=2.5 if s.n>=15 else 1
        return super().tr(v,p,lu)
    def beat(s,lu,e,kit='Fog Signal',rumble=0,**k):
        t=s.t%12; f=(s.t+7)%12
        q={'Kick Click':'22 %','Kick Tune':st(48,{t},24,38),'Tom low Tune':st(85,{t},33,48),'Tom mid Tune':st(125,{t,f},40,54),'Tom high Tune':st(175,{t,(s.t+3)%12},46,60)}
        if rumble: q.update({'Rumble Amount':f'{rumble} %','Rumble Decay':'62 %','Rumble Tone':'150 Hz','Rumble Drive':'45 %','Rumble Duck':'75 %'})
        q.update(k); return s.drums(lu,e,kit,**q)
    def pump(s,a='70 %'):   # viker undan för kicken
        s.o+=[f'insert {V}FX-1.vst3','preset "Pump - On The Floor"']; s.pc=False; s.set(Pump=a); return s
    def auto(s,p,a,b,x,y): s.o.append(f'auto "{p}" {a*4} {b*4} {x} {y}'); return s
    def acid(s,lu,a,b,idx,lo=38,step=.25,cut=(.37,.47),res='38 %',gate=.7,p='Acid Line'):
        s.sh(p,lu,**{'Resonance':res,'Filter Env':'28 %','Drive':'45 %','Reverb Mix':'8 %','Filter Decay':'160 ms','Amp Release':'90 ms'}); s.auto('Cutoff',a,b,*cut)
        k=0;x=a*4
        while x<b*4-.01:
            c=idx[k%len(idx)]
            if c is not None: s.nt(x,step*gate,.62+.3*(k%len(idx)==0)+.12*((k*5)%3==0),s.v[lo+14][s.i(x)][c%4]-12+12*(c//4))
            k+=1;x+=step
        return s
    def ep(s,lu,hits,bar,a,b,lo=55,p='Warm Tine Keys',cut='900 Hz',ln=3.2):   # brutna ackord: hits = slag i takten, bar = taktens längd i slag
        s.keys(lu,p,cut); x=a*4
        while x<b*4-.01:
            for h,ix in hits:
                y=x+h
                if y<b*4-.3:
                    q=s.i(y); L=min(ln,s.ch[q][0]+s.ch[q][1]-y-.03)
                    for j in ix: s.nt(y,max(.2,L),.58,s.v[lo][q][j])
            x+=bar
        return s
    def end(s):
        s.o+=[f'master {V}FX-1.vst3','preset "Start - Clean"']; s.pc=False
        s.set(**{'Drive On':'On','Drive':'14 %','Filter On':'On','Cutoff':str(s.cut),'Resonance':'0 %','Reverb On':'On','Reverb Size':'55 %','Reverb Dark':'75 %','Reverb Mix':'6 %'})
        # undvik att samma ton slås av mitt i en ny
        open(f's4/{s.n}.txt','w').write('\n'.join(s.o)+'\n')
_=None
def go():
    T=U
    # ---- A: kallt och vidsträckt
    s=T(1,100,38,[(6,'i'),(6,'VI/i'),(6,'im')],(HU,-22,{'Wind':'10'})).keys(-22,'Glass Keys','900 Hz').poly(1,18,.75,[0,_,2,_,1,_,_,3],57,hold=4).strings(-25).poly(6,18,1.25,[1,_,_,2],50).mat(-24).choir(-28).beat(-18,[('k',ev(4,18,2),.8),('h',ev(8,18,1,.5),.22),('l',ev(6,18,8,5.5),.5)]).tv([(1,36),(9,38)]).end()
    s=T(2,104,33,[(7,'i'),(5,'v/i'),(7,'i')],(ON,-22,{'Wind':'8'})).film_(-21,0,55).keys(-24,'Soft Keys','700 Hz').poly(2,19,.5,[0,_,_,1,_,2,_],57,hold=3).mat(-24).beat(-18,[('k',ev(5,19,1),.7),('r',ev(9,19,3.5,.75),.35)],rumble=30).choir(-31).tv([(2,41),(11,39)],-30,HER).end()
    s=T(3,108,41,[(20,'i')],(OR,-22,{'Cutoff':'1000','Wind':'6'})).strings(-21).poly(1,20,1.25,[0,_,2,1,_,3,_],53,hold=5).keys(-25,'Glass Keys','800 Hz').poly(5,20,.75,[2,_,_,0,_],60,hold=3).mat(-24).pump().choir(-29).beat(-17,[('k',ev(5,20,1),.75),('h',ev(9,20,1,.5),.25),('m',ev(8,20,7,2.5),.4)]).tv([(1,42),(7,36),(13,43)]).end()
    s=T(4,102,36,[(6,'i'),(5,'iv/i'),(4,'bII/i'),(4,'im')],(CR,-23,{'Wind':'8'})).film_(-20,0,56).wire(-23).poly(3,19,1.75,[0,2,_,1],50).mat(-24).beat(-19,[('k',ev(4,19,4),.9),('k',ev(8,19,4,2.5),.5),('l',ev(6,19,5,1),.45)]).choir(-31).tv([(2,38),(10,37)],-29,WALL).end()
    s=T(5,110,40,[(10,'i5'),(10,'i')],(HU,-21,{'Wind':'8'})).keys(-22,'Bell Keys','700 Hz').poly(1,20,1.25,[0,1,_,2,_],52,hold=4).acid(-25,6,20,[0,_,_,0,_,_,1,_],36,.25,(.33,.42),'20 %').mat(-26).pump().choir(-29).beat(-17,[('k',ev(4,20,1),.75),('r',ev(8,20,1.25,.5),.26)],rumble=35).tv([(1,43),(10,39)]).end()
    # ---- B: brutna ackord, udda takter
    s=T(6,106,38,[(5,'i'),(5,'i/b7'),(3.75,'VI'),(3.75,'iv7')],(BA,-25,{'Cutoff':'1200'})).ep(-20,[(0,(0,1,2)),(1.5,(3,)),(3,(1,2,3))],5,0,17.5).film_(-22,7.5,57).mat(-25,2.5).beat(-18,[('k',ev(5,17.5,5),.85),('k',ev(5,17.5,5,3.5),.5),('s',ev(7.5,17.5,5,3),.32),('h',ev(5,17.5,1),.2)]).choir(-33).tv([(2,41),(11,36)],-30).end()
    s=T(7,112,33,[(4,'i'),(4,'i/7'),(4,'i/b7'),(4,'vi0'),(4,'VI')],(OR,-25,{'Cutoff':'1200'})).ep(-20,[(0,(0,2)),(.75,(1,)),(1.5,(3,)),(2.5,(0,2)),(3.25,(1,))],4,0,20,55,'Soft Keys','850 Hz').mat(-25,4).strings(-26).poly(8,20,.75,[2,_,_,1,_],60,hold=3).beat(-18,[('k',ev(4,20,4),.85),('k',ev(4,20,4,1.75),.5),('s',ev(8,20,4,2),.3),('h',ev(8,20,.5),.17)]).choir(-32).tv([(1,38),(12,43)]).end()
    s=T(8,100,40,[(3.5,'i'),(3.5,'VI#11'),(3.5,'iv9'),(3.5,'v7'),(3.5,'i')],(EV,-24,{'Cutoff':'1200'})).ep(-21,[(0,(0,1)),(1,(2,)),(2,(3,)),(3,(1,))],3.5,0,17.5,54).film_(-20,3.5,57).mat(-25).beat(-19,[('k',ev(3.5,17.5,3.5),.85),('r',ev(7,17.5,3.5,2),.4),('l',ev(10.5,17.5,7,5.5),.5)]).tv([(2,39),(9,41)],-30,HER).end()
    s=T(9,108,37,[(5,'i9'),(5,'iv/b6'),(5,'i/5'),(5,'im')],(ST,-24,{'Cutoff':'1100'})).keys(-20,'Muted Keys','800 Hz').poly(0,20,.5,[0,2,1,_,3,2,_,1,_,2],55,hold=2.5).mat(-24,5).choir(-31).beat(-18,[('k',ev(5,20,5),.85),('k',ev(5,20,5,2),.6),('c',ev(10,20,5,3),.3),('h',ev(5,20,1,.5),.22)]).tv([(1,37),(8,36),(14,42)]).end()
    s=T(10,104,35,[(6,'im'),(4,'ii0/i'),(4,'V'),(5,'im')],(EV,-24,{'Cutoff':'1100'})).film_(-19,0,55,'Dark Pad').wire(-22).poly(2,19,1.5,[0,1,_,2,3,_,1],52,hold=5).mat(-24).beat(-18,[('k',ev(6,19,8),.9),('k',ev(6,19,8,3),.6),('m',ev(8,19,8,5.5),.45),('r',ev(6,19,.75),.18)]).tv([(1,43),(11,38)],-30).end()
    # ---- C: varmt och skört
    s=T(11,105,42,[(5,'i'),(5,'VI'),(5,'iv7'),(4,'i')],(WA,-22,{'Cutoff':'1600'})).keys(-21,'Glass Keys','1.2 kHz').poly(1,19,.5,[0,_,1,2,_,3,_,1],57,hold=2.5).film_(-22,5,57,'Warm Pad').mat(-24).pump('55 %').beat(-18,[('k',ev(5,19,1),.65),('h',ev(9,19,.5,.25),.16),('r',ev(7,19,4,3),.3)]).choir(-32).tv([(2,41)],-30,HER).end()
    s=T(12,114,36,[(6,'i'),(6,'v/i'),(5,'VI/i'),(5,'im')],(BA,-23,{'Cutoff':'1500'})).keys(-21,'Soft Keys','1 kHz').poly(1,22,.75,[0,1,_,2,3,_,1],57,hold=3).strings(-24).poly(6,22,1.25,[2,_,0,_],50).mat(-24).pump('60 %').beat(-17,[('k',ev(5,22,1),.7),('s',ev(10,22,4,1),.22),('s',ev(10,22,4,3),.22),('h',ev(8,22,1,.5),.25)]).choir(-31).tv([(1,36),(13,39)]).end()
    s=T(13,100,39,[(6,'i'),(6,'VI#11'),(6,'i/5')],(EV,-22,{'Cutoff':'1300'})).film_(-19,0,57,'Warm Blanket').keys(-24,'Bell Keys','1 kHz').poly(3,18,1.25,[2,_,1,0,_],58,hold=4).mat(-25).beat(-20,[('k',ev(6,18,2),.7),('l',ev(8,18,6,3.5),.4)]).tv([(2,38),(11,41)],-30).end()
    s=T(14,110,34,[(5,'i'),(5,'iv'),(5,'i'),(5,'VI')],(ST,-23,{'Cutoff':'1300'})).keys(-21,'Warm Tine Keys','900 Hz').poly(1,20,.5,[0,_,2,1,_,_,3,_,1,2,_],55,hold=2.5).acid(-25,5,20,[0,_,1,_,_,0,_],38,.5,(.36,.45),'12 %',.8).beat(-17,[('k',ev(5,20,1),.7),('r',ev(8,20,1.75,.5),.24),('h',ev(10,20,1,.5),.24)],rumble=25).choir(-31).tv([(1,42),(12,37)]).end()
    # ---- D: avskalad rå techno med rumble
    s=T(15,116,41,[(24,'im')],(HU,-26,{})).acid(-20,4,24,[0,_,0,_,1,_,_,0,2,_,_],36,.25,(.37,.55)).beat(-14.5,[('k',ev(2,24,1),.9),('r',ev(6,24,.75,.25),.3),('h',ev(8,24,1,.5),.34),('l',ev(12,24,4,3.5),.45)],'Pinhole',55).choir(-31).tv([(1,43),(14,40)]).end()
    s=T(16,118,38,[(16,'im'),(4,'bII/i'),(4,'im')],(CR,-26,{})).acid(-21,6,24,[0,0,_,3,_,0,_,1,_,0,_,_,2],36,.25,(.38,.56)).beat(-14.5,[('k',ev(1,24,1),.9),('s',ev(8,24,.75,.5),.2),('m',ev(5,24,3,1.75),.45),('l',ev(5,24,4,2.5),.5),('h',ev(10,24,1,.5),.3)],'Pinhole',60).tv([(2,39),(16,43)]).end()
    s=T(17,112,33,[(12,'i5'),(10,'i5')],(ON,-25,{})).keys(-22,'Muted Keys','500 Hz').poly(3,22,1.25,[0,1,_,2],52,hold=2).beat(-14.5,[('k',ev(1,22,1),.88),('l',ev(3,22,1.5,.75),.42),('t',ev(8,22,5,2.25),.35),('r',ev(6,22,.5,.25),.17),('c',ev(10,22,8,7),.3)],'Fog Signal',60).choir(-30).tv([(1,42),(12,36)]).end()
    s=T(18,120,36,[(12,'i'),(6,'ii0/i'),(6,'im')],(OR,-26,{'Cutoff':'900'})).film_(-23,8,55,'Dark Pad').acid(-21,4,24,[0,_,_,0,_,1,_,_,0,_,3,_,_,_,2,_],36,.25,(.36,.54)).beat(-14.5,[('k',ev(2,24,1),.9),('h',ev(6,24,1,.5),.36),('h',ev(12,24,.25),.13),('r',ev(8,24,1.25,.25),.28),('c',ev(12,24,4,3),.3)],'Pinhole',50).tv([(1,38),(16,41)]).end()
    s=T(19,115,40,[(24,'i')],(HU,-25,{})).wire(-22).poly(4,24,1.75,[0,2,_,1,3],51,hold=3).beat(-14.5,[('k',ev(1,24,1),.88),('m',ev(4,24,1.25,.5),.35),('h',ev(8,24,1,.5),.32),('s',ev(12,24,.5,.25),.1),('l',ev(8,24,7,3.75),.55)],'Fog Signal',65).acid(-24,10,24,[0,_,0,_,_],36,.25,(.34,.46),'30 %').choir(-30).tv([(2,37),(13,43)]).end()
    s=T(20,118,35,[(8,'i'),(8,'VI/i'),(8,'im')],(EV,-24,{'Cutoff':'1100'})).film_(-22,0,56).pump('45 %').strings(-23).poly(4,24,.75,[0,_,1,2,_],57,hold=3).keys(-25).poly(8,24,1.25,[2,_,3],52,hold=3).acid(-24,8,24,[0,_,_,0,_,_,1],36,.25,(.33,.45),'25 %').beat(-15,[('k',ev(3,24,1),.88),('h',ev(8,24,1,.5),.32),('r',ev(6,24,1.75,.25),.28),('l',ev(12,24,8,6.5),.5)],'Pinhole',55).tv([(1,36),(12,39)]).end()
if __name__=='__main__': go()
