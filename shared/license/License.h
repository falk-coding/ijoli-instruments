#pragma once
// Betans slutdatum och licensnyckeln – GEMENSAM för alla maskiner.
//
// Betan fungerar till och med lastDay. Efter det öppnas projekt som vanligt med alla inställningar, men synten är tyst
// (FX-1 släpper igenom ljudet orört) tills en licens läggs in. Datumet kontrolleras bara när pluginen laddas, aldrig mitt i en låt.
//
// En licens gäller tre datorer. Den är "IJOLI-" + base64url (text + Ed25519-signatur av texten), texten är "2|all|namn|e-post|id" eller
// "2|ad-6,kl-27|namn|e-post|id". Första gången på en dator frågar pluginen servern (site/licence-server.js) om det finns plats och får
// tillbaka "IJOLIA-" + text "A|id|datorkod", signerad med samma nyckel. Båda sparas i Licences.txt, och sedan behövs inget internet.
// Ungefär en gång i månaden, när en panel öppnas, frågar maskinen om licensen fortfarande gäller (keepChecked). Bara ett uttryckligt nej
// räknas: då tas aktiveringen bort ur filen och nästa laddning är låst. Den som spelar märker inget, och utan svar händer ingenting.
// Datorkoden är en hash av licensens id och datorns id: den säger inget om datorn och är olika för varje licens.
// Utan internet: COPY REQUEST ger "licens.datorkod.system", sidan instruments.ijoli.se/license ger svaret som klistras in med PASTE.
// Den hemliga nyckeln finns ALDRIG i repot (Hans har den). Licenser skapas med tools/licence.py.
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <cstring>
#include <functional>
#include <memory>
#include "monocypher.h"
#include "../brand/Brand.h"

