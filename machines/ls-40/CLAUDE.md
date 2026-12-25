# LS-40 – regler för Claude

Generativt sample-landskap som VST3/AU-plugin (JUCE). Produktnamn **LS-40**, tillverkare **ijoli instruments**.
Byggt med mdl4 som mall. Webbversionen (den ursprungliga ljudreferensen) är borttagen 2026-12-22 på Hans begäran; den finns kvar i git-historiken: `git show dc7ddcb:docs/index.html`.

Allmänna regler: `CLAUDE.md` i repots rot.

## Låsta id:n – får aldrig ändras
- Tillverkarkod `Ijol`, pluginkod `Ls40`, BUNDLE_ID `se.ijoli.instruments.ls40`.
- Parameter-id:n i `Source/plugin/Parameters.h`. Nya parametrar får läggas till, befintliga får inte byta id eller betydelse.
Annars hittar DAW:arna inte sparade projekt och automation.

## Arkitektur
- `Source/engine/` – ljudmotorn (DSP). Ren C++, **ingen JUCE, ingen grafik**. Testas av `tests/EngineTest.cpp`.
  `Sounds.cpp` bygger de inbyggda ljuden (syntetiska, inga lånade inspelningar).
- `Source/plugin/` – processor, parameterkoppling, presets och ljudluckor. Enda bryggan mellan motor och UI.
- `Source/ui/` – allt visuellt. UI:t pratar bara med parametrar via id och läser motorns atomiska visningsvärden; det anropar aldrig DSP-kod.
- Loggan och typsnitten ligger i `shared/`. Byggs in via BinaryData (`Ls40Assets`).

## UI-regler
1. **Separat UI-lager** i `Source/ui/`. Blanda aldrig ritkod, färger eller typsnitt med DSP.
2. **Egen LookAndFeel** (`Source/ui/LookAndFeel.*`) – ingen standard-JUCE-design någonstans.
3. **All layout på ett ställe:** `Source/ui/Layout.h`.
4. **Färger och typsnitt** bara i `Source/ui/Theme.h`.
5. **Allt ritas i kod** (inga bildremsor längre). Bara `shared/assets/dark/logo_mark.png` är en bild. Synterns egen plåt: `Source/ui/PlateWork.h`.
6. **Estetik:** se Utseende nedan. Etiketter i TeX Gyre Heros Cn (versaler), rubriker Heros Bold spärrat, produktnamnet i Michroma, monospace bara i displayer.
7. **All text i produkten är på engelska.** Svar till Hans skrivs på svenska.
8. **Rapportera UI-ändringar:** beskriv kort i klartext vad som ändrades, utan att dumpa kod.

## Utseende (ijoli instruments-familjen, godkänt av Hans)
- **Krackelerad, gulnad emalj**: solblekt mitt, smuts i fickornas hörn, nött ljusare runt rattarna. Bruna vingvred. Kartan är välvt glas i mässingsring.
- **MASTER** (hette MACRO) är en egen, påskruvad, **skitig svart plåt**: damm, fett, rinningar, kanter nötta till metall. Inga rostfläckar längs panelens kant.
- Rubriker graverade inuti modulerna uppe till vänster.

## Ljudmotorns regler
- Cutoff/Resonance (v0.3) ligger på mastern före limitern. Helt öppet = bit-identiskt med v0.2. De separata lagerutgångarna påverkas inte.
- All slump via `Rng` seedad från parametern Seed; nollställs vid transportstart → bounce = uppspelning.
- Händelser schemaläggs sampelnoggrant i `render()`, inga timers eller trådar.
- Kör `EngineTest` efter varje motorändring (NaN, klipp, nivå, CPU, determinism, HOLD-stabilitet).

## Kod som delas mellan mdl4 och LS-40 – ändra båda samtidigt
- mdl4 är mall för LS-40: `Source/music/Theory.*`, `Source/plugin/MidiExport.*`, `Source/ui/ChordPage.*`, `Source/ui/PresetBar.*`
  och `tests/PluginTest.h` är samma kod med annat namn. `Source/ui/LookAndFeel.*`, `Assets.*` likaså. Block mellan `// <pulse>` och `// </pulse>` finns bara i mdl4.
- Låtformen (`arrForm`) gäller bara när DAW:en spelar, och är exakt neutral när den är Off.
- Fabrikspresets ligger i `Source/plugin/PresetBank.h` – nya läggs **alltid sist** (programnumren sparas i projekt).

## Bygga
- Plugintester: `xvfb-run -a Ls40Shot --test`. Riktig skärmdump: `Ls40Shot ut.png [--page] 57 60 64` (`--page` = CHORDS-sidan, `--help` = hjälpen, `--2x` = dubbel storlek).
  Motortester i delar: `EngineTest --part K/N`.
- Lokalt (Linux, utan JUCE, från maskinens mapp): `g++ -std=c++20 -O2 -I../../shared tests/EngineTest.cpp Source/engine/Engine.cpp Source/engine/Sounds.cpp -o EngineTest && ./EngineTest --wav-dir .`
- Plugin: `cmake -S machines/ls-40 -B build/ls-40 -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build/ls-40`

## Senaste release
v0.5.0, 2026-12-24: licens för tre datorer med aktivering och månadskontroll (se rotens CLAUDE.md). Ljudet orört.
v0.4.0, 2026-12-23: gratis beta till 28 feb 2027, licens via hjälpen. Inskrivna värden ("30 %") tolkas rätt. v0.3.2 (aldrig släppt separat): rättningar: tyst efter outrot, HOLD första gången. Tidigare: v0.3.1, 2026-12-23: Section map av som standard, tydligare dragruta.
