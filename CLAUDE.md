# ijoli instruments – alla maskiner i ett repo. Regler för Claude

| Mapp | Maskin |
|---|---|
| `machines/ad-6` | AD-6, trummaskin för mörk techno |
| `machines/sh-812` | SH-812, polyfon synt med sekvenserare |
| `machines/mdl4` | mdl4 (alltid gemener), generativ ambient |
| `machines/ls-40` | LS-40, sample-landskap |
| `machines/kl-27`, `vo-84`, `fx-1` | Slagen metall, filmröst, effektlåda (v0.1, testversioner), bygger på `shared/kit` |
| `shared/` | Allt som delas: `look`, `guide`, `music`, `fonts`, `assets`, `kit` |
| `ci/`, `packaging/` | Byggskript, Install All |

**Läs `machines/<maskin>/CLAUDE.md` innan du ändrar en maskin** (KL-27, VO-84, FX-1: `shared/kit/README.md`).
Repot skapades 2026-12-23 ur ad-6, sh-812, mdl4 och ls-40 (historiken är med, gamla commit-nummer gäller). De gamla repona används inte längre (Hans raderar dem när allt är testat).

## Namnet (Hans, 2026-12-25)
- Vi heter **ijoli instruments**, alltid gemener, på **instruments.ijoli.se**. Hette Falk Instruments till och med 1.0.0 (upptaget varumärke i klass 9).
  Skriv det alltid med gemener. Syncopate på sajten och i filmerna ritar det som versaler, och det är okej (Hans, 2026-12-25). Filmerna följer sajtens typsnitt (`site/brand/video.py`), panelerna har kvar Michroma.
- **INGET får kopplas till det gamla namnet, varken i kod, koder, licenser, sajt eller texter (Hans krav).** Från ver.1.1.0: tillverkarkod `Ijol`, BUNDLE_ID `se.ijoli.instruments.*`, namnrymd `ijoli::`. `ci/check-name.sh` stoppar allt annat.
  Enda undantaget är GitHub-kontots namn i länkar. Projekt gjorda med äldre versioner hittar därför inte maskinerna. Det är medvetet.
- Egna ljud ligger i `ijoli instruments` i Dokument (`shared/brand/Brand.h`). Den gamla mappen används aldrig (Hans, 2026-12-25).
- Licensdelen har ingen koppling till det gamla: prefix `IJOLI-`, `IJOLIA-`, `IJOLIX-`. Kanaler, filmer och mejl: `docs/brand/kanaler.md`.

## Användaren
Hans: tekniskt kunnig men inte utvecklare. Svara på svenska, kort och skumbart (ADHD), komplett lösning direkt, dumpa inte kod.
Kör Ableton på Mac (bytte från Reason 2026-12-22). Kostnadsmedveten. Säg emot om något är en dålig idé. Beskriv UI-ändringar i klartext.

## Hårda regler
1. **Ändra aldrig** tillverkarkod (`Ijol`), pluginkoder, BUNDLE_ID, ValueTree-typer eller parameter-id/områden på en släppt maskin. Då hittar DAW:arna inte gamla projekt.
2. Nya parametrar: standardvärde som inte ändrar ljudet. Nya presets och kit läggs **alltid sist**.
3. Säg aldrig att något är klart förrän testerna och CI (pluginval/auval) är gröna.
4. **All text i produkterna är på engelska.** Inga andras varumärken.
5. Ändras något i `shared/` påverkas alla maskiner: testa alla sju.

## Kostnader (Hans krav)
- Publikt repo = gratis Actions (så är det 2026-12). Privat repo drar minuter, och Mac/Windows kostar flera gånger mer än Linux.
- Bygg och testa i molnmiljön först, se Bygga. Starta CI **en gång per färdig leverans**, aldrig "för säkerhets skull". Misslyckas ett jobb: läs loggen, rätta lokalt.
- Fråga Hans innan något som kostar extra används (betaltjänster, större körningar, många parallella agenter).

## Bygga och testa
`ci/linux.sh <maskin> [-DJUCE_DIR=...]` bygger, kör alla tester och pluginval, precis som CI. `PLUGINVAL=<sökväg>` använder en lokal pluginval. Resultat i `out/<maskin>`.
Paket som behövs: `ninja-build libasound2-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev libxcomposite-dev xvfb`. JUCE 8.0.10.

