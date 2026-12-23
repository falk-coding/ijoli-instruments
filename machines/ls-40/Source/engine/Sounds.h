#pragma once
// Inbyggda ljud för LS-40. Allt är syntetiskt och byggs i koden (inga lånade inspelningar).
// Ljuden byggs en gång per process (vid första anropet) i 48 kHz. Tonala ljud byggs i C
// och transponeras till rätt tonart via uppspelningshastigheten.
#include <vector>

namespace ls40
{
// Ett ljud i minnet. r tom = mono. Ägs av pluginet (egna filer) eller av sounds:: (inbyggda).
struct SampleBuf
{
    std::vector<float> l, r;
    float rate = 48000.0f;
};

namespace sounds
{
constexpr int kCount = 5;                  // ICE FIELD, NIGHT RADIO, CHOIR, HARBOUR, SUBSTRATE
const char* name (int index);              // engelska namn i versaler
bool keyed (int index);                    // följer tonarten (byggt i C)
const SampleBuf& get (int index);          // trådsäker, byggs vid första anropet
void buildAll();                           // anropas från prepare() så att ljudtråden aldrig bygger
} // namespace sounds
} // namespace ls40
