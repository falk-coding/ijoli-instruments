# mdl4

A generative ambient and drone synthesizer by **Falk Instruments**. Every sound is synthesized in real time – no samples, no AI.

**Play it in the browser:** https://falk-coding.github.io/mdl4/

## Plugin (VST3/AU)
Download the latest version under **Releases**. Installation: see `INSTALL.txt` in the zip.

- **Notes come from MIDI:** mdl4 generates drone, pad and pulse from exactly the notes being held (a MIDI clip with chords, or your keyboard).
- **CHORDS page:** pick key and mode, then drag chords or progressions to your sequencer as MIDI clips – every note written out. Or select one and press SAVE .MID.
- **Display** shows seed, transition mode, free/strict, latch and the name of the chord being held.
- **Separate outputs:** Main plus Drone, Pad, Pulse and Field (enable them in your DAW, e.g. on the back of the device in Reason).
- **Your own sounds:** load or drag an audio file into **FIELD SAMPLE** (a looped field recording under the music) or **PULSE SAMPLE** (replaces the FM bells; pitched to the chord notes, TUNE if it isn't recorded at C). The audio is saved inside your project.
- **FILTER:** resonant low-pass (CUTOFF, RESONANCE) on all layers before the reverb and echo.
- **8 factory presets** (Mist, Ice, Deep, Dawn) in the DAW's program list.
- **Seed:** the same seed gives the same result when bouncing and playing back.

## Layers
- **drone** – root, octave and fifth plus subharmonics
- **pad** – four voices slowly gliding between the held notes
- **pulse** – FM bells on a euclidean rhythm
- **field** – rain, wind, crickets, sea
- **space** – long reverb and ping-pong echo

## Structure
- `docs/` – the web version (GitHub Pages)
- `Source/engine/` – sound engine, `Source/music/` – chord theory, `Source/plugin/` – processor/parameters/MIDI export/presets, `Source/ui/` – the panel
- `PLUGIN-SPEC.md` – plugin spec (Swedish)

## MIDI controller
- **Mod wheel (CC1)** raises MOTION from the knob position towards maximum (wheel down = knob value).
- Map any knob to your controller with your DAW (in Reason: right-click a parameter → Edit Remote Override Mapping).
