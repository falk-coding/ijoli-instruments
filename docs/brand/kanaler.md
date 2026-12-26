# Namnbytet utanför maskinerna

Ordning: godkända paneler → nya bilder → filmer → kontona. Byt kontona **samma dag** som 1.0.1 släpps, så att länkar och namn stämmer överens.

## Claude tar fram
- [x] Logga som vektor, profilbild och ikoner
- [x] Panelbilder av alla sju med nya loggan
- [x] Banner till YouTube (2560 x 1440) och SoundCloud (2480 x 520)
- [x] 64 omslag till sajten, 8 stora omslag till SoundCloud
- [x] 8 filmer till YouTube
- [x] Delningsbild, manualer och PDF:er
- [x] Nya kanallänkar i sajtens sidfot, när adresserna är klara
- [x] ijoli.se: menyn och projektsidan

Göra om filmerna: `site/recorder/songs.sh` spelar in låtarna från noterna, sedan `site/brand/video.py`.

## Hans: SoundCloud
Låtarna behöver inte laddas upp igen. Byt bara omslag, så blir lyssningar och länkar kvar.
- [x] Namn: `ijoli instruments`. Adress: `ijoli-instruments` (om den är ledig)
- [x] Profilbild och banner
- [x] Text och länk (nedan)
- [x] Nytt omslag på de 8 låtarna

Omslag till spellistorna: `node site/brand/playlists.js <mapp>`.

## Hans: YouTube
En uppladdad film kan inte bytas ut. Gamla namnet och loggan är inbrända i bilden, så de 8 filmerna laddas upp på nytt.
- [x] Namn: `ijoli instruments`. Handle: `@ijoliinstruments`
- [x] Profilbild, banner, text och länk (nedan)
- [x] Ladda upp de 8 nya filmerna och lägg dem i spellistan
- [x] Gör de gamla 8 privata när de nya ligger uppe. Radera dem inte förrän allt fungerar

## Hans: mejl
- [x] `instruments@ijoli.se` till allt som rör maskinerna (tas emot av Cloudflare Email Routing, skickas från Gmail via Resend, nyckel `gmail-smtp-ijoli`). `hej@ijoli.se` är för företaget
- [x] Texterna på YouTube och SoundCloud nämner inte det gamla namnet (Hans, 2026-12-25)
- [x] Den gamla domänen är borttagen ur Cloudflare-Workern och förnyas inte (Hans, 2026-12-25)
- [ ] Byt avsändarnamn och signatur till ijoli instruments

## Hans och Claude tillsammans: Cloudflare, precis före släppet
- [x] Workern heter `ijoli-instruments`
- [x] GitHub-repot byter namn till `ijoli-instruments` (sajtens nerladdningslänkar pekar redan dit, så det måste ske före släppet)
- [x] Kontrollera att `LICENCE_KEY`, GitHub-kopplingen och domänerna finns på den

## Texter att klistra in

**Profil (SoundCloud och YouTube)**

    Machines for dark electronic music.
    Plugins that live in symbiosis. Each one has its own job, and together they sound like one big machine.
    Seven plugins for Mac and Windows: AD-6, SH-812, MDL4, LS-40, KL-27, VO-84 and FX-1.
    https://instruments.ijoli.se

**Under varje film**

    Everything you hear is played by our own plugins.
    https://instruments.ijoli.se

    ijoli instruments

**Signatur**

    ijoli instruments
    Machines for dark electronic music
    instruments.ijoli.se

