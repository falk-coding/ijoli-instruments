# Namnbyte till ijoli instruments: plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Allt en användare ser heter ijoli instruments och bor på instruments.ijoli.se, utan att gamla projekt, egna ljud, licenser eller utgivna versioner slutar fungera.

**Architecture:** Synliga namnet, adressen och mappvalet samlas i en ny fil, `shared/brand/Brand.h`. Interna identiteter ligger kvar som Falk. Samma Cloudflare-Worker svarar på både nya och gamla domänen, så licensdatan flyttas aldrig.

**Tech Stack:** JUCE 8.0.10 / C++, CMake, bash, Python, Cloudflare Workers.

**Spec:** Samtalet med Hans 2026-12-25. Besluten står under Global Constraints.

## Ändrat 2026-12-25: licensdelen helt utan koppling till det gamla

Hans: inga licenser används än. Det här gäller före allt annat nedan:
- Prefixen är `IJOLI-`, `IJOLIA-`, `IJOLIX-`, datorkoden börjar på `ijoli|` och licensfilen ligger alltid i mappen `ijoli instruments`.
- Licensservern finns bara på instruments.ijoli.se. Gamla domänen skickar sidor vidare och ber 1.0.0 att uppdatera. Den behöver inte förnyas i all framtid, ett år räcker.
- Workern heter `ijoli-instruments`. Namnet i `site/wrangler.jsonc` och i Cloudflare måste vara samma, så det byts tillsammans med Hans **precis före** släppet. `LICENCE_KEY` och domänerna måste finnas på den.
- Nyckelparet behålls. Tillverkarkod och BUNDLE_ID är fortfarande Falk, det gäller projekten och inte licenserna.

## Global Constraints

- Namnet skrivs **ijoli instruments**, alltid gemener. Adress: `https://instruments.ijoli.se`.
- **Ändras ALDRIG:** `PLUGIN_MANUFACTURER_CODE Falk`, pluginkoder, `BUNDLE_ID com.falkinstruments.*`, ValueTree-typer, parameter-id, presetnamn (även "Falk Lead").
- **Ändras inte (syns inte för kunden eller ger bara risk):** C++-namnrymden `falk::`, `FALK_*`-variabler, `falk_*` i CMake, licensprefixen `FALK-`/`FALKA-`/`FALKX-`, `"falk|"` i datorkoden, `/api/licence/*`, `LicenceBox`, `licences-1`.
- Workern behåller namnet `falkinstruments` i `wrangler.jsonc`. Ett nytt namn ger en ny Worker med tom licensdatabas.
- `falkinstruments.com` behålls och förnyas. Version 1.0.0 och äldre anropar den. `/api/*` där får aldrig skickas vidare: ett POST-anrop kan bli GET på vägen.
- All text i produkterna på engelska. Inga nya parametrar, inget ändrat ljud.
- Alla sju maskiner släpps som **ver.1.0.1**, i en enda CI-körning.

## Review Focus

1. Gamla mappen "Falk Instruments" finns: egna kit och presets ska synas direkt (test i uppgift 1).
2. Både gammal och ny mapp finns: den nya vinner, inget raderas eller flyttas (uppgift 1).
3. Licens aktiverad i 1.0.0: 1.0.1 är upplåst utan ny aktivering (uppgift 1).
4. Projekt sparat med 1.0.0: öppnas med samma plugin och samma inställningar (uppgift 3 och 6).
5. Version 1.0.0 aktiverar mot gamla domänen efter flytten: fungerar som förut (uppgift 5).

## Uppgift 0: Hans, innan något byggs

- [x] "ijoli" kontrollerat 2026-12-25: inga träffar hos PRV, ingen relevant hos EUIPO. TMview avvisar automatiska sökningar. Låt ett ombud titta på OJOLI, JOLIV och jolin före försäljning.
- [ ] Bekräfta att `ijoli.se` ligger i samma Cloudflare-konto som Workern `falkinstruments`.
- [ ] Cloudflare: Workers, `falkinstruments`, Settings, Domains & Routes, Add, Custom domain: `instruments.ijoli.se`. Låt de gamla domänerna ligga kvar.
- [ ] Klart när `https://instruments.ijoli.se` visar dagens sajt.

---

### Task 1: Gemensamt namn och mappar

**Files:**
- Create: `shared/brand/Brand.h`, `shared/brand/BrandTests.h`
- Modify: `shared/license/License.h` (`serverAddress`, filen `Licences.txt`, meddelandet om falkinstruments.com), `shared/license/Tests.h`
- Modify: `machines/ad-6/Source/PluginProcessor.cpp:508`, `machines/sh-812/Source/PluginProcessor.cpp:607`, `machines/ls-40/Source/plugin/PluginProcessor.cpp:186`, `machines/mdl4/Source/plugin/PluginProcessor.cpp:186`, `shared/kit/Machine.cpp:177`

