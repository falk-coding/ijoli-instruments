# AD-6

An analog-style drum machine for dark techno by **ijoli instruments**. VST3 (Mac and Windows) and AU (Mac), built with [JUCE](https://juce.com).

## Download and install
Get the latest version under **Releases**.

- **Mac:** `ad-6-mac.zip` → unzip → double-click `Install.command` (first time: right-click → Open).
- **Windows:** `ad-6-windows.zip` → unzip → double-click `Install.bat` (accept the administrator prompt).

Restart your DAW. AD-6 is under **Instruments → ijoli instruments**.

## Features
- **10 analog sounds:** Kick, Snare, Clap, Rim, Closed hat, Open hat, Cymbal, Tom low/mid/high
- **Per sound:** Tune, Decay, Tone/Sweep, Snap/Click/Noise, Drive, Cutoff, Reso, Level, Pan and its own output
- **Sample layer per sound:** drop a WAV/AIFF/FLAC on a strip; Blend, S.Tune, S.Start and S.Decay. Samples are stored in your project
- **Sequencer:** 32 steps with velocity, probability, ratchet and nudge per step; its own length per sound (polymeter), swing, humanize and Reroll (a new random variation – what you drag to your DAW is always what you heard)
- **Conditions per step:** 1:2 … 8:8 (which round the hit plays), FILL / !FILL (last bar of the phrase or every other bar) and 1ST (first bar of the phrase)
- **Parameter locks:** a step can have its own Tune, Decay, Tone, Snap, Drive, Cutoff or Sample start. MIDI files cannot carry locks, but AD-6 applies them when the dragged clip plays on the pattern's grid
- **Patterns A–D and chain:** for example A A A B, with 1–8 bars per pattern. Dragging to your DAW follows the chain. "Pattern" can be automated when the chain is off
- **Rumble:** a rolling sub between the kicks, tuned to the kick and pulsing on the 16ths, inside a dark stereo room. Amount = level, Decay = separate pulses → one long bed, Tone = sub only → more grit, Drive = overtones, Duck = how much the kick pushes it away
- **Song:** Evolve (every sound breathes over minutes), Fills, Phrase and Form (intro, build, main, 32-bar break with buildup, drop, outro). SH-812 uses exactly the same song form
- **79 kits:** straight, groove, rumble, broken, dub, industrial, minimal and 18 "Song" kits for whole tracks
- **Your own kits:** save, load and delete at the bottom of the kit list. Files (.ad6kit) live in Documents/ijoli instruments/AD-6/Kits and include patterns, chain and samples
- **Built-in guide:** click the ijoli logo at the top right. Get started, recipes, every knob explained, and how AD-6, SH-812, mdl4 and LS-40 work together. Works offline. **COPY FOR AI** copies your question, your settings and the guide, ready to paste into any AI chat
- **Drag MIDI to DAW** per sound or all (one track per sound), length from your DAW's locators
- **11 outputs:** Main + one per sound
- **MIDI in** with General MIDI drum notes (C1–D#2 = drum pads on most controllers, velocity sensitive)
- **Mod wheel (CC1)** raises the Rumble amount from the knob position towards maximum

**Formats:** VST3 (Mac and Windows) and AU (Mac). Works in Reason, Ableton, Cubase, FL Studio, Bitwig, Studio One, Reaper, Logic and GarageBand.

## Development
```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release   # -DJUCE_DIR=<local JUCE> to skip the download
cmake --build build
xvfb-run -a build/Ad6Tests_artefacts/Release/Ad6Tests --wav-dir samples --screenshot shot.png
```
The tests check every sound (44.1/96 kHz), outputs, choke, sequencer export = playback, song form, sample layers and exact state restore. CI also runs `pluginval` (strictness 10) and `auval`.

## Licenses
Fonts: TeX Gyre Heros (GUST Font License), Michroma (SIL Open Font License), DejaVu Sans Mono – see `fonts/`. JUCE is used under the JUCE 8 license. VST is a trademark of Steinberg Media Technologies GmbH.
