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
- Header, phone menu and lacquer: `menu.css` + `menu.js`, shared by the front page and the manuals (`gen.py` copies them and adds a version so browsers fetch the new one). Inline menu from 1001 px, drop-down below. The logo lights up only while the menu is open.
- `tex.py` draws the seamless lacquer tiles in `public/i/t/`. An element gets a machine's lacquer with `data-m="ad-6"`. Hans chose this look (number 8, "machines first") 2026-12-23.
- Manual pages: `.it` = screwed-on plate in the lacquer of the machine (overview), `.sheet` = the paper the manual text sits on. The PDFs stay white.

## Player
- `deck()` in `tpl.html`: one player with a playlist, on the front page and on each machine page. Every clip has its own cover in `public/i/c/`, drawn from our own panels by `node covers.js [id ...]`: songs in `covers.js` (only the machines that play), machine clips in `covers-clips.js` (after the title). A new clip needs a new cover. The JPG is for the phone's lock screen and control centre (`media()` in `tpl.html`). The next clip starts by itself and the time counts down (Hans). Each machine on the front page keeps one small clip.
- `peaks.json`: length in seconds and 120 levels per clip.

## Shop (built 2026-12-24, not open)
- One package, "the suite", 49 US dollars with tax included (Hans). Never write how many machines there are. `shop.js` answers `/api/shop/*`: buy, order (thanks page), lost, withdraw, stripe (webhook). `shop.py` builds `public/buy|thanks|lost|withdraw|terms|privacy/`.
- **Withdraw from contract is required by law** (EU directive 2023/2673, Swedish law since 19 June 2026): linked at the bottom of every page, two steps, receipt with the time by email. Never remove it. It refunds nothing by itself: hello@ gets an email with a link to the payment, and the refund in Stripe blocks the licence.
- Stripe Managed Payments is the seller towards the buyer and handles VAT. Costs 3.5 % on top of the card fee. The Stripe account must be approved for it, the product tax code is in `shop.js`.
- No buyer data is stored here. The licence id comes from the payment, so the same payment always gives the same licence. Refund or lost dispute = blocked.
- **To open:** secrets `STRIPE_KEY` (restricted: Checkout Sessions write), `STRIPE_WEBHOOK_SECRET`, `RESEND_KEY` in Cloudflare. Webhook to `https://falkinstruments.com/api/shop/stripe` with checkout.session.completed, checkout.session.async_payment_succeeded, charge.refunded, charge.dispute.closed. The domain verified in Resend. hello@falkinstruments.com must reach Hans. Seller details in the terms (`SELLER DETAILS` in `shop.py`). `OPEN=True` and `SHOP=True` in `gen.py`.
- Sandbox payments give a licence for "test", which opens nothing, so the real site can be tried with test cards. Never change `licenceId` or the text it hashes: old licences would get new numbers.
- Test: top of `shop.test.mjs`. Not yet tried against the real Stripe.

## Licences
- `licence-server.js` answers `/api/licence/*` and counts computers, three per licence. `licence.py` builds the page `public/license/` (`/licence` redirects there, see `public/_redirects`; released versions print the old address) where the buyer removes a computer. The page is not linked and not indexed until the shop opens.
- Needs the secret `LICENCE_KEY` in Cloudflare (Worker falkinstruments, Settings, Variables and Secrets): the whole text of `falk-licence-key.pem`. The storage is created by itself at the first publish (`migrations` in `wrangler.jsonc`, never change or remove that line).
- Test: see the top of `licence.test.mjs`.
