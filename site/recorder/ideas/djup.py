# Åtta AD-6-klipp med botten OCH kropp. Kicken: mer Drive (övertoner som hörs även i telefonen), kortare svans, tydligare svep. Rumble ger djupet.
import ad8,kit8
from kit8 import *
#        tune dec sweep click drive cut res lvl
K.update({'djup':(3.5,36,42,30,60,20000,0,84),'stor':(2.5,44,46,24,70,12000,0,84),'mork':(2,44,36,14,55,7000,0,86),'tung':(4,40,50,34,75,16000,0,82)})
S.update({'kropp':(-3,26,30,46,55,14000,0,62),'bred':(-5,36,38,50,45,12000,0,60)})
T.update({'fat':(-2,42,40,10,60,9000,0,70),'golv':(-4,52,36,6,70,6000,0,72)})
# titel: rad (samma skrivsätt som ad8.py), rumble (amount, decay, tone Hz, drive, duck)
X=[('ad-42','Phase|126|16|djup kropp tick short click fat|suck|0|k:9... r:6..6.6..6.6.@1 b:6..6.6..6.6..@2 h:..6.@1 l:..5..5..5.5.....@2',(52,48,330,60,80)),
('ad-2','Pressure|124|16|stor kropp eight short click golv|suck|8|k:9... h:3.7.3.84 r:...6......5.....@1 l:.......7......6.@1 s:....6.......6...@2',(60,55,300,65,80)),
('ad-11','Bare Kick|120|16|tung low tick short high fat|suck|0|k:9... r:......5.@1 h:..5.@2 s:............7...@2',(66,62,280,70,82)),
('ad-16','Wrong Foot|124|16|djup kropp tick short block fat|suck|0|k:9.....9.....9... h:..7. s:............8...@1 r:...6...6..6.....@1 l:.7.....6.......5@1',(45,45,360,60,80)),
('ad-20','Drag|112|16|stor bred dust short block golv|hard|20|k:9.........7..... h:5.365.37 s:....8.......8...@1 l:.......6......5.@1 r:..5..5..@2',(48,52,320,60,78)),
('ad-27','Heavy Water|80|16|stor bred tick dark block golv|hard|0|k:9.....8......... h:6.6.6.r. s:........9.......@1 l:............7..6@1 t:..........6.....@2',(50,58,300,70,76)),
('ad-33','No Exit|100|16|tung kropp dark dark high golv|hard|0|k:9.....9..9...... h:4454 s:....8.......8...@1 t:.......6.......6@2 l:..............7.@1',(48,46,340,65,80)),
('ad-49','Pinhole|98|16|mork wood tick short high golv|suck|0|k:9.........8..... r:.....5@1 h:4......@1 b:...4.....@2 l:......5......@1',(58,64,260,55,80))]
if __name__=='__main__':
    import sys; mode=sys.argv[1] if len(sys.argv)>1 else ''
    for i,(f,row,(a,d,t,dr,du)) in enumerate(X):
        ti,b,o,s,c=ad8.build(0 if i%2==0 else 3,row)      # ingen transponering nedåt
        o=[x.replace('"Rumble Amount" "0 %"',f'"Rumble Amount" "{a} %"') for x in o]
        j=next(n for n,x in enumerate(o) if 'Rumble Amount' in x)
        o[j+1:j+1]=[f'set "Rumble Decay" "{d} %"',f'set "Rumble Tone" "{t} Hz"',f'set "Rumble Drive" "{dr} %"',f'set "Rumble Duck" "{du} %"']
        o=[('set "Kick Tune" "%g st"'%K[row.split('|')[3].split()[0]][0]) if x.startswith('set "Kick Tune"') else x for x in o]
        # kroppen: Tom mid kort och driven, exakt på varje kick (stämd en oktav över den)
        kt=K[row.split('|')[3].split()[0]][0]; import math; m=round(kt+12*math.log2(144/125),1)
        for n,val in(('Tune',f'{m} st'),('Decay','22 %'),('Sweep','55 %'),('Noise','4 %'),('Drive','85 %'),('Cutoff','3200 Hz'),('Level','96 %'),('Pan','0 %')): o=[f'set "Tom mid {n}" "{val}"' if x.startswith(f'set "Tom mid {n}"') else x for x in o]
        o=[x for x in o if not(x.startswith('note') and x.endswith(' 45'))]
        k=[x for x in o if x.startswith('note') and x.endswith(' 36')]; e=max(n for n,x in enumerate(o) if x.startswith('note'))
        o[e+1:e+1]=[x[:-2]+'45' for x in k]
        o=[x for x in o if x!='set "Drive On" "Off"']
        q=next(n for n,x in enumerate(o) if x=='set "Compressor On" "On"')
        o[q:q]=['set "Drive On" "On"','set "Drive Type" "Tube"','set "Drive" "52 %"','set "Drive Tone" "50 %"','set "Drive Mix" "60 %"']
        open(f'd/{f}.txt','w').write('\n'.join(o)+'\n'); print(f,ti,b,round(s,1))