**Interfaces (Produces), namespace `falk::brand`:**
- `inline const char* const name = "ijoli instruments";`
- `inline const char* const site = "instruments.ijoli.se";`
- `juce::File dataFolder (const juce::File& parent)`
- `juce::StringArray verify()` (i `BrandTests.h`, tom lista = godkänt)

- [ ] **Step 1: Skriv testet.** `verify()` använder en egen tillfällig mapp `p` och kontrollerar:

| Finns i `p` | `dataFolder (p)` ska ge |
|---|---|
| ingenting | `p/ijoli instruments` (skapas inte av anropet) |
| `Falk Instruments` | `p/Falk Instruments` |
| `ijoli instruments` | `p/ijoli instruments` |
| båda | `p/ijoli instruments`, och den gamla finns kvar orörd |

  Anropa `verify()` från `verifyBeta` i `shared/license/Tests.h`, som redan körs i alla sju testprogram.
- [ ] **Step 2:** Kör `ci/linux.sh kl-27`. Förväntat: byggfel, `dataFolder` saknas.
- [ ] **Step 3:** Implementera enligt tabellen. Ingen fil flyttas eller kopieras.
- [ ] **Step 4:** Byt de fem mappställena till `dataFolder (<Documents>).getChildFile (<maskin>)...`. Byt licensfilen till `dataFolder (<Application Support>).getChildFile ("Licences.txt")`. Sätt `serverAddress = "https://instruments.ijoli.se"`.
- [ ] **Step 5:** Kör `ci/linux.sh` för alla sju. Förväntat: gröna, även licenstesterna med befintliga `FALK-`-licenser.
- [ ] **Step 6:** Commit: `Brand: one place for name, address and folders [skip ci]`

### Task 2: Loggan i panelerna

**Beslut (Hans, 2026-12-25):** variant B, två tjocka i där det andra är upp och ned, som slitet tryck: smutsvita streck och roströda punkter. VO-84 är själv röd och får smutsvita punkter.

**Files:**
- Create: `shared/assets/ijoli-mark.svg`, `tools/logo.py`, `shared/assets/plain/logo_mark.png`
- Modify: `shared/assets/dark/logo_mark.png`, `shared/assets/light/logo_mark.png`

**Interfaces:** Bilderna behåller måtten 129 x 144 med märket i mitten, så ingen ritkod ändras.

- [x] **Step 1:** `python3 tools/logo.py` ritar bilderna.
- [ ] **Step 2:** Bygg och ta skärmdump av alla sju. Kontrollera att loggan ryms i knappens ram, inte krockar med presetnamnet och går att läsa i 100 % storlek.
- [ ] **Step 3: Hans godkänner bilderna.** Skicka alla sju. Fortsätt inte utan svar.
- [ ] **Step 4:** Commit: `Panels: ijoli logo [skip ci]`

### Task 3: Namnet i pluginen, hjälpen och installationen

**Files:**
- Create: `ci/check-name.sh`
- Modify: `ci/linux.sh` (anropar kontrollen först)
- Modify: `COMPANY_NAME` i `machines/{ad-6,sh-812,mdl4,ls-40}/CMakeLists.txt` och `shared/kit/kit.cmake:31`
- Modify: `machines/ad-6/Source/PluginEditor.cpp:1457`, `machines/sh-812/Source/PluginEditor.cpp:538`, `shared/guide/GuidePanel.h`, `shared/guide/together.txt`, `machines/*/guide/guide.txt`
- Modify: `machines/*/packaging/**`, `packaging/*`, `machines/*/README.md`, `machines/sh-812/docs/*.md`, `machines/sh-812/tools/make_manual.sh`

- [ ] **Step 1: Skriv kontrollen.** `ci/check-name.sh` söker `Falk Instruments`, `falkinstruments.com`, `Falk logo` och `Falk-loggan`, oavsett versaler, i `machines shared packaging`. Tillåtet är bara `com.falkinstruments.` och det gamla mappnamnet i `shared/brand/`. Träff = skriv raden och avsluta med 1.
- [ ] **Step 2:** Kör den. Förväntat: faller, med rader ur alla sju maskiner.
- [ ] **Step 3:** Byt texterna: `Falk Instruments` till `ijoli instruments`, `the Falk logo` till `the ijoli logo`, `falkinstruments.com/license` till `instruments.ijoli.se/license`. I C++ används `falk::brand::name` och `falk::brand::site`.
- [ ] **Step 4:** Mapptexten i `machines/sh-812/packaging/mac/INSTALL.txt:28` blir: `Documents/ijoli instruments/SH-812/Presets (or Documents/Falk Instruments if you used an earlier version)`.
- [ ] **Step 5:** Kör `ci/check-name.sh` (tyst, kod 0) och `ci/linux.sh` för alla sju (gröna, pluginval också).
- [ ] **Step 6: Identiteten.** Bygg varje maskin från taggen `<maskin>-v1.0.0` och från grenen. Jämför VST3-klassernas ID, till exempel ur `moduleinfo.json`. **Alla ska vara identiska. En skillnad stoppar släppet.** Leverantörsnamnet ska vara det som skiljer.
- [ ] **Step 7:** Commit: `ijoli instruments: name in plugins, help and installers [skip ci]`

