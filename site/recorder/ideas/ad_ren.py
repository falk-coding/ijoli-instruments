# Bygger på djup.py:s mönster (d/*.txt).
# Rena versioner: samma mönster, ingen dist, kicken på 44-50 Hz, kropp en oktav upp utan drive
import re,sys,djup
KT={'djup':-.5,'stor':-1,'mork':-1.5,'tung':0}
def gor(V):
    import math
    for f,row,_ in djup.X:
        L=open(f'd/{f}.txt').read().split('\n'); kt=KT[row.split('|')[3].split()[0]]
        P={'Kick Tune':f'{kt} st','Kick Decay':'60 %' if V=='A' else '52 %','Kick Sweep':'30 %' if V=='A' else '42 %','Kick Click':'14 %' if V=='A' else '22 %','Kick Drive':'0 %','Kick Level':'72 %',
           'Tom mid Tune':f'{kt+12*math.log2(96/125):.2f} st','Tom mid Decay':'24 %','Tom mid Sweep':'45 %','Tom mid Noise':'0 %','Tom mid Drive':'0 %','Tom mid Cutoff':'1800 Hz','Tom mid Level':'46 %' if V=='A' else '62 %',
           'Snare Drive':'0 %','Tom low Drive':'0 %','Tom high Drive':'0 %','Cymbal Drive':'0 %','Closed hat Drive':'0 %','Open hat Drive':'0 %','Rim Drive':'0 %','Clap Drive':'0 %',
           'Rumble Amount':'26 %','Rumble Drive':'0 %','Rumble Tone':'110 Hz','Rumble Duck':'88 %','Rumble Decay':'45 %',
           'Master':'-16 dB','Drive On':'Off','Drive':'0 %','Compressor On':'Off'}
        o=[]; L=[f'beats {float(l.split()[1])+4}' if l.startswith('beats ') else ' '.join(['note',f'{float(l.split()[1])+4:.5f}',*l.split()[2:]]) if l.startswith('note ') else l for l in L]     # fyra slag tyst först, klipps bort i ren.sh
        for l in L:
            m=re.match(r'set "([^"]+)" ',l); o.append(f'set "{m[1]}" "{P[m[1]]}"' if m and m[1] in P else l)
        open(f'ren/{V}-{f}.txt','w').write('\n'.join(o))
gor('A')
