# LS-40 – regler för Claude

Generativt sample-landskap som VST3/AU-plugin (JUCE). Produktnamn **LS-40**, tillverkare **Falk Instruments**.
Byggt med mdl4 som mall. Webbversionen (den ursprungliga ljudreferensen) är borttagen 2026-12-22 på Hans begäran; den finns kvar i git-historiken: `git show dc7ddcb:docs/index.html`.

Användaren (Hans) är inte utvecklare: förklara i klartext, ge enkla steg för git/GitHub, dumpa inte kod i svaren.

## Låsta id:n – får aldrig ändras
- Tillverkarkod `Falk`, pluginkod `Ls40`, BUNDLE_ID `com.falkinstruments.ls40`.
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
  `Sounds.cpp` bygger de inbyggda ljuden (syntetiska, inga lånade inspelningar).
- `Source/plugin/` – processor, parameterkoppling, presets och ljudluckor. Enda bryggan mellan motor och UI.
- `Source/ui/` – allt visuellt. UI:t pratar bara med parametrar via id och läser motorns atomiska visningsvärden; det anropar aldrig DSP-kod.
- `assets/` – PNG-filer, `fonts/` – typsnitt. Byggs in via BinaryData (`Ls40Assets`).

## UI-regler
1. **Separat UI-lager** i `Source/ui/`. Blanda aldrig ritkod, färger eller typsnitt med DSP.
2. **Egen LookAndFeel** (`Source/ui/LookAndFeel.*`) – ingen standard-JUCE-design någonstans.
3. **All layout på ett ställe:** `Source/ui/Layout.h`. `tools/preview.py` läser samma fil – behåll radformatet.
4. **Färger och typsnitt** bara i `Source/ui/Theme.h`.
5. **PNG-assets med reserv (exakta namn, bas 1000×580):** `panel_bg.png` (1000×580), `wear_overlay.png` (1000×580, valfri), `knob_large_strip.png` (112×112/ruta, 128 vertikalt), `knob_small_strip.png` (64×64/ruta, 128 vertikalt), `switch_toggle_strip.png` (48×48/ruta, 2 vertikalt: av/på), `logo_mark.png` (falk-monogrammet, mörkt på transparent, valfri). Placeholders genereras av `tools/make_assets.py`. Saknas en fil ritar komponenten en vektorversion – pluginet får aldrig gå sönder av en saknad bild.
6. **Estetik:** genuin 1970/80-talshårdvara, men **gulnad elfenbensplåt** (bärnstenston, som åldrad vit plast/lack), mörkt brunsvart silkscreen, samma rattar som mdl4 (svarta visarrattar, räfflade makrorattar med aluminiumtopp), svart försänkt display med bärnsten. Etiketter i TeX Gyre Heros Cn (versaler), rubriker Heros Bold spärrat, produktnamnet i Michroma, monospace bara i displayen. **Inga neonfärger, ingen glow, inga glansiga gradienter, inga moderna "kort".**
7. **All text i produkten är på engelska.** Svar till Hans skrivs på svenska.
8. **Rapportera UI-ändringar:** beskriv kort i klartext vad som ändrades, utan att dumpa kod.

## Ljudmotorns regler
- All slump via `Rng` seedad från parametern Seed; nollställs vid transportstart → bounce = uppspelning.
- Händelser schemaläggs sampelnoggrant i `render()`, inga timers eller trådar.
- Kör `EngineTest` efter varje motorändring (NaN, klipp, nivå, CPU, determinism, HOLD-stabilitet).

## Gemensamma filer – ändra alltid alla kopior samtidigt
- `Source/music/Arrangement.h` (`falk::arr`, låtform) är identisk i AD-6, SH-812, mdl4 och LS-40.
- `Source/music/Harmony.h` (`falk::harm`, ackordföljder) är identisk i SH-812, mdl4 och LS-40. Nya följder sist.
- mdl4 är mall för LS-40: `Source/music/Theory.*`, `Source/plugin/MidiExport.*`, `Source/ui/ChordPage.*`, `Source/ui/PresetBar.*`
  och `tests/PluginTest.h` är samma kod med annat namn. Block mellan `// <pulse>` och `// </pulse>` finns bara i mdl4.
- Låtformen (`arrForm`) gäller bara när DAW:en spelar, och är exakt neutral när den är Off.
- Fabrikspresets ligger i `Source/plugin/PresetBank.h` – nya läggs **alltid sist** (programnumren sparas i projekt).

## Hjälpsidan (gemensam, identisk i alla fyra – ändra alltid alla kopior samtidigt)
- Falk-loggan uppe till höger ÄR hjälpknappen (Hans idé: lätt att minnas), med texten HELP under. Kod: `Source/guide/GuidePanel.h`.
- `guide/together.txt` (alla fyra ihop) är också identisk. `guide/guide.txt` och `guide/controls.txt` är maskinens egna.
- Ny parameter = ny rad i `controls.txt`, annars faller testet. Ljudnamn inom {} testas mot presetlistan. Svenska sökord i `tags:`.
- Helt offline. COPY FOR AI kopierar fråga + inställningar + guide till urklipp. Bygg aldrig in en API-nyckel.

## Bygga
- Plugintester: `xvfb-run -a Ls40Shot --test`. Riktig skärmdump: `Ls40Shot ut.png [--page] 57 60 64` (`--page` = CHORDS-sidan).
  Motortester i delar: `EngineTest --part K/N`.
- Lokalt (Linux, utan JUCE): `g++ -std=c++20 -O2 tests/EngineTest.cpp Source/engine/Engine.cpp Source/engine/Sounds.cpp -o EngineTest && ./EngineTest --wav-dir .`
- Plugin: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build`
- CI (GitHub Actions) bygger Linux (tester, pluginval), macOS (VST3+AU, universal) och Windows (VST3). Release: en commit vars meddelande börjar med `Release vX.Y.Z`.
- UI-förhandsvisning utan JUCE: `python3 tools/preview.py` → `preview.png`.
