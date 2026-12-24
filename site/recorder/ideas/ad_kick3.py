# De åtta klippen med bara AD-6:s egen kick (3 = djup och lång, 6 = helt vanlig). Ingen extra trumma ovanpå, ingen dist, ingen Rumble.
import re
W='/tmp/claude-0/s/694103947610/scratchpad/djup/w/ren/A-%s.txt'
K={3:(-.5,74,26,10),6:(0,50,50,30)}
VAL={k:3 for k in "ad-42 ad-2 ad-11 ad-16 ad-20 ad-27 ad-33 ad-49".split()}
for f,v in VAL.items():
    t,d,s,c=K[v]; P={'Kick Tune':f'{t} st','Kick Decay':f'{d} %','Kick Sweep':f'{s} %','Kick Click':f'{c} %','Kick Level':'72 %','Kick Cutoff':'20000 Hz','Rumble Amount':'0 %'}; o=[]
    for l in open(W%f).read().split('\n'):
        if l.startswith('note') and l.endswith(' 45'): continue
        m=re.match(r'set "([^"]+)" ',l); o.append(f'set "{m[1]}" "{P[m[1]]}"' if m and m[1] in P else l)
    open(f'ren/{f}.txt','w').write('\n'.join(o))
