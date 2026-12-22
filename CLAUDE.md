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
- `assets/` – PNG-filer, `fonts/` – typsnitt. Byggs in via BinaryData (`Mdl4Assets`).

## UI-regler
1. **Separat UI-lager** i `Source/ui/`. Blanda aldrig ritkod, färger eller typsnitt med DSP.
2. **Egen LookAndFeel** (`Source/ui/LookAndFeel.*`) – ingen standard-JUCE-design någonstans.
3. **All layout på ett ställe:** `Source/ui/Layout.h` (positioner för rattar, knappar, etiketter, sektioner, klaviatur). `tools/preview.py` läser samma fil – behåll radformatet.
4. **Färger och typsnitt** bara i `Source/ui/Theme.h`.
5. **PNG-assets med reserv (exakta namn, bas 1000×580):** `panel_bg.png` (1000×580), `wear_overlay.png` (1000×580, valfri, ritas under texten), `knob_large_strip.png` (112×112/ruta, 128 vertikalt), `knob_small_strip.png` (64×64/ruta, 128 vertikalt, även stegade vred), `switch_toggle_strip.png` (48×48/ruta, 2 vertikalt: av/på), `pad_rubber_sheet.png` (120×120/ruta, 2 vertikalt, reserverad), `logo_mark.png` (falk-monogrammet, off-white på transparent, valfri – reserv: vektorsol). Antal rutor räknas från bilden. Placeholders genereras av `tools/make_assets.py`. Saknas eller är en fil trasig ritar komponenten en vektorversion – pluginet får aldrig gå sönder av en saknad bild. Filer läggs i `assets/` och plockas upp automatiskt av CMake.
6. **Estetik:** genuin 1970/80-talshårdvara. Varm, mörk, matt och lite sliten plåt (gråbrun), off-white silkscreen med **typografi som riktiga paneler**: etiketter i smal grotesk (TeX Gyre Heros Cn ≈ Helvetica Condensed, versaler), rubriker i Heros Bold (spärrade versaler), produktnamnet MDL4 i Eurostile-stil (Michroma ≈ Microgramma Extended), undertiteln spärrad till samma bredd; monospace (DejaVu Sans Mono) **bara** i displayen, diskreta varma LED-lampor (bärnsten). **Inga neonfärger, ingen glow, inga gradienter som glänser, inga moderna "kort".**
7. **All text i produkten är på engelska:** panelens etiketter, parameternamn (syns i DAW:en), presets, displayen, ACKORD-sidan (CHORDS), installationsfiler och release-texter. Svar till Hans skrivs på svenska.
8. **Rapportera UI-ändringar:** varje gång UI:t ändras, beskriv kort i klartext vad som ändrades (vad som flyttats, lagts till, bytt utseende) – utan att dumpa kod.

## Ljudmotorns regler
- All slump via `Rng` seedad från parametern Seed; nollställs vid transportstart → bounce = uppspelning.
- Händelser schemaläggs sampelnoggrant i `render()`, inga timers eller trådar.
- Kör `EngineTest` efter varje motorändring (NaN, klipp, nivå, CPU, determinism, att bara tonmaterialet låter).

## Gemensamma filer – ändra alltid alla kopior samtidigt
- `Source/music/Arrangement.h` (`falk::arr`, låtform) är identisk i AD-6, SH-812, mdl4 och LS-40.
- `Source/music/Harmony.h` (`falk::harm`, ackordföljder) är identisk i SH-812, mdl4 och LS-40. Nya följder sist.
- mdl4 är mall för LS-40: `Source/music/Theory.*`, `Source/plugin/MidiExport.*`, `Source/ui/ChordPage.*`, `Source/ui/PresetBar.*`
  och `tests/PluginTest.h` är samma kod med annat namn. Block mellan `// <pulse>` och `// </pulse>` finns bara i mdl4.
- Låtformen (`arrForm`) gäller bara när DAW:en spelar, och är exakt neutral när den är Off.
- Fabrikspresets ligger i `Source/plugin/PresetBank.h` – nya läggs **alltid sist** (programnumren sparas i projekt).
- Pulsen är en ren funktion (`Source/music/Pulse.h`) som både motorn och MIDI-exporten använder – uppspelning = export.

## Hjälpsidan (gemensam, identisk i alla fyra – ändra alltid alla kopior samtidigt)
- Falk-loggan uppe till höger ÄR hjälpknappen (Hans idé: lätt att minnas), med texten HELP under. Kod: `Source/guide/GuidePanel.h`.
- `guide/together.txt` (alla fyra ihop) är också identisk. `guide/guide.txt` och `guide/controls.txt` är maskinens egna.
- Ny parameter = ny rad i `controls.txt`, annars faller testet. Ljudnamn inom {} testas mot presetlistan. Svenska sökord i `tags:`.
- Helt offline. COPY FOR AI kopierar fråga + inställningar + guide till urklipp. Bygg aldrig in en API-nyckel.

## Bygga
- Plugintester: `xvfb-run -a Mdl4Shot --test`. Riktig skärmdump: `Mdl4Shot ut.png [--page] 57 60 64` (`--page` = CHORDS-sidan).
  Motortester i delar: `EngineTest --part K/N`.
- Lokalt (Linux, utan JUCE): `g++ -std=c++20 -O2 tests/EngineTest.cpp Source/engine/Engine.cpp Source/music/Theory.cpp -o EngineTest && ./EngineTest --wav-dir .`
- Plugin: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build`
- CI (GitHub Actions) bygger Linux (tester, pluginval), macOS (VST3+AU, universal) och Windows (VST3). Release: en commit vars meddelande börjar med `Release vX.Y.Z` (taggar kan inte pushas från molnmiljön), en tagg `v*`, eller Run workflow med `release_tag`.
- UI-förhandsvisning utan JUCE: `python3 tools/preview.py` → `preview.png` (samma layout och assets).