namespace ijoli::license
{
inline const char* const serverAddress = "https://instruments.ijoli.se";
inline constexpr int endYear = 2027, endMonth = 2, endDay = 28;   // sista dagen betan fungerar
inline const char* const lastDay = "28 FEB 2027";
inline const char* const lastDayLong = "28 February 2027";

// Bara för testerna: låtsasklocka, egen fil, egen nyckel, låtsasdator och låtsasserver (eller en riktig på en annan adress).
struct Testing { juce::int64 now = 0; juce::File file; const juce::uint8* key = nullptr; juce::String device, server; std::function<juce::String (juce::String)> post, check; bool unreadable = false; };
inline Testing& testing() { static Testing t; return t; }
inline void useTestClock()   // testerna ska ge samma svar även efter slutdatumet och aldrig läsa en riktig licens
{
    const bool ended = juce::SystemStats::getEnvironmentVariable ("IJOLI_TEST_DAY", {}) == "ended";   // skärmdump av hur det ser ut efteråt
    testing().now = (ended ? juce::Time (2027, 2, 2, 12, 0) : juce::Time (2026, 11, 23, 12, 0)).toMilliseconds();
    testing().file = juce::File::createTempFile (".licence");
    testing().device = "studio";
    testing().post = testing().check = [] (juce::String) { return juce::String(); };   // aldrig nätet
    if (const auto l = juce::SystemStats::getEnvironmentVariable ("IJOLI_TEST_LICENCE", {}); l.isNotEmpty()) testing().file.replaceWithText (l);   // skärmdump med licens
}

inline juce::File file()
{
    if (testing().file != juce::File()) return testing().file;
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    dir = dir.getChildFile ("Application Support");
   #endif
    return dir.getChildFile (brand::name).getChildFile ("Licences.txt");
}

// Läser licensfilen. false = den finns men går inte att läsa just nu (på Windows kan t.ex. ett antivirus hålla den en stund).
// Då får ingen skriva om den: det skulle radera licensen.
inline bool readFile (juce::StringArray& lines)
{
    const auto f = file();
    for (int i = 0; i < 5; ++i)
    {
        if (i > 0) juce::Thread::sleep (20);
        if (! f.existsAsFile()) return true;
        if (testing().unreadable) continue;
        juce::FileInputStream in (f);
        if (in.failedToOpen()) continue;
        lines.addLines (in.readEntireStreamAsString());
        return in.getStatus().wasOk();
    }
    return false;
}

// Det som klistras in kan ha radbrytningar, osynliga tecken och annan text runt om. Ger kandidaterna att prova, den troligaste först.
inline juce::StringArray candidates (const juce::String& prefix, const juce::String& text)
{
    static const juce::String ok ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_");
    juce::StringArray c;
    // Prefixet kan stå tidigare i mejlet också (t.ex. en länk till ijoli-instruments), därför provas flera ställen.
    for (int at = text.indexOfIgnoreCase (prefix), tries = 0; at >= 0 && tries < 8; at = text.indexOfIgnoreCase (at + 1, prefix), ++tries)
    {
        const auto rest = text.substring (at, at + 4000);
        c.addIfNotAlreadyThere (rest.retainCharacters (ok));                                                  // allt från IJOLI- till slutet
        auto lines = juce::StringArray::fromLines (rest);
        for (int n = 1; n <= juce::jmin (12, lines.size()); ++n) c.addIfNotAlreadyThere (lines.joinIntoString ("", 0, n).retainCharacters (ok));   // text efteråt på egna rader
        c.addIfNotAlreadyThere (rest.initialSectionContainingOnly (ok));                                      // text efteråt på samma rad
    }
    return c;
}

// SHA-512 (FIPS 180-4), behövs för Ed25519.
inline void sha512 (const juce::uint8* data, size_t size, juce::uint8 out[64])
{
    using u64 = juce::uint64;
    static constexpr u64 K[80] {
        0x428a2f98d728ae22ull, 0x7137449123ef65cdull, 0xb5c0fbcfec4d3b2full, 0xe9b5dba58189dbbcull, 0x3956c25bf348b538ull,
        0x59f111f1b605d019ull, 0x923f82a4af194f9bull, 0xab1c5ed5da6d8118ull, 0xd807aa98a3030242ull, 0x12835b0145706fbeull,
        0x243185be4ee4b28cull, 0x550c7dc3d5ffb4e2ull, 0x72be5d74f27b896full, 0x80deb1fe3b1696b1ull, 0x9bdc06a725c71235ull,
        0xc19bf174cf692694ull, 0xe49b69c19ef14ad2ull, 0xefbe4786384f25e3ull, 0x0fc19dc68b8cd5b5ull, 0x240ca1cc77ac9c65ull,
        0x2de92c6f592b0275ull, 0x4a7484aa6ea6e483ull, 0x5cb0a9dcbd41fbd4ull, 0x76f988da831153b5ull, 0x983e5152ee66dfabull,
        0xa831c66d2db43210ull, 0xb00327c898fb213full, 0xbf597fc7beef0ee4ull, 0xc6e00bf33da88fc2ull, 0xd5a79147930aa725ull,
        0x06ca6351e003826full, 0x142929670a0e6e70ull, 0x27b70a8546d22ffcull, 0x2e1b21385c26c926ull, 0x4d2c6dfc5ac42aedull,
        0x53380d139d95b3dfull, 0x650a73548baf63deull, 0x766a0abb3c77b2a8ull, 0x81c2c92e47edaee6ull, 0x92722c851482353bull,
        0xa2bfe8a14cf10364ull, 0xa81a664bbc423001ull, 0xc24b8b70d0f89791ull, 0xc76c51a30654be30ull, 0xd192e819d6ef5218ull,
        0xd69906245565a910ull, 0xf40e35855771202aull, 0x106aa07032bbd1b8ull, 0x19a4c116b8d2d0c8ull, 0x1e376c085141ab53ull,
        0x2748774cdf8eeb99ull, 0x34b0bcb5e19b48a8ull, 0x391c0cb3c5c95a63ull, 0x4ed8aa4ae3418acbull, 0x5b9cca4f7763e373ull,
        0x682e6ff3d6b2b8a3ull, 0x748f82ee5defb2fcull, 0x78a5636f43172f60ull, 0x84c87814a1f0ab72ull, 0x8cc702081a6439ecull,
        0x90befffa23631e28ull, 0xa4506cebde82bde9ull, 0xbef9a3f7b2c67915ull, 0xc67178f2e372532bull, 0xca273eceea26619cull,
        0xd186b8c721c0c207ull, 0xeada7dd6cde0eb1eull, 0xf57d4f7fee6ed178ull, 0x06f067aa72176fbaull, 0x0a637dc5a2c898a6ull,
        0x113f9804bef90daeull, 0x1b710b35131c471bull, 0x28db77f523047d84ull, 0x32caab7b40c72493ull, 0x3c9ebe0a15c9bebcull,
        0x431d67c49c100d4cull, 0x4cc5d4becb3e42b6ull, 0x597f299cfc657e2aull, 0x5fcb6fab3ad6faecull, 0x6c44198c4a475817ull,
    };
    u64 h[8] { 0x6a09e667f3bcc908ull, 0xbb67ae8584caa73bull, 0x3c6ef372fe94f82bull, 0xa54ff53a5f1d36f1ull, 0x510e527fade682d1ull, 0x9b05688c2b3e6c1full, 0x1f83d9abfb41bd6bull, 0x5be0cd19137e2179ull };
    std::vector<juce::uint8> m (data, data + size);
    m.push_back (0x80);
    while (m.size() % 128 != 112) m.push_back (0);
    m.insert (m.end(), 8, (juce::uint8) 0);   // längden är 128 bitar, övre halvan alltid noll
    for (int i = 7; i >= 0; --i) m.push_back ((juce::uint8) (((u64) size * 8) >> (i * 8)));
    const auto rot = [] (u64 x, int n) { return (x >> n) | (x << (64 - n)); };
    for (size_t at = 0; at < m.size(); at += 128)
    {
        u64 w[80];
        for (size_t i = 0; i < 16; ++i) { w[i] = 0; for (size_t j = 0; j < 8; ++j) w[i] = (w[i] << 8) | m[at + i * 8 + j]; }
        for (size_t i = 16; i < 80; ++i)
            w[i] = w[i - 16] + w[i - 7] + (rot (w[i - 15], 1) ^ rot (w[i - 15], 8) ^ (w[i - 15] >> 7)) + (rot (w[i - 2], 19) ^ rot (w[i - 2], 61) ^ (w[i - 2] >> 6));
        u64 v[8]; std::memcpy (v, h, sizeof (v));
        for (size_t i = 0; i < 80; ++i)
        {
            const u64 a = v[7] + (rot (v[4], 14) ^ rot (v[4], 18) ^ rot (v[4], 41)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
            const u64 b = (rot (v[0], 28) ^ rot (v[0], 34) ^ rot (v[0], 39)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
            for (size_t j = 7; j > 0; --j) v[j] = v[j - 1];
            v[4] += a; v[0] = a + b;
        }
        for (size_t i = 0; i < 8; ++i) h[i] += v[i];
    }
    for (size_t i = 0; i < 64; ++i) out[i] = (juce::uint8) (h[i / 8] >> (56 - 8 * (i % 8)));
}

// Kontrollerar signaturen och ger delarna i texten, eller en tom lista.
inline juce::StringArray unsealOne (const juce::String& prefix, const juce::String& text)
{
    static constexpr juce::uint8 real[32] { 0xd9,0xf4,0x97,0x31,0x3f,0x2c,0xb8,0x8a,0x37,0x81,0xaf,0x46,0x48,0xf8,0xe6,0xdd,0x14,0xe3,0xc9,0x91,0x0e,0x27,0x2f,0xad,0x93,0x00,0x8a,0x18,0x19,0xe2,0x18,0xe6, };
    const auto* key = testing().key != nullptr ? testing().key : real;
    auto s = text;
    if (s.length() > 2000 || ! s.startsWithIgnoreCase (prefix)) return {};
    s = s.substring (prefix.length()).replaceCharacters ("-_", "+/");
    while (s.length() % 4 != 0) s << "=";
    juce::MemoryOutputStream bytes;
    if (! juce::Base64::convertFromBase64 (bytes, s) || bytes.getDataSize() < 70) return {};
    const auto* d = static_cast<const juce::uint8*> (bytes.getData());
    const size_t n = bytes.getDataSize() - 64;
    const auto* sig = d + n;
    std::vector<juce::uint8> m (sig, sig + 32);
    m.insert (m.end(), key, key + 32);
    m.insert (m.end(), d, d + n);
    juce::uint8 hash[64], reduced[32];
    sha512 (m.data(), m.size(), hash);
    crypto_eddsa_reduce (reduced, hash);
    if (crypto_eddsa_check_equation (sig, key, reduced) != 0) return {};
    return juce::StringArray::fromTokens (juce::String::fromUTF8 (reinterpret_cast<const char*> (d), (int) n), "|", "");
}

// Som ovan, för inklistrad text. clean får den rena licensen utan det som stod runt om.
inline juce::StringArray unseal (const juce::String& prefix, const juce::String& text, juce::String* clean = nullptr)
{
    for (const auto& c : candidates (prefix, text))
        if (auto f = unsealOne (prefix, c); ! f.isEmpty()) { if (clean != nullptr) *clean = c; return f; }
    return {};
}

struct Licence { juce::StringArray products; juce::String name, email, id, text; bool valid() const { return id.isNotEmpty(); } };

inline Licence read (const juce::String& text)
{
    juce::String clean;
    const auto f = unseal ("IJOLI-", text, &clean);
    if (f.size() != 5 || f[0] != "2") return {};
    return { juce::StringArray::fromTokens (f[1], ",", ""), f[2], f[3], f[4], clean };
}

// Den här datorns kod för en viss licens.
inline juce::String computerCode (const juce::String& licenceId)
{
    static const juce::String own = [] { const auto s = juce::SystemStats::getUniqueDeviceID(); return s.isNotEmpty() ? s : "name:" + juce::SystemStats::getComputerName(); }();
    const auto s = "ijoli|" + licenceId + "|" + (testing().device.isNotEmpty() ? testing().device : own);
    juce::uint8 h[64];
    sha512 (reinterpret_cast<const juce::uint8*> (s.toRawUTF8()), s.getNumBytesAsUTF8(), h);
    return juce::String::toHexString (h, 16, 0);
}
inline const char* systemName()
{
   #if JUCE_MAC
    return "Mac";
   #elif JUCE_WINDOWS
    return "Windows";
   #else
    return "Linux";
   #endif
}

// En fråga till servern i en egen tråd, så att DAW:en aldrig står still. Avbryts om pluginen tas bort under tiden.
class Question : private juce::Thread
{
public:
    Question (const juce::String& path, const juce::String& json) : juce::Thread ("ijoli license"), body (json), fake (path == "check" ? testing().check : testing().post),
        address ((testing().server.isNotEmpty() ? testing().server : juce::String (serverAddress)) + "/api/licence/" + path) { startThread(); }
    ~Question() override
    {
        signalThreadShouldExit();
        { const juce::ScopedLock sl (lock); if (stream != nullptr) stream->cancel(); }
        stopThread (15000);
    }
    bool finished() const noexcept { return done.load (std::memory_order_acquire); }
    const juce::String& answer() const noexcept { return reply; }   // först när finished() är sant

private:
    void run() override
    {
        if (fake) reply = fake (body);
        else
        {
            {
                const juce::ScopedLock sl (lock);
                stream = std::make_unique<juce::WebInputStream> (juce::URL (address).withPOSTData (body), true);
                stream->withExtraHeaders ("Content-Type: application/json").withConnectionTimeout (10000);
            }
            juce::MemoryBlock data;
            if (! threadShouldExit() && stream->connect (nullptr) && ! threadShouldExit()) stream->readIntoMemoryBlock (data, 8192);
            reply = data.toString();
            const juce::ScopedLock sl (lock);
            stream.reset();
        }
        done.store (true, std::memory_order_release);
    }
    juce::CriticalSection lock;
    std::unique_ptr<juce::WebInputStream> stream;
    const juce::String body;
    const std::function<juce::String (juce::String)> fake;
    const juce::String address;
    juce::String reply;
    std::atomic<bool> done { false };
};

// En per plugininstans. locked() får läsas från ljudtråden, resten hör till panelen.
class Gate : private juce::Timer
{
public:
    explicit Gate (const char* productName) : product (juce::String (productName).toLowerCase())
    {
        refresh();
        const auto now = testing().now != 0 ? testing().now : juce::Time::currentTimeMillis();
        ended = now >= juce::Time (endYear, endMonth - 1, endDay, 0, 0).toMilliseconds() + 24 * 3600 * (juce::int64) 1000;
        if (locked()) startTimer (2000);
    }
    ~Gate() override { stopTimer(); }
    // En låst maskin ser själv när licensen har lagts in i en annan, även om dess panel aldrig öppnas. Annars står resten av låten tyst.
    void follow()
    {
        if (locked() && question == nullptr)
            if (const auto t = file().getLastModificationTime(); t != seenFile) { seenFile = t; refresh(); }
        if (! locked()) stopTimer();
    }
    bool locked() const noexcept { return ended && ! licensed.load (std::memory_order_relaxed); }
    bool isLicensed() const noexcept { return licensed.load(); }
    bool betaEnded() const noexcept { return ended; }
    bool isWaiting() const noexcept { return ! licensed.load() && mine.valid(); }   // licensen finns, men datorn är inte aktiverad
    bool isAsking() const noexcept { return question != nullptr; }
    juce::String owner() const { return mine.email.isEmpty() ? mine.name : mine.name + " (" + mine.email + ")"; }
    juce::String shortCode() const { return mine.valid() ? computerCode (mine.id).substring (0, 4).toUpperCase() : juce::String(); }
    juce::String request() const { return mine.valid() ? mine.text + "." + computerCode (mine.id) + "." + systemName() : juce::String(); }

    // Läs filen igen: licensen kan ha lagts in i en annan av maskinerna.
    bool refresh()
    {
        if (licensed.load()) return true;
        juce::StringArray lines;
        readFile (lines);
        for (const auto& l : lines)
            if (const auto found = read (l); found.valid() && covers (found))
            {
                if (question == nullptr) mine = found;                          // den senaste gäller
                for (const auto& a : lines) if (opens (a, found)) { mine = found; licensed = true; return true; }
            }
        return false;
    }

    // Licens eller svar från sidan. Tomt svar = upplåst. Annars texten som visas.
    juce::String enter (const juce::String& text)
    {
        if (text.trim().isEmpty()) return "Copy your license first, then press PASTE.";
        if (text.containsIgnoreCase ("IJOLIA-"))
        {
            refresh();
            if (licensed.load()) return {};
            if (! mine.valid()) return "Paste your license first, then the answer.";
            return opens (text, mine) ? unlock (text) : juce::String ("This answer is for another computer, or not complete. Copy all of it.");
        }
        const auto l = read (text);
        if (! l.valid()) return "This is not a complete license. Copy all of it, from IJOLI- to the last character.";
        if (! covers (l)) return "This license is for " + l.products.joinIntoString (", ").toUpperCase() + ", not for " + product.toUpperCase() + ".";
        question.reset();
        mine = l;
        save (l.text);
        if (refresh()) return {};
        mine = l;
        return activate();
    }

    // Fråga servern om den här datorn får plats. Svaret hämtas med poll().
    juce::String activate()
    {
        if (! isWaiting()) return {};
        question = std::make_unique<Question> ("activate", facts());
        return "Activating this computer ...";
    }

    // Har servern svarat? Då är message texten som visas (tom = upplåst).
    bool poll (juce::String& message)
    {
        if (question == nullptr || ! question->finished()) return false;
        const auto a = juce::JSON::parse (question->answer());
        question.reset();
        const auto text = a["activation"].toString();
        if (opens (text, mine))                          message = unlock (text);
        else if (a["message"].toString().isNotEmpty())   message = a["message"].toString().substring (0, 300);
        else message = "No answer from instruments.ijoli.se. Check the internet and press ACTIVATE again. No internet on this computer? Press COPY REQUEST and paste it at instruments.ijoli.se/license on another one.";
        return true;
    }

    // Månadskontrollen. Anropas ofta av panelen, gör nästan alltid ingenting.
    void keepChecked()
    {
        static constexpr juce::int64 day = 24 * 3600;
        if (checking != nullptr)
        {
            if (! checking->finished()) return;
            const auto active = juce::JSON::parse (checking->answer())["active"];
            checking.reset();
            if (! active.isBool()) return;                 // inget svar: nytt försök tidigast i morgon
            if ((bool) active) setNextCheck (30 * day); else forget();
            return;
        }
        if (asked || ! licensed.load()) return;
        asked = true;                                      // högst en gång per öppnad instans
        juce::StringArray lines; if (! readFile (lines)) return;
        for (const auto& l : lines)
            if (l.startsWith (checkMark())) { const auto left = l.fromLastOccurrenceOf (" ", false, false).getLargeIntValue() - seconds(); if (left > 0 && left <= 31 * day) return; }
        setNextCheck (day);
        checking = std::make_unique<Question> ("check", facts());
    }
    bool isChecking() const noexcept { return checking != nullptr; }

    // Raden under produktnamnet på panelen: det vanliga, eller betan och dess slutdatum.
    juce::String tagline (const juce::String& normal) const
    {
        if (isLicensed()) return normal;
        return juce::String (ended ? "BETA ENDED " : "BETA UNTIL ") + lastDay;
    }

private:
    void timerCallback() override { follow(); }
    bool covers (const Licence& l) const { return l.products.contains ("all") || l.products.contains (product); }
    static bool opens (const juce::String& answer, const Licence& l)
    {
        const auto f = unseal ("IJOLIA-", answer);
        return l.valid() && f.size() == 3 && f[0] == "A" && f[1] == l.id && f[2] == computerCode (l.id);
    }
    static bool save (const juce::String& text)
    {
        juce::StringArray lines;
        if (! readFile (lines)) return false;
        lines.removeEmptyStrings();
        if (lines.contains (text)) return true;
        lines.add (text);
        return file().getParentDirectory().createDirectory().wasOk() && file().replaceWithText (lines.joinIntoString ("\n") + "\n");
    }
    juce::String facts() const
    {
        auto* o = new juce::DynamicObject();
        const juce::var json (o);
        o->setProperty ("licence", mine.text);
        o->setProperty ("code", computerCode (mine.id));
        o->setProperty ("system", systemName());
        return juce::JSON::toString (json, true);
    }
    static juce::int64 seconds() { return (testing().now != 0 ? testing().now : juce::Time::currentTimeMillis()) / 1000; }
    juce::String checkMark() const { return "CHECK " + mine.id + " "; }
    // Skriver om filen utan vissa rader.
    static void rewrite (const std::function<bool (const juce::String&)>& drop, const juce::String& add)
    {
        juce::StringArray lines, keep;
        if (! readFile (lines) || lines.isEmpty()) return;
        for (const auto& l : lines) if (l.trim().isNotEmpty() && ! drop (l)) keep.add (l);
        if (add.isNotEmpty()) keep.add (add);
        file().replaceWithText (keep.joinIntoString ("\n") + "\n");
    }
    void setNextCheck (juce::int64 fromNow) const { rewrite ([this] (const juce::String& l) { return l.startsWith (checkMark()); }, checkMark() + juce::String (seconds() + fromNow)); }
    void forget() const { rewrite ([this] (const juce::String& l) { return l.startsWith (checkMark()) || opens (l, mine); }, {}); }
    juce::String unlock (const juce::String& answer)
    {
        juce::String clean; unseal ("IJOLIA-", answer, &clean);
        const bool saved = save (mine.text) && save (clean);
        if (saved) setNextCheck (30 * 24 * 3600);
        licensed = true;
        return saved ? juce::String() : juce::String ("Unlocked for now, but the license could not be saved: ") + file().getFullPathName();
    }
    juce::String product;
    juce::Time seenFile;
    Licence mine;
    bool ended = false;
    std::atomic<bool> licensed { false };
    bool asked = false;
    std::unique_ptr<Question> question, checking;
};

// Överst i processBlock: tömmer ljud och MIDI på vägen ut när betan är slut.
struct Silence
{
    const Gate& gate; juce::AudioBuffer<float>& audio; juce::MidiBuffer& midi;
    ~Silence() { if (gate.locked()) { audio.clear(); midi.clear(); } }
};
} // namespace ijoli::license
