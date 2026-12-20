# LS-40

A generative sample landscape by **Falk Instruments**. Four layers of slowly stretched sound placed at different distances in one shared space – far away, a little mysterious, everything living together.

**Play it in the browser:** https://falk-coding.github.io/ls-40/

## Plugin (VST3/AU)
Download the latest version under **Releases**. Installation: see `INSTALL.txt` in the zip.

- **Plays** while your DAW is playing, or while you hold a MIDI note (the note also sets the key).
- **Four layers:** pick a built-in sound with the arrows (Ice Field, Night Radio, Choir, Harbour, Substrate) or press **LOAD** / drag in your own audio file. Up to 60 seconds, saved inside your project.
- Per layer: **LEVEL**, **DISTANCE** (darker, quieter, deeper into the space), **PITCH**, **STRETCH** and **ON**.
- **Map:** drag the numbered dots – distance from the centre and direction.
- **SPACE:** SIZE, DARKNESS, SPACE MIX and **HOLD** (freezes the space).
- **ATMOSPHERE:** BREATH, COEXIST (layers make room for each other), MYSTERY (distant fragments), WEATHER (tape hiss, crackle, wow), DRONE, DRONE TONE, KEY and SEED.
- **MACRO:** FAR pushes every layer further away, TIME stretches every layer, VOLUME.
- **Separate outputs:** Main plus Layer 1–4.
- **6 factory presets** in the DAW's program list. Same seed = same result when bouncing.

All built-in sounds are synthesized in code – no borrowed recordings.

## Structure
- `docs/` – the web version (GitHub Pages)
- `Source/engine/` – sound engine and built-in sounds, `Source/plugin/` – processor/parameters/presets/sample slots, `Source/ui/` – the panel
