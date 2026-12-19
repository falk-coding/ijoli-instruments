# modell4

Generativ ambient- och drönarsynt i kornblått. Allt ljud syntetiseras i realtid, utan samplingar och utan AI.

**Spela i webbläsaren:** https://falk-coding.github.io/modell4/

## Lager
- **drone** – grundton, kvint och oktav plus subharmonier
- **pad** – fyra röster som långsamt glider mellan skalans toner
- **puls** – FM-klockor i en euklidisk rytm
- **fält** – regn, vind, syrsor, hav eller egen inspelning
- **rum** – långt reverb och pingpong-eko
- **binaural** – binaurala beats i tonarten (hörlurar)

XY-paden styr ljus/mörker och stillhet/rörelse. Tangenterna A–L spelar skalan, Z/X byter oktav.

På iPhone: stäng av ljudlöst läge.

## Plugin (VST3/AU) – modell4
Ladda ner senaste versionen under **Releases**. Installation: se `INSTALLERA.txt` i zip-filen.

- **Tonmaterial från MIDI:** modell4 genererar drone, pad och puls av exakt de toner som hålls (ett MIDI-klipp med ackord, eller ditt keyboard).
- **ACKORD-sidan:** välj tonart och läge och dra ut ackord eller progressioner som MIDI-klipp – varje ton skrivs ut. Eller markera och tryck SPARA .MID.
- **Displayen** visar seed, ackordbyte, fri/strikt, latch och namnet på ackordet som hålls.
- **Separata utgångar:** Main + Drone, Pad, Puls och Fält (aktiveras i DAW:en, t.ex. Reasons utgångar på pluginets baksida).
- **8 fabrikspresets** (Dimma, Is, Djup, Gryning) i DAW:ens programlista.
- **Seed:** samma seed ger samma resultat vid bounce och uppspelning.

## Struktur
- `docs/` – webbversionen (GitHub Pages)
- `Source/engine/` – ljudmotorn, `Source/music/` – ackordteori, `Source/plugin/` – processor/parametrar/MIDI-export/presets, `Source/ui/` – panelen
- `PLUGIN-SPEC.md` – spec för plugin-versionen
