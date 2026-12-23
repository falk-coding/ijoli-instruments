# falkinstruments.com
Cloudflare publishes the folder `public/` when something in `site/` is pushed to main (settings in `wrangler.jsonc`).
Do not write [skip ci] in the commit message when the site should be updated. The plugin builds ignore `site/` anyway.

- `tpl.html` + `gen.py` + `peaks.json` → `public/index.html`: run `python3 gen.py` in this folder. Texts and version numbers are in `gen.py`.
- **After every release:** change the version numbers in `gen.py`, otherwise the download buttons give the old version.
- `demos/*.txt` are the scores for the sound examples, `recorder/` plays them through our own VST3 files: `demo site/demos/ad1.txt ad1.wav` (run from the repo root). MP3, -15 LUFS.
- The downloads are GitHub releases, so the repo has to stay public for the buttons to work.
- The synth is written **MDL4** on the site (Hans, 2026-12-23). File names and links keep `mdl4`.
- `OPEN` in `gen.py` turns the download buttons and the install help on. Off until the free beta (with end date and licence) is ready.

## Manuals
- `manuals.py` (run by `gen.py`) builds `public/manuals/` from the same text as the built-in help: `machines/*/guide/*.txt` and `shared/guide/together.txt`. Change the text there, never in `public/manuals/`.
- After a text change: `python3 gen.py && node pdf.js`, then push without [skip ci].
- `node share.js` (after `gen.py`) makes the picture shown when someone shares the link. Run it when the headline or the machines change. No machine count in the texts (Hans, 2026-12-23).
