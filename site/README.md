# instruments.ijoli.se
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
- Header, phone menu and lacquer: `menu.css` + `menu.js`, shared by the front page and the manuals (`gen.py` copies them and adds a version so browsers fetch the new one). The glowing Menu button is the same on all widths: a panel to the right on computers, full width on phones (Hans, 2026-12-25).
- Fonts (Hans, 2026-12-25): Syncopate Bold for headings, names and buttons (`Skylt` in the CSS), Barlow for everything else. Self-hosted in `public/f/` with their licenses. Syncopate is very wide, so keep the sizes small.
- `tex.py` draws the seamless lacquer tiles in `public/i/t/`. An element gets a machine's lacquer with `data-m="ad-6"`. Hans chose this look (number 8, "machines first") 2026-12-23.
- Manual pages: `.it` = screwed-on plate in the lacquer of the machine (overview), `.sheet` = the paper the manual text sits on. The PDFs stay white.

## Player
- `deck()` in `tpl.html`: one player with a playlist, on the front page and on each machine page. Every clip has its own cover in `public/i/c/`, drawn from our own panels by `node covers.js [id ...]`: songs in `covers.js` (only the machines that play), machine clips in `covers-clips.js` (after the title). A new clip needs a new cover. The JPG is for the phone's lock screen and control centre (`media()` in `tpl.html`). The next clip starts by itself and the time counts down (Hans). Each machine on the front page keeps one small clip.
- The links under the player follow the page (`PL` in `manuals.py`).
- Songs come in two pages (`pgs` in `tpl.html`, `g=1` in `gen.py`): 1 slow and dark, 2 techno (Hans, 2026-12-25, never over 130 BPM). Page 2 is made by `recorder/ideas/tekno_songs.py` and `tekno_master.py`, the videos by `brand/panels.py`, the thumbnails by `brand/thumbs.py`.
- `peaks.json`: length in seconds and 120 levels per clip.

## Licences
- `licence-server.js` answers `/api/licence/*` and counts computers, three per licence. `licence.py` builds the page `public/license/` (`/licence` redirects there, see `public/_redirects`; released versions print the old address) where the buyer removes a computer. The page is not linked and not indexed until the shop opens.
- Needs the secret `LICENCE_KEY` in Cloudflare (Worker ijoli-instruments, Settings, Variables and Secrets): the whole text of `ijoli-license-key.pem`. The storage is created by itself at the first publish (`migrations` in `wrangler.jsonc`, never change or remove that line).
- Test: see the top of `licence.test.mjs`.
