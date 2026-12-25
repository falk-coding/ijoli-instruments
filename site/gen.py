import json
P=json.load(open('peaks.json'))
R='https://github.com/falk-coding/ijoli-instruments/releases/download/'
M=[
dict(id='ad-6',n='AD-6',v='1.1.0',bg='#939c99',ink='#121413',kind='Analog drum machine',line='Ten analog drum sounds and a rumble that is tuned to the kick.',
 clips=[('ad-42', 'Phase'), ('ad-2', 'Pressure'), ('ad-11', 'Bare Kick'), ('ad-16', 'Wrong Foot'), ('ad-20', 'Drag'), ('ad-27', 'Heavy Water'), ('ad-33', 'No Exit'), ('ad-49', 'Pinhole')],
 facts=[('79','kits'),('10','sounds'),('32','steps'),('11','outputs')],
 pts=[('Rumble that follows the kick','A rolling sub between the kicks, tuned to the kick and ducked by it, inside a dark stereo room.'),
 ('Patterns that never repeat too soon','Give every sound its own length. Add probability, ratchets, nudges and conditions per step, or lock a step to its own tune and decay.'),
 ('Your samples on top','Drop a WAV, AIFF or FLAC on any strip and blend it with the analog sound. It is saved in your project.'),
 ('One clip, or one track per sound','Drag the pattern to your DAW as one MIDI clip. When the clip plays, AD-6 stops its own sequencer so nothing sounds twice.')]),
dict(id='sh-812',n='SH-812',v='1.1.0',bg='#4b4843',ink='#f1ece0',kind='Polyphonic synthesizer',line='Three oscillators, each with its own subharmonic, and a sequencer that likes odd numbers.',
 clips=[('sh-49', 'Pressure Lead'), ('sh-2', 'Cold kitchen'), ('sh-8', 'Unsent letter'), ('sh-13', 'Last scene'), ('sh-19', 'End titles'), ('sh-26', 'Seven under'), ('sh-34', 'Hollow'), ('sh-39', 'Divided')],pic='sh-812-full',
 facts=[('225','presets'),('8','voices'),('64','steps'),('4','modulation slots')],
 pts=[('Subharmonics in every oscillator','Divide each oscillator by 1 to 16 and mix the result back in. One key becomes a chord that sits below the note.'),
 ('Two filters with character','A 24 dB ladder that sings on its own, and Steppe, a raw 12 dB filter that screams. Feedback and warmth push both further.'),
 ('Steps, arpeggios and polyrhythms','Seven steps against sixteen, five over four, up to four chord changes from one held key. Meet brings the odd lengths back together.'),
 ('A manual you can print','The PDF manual comes with the download, in English and Swedish.')]),
dict(id='mdl4',n='MDL4',v='1.1.0',bg='#2b2421',ink='#eee4d3',kind='Generative ambient synthesizer',line='Hold a chord. It turns into a drone, a slow pad, soft bells and weather.',
 clips=[('m-34', 'Cathedral - Stone Nave'), ('m-3', 'Ice - Cornflower'), ('m-10', 'Ice - Glacier Mouth'), ('m-15', 'Deep - Hull Pressure'), ('m-23', 'Night - Empty Road'), ('m-28', 'Pulse - Seven Lanterns'), ('m-40', 'Break - Strobe Memory'), ('m-45', 'Still - Bare Room')],
 facts=[('64','presets'),('5','layers'),('0','samples'),('5','outputs')],
 pts=[('Only the notes you hold','Drone, pad and pulse are made from your chord and nothing else, so it always fits the track.'),
 ('A page for chords','Pick a key and a mode, then drag a progression, or a whole song with chords, bass and pulse, to your DAW.'),
 ('The same every time','Everything random comes from one seed. What you hear is what you bounce.'),
 ('Bring your own field recording','Load a sound under the music, or replace the bells with your own sample.')]),
dict(id='ls-40',n='LS-40',v='1.1.0',bg='#c9bd98',ink='#1e1a12',kind='Distant sample landscapes',line='Four slow sounds, placed near or far away in one shared space.',
 clips=[('l-36', 'Choir - Small Hours'), ('l-4', 'Cold vespers, slow'), ('l-8', 'Coast - Harbour Fog'), ('l-17', 'Coast - Lighthouse'), ('l-21', 'Coast - Slack Water'), ('l-31', 'Deep - Root System'), ('l-39', 'Tape - Dust and Hum'), ('l-46', 'Motion - Shoal')],
 facts=[('59','presets'),('4','layers'),('8','notes at once'),('60','seconds per sample')],
 pts=[('A map instead of a mixer','Drag a dot away from the centre and that layer gets darker, quieter and deeper into the space.'),
 ('Five built-in places','Ice Field, Night Radio, Choir, Harbour and Substrate. Or load your own files.'),
 ('Hold freezes the room','Press Hold and the space stands still while you play something new over it.'),
 ('Layers that make room','Coexist lets the layers step aside for each other. Mystery sends fragments from the horizon.')]),
dict(id='kl-27',n='KL-27',v='1.1.0',bg='#3a4a43',ink='#e9eadb',kind='Struck metal synthesizer',line='It hits things. You choose what it hits, how hard, and two hands play your chord.',
 clips=[('k-10', 'Tower clock, far'), ('k-3', 'Seven slow hammers'), ('k-15', 'Two harps'), ('k-21', 'Wire duet one'), ('k-23', 'Wire duet two'), ('k-29', 'Start - Struck Plate'), ('k-34', 'Bars - Warehouse Marimba'), ('k-40', 'Bowed - Singing Steel')],
 facts=[('26','presets'),('6','materials'),('30','resonances per note'),('2','hands')],
 pts=[('One knob from string to tube','Material glides from string to bar, plate, bell, skin and tube without a step in between.'),
 ('Two hands','The left hand plays the low half of your chord, the right hand the high half. Each has its own pattern length.'),
 ('Hit it or bow it','A soft mallet, a hard hammer, or a bow that keeps the metal singing.'),
 ('No samples','Every note is a set of small vibrations that are put in motion.')]),
dict(id='vo-84',n='VO-84',v='1.1.0',bg='#6c3225',ink='#f3e6cd',kind='Movie voice machine',line='Lines from a film that was never made, on eight keys.',
 clips=[('v-28', 'And the cold'), ('v-3', 'Do you remember the sea'), ('v-12', 'The machine still knows my name'), ('v-15', "I dream in someone else's voice"), ('v-20', 'Lower the lights'), ('v-34', 'Help is not coming'), ('v-42', 'It sounds like you'), ('v-49', 'And I am running out of matches')],
 facts=[('25','presets'),('8','lines'),('6','voices'),('6','genres')],
 pts=[('Write your own script','Click a line and type. Or press New script for eight new ones in the genre you choose.'),
 ('Six actors','Narrator, villain, actress, stranger, android and computer. Every line can have its own.'),
 ('Through old equipment','Cinema, VHS tape, telephone, radio or megaphone.'),
 ('Made for the club','Stutter, chop word by word, play a line as a melody, or let the Director drop one in now and then.')]),
dict(id='fx-1',n='FX-1',v='1.1.0',bg='#3b4651',ink='#ebe6d8',kind='Six effects in one box',line='Drive, filter, chorus, echo, reverb and comp, in the order you want.',
 clips=[('fx-8', 'Concrete Room on techno beat'), ('fx-4', 'Parallel Smash on broken beat'), ('fx-18', 'Hypnotic Echo on chords'), ('fx-24', 'Acid Bath on bassline'), ('fx-28', 'Sixteen Bar Opening on bassline'), ('fx-33', 'Six Stage on chords'), ('fx-39', 'Ghost Station on broken beat'), ('fx-45', 'Cinema Echo on voice')],
 facts=[('26','presets'),('6','effects'),('4','signal orders'),('1','big mix knob')],
 pts=[('Untouched when it is off','With every box off, the sound passes through bit for bit.'),
 ('Pump without a cable','Comp can dip on every beat in time with your DAW. No sidechain needed.'),
 ('Movement in bars','The filter sweeps in time with the song, from a fast wobble to a sixteen bar opening.'),
 ('Space first','Send the echo and reverb into the distortion. Dirty and huge.')])]
