# 50 torra AD-6-klipp. Rad: titel | bpm | taktlängd i 16-delar | kick snare hat open rim tom | kompressor | swing | spår
# Spår: röst:mönster[@fjärdedel där det börjar][<fjärdedel där det slutar]. 1-9 = styrka, r = två snabba, t = tre snabba. Olika längd = polyrytm.
from kit8 import *
X='''
Black Floor|126|16|nine nine tick short click eight|suck|0|k:9... h:..7. s:....7.......7...@1 o:..............5.@2 l:..........6..7..@2
Pressure|124|16|deep tight eight short click deep|suck|8|k:9... h:3.7.3.84 r:...6......5.....@1 l:.......7......6.@2
Concrete|128|16|hard nine nine short high dead|hard|0|k:9... h:4474 s:....8.......8...@1 r:..6..6..6.6.....@2
Under the Floor|122|16|boom eight dark dark block deep|suck|12|k:9....... h:..6...7. k:........7.....5.@1 s:............7...@1 l:...6..6...@2
Steel Door|130|16|hard tight tick mid click conga|hard|0|k:9... h:6.6.7.64 r:.6..6.6.@1 m:......7..6......@2 s:............8..6@2
Long Tunnel|125|16|long low eight dark block deep|glue|6|k:9... h:..8. h:5...@2 l:......6.....7...@1 s:....6.......6..3@2
Hollow|123|16|sub wood dust short click eight|suck|10|k:9... h:..5...63 r:7..7..7.7..7..7.@1 s:............8...@2
Machine Hall|127|16|nine tight nine mid high dead|suck|0|k:9...9...9...9.6. h:3363 o:..6.....@1 s:....7..3....7...@2 l:.......6..5.....@2
Low Pressure|121|16|deep air dark dark block deep|glue|14|k:9... h:.4.74.7. s:....5.......6...@1 l:7.....5...6.....@2 m:...5......@2
Night Work|129|16|knock nine tick short click conga|hard|0|k:9... h:..7..67. s:....7.......7.r.@1 r:5.5...5.@2 t:..............65@2
Bare Kick|120|16|boom low tick short high eight|None|0|k:9... r:......5.@1 h:..5.@2 s:............7...@2
Iron Lung|126|16|long nine dust dark block deep|hard|8|k:9.......9..... h:..6. k:....8...@1 s:....7...@1 l:..5..5..5.5.....@2
Broken Lift|118|16|nine nine tick short click dead|suck|14|k:9.....8...9..... h:6.4.7.4.6.4.7.r. s:....8.......8...@1 r:.......5.5......@2
Electro Grey|122|16|deep eight eight mid high conga|suck|0|k:9..8..7...8..... h:7.5.7.5. s:....8.......8...@1 l:..............7.@2 m:...........6....@2
Half Machine|116|16|knock tight nine short click eight|hard|16|k:9..7......8..7.. h:5565 s:....8.......8..4@1 l:......6...7.....@2
Wrong Foot|124|16|hard low tick short block dead|suck|0|k:9.....9.....9... h:..7. s:............8...@1 r:...6...6..6.....@1 l:.7.....6.......5@2
Two Left Hands|120|16|nine wood dark dark high conga|glue|12|k:9..8..9...8..8.. h:6..5..6..5..6.5. s:....7.......7...@1 l:..5....6..@2 t:.....5......@2
Loose Bolt|126|16|deep nine nine short click deep|suck|0|k:9......8..8..... h:4.7.4.7. s:....8..3.3..8...@1 l:.............76.@2
Robot Funeral|108|16|long eight eight mid high eight|suck|0|k:9.....8.8....... h:7.4.6.4.7.4.6.44 s:....8.......8...@1 l:..........7..7..@2 m:.............6..@2
Drag|112|16|boom low dust short block deep|hard|20|k:9.........7..... h:5.365.37 s:....8.......8...@1 l:.......6........@2 r:..5..5..@2
Stumble|128|16|hard tight tick short click dead|hard|0|k:9..9....9.9..... h:..7...7. s:....8.......8.5.@1 r:5..5.5..5.5.@2
Night Bus|114|16|sub air eight dark click conga|glue|18|k:9.......7..8.... h:6464 s:....6.......7...@1 l:...6..5.......7.@2
Dead Signal|125|16|nine air tick mid high dead|suck|0|k:9..........8.... h:7.7.77.7 s:........8.......@1 r:..5..5..5..5..5.@2 l:.....7........6.@2
Rust|119|16|knock low nine short block deep|hard|10|k:9....8..9..... h:..6. s:....8.......8...@1 l:6..5...@2
Slow Descent|84|16|boom low dark dark block deep|suck|12|k:9.........6..... s:........8.......@1 h:5.4.6.4.@1 l:......6......7..@2
Basement Clock|90|16|long eight eight short click eight|suck|0|k:9......7........ h:6...5...6...5.4. s:........8.......@1 r:..5..5..@1 l:...........6.7..@2
Heavy Water|80|16|boom wood tick dark block deep|hard|0|k:9.....8......... h:6.6.6.r. s:........9.......@1 l:............7..6@2 m:..........6.....@2
Cold Room|96|16|deep tight nine short high conga|suck|16|k:9.......9.7..... h:5.6.5.64 s:....8.......8...@1 r:.......5........@1 l:..6..6....@2
Last Heartbeat|72|16|boom low tick dark click deep|suck|0|k:95.............. k:........95......@1 h:....5.......5...@1 s:........7.......@2 r:...4..4..4@2
Sinking|88|16|sub air dust dark block deep|glue|14|k:9.....7...8..... h:..5...5..5..5... s:........6.......@1 l:.6......5......7@2
Grey Procession|78|16|long low eight mid block eight|hard|0|k:9.......6.6..... h:6.4.6.4.6.4.6.tr s:........9.......@1 l:7.......7..7..6.@2
Undertaker|92|16|boom nine tick short click dead|suck|10|k:9..7......7..... h:7.5.7.5.7.5.r.5. s:........9......4@1 l:.....6...6......@2
No Exit|100|16|knock tight dark dark high deep|hard|0|k:9.....9..9...... h:4454 s:....8.......8...@1 m:.......6.......6@2 l:..............7.@2
Deep Breath|86|16|long eight eight dark click conga|suck|20|k:9.........8..... h:6.36.36.36.3.6.. s:........8.......@1 l:....5..5..5.....@2
Black Snow|94|16|deep wood dust short block eight|None|0|k:9.....7......8.. h:3.3.5.3. s:........8.......@1 l:...6......@1 r:.....5.@2
Standing Still|76|16|boom air tick short high deep|suck|0|k:9............... h:..5..5..5..5..5.@1 k:..........8..... s:........7.......@2 l:.............7..@2
Three Against Four|122|16|deep nine tick short click eight|suck|0|k:9... r:7..@1 h:..6.@1 l:......7.....@2 s:............7...@3
Five Steps|120|16|nine tight eight short block conga|suck|0|k:9... h:7.4.5@1 r:..6..@1 l:7....5....@2
Seven Below|118|16|deep low tick dark click deep|suck|8|k:9... r:6..5.5.@1 h:..5.@1 l:7......6......@2 s:............7...@3
Eleven|116|16|long wood nine short high dead|glue|0|k:9....... h:6.4.6..4.5.@1 r:7..5...6...@1 l:....7..........@2
Two Clocks|110|16|knock eight eight dark block conga|suck|0|k:9....7.... h:6.. s:........8.......@1 l:.......6@2 t:....5......@2
Phase|126|16|nine air tick short click dead|suck|0|k:9... r:6..6.6..6.6.@1 b:6..6.6..6.6..@2 h:..6.@1
Five Four|112|20|deep nine eight short click deep|suck|0|k:9.....8...9......... h:6.4. s:........8.......8...@1 l:.............6..7...@2
Seven Eight|120|14|hard low tick mid block eight|hard|0|k:9.....9....... h:6.5.6.5.6.5.6r s:..........8...@1 l:...6....6...6.@2
Limp|104|14|boom tight dark dark high conga|suck|0|k:9......8...... s:....8......8..@1 h:6.46.4.@1 m:..6...5@2
Triplet Machine|120|12|deep nine tick short click eight|suck|T|k:9.. h:..5@1 h:5..@2 r:7...@1 l:.......6..7.@2 s:.........8..@2
Slow Triplets|84|12|boom low eight dark block deep|suck|T|k:9....7...... h:6.4@1 s:......8.....@1 l:.........6.7@2
Falling Down Stairs|106|16|knock wood tick short click dead|hard|0|k:9..9..9..9..9.9. s:....7.......7...@1 t:..6.............@1 m:.....6..........@1 l:........7..7....@1 h:7..@2
Pinhole|98|16|sub wood tick short high conga|None|0|k:9.........8..... r:.....5@1 h:4......@1 b:...4.....@2 l:......5......@2
Empty Station|82|20|long air dust dark click deep|suck|0|k:9.......... s:............7.......@1 h:5....@1 l:.......6@2 r:..4......@2
'''
def lanes(t):
    for a in t.split():
        v,p=a.split(':'); q0,q1=0,4
        if '<' in p: p,z=p.split('<'); q1=int(z)
        if '@' in p: p,z=p.split('@'); q0=int(z)
        yield v,p,q0,q1
