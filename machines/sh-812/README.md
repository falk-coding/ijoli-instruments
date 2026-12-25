# SH-812

A polyphonic analog-style synthesizer by **ijoli instruments** – three oscillators with subharmonics, two filter types, a step sequencer, an arpeggiator and polyrhythms. VST3 (Mac and Windows) and AU (Mac), built with [JUCE](https://juce.com).

## Download and install
Get the latest version under **Releases**.

- **Mac:** `sh-812-mac.zip` → unzip → double-click `Install.command` (first time: right-click → Open).
- **Windows:** `sh-812-windows.zip` → unzip → double-click `Install.bat` (accept the administrator prompt).

Restart your DAW. SH-812 is under **Instruments → ijoli instruments**.
The full manual (English and Swedish) is included as PDF in both zip files and in `docs/`.

## Features
- **8 voices**, Poly / Mono / Legato, glide, sustain pedal, pitch bend (1–12 st), mod wheel → vibrato
- **Three band-limited oscillators** (saw, square with PWM, triangle, sine) + sub octave + noise
- **Subharmonics:** each oscillator has its own subharmonic (÷1–16) with level, framed inside the oscillator
- **Filters:** 24 dB ladder low-pass with resonance up to self-oscillation and drive, plus *Steppe LP* and *Steppe BP* (12 dB, saturating – raw and screaming)
- **Feedback** (filter output back into the filter) and **Warmth** (tube-like saturation)
- **Unison** 1–4 stacks per voice with detune, **2x oversampling**
- Exponential ADSR for filter and amp, velocity to filter and amp, LFO (sine, triangle, saw, square, S&H) with fade-in
- LFO 2 (free or tempo-synced), four-slot modulation matrix, channel and polyphonic aftertouch, tempo-synced delay
- Chord progressions in the sequencer: hold one key, get a four-chord song (same rules as mdl4 and LS-40)
- Chorus, stereo delay and reverb
- **225 factory presets** in Bass, Lead, Keys, Pad, Brass, Pluck, FX, Sequence, Polyrhythm, Subharmonic, Song, Progression, Motion, Expression, Techno, Ambient and Trio – level calibrated
- **Built-in guide:** click the ijoli logo at the top right. Get started, recipes, every knob explained, and how AD-6, SH-812, mdl4 and LS-40 work together. Works offline. **COPY FOR AI** copies your question, your settings and the guide, ready to paste into any AI chat.
- **User presets:** SAVE / DELETE, stored as `.sh812` files in `Documents/ijoli instruments/SH-812/Presets`

## Step sequencer and arpeggiator
- Fold out with **SEQ**. **Seq** plays the steps relative to the key you hold; **Arp** plays the chord you hold (Up, Down, Up/Down, Random, As Played, 1–4 octaves). **Latch** keeps it playing.
- 1–64 steps with separate lengths for steps, accents and gates → polymeter. Per step: on/off, accent, tie/slide, pitch ±24, probability and gate. **Euclid** spreads hits evenly.
- **Meet every:** run several SH-812 with different pattern lengths (16, 7, 63 …) and let them drift apart and meet again on the same bar. The display shows the next meet and the nearest length that comes out even. Four ready-made trios.
- **DRAG MIDI TO DAW:** drag the box to a MIDI track to get exactly what plays as a clip. The length comes from your DAW's locators or From/To. The sequencer then switches off so nothing doubles (**Re-enable** turns it back on).
- **MIDI out** sends the notes live to DAWs that record MIDI from instruments.

## Polyrhythm
- Turn on **Polyrhythm** in the sequencer. Four lanes with **Pulses**, **Hits**, **Pitch** and **Steps** (1–8 pitches walked one per hit). **Bar** = pulses spread over the cycle (1–4 bars), **Div** = clock divider. Where lanes meet you get an accent.
- Quick setups: 4:3, 3:2, 5:4, 7:4, Div, Init.

## Song
**Evolve**, **Fills**, **Phrase** and **Form** make long MIDI drags come alive: density breathes per phrase, fills at phrase ends, and a full song form (intro, build, main, 32-bar break with buildup, drop, outro) with markers in the MIDI file. **Section map** adds a track with one note per part. AD-6 uses exactly the same form.

**Formats:** VST3 (Mac and Windows) and AU (Mac). Works in Reason, Ableton, Cubase, FL Studio, Bitwig, Studio One, Reaper, Logic and GarageBand.

## Development
```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release   # -DJUCE_DIR=<local JUCE> to skip the download
cmake --build build
xvfb-run -a build/Sh812Tests_artefacts/Release/Sh812Tests --wav-dir samples --screenshot shot.png
```
The tests render every preset (44.1 and 96 kHz) and check NaN, clipping, silence, stuck voices, CPU, voice modes, the sustain pedal, sequencer export = playback and exact state restore. CI also runs `pluginval` (strictness 10) and `auval`.

| File | Contents |
|---|---|
| `Source/Parameters.*` | All parameters |
| `Source/Presets.cpp`, `tools/gen_presets.py` → `Source/PresetBank.inc`, `PresetBank2.inc`, `PresetBank3.inc` | Factory presets (levels in `tools/levels.json`) |
| `Source/dsp/` | Oscillators, envelopes, filters, voices, effects |
| `Source/seq/` | Sequencer, arpeggiator, polyrhythm, song form, MIDI export |
| `Source/PluginEditor.*`, `Source/UiCommon.h`, `Source/SeqPanel.*`, `Source/PolyPanel.*` | The panel |
| `docs/Manual-*.md` → `tools/make_manual.sh` → `docs/Manual-*.pdf` | Manual |

## Licenses
Fonts: TeX Gyre Heros (GUST Font License), Michroma (SIL Open Font License), DejaVu Sans Mono – see `fonts/`. JUCE is used under the JUCE 8 license. VST is a trademark of Steinberg Media Technologies GmbH.
