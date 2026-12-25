# shared/kit – grunden för KL-27, VO-84 och FX-1

Panel, presets, sparat läge, ljudbyggstenar och mönster ligger här. Själva maskinen är en enda fil: `machines/<maskin>/Source/Product.cpp`, plus `Presets.inc` och `guide/`.
`kit.cmake` innehåller `ijoli_machine(...)`. En ny maskin = ny mapp med en CMakeLists på tio rader, en rad i `ci/machines.txt` och en i `packaging/machines.txt`.

| Maskin | Vad | Pluginkod | BUNDLE_ID |
|---|---|---|---|
| **KL-27** | Struck metal synthesizer: fysisk modell, två händer spelar ackordet | `Kl27` | se.ijoli.instruments.kl27 |
| **VO-84** | Movie voice machine: åtta repliker, egen text, slumpade 80-talsrepliker | `Vo84` | se.ijoli.instruments.vo84 |
| **FX-1** | Sex effekter: drive, filter, chorus, echo, reverb, comp | `Fx01` | se.ijoli.instruments.fx1 |

- Status: v0.1, testversioner (prerelease på GitHub). Från och med 0.2 / första riktiga release: ändra aldrig koder, BUNDLE_ID, `treeType` eller parameter-id. Nya presets sist.
- Rösten i VO-84 är Flite 2.2 (CMU), fri även i kommersiella produkter. `machines/vo-84/licenses/LICENSE-Flite.txt` måste följa med i paketen (gör den automatiskt). `-DFLITE_DIR=` = lokal kopia.
- Test: `kl27Shot --test`. Skärmdump: `kl27Shot ut.png --2x --preset 1 45 57 60 64`. Nivåer: `--levels`.
