# mdl4

A generative ambient and drone synthesizer by **ijoli instruments**. Every sound is synthesized in real time – no samples, no AI.


## Plugin (VST3/AU)
Download the latest version under **Releases**. Installation: see `INSTALL.txt` in the zip.

- **Notes come from MIDI:** mdl4 generates drone, pad and pulse from exactly the notes being held (a MIDI clip with chords, or your keyboard).
- **CHORDS page:** pick key and mode, then drag chords or progressions to your sequencer as MIDI clips – every note written out. Nine progressions, or double-click chords to build your own.
- **SONG:** pick a song form (Classic, Long break, Hypnotic, Short), a length (your DAW locators or a fixed number of bars) and drag the whole song as one MIDI file with separate tracks: Chords, Bass and Pulse. **SECTION MAP** adds a track with one note per part, a map of the song. The same form in AD-6 and SH-812 puts breaks and drops on the same bars. With a form selected the sound follows the song while your DAW plays: a thin intro, atmosphere that grows in the breaks, and an outro that fades.
- **Display** shows seed, transition mode, free/strict, latch and the name of the chord being held.
- **Separate outputs:** Main plus Drone, Pad, Pulse and Field (in Ableton Live: an audio track with Audio From set to the plugin; in Reason: on the back of the device).
- **Your own sounds:** load or drag an audio file into **FIELD SAMPLE** (a looped field recording under the music) or **PULSE SAMPLE** (replaces the FM bells; pitched to the chord notes, TUNE if it isn't recorded at C). The audio is saved inside your project.
- **FILTER:** resonant low-pass (CUTOFF, RESONANCE) on all layers before the reverb and echo.
- **64 factory presets** in ten categories, from the preset display or the DAW's program list.
- **Your own presets:** click the preset name to browse, save, load and delete. Files (.mdl4) live in Documents/ijoli instruments/mdl4/Presets and include your loaded samples.
- **Built-in guide:** click the ijoli logo at the top right. Get started, recipes, every knob explained, and how AD-6, SH-812, mdl4 and LS-40 work together. Works offline. **COPY FOR AI** copies your question, your settings and the guide, ready to paste into any AI chat.
- **Seed:** the same seed gives the same result when bouncing and playing back.

## Layers
- **drone** – root, octave and fifth plus subharmonics
- **pad** – four voices slowly gliding between the held notes
- **pulse** – FM bells on a euclidean rhythm
- **field** – rain, wind, crickets, sea
- **space** – long reverb and ping-pong echo

## Structure
- `Source/engine/` – sound engine, `Source/music/` – chord theory, `Source/plugin/` – processor/parameters/MIDI export/presets, `Source/ui/` – the panel
- `PLUGIN-SPEC.md` – plugin spec (Swedish)

## MIDI controller
- **Sustain pedal (CC64)** holds the chord until you lift it.
- **Mod wheel (CC1)** raises MOTION from the knob position towards maximum (wheel down = knob value).
- Map any knob to your controller with your DAW (in Ableton Live: Configure on the device, then MIDI Map; in Reason: right-click a parameter → Edit Remote Override Mapping).
