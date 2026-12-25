# SH-812 – manual

**ijoli instruments · version 2.3**

SH-812 är en polyfon analog-inspirerad synt med tre oscillatorer, undertoner, två filtertyper, stegsekvenserare, arpeggiator och polyrytm. Den här manualen tar dig från installation till eget ljud på tio minuter.

---

## 1. Installera

**Mac (VST3 + AU)**

1. Packa upp `sh-812-mac.zip`.
2. Högerklicka på **Install.command** → **Öppna** (första gången, eftersom programmet inte är notariserat än).
3. Starta om din DAW. SH-812 finns under *ijoli instruments*.

**Windows (VST3)**

1. Packa upp `sh-812-windows.zip`.
2. Dubbelklicka på **Install.bat** och godkänn administratörsfrågan.
3. Starta om din DAW.

**Reason:** SH-812 finns i webbläsaren under *Instruments → Plugins → ijoli instruments*. Fungerar även i Ableton, Logic (AU), Cubase, FL Studio, Bitwig, Studio One och Reaper.

---

## 2. Kom igång på en minut

1. Lägg SH-812 på ett instrumentspår och spela.
2. Bläddra bland ljuden med **<** och **>** uppe till höger, eller klicka på namnet för att se alla ljud i kategorier.
3. Prova kategorierna **Sequence**, **Polyrhythm** och **Subharmonic** – håll en tangent och tryck Play i DAW:n.
4. Gillar du något du skruvat fram: **SAVE**.

**Bra att veta**

- **Dubbelklick** på en ratt = standardvärde.
- Dra uppåt/nedåt på en ratt för att vrida. Värdet visas medan du drar.
- Hovra över en kontroll för en kort förklaring.
- Dra i fönstrets nedre högra hörn för att göra det större eller mindre.
- **Klicka på ijoli-loggan** längst upp till höger för den inbyggda guiden (på engelska, men sökningen förstår många svenska ord): recept, alla rattar förklarade och hur de fyra ijoli instruments-maskinerna används ihop. **COPY FOR AI** kopierar din fråga, dina inställningar och guiden, så att du kan klistra in allt i valfri AI-chatt.
- **SEQ** och **KEYS** fäller ut sekvenseraren och klaviaturen. Lampan på SEQ lyser när sekvenseraren spelar fast den är infälld.

---

## 3. Så hänger ljudet ihop

```
OSC 1 ─┐
OSC 2 ─┼─► MIXER ─► FILTER ─► AMP ENV ─► EFFECTS ─► OUTPUT
OSC 3 ─┤            ▲             ▲
Under- ┘       FILTER ENV     velocity
toner               ▲
              LFO: tonhöjd, filter, PW
```

---

## 4. Sektionerna

### Oscillatorer (OSC 1–3)
**OSC 1 är referensen.** Den spelar exakt den ton du trycker och väljer register med **Octave** (−2 till +2). **OSC 2 och 3 stäms mot OSC 1**: **Semi** ger intervall (+7 = kvint, ±12 = oktav), **Fine** stämmer isär lite för en fet, svävande klang.

| Ratt | Gör |
|---|---|
| Wave | Saw, Square, Triangle, Sine |
| PW | Pulsbredd för Square (50 % = fyrkant, smalare = tunnare, nasalare) |
| **Sub N Div** | Undertonens delare: oscillatorns frekvens ÷ 1–16 |
| **Sub N** | Undertonens nivå (0 = av) |

**Undertoner (Sub 1–3)** har en egen sektion, ett par per oscillator. Varje par följer sin oscillators tonhöjd, vågform och PW exakt. ÷2 = en oktav ner, ÷3 = en kvint under det, ÷4 = två oktaver ner, ÷5, ÷6 … ger allt mörkare, mer sällsamma klanger. Prova OSC 1 med Sub 1 Div = 3 och Sub 1 = 50 %.

### Mixer
Volym för **OSC 1–3**, **Sub Oct** (en klassisk fyrkant en oktav under OSC 1) och **Noise** (brus).

### Filter (VCF)
| Ratt | Gör |
|---|---|
| Type | **Ladder** (rund, fet, 24 dB) · **Steppe LP** (aggressiv, rå) · **Steppe BP** (bandpass, nasal) |
| Cutoff | Brytfrekvens – mörkt/ljust  |
| Reso | Resonans – tjut vid brytfrekvensen; självsvänger högst upp |
| Drive | Överstyrning in i filtret |
| Env | Hur mycket Filterkurvan öppnar filtret |
| Key | Filtret följer tangenterna (ljusare uppåt) |
| Velocity | Hårdare anslag = ljusare |
| Feedback | Filtrets utgång tillbaka in – smutsigare, tjockare |
| Warmth | Mjuk mättnad efter filtret |

