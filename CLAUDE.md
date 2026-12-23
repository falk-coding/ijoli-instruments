# SH-812 (Falk Instruments) – arbetsanteckningar för Claude

Polyfon analog-inspirerad synth som VST3 (Mac + Windows) och AU (Mac), byggd med JUCE 8.0.10.
Produkt: **SH-812**, tillverkare: **Falk Instruments** (en del av produktfamiljen med mdl4, LS-40 och AD-6).
Repo: **github.com/falk-coding/sh-812**. GitHub-verktygen: `owner: falk-coding`, `repo: sh-812`.

## Användaren
Hans: tekniskt kunnig men inte utvecklare, svarar på svenska, vill ha korta skumbara svar (ADHD), komplett lösning direkt.
Kör Ableton på Mac (bytte från Reason 2026-12-22). Kostnadsmedveten. Säg emot om något är en dålig idé.

## Hårda regler
1. **Ändra aldrig** `PLUGIN_MANUFACTURER_CODE Falk` / `PLUGIN_CODE S812`, `BUNDLE_ID com.falkinstruments.sh812` eller
   ValueTree-typen `"SH812"` i `PluginProcessor.cpp` (apvts) – då hittar DAW:arna inte gamla projekt/sparat läge.
2. **Ändra aldrig ett parameter-ID** i `Parameters.h`. Nya parametrar: standardvärde som stänger av funktionen så
   att gamla projekt/presets låter som förut.
3. Fabrikspresets läggs **alltid sist** (programnumren sparas i projekt). Listan i GUI:t grupperas per kategori ändå.
4. Säg aldrig att något är klart förrän `Sh812Tests` och CI (pluginval/auval) är gröna.
5. Av/på-parametrar: använd `AudioParameterChoice {"Off","On"}`, inte `AudioParameterBool` (pluginval state restoration fallerar).
6. **All text i produkten är på engelska** (panel, knappar, tooltips, dialoger, installationsfiler, release-texter).
   Manualen finns på engelska och svenska. Svar till Hans skrivs på svenska. Inga andras varumärken i UI/presets.

## Kostnader (Hans krav, gäller alla repon)
- **Var sparsam med GitHub Actions och annat som kostar pengar.** Publika repon kör gratis (så är det 2026-12), men
  privata repon drar minuter, och macOS/Windows kostar flera
  gånger mer än Linux.
- Bygg och testa i molnmiljön först (JUCE går att bygga där: installera `libasound2-dev libxrandr-dev libxinerama-dev
  libxcursor-dev libxext-dev libxcomposite-dev`, sätt `-DJUCE_DIR=`). Kör alla tester och gärna pluginval lokalt.
- Starta CI **en gång per färdig leverans**, inte per commit. Samla ändringar, pusha sällan till main, kör aldrig om CI "för säkerhets skull".
  Misslyckas ett jobb: läs loggen, rätta lokalt, kör sedan bara om det som behövs.
- Fråga Hans innan något som kostar extra används (betaltjänster, större körningar, många parallella agenter).
- **Byggflödet (2026-12-22):** vanlig push till main = bara Linux. Mac och Windows byggs bara vid release eller Run workflow, efter grönt Linux.
  Bara text ändrad: skriv `[skip ci]` i commit-meddelandet. En release av en synt kostar ca 1 dollar i ett privat repo (Mac är nästan allt).

## Utseende (Falk Instruments-familjen, nytt 2026-12-22, godkänt av Hans)
- **Varmgrå pulverlack** med graverade off-white rubriker inuti modulerna uppe till vänster. Cutoff, Reso och Volume har silvertopp.
- Gemensam grund: `Source/look/Hardware.h` (`falk::look`: material, rattar, lampor, displayer, `BackgroundCache`, `Clock`).
  **Identisk i alla fyra – ändra alltid alla kopior samtidigt.**
- Ett enda ljus uppifrån vänster som står still. **Svag glöd bara på det som lyser på riktigt:** displayer, lampor och tända steg.
  Inga neonfärger, inga glansiga gradienter, inga moderna "kort". Inga fläktar, VU-mätare eller rör (Hans: "ser billigt ut").
- Rattar ska ha luft till modulens kant åt båda håll (Hans: "trillar ur").
- Allt som står still ritas en gång i bakgrunden. Under spelning målas bara det som ändras; testet vaktar det.
- Panelens rader delas efter antal kontroller, i signalens ordning (`place` i `resized()`): VCO 1–3 + Subharmonics, Mixer + VCF, Filter Env + Amp Env + LFO, Voice + Effects + Output. Översta raden har `setKnobLimit (52)`; krymp hellre innehållet per rad än rattarna.
- Färger och typsnitt: `Source/UiCommon.h`; ritning: `Source/PluginEditor.cpp`, `SeqPanel.*`, `PolyPanel.*`. Flyttas en ratt: `invalidateBackground()`. `SH812_LOOK=1` kör bara utseendetestet.

## Bygga och testa
```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=<lokal JUCE 8.0.10>
cmake --build build
xvfb-run -a build/Sh812Tests_artefacts/Release/Sh812Tests --wav-dir wav --screenshot shot.png
```
`SH812_QUICK=1` hoppar över preset-renderingen. Testerna: alla presets (44.1/96 kHz: NaN, klipp, tystnad, hängande röster, CPU),
röstlägen/pedal, spara/ladda läge (även pluginval-liknande slumpvärden), sekvenser (export = uppspelning, polymetri, arp, bypass),
stresstest, egna förinställningar, Polyrytm, undertoner, låtform, skärmdumpar (`shot.png`, `shot-full.png`, `shot-poly.png`).
Delkörning: `SH812_PART=K/N` (var N:te preset, K från 0), `SH812_FIRST=153` (bara de nyaste). Molnmiljön kan bygga JUCE, se Kostnader.

