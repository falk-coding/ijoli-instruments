# AD-6 (ijoli instruments) – arbetsanteckningar för Claude

Analog-inspirerad trummaskin för mörk techno som VST3 (Mac + Windows) och AU (Mac), byggd med JUCE 8.0.10.
Produkt: **AD-6**, tillverkare: **ijoli instruments** (produktfamilj med mdl4, LS-40 och SH-812 – skin, byggflöde och
sekvenserarprinciper delas med SH-812). Allmänna regler: `CLAUDE.md` i repots rot.

## Hårda regler
1. **Ändra aldrig** `PLUGIN_MANUFACTURER_CODE Ijol` / `PLUGIN_CODE Ad6k`, `BUNDLE_ID se.ijoli.instruments.ad6` eller
   ValueTree-typen `"AD6"` (apvts) efter release – då hittar DAW:arna inte gamla projekt.
2. **Ändra aldrig ett parameter-ID** (`Source/Parameters.h`, prefix per ljud + suffix). Nya parametrar: standardvärde
   som inte ändrar ljudet. Ändra aldrig ordningen på ljuden (index används i mönster, utgångar och bitmasker).
3. Fabrikskit läggs **alltid sist**.
4. Testprogrammet heter `Ad6Tests`.
5. Av/på-parametrar: `AudioParameterChoice {"Off","On"}`, inte `AudioParameterBool`.
6. **All text i produkten är på engelska** (panel, knappar, tooltips, dialoger, installationsfiler, release-texter).
   Svar till Hans skrivs på svenska. Inga andras varumärken (ingen 808/909/TR i namn, kit eller texter).
7. Hans krav: MIDI-dragning ska ge **separata spår per ljud** (ett spår per ljud i filen, en dragruta per ljud),
   och varje ljud ska kunna gå till **egen utgång**. Sedan v1.3 även ett enda klipp med alla ljud (stora rutan), att släppa på AD-6-spåret.
8. MIDI First (`midiFirst`, v1.3): sekvensern vilar när spåret har ett klipp. På i nya projekt, av i projekt utan parametern. Följer inte med kit.

## Utseende (ijoli instruments-familjen, godkänt av Hans)
- Askgrå hammarlack med svart tryck.
- Färger, typsnitt och JUCE-koppling: `Source/Skin.*`.
- Allt som står still ritas en gång i bakgrunden (`paintBackground`, `paintStatic`, `drawStaticParts`). Flyttas eller byts en ratt:
  anropa `invalidateBackground()`. Under spelning målas bara steg och lampor som ändras. `AD6_LOOK=1` kör testet som vaktar det.
- Rumble och Song har mindre rattar (`setKnobSize (34)`) så att de ryms i fickan. Level och Volume har ljus topp.

## Bygga och testa
```bash
cmake -S machines/ad-6 -B build/ad-6 -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=<lokal JUCE 8.0.10> && cmake --build build/ad-6
xvfb-run -a build/ad-6/Ad6Tests_artefacts/Release/Ad6Tests --wav-dir wav --screenshot ad-6.png
```
Testerna: varje ljud (44.1/96 kHz: NaN, klipp, för tyst, klingar ut), stresstest, Main/egen utgång, choke,
sekvenserare med DAW-transport (uppspelning = export per ljud, spårnamn, polymeter, velocity, avstängt ljud efter dragning),
spara/ladda (även pluginval-liknande slumpvärden), mönster A–D/villkor/lås/egna kit, sample-lager, låtform,
skärmdumpar (`ad-6.png`, `-kit`, `-cond`, `-lock`, `-sample`). Delkörning parallellt: `AD6_PART=K/N`. Molnmiljön kan bygga JUCE.

## Var saker finns
| Del | Fil |
|---|---|
| Ljudmodellerna (kick, snare, clap, rim, 3 metall, 3 toms), filter, choke, sample-uppspelning | `Source/Voices.h` |
| Sample-lager: läsa WAV/AIFF/FLAC (mono, max 10 s), inbäddning (FLAC 24 bit base64 + sökväg) | `Source/SampleLayer.*` |
| Rumble (omgjord v1.1): stämd sub på 16-delarna, faslåst till kicken, + mörkt stereorum utan botten; ducking | `Source/Rumble.h` |
| Fabrikskit 1–23, byggaren `K` | `Source/Kits.*` |
| Fabrikskit 24–79 (mönster B–D, kedja, villkor, lås) – nya läggs sist | `Source/KitBank.inc` |
| Parametrar, ljudlista (namn, GM-not, etiketter, standardvärden) | `Source/Parameters.*` |
| Mönster, generering i PPQ, MIDI-fil (typ 1, ett spår per ljud) | `Source/Pattern.*` |
| Ljudtråd, utgångar (Main + 10), transport, MIDI in, export, sample-byte | `Source/PluginProcessor.*` |
| GUI: ljudremsor, rutnät, dragrutor | `Source/PluginEditor.*` |
| Skin (färger, typsnitt, rattar, knappar, LookAndFeel) | `Source/Skin.*` |
| Installation | `packaging/mac`, `packaging/windows` |

## Mönster (v1.1)
- `seq::PatternBank`: A–D + kedja. A sparas i noden "Pattern" som förut, B–D och kedjan i "Bank" (saknas den: B–D = kopior av A).
- Ordningen i `seq::Cond` och `seq::Lock` sparas i projekt – nya sist. Allt räknas ur positionen i låten (uppspelning = export).
- Kedjan läser alltid A:s frö; Reroll sätter samma frö på alla fyra.
- Lås kan inte skrivas i MIDI-filer. `locksForMidi` hämtar dem ur mönstret när sekvensern är av för ljudet och DAW:en spelar noten.
- Egna kit: `.ad6kit` i Dokument/ijoli instruments/AD-6/Kits. Out och Seq följer inte med.

## Status (2026-12, v1.5.0)
v1.3: ett klipp med alla ljud, MIDI First, Section map av som standard. Ljudet orört.
v1.2: nytt utseende, hjälpsida om Ableton. Ljudet orört.
v1.1: parameterlås, villkor, mönster A–D med kedja, egna kit, 56 nya kit. Gamla projekt och kit spelar som i v1.0, utom Rumble
som är omgjord från grunden (Hans: den gamla lät dåligt – den var ostämd och Amount styrde inte nivån).

**Kvar:** manual en/sv. Hans testar i Ableton: dragning med flera spår, egna utgångar, lås via dragna klipp.

## Senaste release
v1.5.0, 2026-12-24: licens för tre datorer med aktivering och månadskontroll (se rotens CLAUDE.md). Ljudet orört.
v1.4.0, 2026-12-23: gratis beta till 28 feb 2027, licens via hjälpen. Inskrivna värden ("30 %") tolkas rätt. v1.3.1 (aldrig släppt separat): rättningar: ettan med Humanize, MIDI First vilar per takt. Tidigare: v1.3.0, 2026-12-23: ett klipp med alla ljud, MIDI First, Section map av som standard.
