# mdl4 – regler för Claude

Generativ ambient-synt som VST3/AU-plugin (JUCE). Produktnamn **mdl4** (endast gemener), tillverkare **Falk Instruments**.
Spec: `PLUGIN-SPEC.md`. Webbversionen (den ursprungliga ljudreferensen) är borttagen 2026-12-22 på Hans begäran; den finns kvar i git-historiken: `git show c6aae32:docs/index.html`.

Användaren (Hans) är inte utvecklare: förklara i klartext, ge enkla steg för git/GitHub, dumpa inte kod i svaren.

## Låsta id:n – får aldrig ändras
- Tillverkarkod `Falk`, pluginkod `Mdl4`, BUNDLE_ID `com.falkinstruments.mdl4`.
- Parameter-id:n i `Source/plugin/Parameters.h`. Nya parametrar får läggas till, befintliga får inte byta id eller betydelse.
Annars hittar DAW:arna inte sparade projekt och automation.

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

## Arkitektur
- `Source/engine/` – ljudmotorn (DSP). Ren C++, **ingen JUCE, ingen grafik**. Testas av `tests/EngineTest.cpp`.
- `Source/music/` – musikteori (ackord, progressioner, ackordnamn). Ren C++, ingen DSP – får användas av både UI och tester.
- `Source/plugin/` – processor, parameterkoppling och MIDI-export. Enda bryggan mellan motor och UI.
- `Source/ui/` – allt visuellt. UI:t pratar bara med parametrar via id och läser motorns atomiska visningsflaggor; det anropar aldrig DSP-kod.
- `assets/` – loggan, `fonts/` – typsnitt. Byggs in via BinaryData (`Mdl4Assets`).

## UI-regler
1. **Separat UI-lager** i `Source/ui/`. Blanda aldrig ritkod, färger eller typsnitt med DSP.
2. **Egen LookAndFeel** (`Source/ui/LookAndFeel.*`) – ingen standard-JUCE-design någonstans.
3. **All layout på ett ställe:** `Source/ui/Layout.h`.
4. **Färger och typsnitt** bara i `Source/ui/Theme.h`.
5. **Allt ritas i kod** (inga bildremsor längre). Bara `assets/logo_mark.png` är en bild. Synterns egen plåt: `Source/ui/PlateWork.h`.
6. **Estetik:** se Utseende nedan. Etiketter i TeX Gyre Heros Cn (versaler), rubriker Heros Bold spärrat, produktnamnet i Michroma, monospace bara i displayer.
7. **All text i produkten är på engelska:** panelens etiketter, parameternamn (syns i DAW:en), presets, displayen, ACKORD-sidan (CHORDS), installationsfiler och release-texter. Svar till Hans skrivs på svenska.
8. **Rapportera UI-ändringar:** varje gång UI:t ändras, beskriv kort i klartext vad som ändrades (vad som flyttats, lagts till, bytt utseende) – utan att dumpa kod.

## Utseende (Falk Instruments-familjen, nytt 2026-12-22, godkänt av Hans)
- **Svartbrun skrynkellack**, vingvred, silverrattar på Cutoff/Resonance. **Macro är en egen, påskruvad, borstad brungrå plåt – ren** (Hans: "känns lappad", ska vara kvar).
- Rubriker graverade inuti modulerna uppe till vänster.
- Gemensam grund: `Source/look/Hardware.h` (`falk::look`: material, rattar, lampor, displayer, `BackgroundCache`, `Clock`).
  **Identisk i alla fyra – ändra alltid alla kopior samtidigt.**
- Ett enda ljus uppifrån vänster som står still. **Svag glöd bara på det som lyser på riktigt:** displayer, lampor och tända steg.
  Inga neonfärger, inga glansiga gradienter, inga moderna "kort". Inga fläktar, VU-mätare eller rör (Hans: "ser billigt ut").
- Rattar ska ha luft till modulens kant åt båda håll (Hans: "trillar ur").
- Allt som står still ritas en gång i bakgrunden. Under spelning målas bara det som ändras; testet vaktar det.

## Ljudmotorns regler
- All slump via `Rng` seedad från parametern Seed; nollställs vid transportstart → bounce = uppspelning.
- Händelser schemaläggs sampelnoggrant i `render()`, inga timers eller trådar.
- Kör `EngineTest` efter varje motorändring (NaN, klipp, nivå, CPU, determinism, att bara tonmaterialet låter).

## Gemensamma filer – ändra alltid alla kopior samtidigt
- `Source/music/Arrangement.h` (`falk::arr`, låtform) är identisk i AD-6, SH-812, mdl4 och LS-40.
- `Source/music/Harmony.h` (`falk::harm`, ackordföljder) är identisk i SH-812, mdl4 och LS-40. Nya följder sist.
- mdl4 är mall för LS-40: `Source/music/Theory.*`, `Source/plugin/MidiExport.*`, `Source/ui/ChordPage.*`, `Source/ui/PresetBar.*`
  och `tests/PluginTest.h` är samma kod med annat namn. `Source/ui/LookAndFeel.*`, `Assets.*` likaså. Block mellan `// <pulse>` och `// </pulse>` finns bara i mdl4.
- Låtformen (`arrForm`) gäller bara när DAW:en spelar, och är exakt neutral när den är Off.
- Fabrikspresets ligger i `Source/plugin/PresetBank.h` – nya läggs **alltid sist** (programnumren sparas i projekt).
- Pulsen är en ren funktion (`Source/music/Pulse.h`) som både motorn och MIDI-exporten använder – uppspelning = export.

## Hjälpsidan (gemensam, identisk i alla fyra – ändra alltid alla kopior samtidigt)
- Falk-loggan uppe till höger ÄR hjälpknappen (Hans idé: lätt att minnas), utan text (Hans tog bort HELP 2026-12-22). Tooltip och tunn ram vid pekning. Kod: `Source/guide/GuidePanel.h`.
- `guide/together.txt` (alla fyra ihop) är också identisk. `guide/guide.txt` och `guide/controls.txt` är maskinens egna.
- Ny parameter = ny rad i `controls.txt`, annars faller testet. Ljudnamn inom {} testas mot presetlistan. Svenska sökord i `tags:`.
- Helt offline. COPY FOR AI kopierar fråga + inställningar + guide till urklipp. Bygg aldrig in en API-nyckel.

## Bygga
- Plugintester: `xvfb-run -a Mdl4Shot --test`. Riktig skärmdump: `Mdl4Shot ut.png [--page] 57 60 64` (`--page` = CHORDS-sidan, `--help` = hjälpen, `--2x` = dubbel storlek).
  Motortester i delar: `EngineTest --part K/N`.
- Lokalt (Linux, utan JUCE): `g++ -std=c++20 -O2 tests/EngineTest.cpp Source/engine/Engine.cpp Source/music/Theory.cpp -o EngineTest && ./EngineTest --wav-dir .`
- Plugin: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build`
- CI (GitHub Actions) bygger Linux (tester, pluginval), macOS (VST3+AU, universal) och Windows (VST3). Release: en commit vars meddelande börjar med `Release vX.Y.Z` (taggar kan inte pushas från molnmiljön), en tagg `v*`, eller Run workflow med `release_tag`.

## Senaste release
v0.5.0 släppt 2026-12-23 (nytt utseende i hela familjen).