def build(i,row):
    ti,bpm,bl,kit,cp,sw,ln=row.split('|'); bpm=int(bpm); bl=int(bl); st=1/3 if sw=='T' else .25; bb=bl*st; ks,sn,ha,oh,ri,to=kit.split()
    bars=max(4,round(16.5*bpm/60/bb)); bars+=bars%2 if bars*bb*60/bpm<16.5 or bars*bb*60/bpm>18 else 0
    while bars*bb*60/bpm>20: bars-=1
    q=[0,max(1,round(bars*.25)),round(bars*.5),round(bars*.75),bars]
    o=head(bpm,bars*bb,.5)+dry(); key=[0,1,-1,.5,-.5][i%5]
    o+=voice('k',K[ks],key)+voice('s',S[sn],pan=0)+voice('h',H[ha],pan=[8,-8][i%2])+voice('o',O[oh],pan=[8,-8][i%2])+voice('r',R[ri],pan=[-22,22][i%2])
    for v,d,pn in(('l',0,-12),('m',0,10),('t',0,24)): o+=voice(v,T[to],d,pan=pn)
    ev=[]; tot=bars*bl
    for v,p,a,b in lanes(ln):
        g='c' if v=='b' else v
        for s in range(q[a]*bl,q[b]*bl):
            c=p[(s-(0 if v in 'k' else q[a]*bl))%len(p)]
            if c=='.': continue
            bar,x=divmod(s,bl)
            if v=='k' and bar==q[2]-1 and x>=bl*5//8 and bars>4: continue      # ett andetag före andra halvan
            if v=='k' and bar==bars-1 and x>=bl*3//4: continue
            t=s*st+(int(sw)/100*st if sw!='T' and s%2 else 0); w=.9 if c in 'rt' else int(c)/9
            if v in 'hr' : w*=[1,.93,1,.88,.97][(s*7+bar)%5]                     # liten variation, samma varje gång
            for n in range(dict(r=2,t=3).get(c,1)): ev.append((t+n*st/dict(r=2,t=3).get(c,1),w*(.8+.1*n if c in 'rt' else 1),g))
    if any(e[2]=='s' for e in ev) and i%3==0: ev+=[((tot-3+n)*st,.55+.12*n,'s') for n in range(2)]
    if any(e[2]=='c' for e in ev): o+=['set "Clap Tune" "0 st"']
    ev=sorted({(round(t,5),g):(t,w,g) for t,w,g in ev}.values())
    for t,w,g in ev:
        n=GM['t' if g=='c' else g]; o.append(f'note {t:.5f} 0.05 {min(1,w):.3f} {n}')
    return ti,bpm,o+comp(None if cp=='None' else cp),bars*bb*60/bpm,cp
R_=[r for r in X.strip().split('\n')]
if __name__=='__main__':
    assert len(R_)==50,len(R_); L=[]
    for i,r in enumerate(R_):
        ti,b,o,d,c=build(i,r); open(f'd/{i+1}.txt','w').write('\n'.join(o)+'\n'); L.append(d)
    print(len(L),min(L),max(L))