### Filter env och Amp env (ADSR)
**Attack** (insvängning), **Decay** (avklingning), **Sustain** (nivå medan tangenten hålls), **Release** (efterklang när du släpper). Volymkurvans **Velocity** styr hur mycket anslaget påverkar volymen.

### LFO
En långsam oscillator som rör ljudet: **Wave** (form), **Rate** (hastighet), **Fade In** (vibratot smyger in), och mängd till **Pitch** (vibrato), **Filter** (wah) och **PW** (pulsbreddsmodulering, alla tre oscillatorer). Modhjulet ger extra vibrato.

### Voice
| Ratt | Gör |
|---|---|
| Mode | **Poly** (ackord) · **Mono** · **Legato** (glid bara när tonerna binds) |
| Glide | Portamento mellan toner |
| Bend | Pitch bend-omfång |
| Drift | Analog ostadighet i stämning och filter |
| Spread | Sprider stämmorna i stereo |
| Unison | 1–4 lager per stämma |
| Detune | Hur mycket unison-lagren stämmer isär |

### Modulationsmatris (MOD)
Fäll ut med **MOD**. Lampan på MOD lyser när en plats används fast enheten är infälld.

**LFO 2** har egen **Wave** och **Rate** (ner till 0,02 Hz = 50 sekunder per varv). **Sync** låser den till tempot, från 16 takter till 1/16, och till platsen i låten, så att en bounce låter som uppspelningen.

**MOD 1–4:** välj källa (**Source**), mål (**Destination**) och mängd (**Amount**, vänster om mitten = omvänt).

| Källor | |
|---|---|
| LFO 1, LFO 2, Filter Env | rörelse |
| Velocity, Mod Wheel, Touch, Key | spelet. *Touch* = aftertouch, både kanal och per ton |
| Random | nytt värde för varje ton |

Mål: **Pitch, Osc 2, Osc 3, PW, Cutoff, Reso, Feedback, Noise, Volume, Pan**.

**Prova:** LFO 2 (Sync *8 bars*) → Cutoff 30 % för ett långsamt svep · Random → Pan 50 % för ett brett arp · Touch → Cutoff 40 % · LFO 2 (Saw, *1/4*) → Volume 80 % för pumpande ljud.

### Effects och Output
**Chorus** (Off/I/II), **Delay** (Sync, Time, Feedback, mängd). Med **Sync** på ett notvärde (1/8D = punkterad åttondel, T = triol) följer ekot tempot och *Time* används inte, **Reverb** (mängd). **Volume** är huvudvolymen. *VOICES* i OUTPUT visar hur många röster som spelar.

---

## 5. Stegsekvenserare och arpeggiator

Fäll ut med **SEQ**. Följer DAW:ns tempo; utan transport kör den på egen klocka så länge du håller en tangent.

**Mode**

- **Arp** – spelar ackordet du håller. **Arp** väljer ordning (Up, Down, Up/Down, Random, As Played), **Octaves** 1–4.
- **Seq** – spelar mönstret, transponerat av tangenten du håller.

**Rutnätet** (klicka/dra): **Step** på/av · **Accent** · **Tie** (bind till nästa steg = glid) · **Pitch** (dra upp/ner, ±24) · **Prob** (sannolikhet) · **Gate** (tonlängd). Dubbelklick nollställer Pitch/Prob/Gate.

| Kontroll | Gör |
|---|---|
| Rate | Stegens längd (1/4 … 1/32, trioler, punkterade) |
| Swing | Fördröjer vartannat steg |
| Gate | Längd på alla toner |
| Steps / Acc steps / Gate steps | Egna längder (1–64) → polymetri, t.ex. 7 steg mot 4/4. Över 32 har rutnätet två sidor, **1-32** och **33-64** |
| Meet every | Mönstret börjar om från steg 1 så här ofta, räknat från takt 1. Välj samma tal i flera SH-812 med olika Steps, så möts de alltid på samma takt. Displayen visar nästa möte; **USE** väljer närmaste längd som går jämnt upp. Prova presets i kategorin Trio: en per instans, samma tangent på alla tre |
| Latch | Fortsätter spela när du släpper tangenterna, så länge DAW:en spelar |
| MIDI out | Skickar tonerna till DAW:n (inte Reason/Logic – dra MIDI i stället) |
| Euclid | Sprider *Hits* jämnt över stegen. **Init** nollställer mönstret |

**DRAG MIDI TO DAW** – dra rutan till ett MIDI-spår så får du exakt det som spelas som MIDI-klipp. Längden tas från DAW:ns loop-markörer eller från **From/To** (takter). Sekvenseraren stängs sedan av så att det inte låter dubbelt; **Re-enable** startar den igen.

---

### Song – en hel låt på en gång
Rutan **SONG** uppe till höger i sekvenseraren gör långa MIDI-dragningar levande, i Seq, Arp och Polyrytm:

