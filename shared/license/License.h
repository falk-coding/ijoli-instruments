#pragma once
// Betans slutdatum och licensnyckeln – GEMENSAM för alla maskiner.
//
// Betan fungerar till och med lastDay. Efter det öppnas projekt som vanligt med alla inställningar, men synten är tyst
// (FX-1 släpper igenom ljudet orört) tills en licens läggs in. Datumet kontrolleras bara när pluginen laddas, aldrig mitt i en låt.
// Allt sker på datorn, inget skickas. En licens är "FALK-" + base64url (text + Ed25519-signatur av texten), texten är
// "1|all|namn|nummer" eller "1|ad-6,kl-27|namn|nummer". Den hemliga nyckeln finns ALDRIG i repot (Hans har den). Skapas med tools/licence.py.
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <cstring>
#include "monocypher.h"

namespace falk::license
{
inline constexpr int endYear = 2027, endMonth = 2, endDay = 28;   // sista dagen betan fungerar
inline const char* const lastDay = "28 FEB 2027";
inline const char* const lastDayLong = "28 February 2027";

// Bara för testerna: låtsasklocka, egen fil och egen nyckel.
struct Testing { juce::int64 now = 0; juce::File file; const juce::uint8* key = nullptr; };
inline Testing& testing() { static Testing t; return t; }
inline void useTestClock()   // testerna ska ge samma svar även efter slutdatumet och aldrig läsa en riktig licens
{
    const bool ended = juce::SystemStats::getEnvironmentVariable ("FALK_TEST_DAY", {}) == "ended";   // skärmdump av hur det ser ut efteråt
    testing().now = (ended ? juce::Time (2027, 2, 2, 12, 0) : juce::Time (2026, 11, 23, 12, 0)).toMilliseconds();
    testing().file = juce::File::createTempFile (".licence");
}

inline juce::File file()
{
    if (testing().file != juce::File()) return testing().file;
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    dir = dir.getChildFile ("Application Support");
   #endif
    return dir.getChildFile ("Falk Instruments").getChildFile ("Licences.txt");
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

struct Licence { bool valid = false; juce::StringArray products; juce::String name; };

inline Licence read (const juce::String& text)
{
    static constexpr juce::uint8 real[32] { 0xd9,0xf4,0x97,0x31,0x3f,0x2c,0xb8,0x8a,0x37,0x81,0xaf,0x46,0x48,0xf8,0xe6,0xdd,0x14,0xe3,0xc9,0x91,0x0e,0x27,0x2f,0xad,0x93,0x00,0x8a,0x18,0x19,0xe2,0x18,0xe6, };
    const auto* key = testing().key != nullptr ? testing().key : real;
    Licence out;
    auto s = text.removeCharacters (" \t\r\n\"'");
    if (s.length() > 2000 || ! s.startsWithIgnoreCase ("FALK-")) return out;
    s = s.substring (5).replaceCharacters ("-_", "+/");
    while (s.length() % 4 != 0) s << "=";
    juce::MemoryOutputStream bytes;
    if (! juce::Base64::convertFromBase64 (bytes, s) || bytes.getDataSize() < 70) return out;
    const auto* d = static_cast<const juce::uint8*> (bytes.getData());
    const size_t n = bytes.getDataSize() - 64;
    const auto* sig = d + n;
    std::vector<juce::uint8> m (sig, sig + 32);
    m.insert (m.end(), key, key + 32);
    m.insert (m.end(), d, d + n);
    juce::uint8 hash[64], reduced[32];
    sha512 (m.data(), m.size(), hash);
    crypto_eddsa_reduce (reduced, hash);
    if (crypto_eddsa_check_equation (sig, key, reduced) != 0) return out;
    const auto f = juce::StringArray::fromTokens (juce::String::fromUTF8 (reinterpret_cast<const char*> (d), (int) n), "|", "");
    if (f.size() < 3 || f[0] != "1") return out;
    out.products = juce::StringArray::fromTokens (f[1], ",", "");
    out.name = f[2];
    out.valid = true;
    return out;
}

// En per plugininstans. locked() får läsas från ljudtråden.
class Gate
{
public:
    explicit Gate (const char* productName) : product (juce::String (productName).toLowerCase())
    {
        refresh();
        const auto now = testing().now != 0 ? testing().now : juce::Time::currentTimeMillis();
        ended = now >= juce::Time (endYear, endMonth - 1, endDay, 0, 0).toMilliseconds() + 24 * 3600 * (juce::int64) 1000;
    }
    bool locked() const noexcept { return ended && ! licensed.load (std::memory_order_relaxed); }
    bool isLicensed() const noexcept { return licensed.load(); }
    bool betaEnded() const noexcept { return ended; }
    juce::String owner() const { return name; }

    // Läs filen igen: licensen kan ha lagts in i en annan av maskinerna.
    bool refresh()
    {
        if (licensed.load()) return true;
        juce::StringArray lines;
        if (file().existsAsFile()) file().readLines (lines);
        for (const auto& l : lines) if (accept (read (l))) return true;
        return false;
    }

    // Tomt svar = upplåst. Annars texten som visas.
    juce::String enter (const juce::String& text)
    {
        if (text.trim().isEmpty()) return "Copy your licence first, then press PASTE.";
        const auto l = read (text);
        if (! l.valid) return "This is not a complete licence. Copy all of it, from FALK- to the last character.";
        if (! covers (l)) return "This licence is for " + l.products.joinIntoString (", ").toUpperCase() + ", not for " + product.toUpperCase() + ".";
        const auto f = file();
        auto old = f.existsAsFile() ? f.loadFileAsString() : juce::String();
        const auto line = text.removeCharacters (" \t\r\n\"'");
        const bool saved = old.contains (line) || (f.getParentDirectory().createDirectory().wasOk() && f.replaceWithText (old.trimEnd() + (old.isEmpty() ? "" : "\n") + line + "\n"));
        accept (l);
        return saved ? juce::String() : juce::String ("Unlocked for now, but the licence could not be saved: ") + f.getFullPathName();
    }

    // Raden under produktnamnet på panelen: det vanliga, eller betan och dess slutdatum.
    juce::String tagline (const juce::String& normal) const
    {
        if (isLicensed()) return normal;
        return juce::String (ended ? "BETA ENDED " : "BETA UNTIL ") + lastDay;
    }

private:
    bool covers (const Licence& l) const { return l.products.contains ("all") || l.products.contains (product); }
    bool accept (const Licence& l) { if (! l.valid || ! covers (l)) return false; name = l.name; licensed = true; return true; }
    juce::String product, name;
    bool ended = false;
    std::atomic<bool> licensed { false };
};

// Överst i processBlock: tömmer ljud och MIDI på vägen ut när betan är slut.
struct Silence
{
    const Gate& gate; juce::AudioBuffer<float>& audio; juce::MidiBuffer& midi;
    ~Silence() { if (gate.locked()) { audio.clear(); midi.clear(); } }
};
} // namespace falk::license