## CI och release (`.github/workflows/build.yml`)
- Push till main: bara Linux, bara de maskiner som ändrats (`shared/` eller `ci/` ändrat = alla). Bara text: `[skip ci]`.
- **Mac-servrar:** fyra grupper frågas samtidigt (`mac-probe`), maskinerna fördelas på dem som svarade inom tre minuter efter den snabbaste (`ci/pick-mac.sh`). Går ett Mac-jobb ändå i stå: starta om hela körningen, inte bara jobbet, så väljs servrar på nytt.
- **Release:** höj `VERSION` i maskinens CMakeLists.txt, commit som börjar med `Release ad-6: ...` eller `Release ad-6, mdl4: ...`. Taggen blir `ad-6-v1.0.1`. En version som redan är släppt stoppas.
- **Versioner (Hans, 2026-12-25):** alla sju började om på **ver.1.0.0**. Det skrivs "ver.1.0.0" överallt där det syns. Sista siffran = rättning, mittersta = nya funktioner eller ljud,
  första = stor omgörning. Varje maskin räknas för sig. Högre nummer i äldre anteckningar (AD-6 1.5.2, SH-812 2.5.2 osv.) är från före omstarten. Versionen sparas i projekt men läses aldrig.
- Run workflow: valda maskiner på alla system, och release av dem som anges i rutan `release`.
- Varje sådan körning gör också `ijoli-instruments-all-mac` och `-windows` (Install All) av senaste bygget av varje maskin. Byggena sparas i 90 dagar; har något gått ut, kör Run workflow för den maskinen.

## Utseende (godkänt av Hans 2026-12-22)
- Varje maskin är ett eget slitet 70/80-talsmaterial: AD-6 askgrå hammarlack, SH-812 varmgrå pulverlack, mdl4 svartbrun skrynkellack med brungrå Macro-plåt,
  LS-40 krackelerad emalj med skitig svart Master-plåt, KL-27 grön hammarlack med stålplåt, VO-84 oxidröd med svart plåt, FX-1 blågrå med gräddvit plåt. Den påskruvade, "lappade" plåten uppskattas.
- Loggan är två i, det andra upp och ned, som slitet tryck (`python3 tools/logo.py`): `shared/assets/dark` (svartbruna streck: AD-6, LS-40), `light` (smutsvita: övriga), båda med roströda punkter.
  `plain` har smutsvita punkter: VO-84 är själv röd.
- Grund: `shared/look/Hardware.h` (material, rattar, lampor, displayer, `BackgroundCache`, `Clock`).
- Produktnamnet (Michroma) uppe till vänster, ijoli-märket uppe till höger, rubriker graverade inuti modulerna uppe till vänster. Skruvar i hörnen, inga rackfästen.
- Ett enda ljus uppifrån vänster som står still. **Svag glöd bara på det som lyser på riktigt:** displayer, lampor och tända steg.
  Inga neonfärger, inga glansiga gradienter, inga moderna "kort". Inga fläktar, VU-mätare eller rör (Hans: "ser billigt ut").
- Rattar ska ha luft till modulens kant åt båda håll (Hans: "trillar ur").
- Allt som står still ritas en gång i bakgrunden. Under spelning målas bara det som ändras; testerna vaktar det.

## Hjälpsidan
- ijoli-märket uppe till höger ÄR hjälpknappen, utan text. Tooltip och tunn ram vid pekning. Kod: `shared/guide/GuidePanel.h`.
- `shared/guide/together.txt` handlar om hur maskinerna spelar ihop. `guide/guide.txt` och `guide/controls.txt` är maskinens egna.
- Ny parameter = ny rad i `controls.txt`, annars faller testet. Ljudnamn inom {} testas mot presetlistan. Svenska sökord i `tags:`.
- Helt offline. COPY FOR AI kopierar fråga + inställningar + guide till urklipp. Bygg aldrig in en API-nyckel.

## Gemensam musik
- `shared/music/Arrangement.h` (`ijoli::arr`, låtform): parametern heter `arrForm` överallt (Off/Classic/Long break/Hypnotic/Short). Break 32 takter (Short: 16), sista 8 = buildup;
  första takten efter break = drop. Spåret "Sections" (`sectionNote`): en ton per del, C3 intro … B3 outro. **Av som standard** (SECTION MAP, sparas som `sectionMap`): i Ableton hamnar extra spår på maskinerna under.
- `shared/music/Harmony.h` (`ijoli::harm`, ackordföljder): SH-812, mdl4 och LS-40. Nya följder sist.

