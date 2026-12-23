# Falk Instruments Labs

Tre nya maskiner i samma familj, version 0.1. De ligger här tills de eventuellt får egna repon.

| Maskin | Vad | Pluginkod | BUNDLE_ID |
|---|---|---|---|
| **KL-27** | Struck metal synthesizer: fysisk modell, två händer spelar ackordet | `Kl27` | com.falkinstruments.kl27 |
| **VO-84** | Movie voice machine: åtta repliker, egen text, slumpade 80-talsrepliker | `Vo84` | com.falkinstruments.vo84 |
| **FX-1** | Sex effekter: drive, filter, chorus, echo, reverb, comp | `Fx01` | com.falkinstruments.fx1 |

- `common/`: allt gemensamt (panel, presets, sparat läge, ljudbyggstenar, mönster). `products/<maskin>/Product.cpp`: hela maskinen.
- Delas med AD-6: `../Source/look/Hardware.h`, `../Source/guide/GuidePanel.h`, `../Source/Arrangement.h`, `../guide/together.txt`, typsnitt och logga.
- Rösten i VO-84 är Flite 2.2 (CMU), fri även i kommersiella produkter. Licenstexten (`licenses/LICENSE-Flite.txt`) måste följa med.
- Efter första riktiga release: ändra aldrig koder, BUNDLE_ID, `treeType` eller parameter-id. Nya presets sist.

Bygg: `cmake -S labs -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=... -DFLITE_DIR=...` (utan de två sista hämtas de från GitHub).
Test: `xvfb-run -a build/kl27Shot_artefacts/Release/kl27Shot --test`. Skärmdump: `kl27Shot ut.png --2x --preset 1 45 57 60 64`. Nivåer: `--levels`.
CI: `.github/workflows/labs.yml` kör bara när commit-meddelandet innehåller `[build labs]`.
