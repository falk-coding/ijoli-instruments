# LS-40

A generative sample landscape by **ijoli instruments**. Four layers of slowly stretched sound placed at different distances in one shared space – far away, a little mysterious, everything living together.


## Plugin (VST3/AU)
Download the latest version under **Releases**. Installation: see `INSTALL.txt` in the zip.

- **An instrument:** silent until you play MIDI notes. Every note transposes all four layers (C4 = original pitch) and chords work (up to 8 notes). ATTACK and RELEASE shape each note.
- **Four layers:** pick a built-in sound with the arrows (Ice Field, Night Radio, Choir, Harbour, Substrate) or press **LOAD** / drag in your own audio file. Up to 60 seconds, saved inside your project.
- Per layer: **LEVEL**, **DISTANCE** (darker, quieter, deeper into the space), **TONE** (dark ↔ bright, so the layers blend), **PITCH** and **FINE** (tune a layer so it sits in key), **STRETCH** and **ON**.
- **Map:** drag the numbered dots – distance from the centre and direction.
- **SPACE:** SIZE, DARKNESS, SPACE MIX and **HOLD** (freezes the space).
- **ATMOSPHERE:** BREATH, COEXIST (layers make room for each other), MYSTERY (distant fragments), WEATHER (tape hiss, crackle, wow), DRONE (follows the lowest note), DRONE TONE, ATTACK and RELEASE.
- **MASTER:** FAR pushes every layer further away, TIME stretches every layer, CUTOFF and RESONANCE filter the whole sound (fully open = no filter at all; the separate layer outputs are not filtered), SEED, VOLUME.
- **Separate outputs:** Main plus Layer 1–4.
- **CHORDS page:** pick key and mode, then drag chords or progressions to your sequencer as MIDI clips – every note written out. Nine progressions, or double-click chords to build your own.
- **SONG:** pick a song form (Classic, Long break, Hypnotic, Short), a length (your DAW locators or a fixed number of bars) and drag the whole song as one MIDI file with separate tracks: Chords and Bass. **SECTION MAP** adds a track with one note per part, a map of the song. The same form in AD-6 and SH-812 puts breaks and drops on the same bars. With a form selected the sound follows the song while your DAW plays: a thin intro, atmosphere that grows in the breaks, and an outro that fades.
- **59 factory presets** in ten categories, from the preset display or the DAW's program list. Same seed = same result when bouncing.
- **Built-in guide:** click the ijoli logo at the top right. Get started, recipes, every knob explained, and how AD-6, SH-812, mdl4 and LS-40 work together. Works offline. **COPY FOR AI** copies your question, your settings and the guide, ready to paste into any AI chat.
- **Your own presets:** click the preset name to browse, save, load and delete. Files (.ls40) live in Documents/ijoli instruments/LS-40/Presets and include your loaded samples.

All built-in sounds are synthesized in code – no borrowed recordings.

## Structure
- `Source/engine/` – sound engine and built-in sounds, `Source/plugin/` – processor/parameters/presets/sample slots, `Source/ui/` – the panel

## MIDI controller
- **Velocity** sets each note's level, and the **sustain pedal (CC64)** holds notes until you lift it.
- **Mod wheel (CC1)** raises FAR from the knob position towards maximum (wheel down = knob value).
- **Pitch wheel** bends all layers and the drone ±2 semitones.
- Map any knob to your controller with your DAW (in Ableton Live: Configure on the device, then MIDI Map; in Reason: right-click a parameter → Edit Remote Override Mapping).
