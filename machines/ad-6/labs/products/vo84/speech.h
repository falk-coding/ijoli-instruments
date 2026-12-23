#pragma once
/* Talsyntesen (Flite, CMU). Tunt lager i C: fel i Flite får aldrig avsluta DAW:en. */
#ifdef __cplusplus
extern "C" {
#endif
enum { kSpeechVoices = 6 };
/* Läser upp texten. Ger antal samplingar (0 = misslyckades); *pcm frigörs med speechFree. words = var varje ord börjar. Ej trådsäker. */
int speechRender (const char* text, int voice, float drama, short** pcm, int* rate, int* words, int maxWords, int* wordCount);
void speechFree (short* pcm);
#ifdef __cplusplus
}
#endif
