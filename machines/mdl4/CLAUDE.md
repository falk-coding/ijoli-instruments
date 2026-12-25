# mdl4 – regler för Claude

Generativ ambient-synt som VST3/AU-plugin (JUCE). Produktnamn **mdl4** (endast gemener), tillverkare **ijoli instruments**.
Spec: `PLUGIN-SPEC.md`. Webbversionen (den ursprungliga ljudreferensen) är borttagen 2026-12-22 på Hans begäran; den finns kvar i git-historiken: `git show c6aae32:docs/index.html`.

Allmänna regler: `CLAUDE.md` i repots rot.

## Låsta id:n – får aldrig ändras
- Tillverkarkod `Ijol`, pluginkod `Mdl4`, BUNDLE_ID `se.ijoli.instruments.mdl4`.
- Parameter-id:n i `Source/plugin/Parameters.h`. Nya parametrar får läggas till, befintliga får inte byta id eller betydelse.
Annars hittar DAW:arna inte sparade projekt och automation.

## Arkitektur
- `Source/engine/` – ljudmotorn (DSP). Ren C++, **ingen JUCE, ingen grafik**. Testas av `tests/EngineTest.cpp`.
- `Source/music/` – musikteori (ackord, progressioner, ackordnamn). Ren C++, ingen DSP – får användas av både UI och tester.
- `Source/plugin/` – processor, parameterkoppling och MIDI-export. Enda bryggan mellan motor och UI.
- `Source/ui/` – allt visuellt. UI:t pratar bara med parametrar via id och läser motorns atomiska visningsflaggor; det anropar aldrig DSP-kod.
- Loggan och typsnitten ligger i `shared/`. Byggs in via BinaryData (`Mdl4Assets`).

## UI-regler
1. **Separat UI-lager** i `Source/ui/`. Blanda aldrig ritkod, färger eller typsnitt med DSP.
2. **Egen LookAndFeel** (`Source/ui/LookAndFeel.*`) – ingen standard-JUCE-design någonstans.
3. **All layout på ett ställe:** `Source/ui/Layout.h`.
4. **Färger och typsnitt** bara i `Source/ui/Theme.h`.
5. **Allt ritas i kod** (inga bildremsor längre). Bara `shared/assets/light/logo_mark.png` är en bild. Synterns egen plåt: `Source/ui/PlateWork.h`.
6. **Estetik:** se Utseende nedan. Etiketter i TeX Gyre Heros Cn (versaler), rubriker Heros Bold spärrat, produktnamnet i Michroma, monospace bara i displayer.
7. **All text i produkten är på engelska:** panelens etiketter, parameternamn (syns i DAW:en), presets, displayen, ACKORD-sidan (CHORDS), installationsfiler och release-texter. Svar till Hans skrivs på svenska.
8. **Rapportera UI-ändringar:** varje gång UI:t ändras, beskriv kort i klartext vad som ändrades (vad som flyttats, lagts till, bytt utseende) – utan att dumpa kod.

## Utseende (ijoli instruments-familjen, godkänt av Hans)
- **Svartbrun skrynkellack**, vingvred, silverrattar på Cutoff/Resonance. **Macro är en egen, påskruvad, borstad brungrå plåt – ren** (Hans: "känns lappad", ska vara kvar).
- Rubriker graverade inuti modulerna uppe till vänster.

## Ljudmotorns regler
- All slump via `Rng` seedad från parametern Seed; nollställs vid transportstart → bounce = uppspelning.
- Händelser schemaläggs sampelnoggrant i `render()`, inga timers eller trådar.
- Kör `EngineTest` efter varje motorändring (NaN, klipp, nivå, CPU, determinism, att bara tonmaterialet låter).

## Kod som delas mellan mdl4 och LS-40 – ändra båda samtidigt
- mdl4 är mall för LS-40: `Source/music/Theory.*`, `Source/plugin/MidiExport.*`, `Source/ui/ChordPage.*`, `Source/ui/PresetBar.*`
  och `tests/PluginTest.h` är samma kod med annat namn. `Source/ui/LookAndFeel.*`, `Assets.*` likaså. Block mellan `// <pulse>` och `// </pulse>` finns bara i mdl4.
- Låtformen (`arrForm`) gäller bara när DAW:en spelar, och är exakt neutral när den är Off.
- Fabrikspresets ligger i `Source/plugin/PresetBank.h` – nya läggs **alltid sist** (programnumren sparas i projekt).
- Pulsen är en ren funktion (`Source/music/Pulse.h`) som både motorn och MIDI-exporten använder – uppspelning = export.

## Bygga
- Plugintester: `xvfb-run -a Mdl4Shot --test`. Riktig skärmdump: `Mdl4Shot ut.png [--page] 57 60 64` (`--page` = CHORDS-sidan, `--help` = hjälpen, `--2x` = dubbel storlek).
  Motortester i delar: `EngineTest --part K/N`.
- Lokalt (Linux, utan JUCE, från maskinens mapp): `g++ -std=c++20 -O2 -I../../shared tests/EngineTest.cpp Source/engine/Engine.cpp Source/music/Theory.cpp -o EngineTest && ./EngineTest --wav-dir .`
- Plugin: `cmake -S machines/mdl4 -B build/mdl4 -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build/mdl4`

## Senaste release
v0.7.0, 2026-12-24: licens för tre datorer med aktivering och månadskontroll (se rotens CLAUDE.md). Ljudet orört.
v0.6.0, 2026-12-23: gratis beta till 28 feb 2027, licens via hjälpen. Inskrivna värden ("30 %") tolkas rätt. v0.5.2 (aldrig släppt separat): rättningar: tyst efter outrot, ackord vid tempoändring. Tidigare: v0.5.1, 2026-12-23: Section map av som standard, tydligare dragruta.