# hur klippen är inspelade (står under klippen på maskinens sida)
REC={'ad-6':'Only AD-6, with no drive and no effects.','fx-1':'Every clip starts dry. After a few seconds FX-1 comes in.',
 **{k:'Recorded straight from the plugin, no other processing than level.' for k in('mdl4','ls-40')},**{k:'Recorded from the plugin. Most clips also run through our own FX-1.' for k in('sh-812','kl-27','vo-84')}}
for m in M:
    m['rec']=REC[m['id']]
    m['clips']=[dict(f=c,t=t,s=P[c][0],p=P[c][1]) for c,t in m['clips']]
    m['mac']=f"{R}{m['id']}-v{m['v']}/{m['id']}-mac.zip"; m['win']=f"{R}{m['id']}-v{m['v']}/{m['id']}-windows.zip"
OPEN=False   # True = nedladdningsknappar och installationshjälp visas
if not OPEN:
    for m in M: m.pop('mac'); m.pop('win'); m.pop('v')
# låtar där maskinerna spelar ihop (pulse-5 och pulse-9 saknar KL-27): fil, känsla, tempo
ALL=[dict(f=f,t=t,b=b,s=P[f][0],p=P[f][1]) for f,t,b in [('seven','Desolate and slow',75),('seven-1','Restless and melancholic',85),('seven-7','Dark and hypnotic',90),('seven-8','Mournful and drifting',80),
 ('pulse-1','Cold and vast',100),('pulse-3','Weightless and pulsing',108),('pulse-5','Deep and brooding',110),('pulse-9','Fragile and uneasy',108)]]
# page 2 in the player: techno, never over 130 BPM (Hans, 2026-12-25)
ALL+=[dict(f=f,t=t,b=b,s=P[f][0],p=P[f][1],g=1) for f,t,b in [('tech-1','Rolling sixteenths',130),('tech-2','Pumping reese',126),('tech-3','Acid grinder',130),('tech-5','Octave engine',128),
 ('tech-6','Sub and iron',124),('tech-7','Dirty half step',130),('tech-9','Growling triplets',128),('tech-10','Full machine',130)]]
import manuals
D=dict(sc=manuals.SC,yt=manuals.YT,open=OPEN,m=M,all=ALL)
import licence; licence.build(M)
for i,h in manuals.build(M).items(): next(m for m in M if m['id']==i)['how']=h
open('public/index.html','w').write(open('tpl.html').read().replace('/*DATA*/',json.dumps(D)).replace('/*HEAD*/',manuals.head(M,'',False)).replace('/*V*/',manuals.V).replace('/*SC*/',manuals.sc()))
