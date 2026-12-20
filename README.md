# LS-40

A generative sample landscape by **Falk Instruments**. Four layers of slowly stretched sound placed at different distances in one shared space – far away, a little mysterious, everything living together.

**Play it in the browser:** https://falk-coding.github.io/ls-40/

## Plugin (VST3/AU)
Download the latest version under **Releases**. Installation: see `INSTALL.txt` in the zip.

- **An instrument:** silent until you play MIDI notes. Every note transposes all four layers (C4 = original pitch) and chords work (up to 8 notes). ATTACK and RELEASE shape each note.
- **Four layers:** pick a built-in sound with the arrows (Ice Field, Night Radio, Choir, Harbour, Substrate) or press **LOAD** / drag in your own audio file. Up to 60 seconds, saved inside your project.
- Per layer: **LEVEL**, **DISTANCE** (darker, quieter, deeper into the space), **TONE** (dark ↔ bright, so the layers blend), **PITCH** and **FINE** (tune a layer so it sits in key), **STRETCH** and **ON**.
- **Map:** drag the numbered dots – distance from the centre and direction.
- **SPACE:** SIZE, DARKNESS, SPACE MIX and **HOLD** (freezes the space).
- **ATMOSPHERE:** BREATH, COEXIST (layers make room for each other), MYSTERY (distant fragments), WEATHER (tape hiss, crackle, wow), DRONE (follows the lowest note), DRONE TONE, ATTACK and RELEASE.
- **MACRO:** FAR pushes every layer further away, TIME stretches every layer, SEED, VOLUME.
- **Separate outputs:** Main plus Layer 1–4.
- **6 factory presets** in the DAW's program list. Same seed = same result when bouncing.

All built-in sounds are synthesized in code – no borrowed recordings.

## Structure
- `docs/` – the web version (GitHub Pages)
- `Source/engine/` – sound engine and built-in sounds, `Source/plugin/` – processor/parameters/presets/sample slots, `Source/ui/` – the panel

## MIDI controller
- **Mod wheel (CC1)** raises FAR from the knob position towards maximum (wheel down = knob value).
- **Pitch wheel** bends all layers and the drone ±2 semitones.
- Map any knob to your controller with your DAW (in Reason: right-click a parameter → Edit Remote Override Mapping).
