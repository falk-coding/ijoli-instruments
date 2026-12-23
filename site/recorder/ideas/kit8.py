# Torra ljud för AD-6. Kick: tune, decay, sweep, click, drive, cutoff, level
F='build/VST3/'
P=['Tune','Decay','A','B','Drive','Cutoff','Reso','Level','Pan']
NAME=dict(k='Kick',s='Snare',c='Clap',r='Rim',h='Closed hat',o='Open hat',y='Cymbal',l='Tom low',m='Tom mid',t='Tom high')
AB=dict(k=('Sweep','Click'),s=('Tone','Snappy'),c=('Tone','Spread'),r=('Tone','Click'),h=('Tone','Noise'),o=('Tone','Noise'),y=('Tone','Noise'),l=('Sweep','Noise'),m=('Sweep','Noise'),t=('Sweep','Noise'))
GM=dict(k=36,s=38,c=39,r=37,h=42,o=46,y=49,l=41,m=45,t=48)
#        tune dec  A   B  drive cut   res lvl
K={'deep':(-1,60,16,10,14,20000,0,92),'long':(-.5,80,12,8,22,20000,0,88),'sub':(-2,56,7,4,0,1400,0,96),'nine':(1.5,46,38,40,30,20000,0,88),'hard':(1.5,42,44,50,50,20000,0,84),'knock':(2.5,38,30,30,40,9000,0,88),'boom':(-3,72,24,16,34,20000,0,88)}
S={'nine':(1,30,42,50,20,20000,0,62),'eight':(-1,22,25,32,10,20000,0,62),'tight':(4,12,45,45,25,20000,0,64),'low':(-6,34,28,34,30,9000,0,64),'air':(2,20,85,75,10,16000,0,50),'wood':(6,8,10,8,30,12000,0,70)}
H={'tick':(2,22,60,15,0,20000,0,52),'eight':(0,48,45,8,0,20000,0,54),'nine':(1,40,62,45,12,20000,0,48),'dark':(-4,36,20,10,10,9500,0,66),'dust':(3,30,40,90,0,14000,0,46)}
O={'short':(0,26,50,20,0,20000,0,40),'mid':(-1,42,45,15,8,18000,0,38),'dark':(-5,36,25,10,10,10000,0,50)}
R={'click':(0,30,50,40,10,20000,0,52),'block':(-5,42,25,20,20,8000,0,60),'high':(5,20,75,50,0,20000,0,46)}
T={'eight':(0,38,22,8,14,20000,0,66),'dead':(-2,18,30,16,20,7000,0,72),'deep':(-5,50,26,5,20,6000,0,68),'conga':(4,24,14,6,10,16000,0,62)}
def head(bpm,beats,tail=.6): return [f'bpm {bpm}',f'beats {beats}',f'tail {tail}',f'track {F}AD-6.vst3','preset "Pinhole"','lufs -18']
def voice(v,x,tune=0,**k):
    x=list(x); x[0]+=tune; o=[]
    x[-1]=min(100,round(x[-1]*dict(k=.78,s=1.3,h=1.7,o=1.5,r=1.3,l=1.0,m=.95,t=.95).get(v,1)))
    for n,a,u in zip(['Tune','Decay',*AB[v],'Drive','Cutoff','Reso','Level'],x,['st','%','%','%','%','Hz','%','%']): o.append(f'set "{NAME[v]} {n}" "{a} {u}"')
    o.append(f'set "{NAME[v]} Pan" "{k.get("pan",0)} %"'); return o
def dry(): return [f'set "{n} Sequencer" "Off"' for n in NAME.values()]+[f'set "{n} Sample Blend" "0 %"' for n in NAME.values()]+[f'set "{n} Mute" "Off"' for n in NAME.values()]+['set "Rumble Amount" "0 %"','set "Humanize" "0 %"','set "Evolve" "0 %"','set "Fills" "0 %"','set "Swing" "0 %"','set "Master" "-3 dB"']
C={'glue':(22,4,120,100),'suck':(42,2.5,190,100),'hard':(62,1.2,130,70)}
def comp(c):
    if c is None: return []
    q,a,r,m=C[c]; return [f'insert {F}FX-1.vst3','preset "Start - Clean"',*[f'set "{n} On" "Off"' for n in('Drive','Filter','Chorus','Echo','Reverb')],'set "Compressor On" "On"',f'set "Squeeze" "{q} %"',f'set "Attack" "{a} ms"',f'set "Release" "{r} ms"','set "Pump" "0 %"',f'set "Compressor Mix" "{m} %"']
