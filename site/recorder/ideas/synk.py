# De åtta låtarna på startsidan, i takt: mönstren börjar om på ettan i varje takt, melodin var annan takt. Trummorna är stämda och har kropp.
# Harmoni, ljud, nivåer och ordning är desamma som i comp3.py och comp4.py. Skriver till s6/<namn>.txt.
import math,re,sys
import comp3,comp4
from comp3 import *
from comp4 import U,st
_=None
STEG={1.25:1.5,1.75:1.5,2.5:2,2/3:.75}      # steg som aldrig går jämnt upp i en fyrtakt byts mot närmaste som gör det
def poly(s,a,b,step,idx,lo,v=.6,hold=6):
    step=STEG.get(step,step); N=[]; x0=a*4
    for bar in range(a,b):
        n=0; k0=0 if (bar-a)%2==0 else math.ceil(4/step-1e-9)
        while n*step<4-.01:
            x=bar*4+n*step; c=idx[(k0+n)%len(idx)]
            if n==0 and c is None: c=next(q for q in idx if q is not None)      # ettan hörs alltid
            if c is not None and x<b*4-.01:
                g=1 if n==0 else (.93 if x%1==0 else .86)
                N.append([x,v*g*min(1,.5+.5*(x-x0)/12),s.v[lo][s.i(x)][c%4]+12*(c//4)])
            n+=1
    for j,(x,g,n) in enumerate(N):
        e=min([x+hold]+[y for y,_,m in N[j+1:] if m==n and y>x]); q=s.i(x); end=s.ch[q][0]+s.ch[q][1]
        if e>end and q+1<len(s.ch) and (n-s.t)%12 not in C[s.ch[q+1][2]][1]: e=end
        s.nt(x,max(.1,e-x-.02),g,n)
    return s
def drums(s,lu,evs,kit='Fog Signal',**k):
    # samma ordning som originalet, men betoningen följer takten och varje kick får en stämd kropp
    q=[[w,xs,v] for w,xs,v in evs]; o=len(s.o); ORG(s,lu,[],kit,**k); i=next(n for n in range(o,len(s.o)) if s.o[n].startswith('insert'))
    t=s.t%12; kt=float(st(48,{t},24,38).split()[0]) if 'Kick Tune' not in k else float(k['Kick Tune'].split()[0]); f=48*2**(kt/12)
    P={'Kick Tune':f'{kt} st','Kick Drive':f'{DRV} %','Kick Sweep':'38 %','Kick Cutoff':'6000 Hz','Kick Decay':'50 %','Kick Click':'22 %'}
    if 'Tom low Tune' not in k: P.update({'Tom low Tune':st(85,{t},33,48),'Tom mid Tune':st(125,{t,(s.t+7)%12},40,54)})
    P.update({'Tom high Tune':f'{12*math.log2(2*f/175):.2f} st','Tom high Decay':'30 %','Tom high Sweep':'42 %','Tom high Noise':'5 %','Tom high Drive':'85 %','Tom high Cutoff':'2800 Hz','Tom high Level':f'{BODY} %','Tom high Pan':'0 %','Tom low Drive':'55 %','Tom mid Drive':'55 %','Clap Drive':'25 %','Rim Drive':'25 %'})
    L=[f'set "{a}" "{b}"' for a,b in P.items()]; G=dict(k=36,s=38,c=39,r=37,h=42,o=46,y=49,l=41,m=45,t=48)
    for w,xs,v in q:
        for x in xs:
            if x>=s.beats-.5: continue
            g=v*(1 if x%4==0 or w not in'kh' else .88); L.append(f'note {x:.5f} 0.10000 {g:.3f} {G[w]}')
            if w=='k': L.append(f'note {x:.5f} 0.10000 {g:.3f} 48')
    s.o[i:i]=L; return s
DRV,BODY=62,78
ORG=comp3.T.drums; comp3.T.poly=poly; comp3.T.drums=drums
def acid(s,*a,**k):      # betoning på slagen i stället för var tredje ton
    n=len(s.o); ACID(s,*a,**k)
    for i in range(n,len(s.o)):
        w=s.o[i].split()
        if w[0]=='note': w[3]='%.3f'%(.92 if float(w[1])%2==0 else .74 if float(w[1])%1==0 else .64); s.o[i]=' '.join(w)
    return s
ACID=U.acid; U.acid=acid
def spara(s,namn):
    s.end(); import shutil,os; os.makedirs('s6',exist_ok=True); shutil.copy(f's{"4" if isinstance(s,U) else "3"}/{s.n}.txt',f's6/{namn}.txt')
def go():
    T=comp3.T
    s=T(13,75,40,[(5,'iM'),(5,'VI/i'),(4,'i5')],(HU,-21,{'Cutoff':'1500'})).keys(-22,'Warm Tine Keys').poly(1,14,2.5,[3,2,1,_],57,hold=9).strings(-24).poly(4,14,.75,[0,_,_,1,_],52).mat(-24).choir(-29)
    spara(s.drums(-18,[('k',ev(2,14,8),.9),('k',ev(4,14,8,3.5),.5),('k',ev(3,14,8),.7),('l',ev(3,14,8,2),.7),('y',[40],.3)]).tv([(2,37),(9,43)]),'seven')
    s=T(1,85,38,[(5,'i'),(4,'VI/i'),(5,'im')],(EV,-22,{'Cutoff':'1300'})).strings(-21).poly(1,14,.75,[0,_,1,2,_],57).keys(-23).poly(3,14,1.25,[2,_,3],50).wire(-25).poly(5,14,2,[1,0],45)
    spara(s.mat(-26,1).choir().drums(-19,[('k',ev(4,14,4),.85),('k',ev(6,14,8,6.5),.5),('l',ev(5,14,8,6),.6),('r',ev(6,14,4,2),.4)]).tv([(1,36),(6,39),(10,43)]),'seven-1')
    s=T(7,90,41,[(15,'i7')],(HU,-22,{})).keys(-20).poly(1,15,1.75,[0,1,_,2,3,_],53).strings(-24).poly(3,15,.75,[2,_,_,1,_,_,_],60).mat(-24).choir(-30)
    spara(s.drums(-17,[('k',ev(4,15,4),.9),('k',ev(7,15,4,2.5),.55),('l',ev(5,15,8,6.5),.6),('h',ev(7,15,1,.5),.22),('c',ev(8,15,4,2),.33)]).tv([(1,39),(7,41),(11,36)]),'seven-7')
    s=T(8,80,33,[(5,'i'),(5,'VI'),(4,'i/5')],(CR,-23,{})).strings(-20).poly(1,14,.75,[0,2,1,_,3,1,2,_],57).film_(-21,5,57).mat(-26)
    spara(s.drums(-18,[('k',ev(3,14,4),.85),('k',ev(5,14,8,2.5),.5),('r',ev(4,14,4,2),.42),('l',ev(8,14,8,6),.6)]).choir(-31).tv([(2,36),(7,43)]),'seven-8')
    T=U
    s=T(1,100,38,[(6,'i'),(6,'VI/i'),(6,'im')],(HU,-22,{'Wind':'10'})).keys(-22,'Glass Keys','900 Hz').poly(1,18,.75,[0,_,2,_,1,_,_,3],57,hold=4).strings(-25).poly(6,18,1.25,[1,_,_,2],50).mat(-24).choir(-28)
    spara(s.beat(-18,[('k',ev(4,18,2),.8),('h',ev(8,18,1,.5),.22),('l',ev(6,18,8,6.5),.5)]).tv([(1,36),(9,38)]),'pulse-1')
    s=T(3,108,41,[(20,'i')],(OR,-22,{'Cutoff':'1000','Wind':'6'})).strings(-21).poly(1,20,1.25,[0,_,2,1,_,3,_],53,hold=5).keys(-25,'Glass Keys','800 Hz').poly(5,20,.75,[2,_,_,0,_],60,hold=3).mat(-24).pump().choir(-29)
    spara(s.beat(-17,[('k',ev(5,20,1),.75),('h',ev(9,20,1,.5),.25),('m',ev(8,20,8,6.5),.4)]).tv([(1,42),(7,36),(13,43)]),'pulse-3')
    s=T(5,110,40,[(10,'i5'),(10,'i')],(HU,-21,{'Wind':'8'})).keys(-22,'Bell Keys','700 Hz').poly(1,20,1.25,[0,1,_,2,_],52,hold=4).acid(-25,6,20,[0,_,_,0,_,_,1,_],36,.25,(.33,.42),'20 %').mat(-26).pump().choir(-29)
    spara(s.beat(-17,[('k',ev(4,20,1),.75),('r',sorted(ev(8,20,4,1.5)+ev(8,20,4,3)),.26)],rumble=35).tv([(1,43),(10,39)]),'pulse-5')
    s=T(9,108,37,[(5,'i9'),(5,'iv/b6'),(5,'i/5'),(5,'im')],(ST,-24,{'Cutoff':'1100'})).keys(-20,'Muted Keys','800 Hz').poly(0,20,.5,[0,2,1,_,3,2,_,1],55,hold=2.5).mat(-24,5).choir(-31)
    spara(s.beat(-18,[('k',ev(5,20,4),.85),('k',ev(5,20,4,2.5),.6),('c',ev(10,20,4,2),.3),('h',ev(5,20,1,.5),.22)]).tv([(1,37),(8,36),(14,42)]),'pulse-9')
if __name__=='__main__': go()
