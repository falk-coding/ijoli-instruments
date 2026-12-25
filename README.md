# ijoli instruments

Seven music machines as VST3 (Mac and Windows) and AU (Mac), built with [JUCE](https://juce.com).

| Machine | What it is |
|---|---|
| [AD-6](machines/ad-6) | Drum machine for dark techno |
| [SH-812](machines/sh-812) | Polyphonic synthesizer with sequencer |
| [mdl4](machines/mdl4) | Generative ambient synth |
| [LS-40](machines/ls-40) | Distant sample landscapes |
| KL-27 | Struck metal synthesizer (test version) |
| VO-84 | Movie voice machine (test version) |
| FX-1 | Six effects in one box (test version) |

## Download
Finished versions are under **Releases**, one per machine. Unzip and double-click `Install.command` (Mac) or `Install.bat` (Windows), then restart your DAW.

## Structure
`machines/` one folder per machine, `shared/` everything they have in common, `packaging/` the Install All package, `ci/` build scripts.
Build and test one machine on Linux: `ci/linux.sh ad-6`
