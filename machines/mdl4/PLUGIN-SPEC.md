# mdl4 – plugin-spec (VST3/AU)

Beslut från designdiskussion 2026-12-19. Webbversionen (borttagen 2026-12-22, finns i git-historiken: `c6aae32:docs/index.html`) var ljudreferens för motorn.

## Format och bygge
- Instrument-plugin, VST3 + AU, JUCE + CMake. Samma upplägg som `falk-coding/Bakelit` (mall, tester, pluginval, GitHub Actions, Releases med `Install.command`/`Install.bat`).
- Produktnamn `mdl4` (endast gemener), tillverkare `ijoli instruments`.
- Tillverkarkod `Falk`. Pluginkod `Mdl4`. **Får aldrig ändras.**
- Osignerat på Mac, som Bakelit.

## Grundidé
Tonmaterialet kommer från MIDI. Det MIDI-klipp som ligger på spåret visar exakt vilka toner som gäller – aldrig en enda not som triggar ett dolt ackord. mdl4 genererar drone, pad och puls inom de toner som hålls just nu.

## Arbetsflöde i DAW
1. Ladda mdl4 på ett instrumentspår.
2. Ackordpanelen: välj tonart + läge. Rutor med ackord (m9, sus2, add9 m.fl.) och färdiga progressioner (4/8 takter). Varje ruta visar sina toner på en miniklaviatur.
3. Dra en ruta till sequencern → MIDI-klipp med varje ton utskriven, långa notlängder, ackordbyten på rätt takt. En skala dras ut som kluster av alla skaltoner.
4. Play: mdl4 läser hållna toner.
   - Drone = lägsta hållna ton (+ subharmonier).
   - Pad = fyra röster fördelade på hållna toner.
   - Puls = väljer bland hållna toner.
5. Ackordbyte: pad-röster glider till närmaste ton i nya ackordet (stämföring). Parameter **Byte**: glid / direkt / vänta till nästa takt.

## Live
- Live-spel från keyboard tar över klippet så länge tangenter hålls; släpp → tillbaka till klippet.
- **Latch**: senast spelade toner ligger kvar tills nya spelas.
- Inspelning på spåret ger vanliga noter i klippet.

## Oktaver
- Standard **Fri**: samma tonnamn i valfri oktav.
- Val **Strikt**: endast exakt de noter som står i klippet.

## Visning
Klaviatur i två lager: **kontur** = tonmaterial (hållet), **fylld** = det som låter just nu.

## Tid och slump
- Tempo, takt och position från värden (host). Euklidisk puls låst till rutnät. Eko synkat till tempo.
- **Seed**-parameter. Slumpgeneratorn nollställs vid transportstart → bounce och uppspelning blir identiska.
- Alla händelser schemaläggs sampelnoggrant i `processBlock`, inga timers. Offline-bounce ska fungera snabbare än realtid.

## Utgångar och effekter
- Separata stereoutgångar: main, drone, pad, puls, fält.
- Reverb och eko inbyggda men går att stänga av. Impulssvar genereras en gång per inställning (inte per parameterändring), i bakgrundstråd.
- Alla parametrar mjukas upp (inga klick vid automation).

## Parametrar som finns kvar från webben
drone (nivå, ton, sub, bredd), pad (nivå, ton, glid, förändring), puls (nivå, steg, slag, rotation, täthet, klang), fält (regn, vind, syrsor, hav), rum (rum, storlek, mörker, eko, ekotid, återkoppling), värme, makron **Ljus** och **Rörelse** (ersätter XY-paden), seed, byte, latch, oktavläge.

## Bort jämfört med webben
Tonart/skal-väljare som ljudkälla (ersätts av MIDI; ackordpanelen finns kvar för att skapa klipp), tempo-ratt, start/stopp, sömntimer, volym, scener (presets + automation i DAW), melodiknappar, egen inspelning (v1), binaural (v1).

## Risker att testa tidigt
- Drag-och-släpp av MIDI från pluginfönster till Reasons sequencer. Reserv: knapp **Spara .mid** + dra från Finder.
- Flera utgångar i Reason (VST3 multi-out).

## Byggordning
1. Motor i C++: MIDI in, hållna toner, host-tempo, seed. Ingen UI. Testa i Reason.
2. Separata utgångar, reverb, eko.
3. Ackordpanel + MIDI-export (drag / Spara .mid).
4. UI i kornblått, klaviatur i två lager.
5. Release via GitHub Actions.

## Status (2026-12-19)
- [x] 1. Motor i C++: MIDI in, hållna toner, host-tempo, seed.
- [x] 2. Separata utgångar (Main, Drone, Pad, Puls, Fält), reverb (FDN), eko.
- [x] 3. Ackordpanel (ACKORD-sidan) + MIDI-export (dra ut / Spara .mid). Displayen namnger hållet ackord.
- [x] 4. UI: 80-talspanel (mdl4), vingvred + makrorattar i aluminium, bärnstensdisplay.
- [x] 5. Release via GitHub Actions.
- [x] Fabrikspresets som DAW-program.

Avvikelse från spec: pluginet kan inte skilja MIDI från klippet och från keyboardet (DAW:en skickar dem på samma ingång),
så live-spel läggs **till** klippets toner i stället för att ta över.

## v0.3 (2026-12-20)
- Namnbyte till **mdl4**, all produkttext på engelska.
- Ljudluckor: FIELD SAMPLE (loop med överkors) och PULSE SAMPLE (one-shot, tonhöjd följer ackordet, TUNE). Ljudet bäddas in i projektets state (max 60 s, max 40 MB fil).
- FILTER: resonant lågpass (CUTOFF, RESONANCE) på torra lager och sändningar till rum och eko.
- Panelen 1000×580 med en tredje rad (FIELD SAMPLE, PULSE SAMPLE, FILTER).