## Hjälpsidan (gemensam, identisk i alla fyra – ändra alltid alla kopior samtidigt)
- Falk-loggan uppe till höger ÄR hjälpknappen (Hans idé: lätt att minnas), utan text (Hans tog bort HELP 2026-12-22). Tooltip och tunn ram vid pekning. Kod: `Source/guide/GuidePanel.h`.
- `guide/together.txt` (alla fyra ihop) är också identisk. `guide/guide.txt` och `guide/controls.txt` är maskinens egna.
- Ny parameter = ny rad i `controls.txt`, annars faller testet. Ljudnamn inom {} testas mot presetlistan. Svenska sökord i `tags:`.
- Helt offline. COPY FOR AI kopierar fråga + inställningar + guide till urklipp. Bygg aldrig in en API-nyckel.

## Release
Release-commit på main → `.github/workflows/build.yml` kör Linux (tester + pluginval), macOS (`macos-15-intel`, universal, ad hoc-signerat,
pluginval + auval) och Windows (pluginval). Release: en commit vars meddelande börjar med `Release vX.Y.Z`
(taggar kan inte pushas från molnmiljön), en tagg `v*` eller Run workflow med `release_tag`. Kontrollera att
`sh-812-mac.zip` och `sh-812-windows.zip` finns. Höj `project(... VERSION x.y.z)` i CMakeLists.txt.

## Gemensam låtform (SH-812 + AD-6)
`Source/seq/Arrangement.h` (`falk::arr`) är **identisk** i SH-812 och AD-6. Ändra alltid båda samtidigt – annars hamnar
breaks/drops på olika takter. Parametern heter `arrForm` i båda (Off/Classic/Long break/Hypnotic/Short).
Break 32 takter (Short: 16), sista 8 = buildup; första takten efter break = drop.
`Source/seq/Harmony.h` (`falk::harm`, ackordföljder) är **identisk** i SH-812, mdl4 och LS-40 – ändra alla tre samtidigt, nya följder sist.
Spåret "Sections" (`sectionNote`): en ton per del, C3 intro … B3 outro – för Reason, som troligen inte läser textmarkörer.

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
| Egna förinställningar (`.sh812` i Dokument/Falk Instruments/SH-812/Presets), sparat läge, värdinfo | `Source/PluginProcessor.*` |
| GUI: enheter, skin, rubriker | `Source/PluginEditor.*`, `Source/UiCommon.h` |
| Installation | `packaging/mac`, `packaging/windows` |
| Manual en/sv | `docs/Manual-*.md` → `tools/make_manual.sh` → `docs/Manual-*.pdf` (följer med i release-zipparna). Uppdatera vid nya funktioner! |

## 64 steg och Meet (v2.2)
- `seqLength`, `seqAccLen` och `seqGateLen` går fortfarande till 32. Steg 33–64 ligger i `seqLengthX` m.fl. – höj aldrig gränsen på de gamla,
  då byter automation i sparade projekt betydelse. Panelens ratt (`StepsControl`) styr båda. Läs alltid längden via `currentSeqSettings()`.
- `meetBars`: mönstret börjar om var N:e takt från låtens början (`seq::cycleStep`). Instanserna pratar inte med varandra, samma tal räcker.
- Kontroll att gamla mönster är orörda: `Sh812Tests --midi-dump fil` före och efter en ändring, jämför med diff.

## Status (2026-12, v2.3.1)
v2.3: nytt utseende, hjälpsida om Ableton. Ljud, presets och sekvenser orörda.
v2.2: upp till 64 steg, Meet, fyra trior (12 presets). MIDI från alla 213 äldre presets är identisk med v2.1. Släppt 2026-12-22. Nästa idé: låtformen "Drift" i alla fyra.
v2.1: ackordföljd i sekvenseraren, LFO 2 + matris med fyra platser (enheten MOD), aftertouch, synkat delay, 60 nya presets.
De gamla ljuden är bit-identiska med v2.0.1. Låtformen gäller bara när DAW:n rullar (provspelning utan transport är inte tyst i introt).
v2.0: ny produkt i Falk Instruments-familjen. Nya plugin-id:n (installeras som en ny plugin), engelska texter, nytt utseende
som mdl4 (grånad plåt), produktnamn + monogram i huvudet, inga rackfästen. Ljudmotor, presets och sekvenser oförändrade.

**Kvar innan försäljning** (i ordning):
1. Hans lyssnar och testar i Ableton (ljud, presets, dra MIDI, fönsterstorlek vid utfällning).
2. ~~Byggflödet för privat repo~~ klart 2026-12-22. Kvar: Hans byter synlighet på GitHub.
3. Signering: Apple Developer (notarisering) + Windows-kodsignering; riktiga installationsprogram (.pkg/.exe).
4. JUCE-licens för sluten kod (kolla juce.com), varumärkessök Falk Instruments/SH-812 (TMview, klass 9).
5. Betatest, ljuddemos, produktsida, butik via merchant of record (Paddle/Lemon Squeezy).

## Senaste release
v2.3.1 släppt 2026-12-23 (undertonerna i egen modul, mixern vid filtret, luftigare övre rad). v2.3.0 samma dag: nytt utseende.
