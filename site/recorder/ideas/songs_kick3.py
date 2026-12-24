# Låtarna utan dist på trummorna och på mastern; Acid Line med långsammare filter så att den håller tonen
import re
for n in 'seven seven-1 seven-7 seven-8 pulse-1 pulse-3 pulse-5 pulse-9'.split():
    o=[]; t=''; acid=False
    P={'Rumble Amount':'0 %','Kick Drive':'0 %','Snare Drive':'0 %','Clap Drive':'0 %','Rim Drive':'0 %','Tom low Drive':'0 %','Tom mid Drive':'0 %','Tom high Drive':'0 %','Closed hat Drive':'0 %','Open hat Drive':'0 %','Cymbal Drive':'0 %','Rumble Drive':'0 %',
       'Kick Sweep':'26 %','Kick Click':'10 %','Kick Decay':'74 %','Kick Cutoff':'20000 Hz','Kick Level':'72 %','Tom high Decay':'24 %','Tom high Sweep':'45 %','Tom high Noise':'0 %','Tom high Cutoff':'1800 Hz','Tom high Level':'50 %','Rumble Tone':'110 Hz','Rumble Duck':'88 %'}
    for l in open(f's6/{n}.txt').read().split('\n'):
        w=l.split(' ')[0]
        if w in('track','insert','master'):
            t='ad' if l.endswith('AD-6.vst3') else w; acid=False
        if l=='preset "Acid Line"': acid=True
        if t=='ad' and w=='note' and l.endswith(' 48'): continue      # den extra trumman bort
        m=re.match(r'set "([^"]+)" ',l)
        if t=='ad' and m and m[1] in P: l=f'set "{m[1]}" "{P[m[1]]}"'
        if t=='ad' and w=='note' and o[-1][:4]!='note':      # det som inte sattes i originalet står på setets egna värden
            o+=[f'set "{a}" "{b}"' for a,b in P.items() if a.endswith('Drive') or a in('Kick Level','Rumble Amount')]+['set "Master" "-16 dB"']
        if t=='master' and m and m[1]=='Drive On': l='set "Drive On" "Off"'
        if acid: l={'set "Filter Env" "28 %"':'set "Filter Env" "8 %"','set "Filter Decay" "160 ms"':'set "Filter Decay" "500 ms"'}.get(l,l).replace('auto "Cutoff" 24 80 0.33 0.42','auto "Cutoff" 24 80 0.42 0.50')
        o.append(l)
    open(f'r7/{n}.txt','w').write('\n'.join(o))
