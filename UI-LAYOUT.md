# mdl4 – panelens struktur (v0.3.1)

Referensstorlek 1000 × 580. Alla koordinater finns i `Source/ui/Layout.h`. Den här filen beskriver bara strukturen.

## Rutnät
| Rad | Kolumn 1 (20–250) | Kolumn 2 (260–560/490) | Kolumn 3 (500/570–790) | Kolumn 4 (800–980) |
|---|---|---|---|---|
| Topplist (0–70) | MDL4 + GENERATIVE AMBIENT, MIDI-LED | display (340–660) | CHORDS | FI-monogram |
| 1 (74–254) | DRONE (dubbel ram) | PAD | CONTROL | MACRO (dubbel ram, full höjd 74–566) |
| 2 (264–444) | FIELD | SPACE | PULSE | ↓ |
| 3 (456–566) | FIELD SAMPLE | FILTER (dubbel ram) | PULSE SAMPLE | ↓ |

- FIELD SAMPLE ligger rakt under FIELD och PULSE SAMPLE rakt under PULSE, med samma bredd. Ramarnas sidolinjer fortsätter mellan sektion och lucka (`kLinks`). FILTER saknar koppling, så det läses som ett eget block.
- Alla sektioner har 10 px mellanrum och samma ramtjocklek. Rubriken sitter centrerad i ramens överkant.

## Komponenter
- **Display:** jämnt mörkt glas utan släckta segment. Fyra fasta kolumner (`kDisplayCols`): SEED nnn · GLIDE/DIRECT/BAR · FREE/STRICT · LATCH. Ackordnamnet är högerställt.
- **Rattar:** alla har samma skalkrans, och VOLUME använder samma lilla ratt som modulerna. Etiketten sitter alltid under ratten.
- **Stegat vred (TRANSITION):** lägestexterna sitter `kTickGap` (8 px) utanför skalstrecken. GLIDE är högerställd till vänster, BAR vänsterställd till höger och DIRECT centrerad ovanför. Ingen av dem går in mot vredet eller ner mot etiketten.
- **Låsande knappar (FX ON, LATCH, STRICT):**
  - AV: knappen står uppe, med ljusare yta, ljus överkant, synlig sida och släckt nästan svart LED.
  - PÅ: knappen är nedtryckt och djupt försänkt, med mörk yta, skugga i överkant och tänd bärnstens-LED med ljus lins. Ingen glow.
- **Ljudlucka:** display med filnamn och × överst, LOAD under. Fältluckan visar "OR DROP FILE". Pulsluckan har i stället en liten låsande SAMPLE-knapp med LED (parameter `pulseSrc`, samma id som tidigare).