## Buggjakten 2026-12-23 (släppt med betan 2026-12-23: ad-6 1.4.0, sh-812 2.4.0, mdl4 0.6.0, ls-40 0.4.0, kl-27/vo-84/fx-1 0.2.0)
- Alla sju granskade. Varje rättning har ett test. Fabriksljud och SH-812:s MIDI är oförändrade.
- Hörs i gamla projekt: AD-6 med Humanize (ettan flyttas aldrig före takten, kickar som saknades är tillbaka),
  mdl4/LS-40 (tyst efter outrot i stället för att hoppa upp), FX-1 (chorus med feedback över 80 % självsvänger inte).
- Medvetet lämnat: KL-27 Bow och FX-1 Duck beror något på samplerate, SH-812:s brus likaså (ändring = annat ljud i sparade projekt).
- Pluginval på Linux kan krascha ibland i sin egen händelseslinga (`juce::RunLoop`, FdCallback). Kör om och läs gdb-spåret innan du letar i pluginen.

## Beta och licens (`shared/license/`)
- Betan fungerar till och med **28 feb 2027** (Hans val). Datumet ändras på tre rader överst i `License.h`. Kontrolleras bara när pluginen laddas, aldrig mitt i en låt.
- Efter slutdatumet: projekt öppnas med allt kvar, synten är tyst, FX-1 släpper igenom ljudet orört. Licensen klistras in via hjälpen (LICENCE).
- **Tre datorer per licens (Hans, 2026-12-24).** Aktiveras en gång per dator över internet, sedan offline för alltid. Utan internet: COPY REQUEST + instruments.ijoli.se/license.
  **Amerikansk stavning i allt som syns: license (Hans, 2026-12-24).** Kvar med c, ändra ALDRIG: `/api/licence/*` och JSON-fältet `licence` (utgivna versioner anropar dem), hemligheten `LICENCE_KEY`, filen `Licences.txt` på kundens dator, `LicenceBox`/`licences-1` i wrangler. `/licence` skickar vidare till `/license`.
  Köparen tar själv bort datorer där, högst tre per år. **Månadskontroll (Hans, 2026-12-24):** när en panel öppnas och 30 dagar gått frågar maskinen servern. Bara ett uttryckligt nej (spärrad licens, borttagen dator) låser, och först
  vid nästa laddning. Utan internet eller vid fel på servern händer ingenting: en betalande kund får aldrig låsas ute av oss.
- Namn och e-post står i licensen och visas i maskinen. Servern (`site/licence-server.js`, ett Durable Object per licens) sparar bara datorkod, Mac/Windows och datum.
- Licenser: `python3 tools/licence.py ijoli-license-key.pem new all "Namn" e-post`, och `show|block|unblock|clear ID`. Den gamla sorten ("1|", utan datorgräns) godkänns inte längre.
- **Den hemliga nyckeln finns bara hos Hans** och som hemlighet `LICENCE_KEY` i Cloudflare – aldrig i repot, aldrig i en logg. Byts nyckelparet slutar alla sålda licenser fungera.
- Testa servern: `site/licence.test.mjs` (överst står hur). Maskinerna mot samma server: `IJOLI_LICENCE_SERVER` + `IJOLI_LICENCE_TEXT`, se `shared/license/Tests.h`.
- Ordning vid släpp: `LICENCE_KEY` i Cloudflare, sajten, sedan maskinerna. Utan nyckeln svarar servern "not open yet" och sajten fungerar som vanligt.
- `verifyBeta` i `shared/license/Tests.h` körs i alla sju testprogram. `IJOLI_TEST_DAY=ended` ger skärmdump av hur det ser ut efteråt, `IJOLI_TEST_LICENCE` lägger in en licens.
- Sidan ligger i `site/` (se `site/README.md`). Bara ändringar där startar inga pluginbyggen; Cloudflare lägger ut dem själv.

## Inskrivna värden (`shared/kit/TypedValue.h`)
- Varje parameter som visar en enhet (%, Hz, kHz, ms, L/R) måste också kunna läsa den: `withStringFromValueFunction` och `withValueFromStringFunction` hör alltid ihop. Annars blir "30 %" till 100 % när man skriver i DAW:en.
- `ijoli::typed::verify` i `shared/kit/tests/TypedTests.h` vaktar det i AD-6, SH-812, mdl4 och LS-40. KL-27, VO-84 och FX-1 har samma test i `Shot.cpp`.

## Kvar innan försäljning
1. Hans lyssnar och testar i Ableton.
2. Hans byter repot till privat.
3. Signering: Apple Developer (notarisering) + Windows-kodsignering; riktiga installationsprogram.
4. JUCE-licens för sluten kod (juce.com), varumärkessök (TMview, klass 9).
5. Betatest, ljuddemos, produktsida, butik via merchant of record (Paddle/Lemon Squeezy).