| Kontroll | Gör |
|---|---|
| Evolve | Tätheten andas från fras till fras, styrkan **byggs upp genom frasen** (filtret öppnas via Velocity) och enstaka toner lyfter en oktav mot slutet |
| Fills | Chans till fill i frasens sista taktslag: rullningar som stiger |
| Phrase | Frasens längd: 4/8/16/32 takter |
| Form | **Låtform** för hela dragningen: *Classic*, *Long break*, *Hypnotic*, *Short* (Off = av). Intro → uppbyggnad → huvuddel → **break 32 takter** (glest och lågt, spänningen byggs i slutet med rullningar och en kort paus) → **drop** → … → outro. Markörer (Intro, Break, Drop …) följer med i MIDI-filen, och med **Section map** på även ett spår **Sections** med en ton i början av varje del (C intro, D uppbyggnad, E huvuddel, F break, G buildup, A drop, H outro) – syns som karta även i Reason. AD-6 följer exakt samma form – samma markörer ger breaks och drops på samma takter |

**Kom igång:** välj ett ljud i kategorin **Song** (eller ett som börjar med *Song* under **Progression**), lägg markörerna över hela låten (t.ex. 5 minuter) och dra MIDI till DAW:n. Sedan är det bara att muta där du vill ha brejk. Samma takt blir alltid likadan, så det du drar är exakt det du hörde.

### Chords – en tangent, en hel ackordföljd
Rutan **CHORDS** flyttar mönstret (Seq, Arp eller Polyrytm) genom en ackordföljd medan du håller en enda tangent. Den lägsta tangenten är skalans grundton.

| Kontroll | Gör |
|---|---|
| Progression | *I VI III VII*, *I IV VI V* … (Off = som förut). I A-moll är *I VI III VII* Am–F–C–G |
| Scale | Minor (moll), Dorian, Phrygian, Lydian, Mixolydian, Major (dur) |
| Change | Takter per ackord: 1, 2, 4 eller 8 |

Med en låtform (**Form**) börjar varje del på första ackordet, intro och outro ligger kvar på det, och buildup håller sista ackordet så att dropet löser upp det. Ackorden följer med när du drar MIDI. mdl4 och LS-40 följer samma regler: samma tonart, följd, skala och takter = samma ackordbyten.

## 6. Polyrytm

Slå på **Polyrhythm** i sekvenserarens rad. Den går före Arp/Seq och spelar från tangenten du håller. Ringarna visar var slagen ligger – där spåren möts blir det **accent**.

Fyra spår, var och en med:

| Kolumn | Gör |
|---|---|
| Lane (1–4) | Spåret av/på |
| Type | **Bar** = *Pulses* slag jämnt fördelade över cykeln · **Div** = ett slag var *Pulses*:e steg av Rate (klockdelare) |
| Pulses | Antal slag per cykel (eller delare i Div) |
| Hits | Hur många av slagen som spelas, jämnt utspridda (euklidiskt) |
| Pitch | Spårets tonhöjd mot tangenten, ±24 halvtoner |
| Steps + Notes | 1–8 tonhöjder som spåret går igenom, ett per slag. Dra i rutorna |

**Cycle bars** (1–4) = cykelns längd i takter för Bar-spår.

**Snabbval:** **4:3**, **3:2**, **5:4**, **7:4**, **Div** (÷2 ÷3 ÷5 ÷7), **Init**.

**Kom igång:** klicka **4:3**, håll en ton och tryck Play. Ändra sedan *Pulses* på spår 2 till 5, eller slå på spår 3.

---

## 7. Egna ljud

- **SAVE** sparar alla rattar och mönster. Samma namn = skriv över (frågar först).
- **DELETE** tar bort valt eget ljud.
- Egna ljud ligger överst i listan under **User**.
- Filerna (`.sh812`) finns i **Dokument/ijoli instruments/SH-812/Presets** – kopiera mappen för säkerhetskopia eller för att flytta mellan Mac och Windows.
- DAW-projektet minns allt, även mönster och utfällda paneler.

---

## 8. Felsökning

| Problem | Lösning |
|---|---|
| Syns inte i DAW:n | Starta om DAW:n. Kör om installationen. Låt DAW:n söka efter nya plugins |
| Mac: "kan inte öppnas" | Högerklicka → Öppna, eller Systeminställningar → Integritet och säkerhet → Öppna ändå |
| Sekvenseraren tyst | Mode eller Polyrhythm måste vara på, och en tangent hållas (eller Latch) |
| Dubbla toner efter MIDI-dragning | Sekvenseraren ska vara av – det sker automatiskt; kolla att *Re-enable* inte är tryckt |
| Hackar | Höj buffertstorleken i DAW:n, eller sänk Unison |

---

*SH-812 © ijoli instruments. VST är ett varumärke som tillhör Steinberg Media Technologies GmbH.*