### Task 4: Sajten

**Files:**
- Modify: `site/tpl.html`, `site/gen.py`, `site/manuals.py`, `site/licence.py`, `site/licence-server.js` (meddelandet på rad 94), `site/pdf.js`, `site/brand/*`, `site/README.md`, `tools/licence.py:15`
- Regenerate: `site/public/**`, även panelbilder, omslag, delningsbild, ikoner och PDF:er (de visar gamla loggan)

- [ ] **Step 1:** Byt namn, logga och adress. Canonical och `og:image` ska peka på `https://instruments.ijoli.se/`. Behåll nedladdningslänkarna till `falk-coding/falk-instruments`.
- [ ] **Step 2:** Kör `python3 gen.py && node pdf.js`, `node share.js` och omslagen enligt `site/README.md`. Versionsnumren i `gen.py` sätts till 1.0.1.
- [ ] **Step 3:** `grep -rniE 'falk instruments|falkinstruments\.com|falk logo' site/public` ger inga träffar.
- [ ] **Step 4:** Titta på start, manualer och licenssidan i mobil- och datorbredd.
- [ ] **Step 5:** Commit: `Site: ijoli instruments`. Publicera först i uppgift 6.

### Task 5: Gamla domänen skickar vidare

**Files:**
- Modify: `site/worker.js`, `site/wrangler.jsonc` (`run_worker_first: true`)
- Create: `site/redirect.test.mjs`

**Interfaces (Produces):** `export function moved (request)` i `site/redirect.js` ger ett `Response` eller `null`.

- [ ] **Step 1: Skriv testet:**

| Anrop | Resultat |
|---|---|
| GET `https://falkinstruments.com/manuals/ad-6/?a=1` | 301 till `https://instruments.ijoli.se/manuals/ad-6/?a=1` |
| GET `https://www.falkinstruments.com/` | 301 till `https://instruments.ijoli.se/` |
| GET `https://falkinstruments.com/licence` | 301 till `https://instruments.ijoli.se/licence` |
| POST `https://falkinstruments.com/api/licence/activate` | `null` (besvaras på plats) |
| allt på `instruments.ijoli.se` | `null` |

- [ ] **Step 2:** Kör `node redirect.test.mjs`. Förväntat: faller, `moved` saknas.
- [ ] **Step 3:** Implementera, och anropa `moved` först i `worker.js`.
- [ ] **Step 4:** Kör `redirect.test.mjs` och `licence.test.mjs` (instruktion överst i filen). Förväntat: alla `ok`, även ljudfilernas delhämtning.
- [ ] **Step 5:** Commit: `Site: old address redirects, licence server stays on both`

### Task 6: Släpp

- [ ] **Step 1:** Höj `VERSION` till 1.0.1 i alla sju. Uppdatera `CLAUDE.md`: namn, adress, regel 1 ("koderna heter Falk för alltid"), mappregeln och att falkinstruments.com måste förnyas.
- [ ] **Step 2: Hans säger ja till släppet.** Pusha sedan till main med `Release all: ijoli instruments`. Det bygger allt och publicerar sajten.
- [ ] **Step 3:** CI grön: pluginval, auval och sju releaser.
- [ ] **Step 4:** Kontrollera skarpt: nya sajten svarar, gamla startsidan ger 301, och `/api/licence/check` med skräptext ger samma svar på båda domänerna.
- [ ] **Step 5: Hans testar i Ableton:**
  1. Öppna ett projekt sparat med 1.0.0. Alla maskiner ska laddas med rätt ljud.
  2. Kontrollera att egna kit och presets syns.
  3. Kontrollera att maskinerna ligger under "ijoli instruments" i Plug-Ins.

**Om något går fel:** 1.0.0 ligger kvar som release och kan installeras ovanpå. Inga filer har flyttats.

### Task 7: Runt omkring

- [ ] **Claude:** i repot `falk-coding/ijoli`, byt "Falk Instruments" i menyn och på `/projekt/` till "ijoli instruments", med länk till `https://instruments.ijoli.se`.
- [ ] SoundCloud, YouTube, banner, omslag, filmer och mejl: se `docs/brand/kanaler.md`.
- [ ] **Hans:** slå på automatisk förnyelse för `falkinstruments.com`.
- [ ] **Hans, valfritt:** byt namn på mappen `Documents/Falk Instruments` till `ijoli instruments`. Maskinerna hittar den direkt.
- [ ] **Senare:** GitHub-repots namn. Det syns bara i nedladdningslänkarna, som ändå måste flyttas när repot blir privat.
