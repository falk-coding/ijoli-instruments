# SH-812 (ijoli instruments) – arbetsanteckningar för Claude

Polyfon analog-inspirerad synth som VST3 (Mac + Windows) och AU (Mac), byggd med JUCE 8.0.10.
Produkt: **SH-812**, tillverkare: **ijoli instruments** (en del av produktfamiljen med mdl4, LS-40 och AD-6).
Allmänna regler: `CLAUDE.md` i repots rot.

## Hårda regler
1. **Ändra aldrig** `PLUGIN_MANUFACTURER_CODE Ijol` / `PLUGIN_CODE S812`, `BUNDLE_ID se.ijoli.instruments.sh812` eller
   ValueTree-typen `"SH812"` i `PluginProcessor.cpp` (apvts) – då hittar DAW:arna inte gamla projekt/sparat läge.
2. **Ändra aldrig ett parameter-ID** i `Parameters.h`. Nya parametrar: standardvärde som stänger av funktionen så
   att gamla projekt/presets låter som förut.
3. Fabrikspresets läggs **alltid sist** (programnumren sparas i projekt). Listan i GUI:t grupperas per kategori ändå.
4. Testprogrammet heter `Sh812Tests`.
5. Av/på-parametrar: använd `AudioParameterChoice {"Off","On"}`, inte `AudioParameterBool` (pluginval state restoration fallerar).
6. **All text i produkten är på engelska** (panel, knappar, tooltips, dialoger, installationsfiler, release-texter).
   Manualen finns på engelska och svenska. Svar till Hans skrivs på svenska. Inga andras varumärken i UI/presets.

## Utseende (ijoli instruments-familjen, godkänt av Hans)
- **Varmgrå pulverlack** med graverade off-white rubriker inuti modulerna uppe till vänster. Cutoff, Reso och Volume har silvertopp.
- Panelens rader delas efter antal kontroller, i signalens ordning (`place` i `resized()`): VCO 1–3 + Subharmonics, Mixer + VCF, Filter Env + Amp Env + LFO, Voice + Effects + Output. Översta raden har `setKnobLimit (52)`; krymp hellre innehållet per rad än rattarna.
- Färger och typsnitt: `Source/UiCommon.h`; ritning: `Source/PluginEditor.cpp`, `SeqPanel.*`, `PolyPanel.*`. Flyttas en ratt: `invalidateBackground()`. `SH812_LOOK=1` kör bara utseendetestet.

## Bygga och testa
```bash
cmake -S machines/sh-812 -B build/sh-812 -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=<lokal JUCE 8.0.10>
cmake --build build/sh-812
xvfb-run -a build/sh-812/Sh812Tests_artefacts/Release/Sh812Tests --wav-dir wav --screenshot shot.png
```
`SH812_QUICK=1` hoppar över preset-renderingen. Testerna: alla presets (44.1/96 kHz: NaN, klipp, tystnad, hängande röster, CPU),
röstlägen/pedal, spara/ladda läge (även pluginval-liknande slumpvärden), sekvenser (export = uppspelning, polymetri, arp, bypass),
stresstest, egna förinställningar, Polyrytm, undertoner, låtform, skärmdumpar (`shot.png`, `shot-full.png`, `shot-poly.png`).
Delkörning: `SH812_PART=K/N` (var N:te preset, K från 0), `SH812_FIRST=153` (bara de nyaste). Molnmiljön kan bygga JUCE.

## Var saker finns
| Del | Fil |
|---|---|
| Parametrar | `Source/Parameters.*` |
| Fabrikspresets 1–35, Polyrytm 136–145, Subharmonic 146–149, Song 150–153 | `Source/Presets.cpp` |
| Presets 36–135, 154–213 och triorna 214–225 | `tools/gen_presets.py` → `Source/PresetBank.inc`, `PresetBank2.inc` och `PresetBank3.inc` (nivåer i `tools/levels.json`) |
| Oscillator, envelope, Ladder-/Steppe-filter, halvbandsdecimator | `Source/dsp/DspUtils.h` |
| Röster (3 osc, unison, 2x oversampling, feedback, warmth), MIDI, LFO | `Source/dsp/SynthEngine.*` |
| Chorus, delay, reverb | `Source/dsp/Effects.*` |
| Stegsekvenserare/arp/Polyrytm/låtform, MIDI-export | `Source/seq/*`, GUI `Source/SeqPanel.*`, `Source/PolyPanel.*` |
| Egna förinställningar (`.sh812` i Dokument/ijoli instruments/SH-812/Presets), sparat läge, värdinfo | `Source/PluginProcessor.*` |
| GUI: enheter, skin, rubriker | `Source/PluginEditor.*`, `Source/UiCommon.h` |
| Installation | `packaging/mac`, `packaging/windows` |
| Manual en/sv | `docs/Manual-*.md` → `tools/make_manual.sh` → `docs/Manual-*.pdf` (följer med i release-zipparna). Uppdatera vid nya funktioner! |

## 64 steg och Meet (v2.2)
- `seqLength`, `seqAccLen` och `seqGateLen` går fortfarande till 32. Steg 33–64 ligger i `seqLengthX` m.fl. – höj aldrig gränsen på de gamla,
  då byter automation i sparade projekt betydelse. Panelens ratt (`StepsControl`) styr båda. Läs alltid längden via `currentSeqSettings()`.
- `meetBars`: mönstret börjar om var N:e takt från låtens början (`seq::cycleStep`). Instanserna pratar inte med varandra, samma tal räcker.
- Kontroll att gamla mönster är orörda: `Sh812Tests --midi-dump fil` före och efter en ändring, jämför med diff.

## Status (2026-12, v2.5.0)
v2.3: nytt utseende, hjälpsida om Ableton. Ljud, presets och sekvenser orörda.
v2.2: upp till 64 steg, Meet, fyra trior (12 presets). MIDI från alla 213 äldre presets är identisk med v2.1. Släppt 2026-12-22. Nästa idé: låtformen "Drift" i alla fyra.
v2.1: ackordföljd i sekvenseraren, LFO 2 + matris med fyra platser (enheten MOD), aftertouch, synkat delay, 60 nya presets.
De gamla ljuden är bit-identiska med v2.0.1. Låtformen gäller bara när DAW:n rullar (provspelning utan transport är inte tyst i introt).
v2.0: ny produkt i ijoli instruments-familjen. Nya plugin-id:n (installeras som en ny plugin), engelska texter, nytt utseende
som mdl4 (grånad plåt), produktnamn + monogram i huvudet, inga rackfästen. Ljudmotor, presets och sekvenser oförändrade.

## Senaste release
v2.5.0, 2026-12-24: licens för tre datorer med aktivering och månadskontroll (se rotens CLAUDE.md). Ljudet orört.
v2.4.0, 2026-12-23: gratis beta till 28 feb 2027, licens via hjälpen. v2.3.3 (aldrig släppt separat): rättningar: hängande toner via MIDI OUT, andra dragningen, förbikoppling. Tidigare: v2.3.2, 2026-12-23: Section map av som standard. v2.3.1: undertonerna i egen modul, mixern vid filtret, luftigare övre rad.
