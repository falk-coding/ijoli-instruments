#include "speech.h"
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include "flite.h"

cst_voice* register_cmu_us_rms (const char*);
cst_voice* register_cmu_us_slt (const char*);
cst_voice* register_cmu_us_awb (const char*);
cst_voice* register_cmu_us_kal (const char*);

typedef struct { int base; float mean, spread, stretch; } Role;     /* mean 0 = röstens egen tonhöjd */
static const Role roles[kSpeechVoices] = {
    { 0,   0.0f, 1.25f, 1.05f },    /* Narrator */
    { 1,   0.0f, 1.2f,  1.02f },    /* Actress  */
    { 2,   0.0f, 1.2f,  1.05f },    /* Stranger */
    { 0,  66.0f, 0.9f,  1.22f },    /* Villain  */
    { 3,   0.0f, 1.0f,  1.0f  },    /* Computer */
    { 1, 150.0f, 0.05f, 1.12f },    /* Android  */
};
static cst_voice* bases[4];

int speechRender (const char* text, int voice, float drama, short** pcm, int* rate, int* words, int maxWords, int* wordCount)
{
    static int ready = 0;
    jmp_buf jump;
    jmp_buf* old = cst_errjmp;
    cst_utterance* volatile u = NULL;
    volatile int result = 0;
    *pcm = NULL; *wordCount = 0;
    if (voice < 0 || voice >= kSpeechVoices) voice = 0;
    cst_errjmp = &jump;
    if (setjmp (jump) == 0)
    {
        const Role* r = &roles[voice];
        cst_voice* v;
        cst_wave* w;
        const cst_item* it;
        if (! ready) { cst_regex_init(); ready = 1; }
        if (bases[r->base] == NULL)
            bases[r->base] = r->base == 0 ? register_cmu_us_rms (NULL) : r->base == 1 ? register_cmu_us_slt (NULL) : r->base == 2 ? register_cmu_us_awb (NULL) : register_cmu_us_kal (NULL);
        v = bases[r->base];
        u = new_utterance();
        utt_set_input_text (u, text);
        utt_init (u, v);
        feat_set_float (u->features, "duration_stretch", r->stretch);
        if (r->base != 3)
        {
            static const float means[3] = { 104.0f, 172.0f, 130.0f }, spreads[3] = { 17.0f, 27.0f, 22.0f };
            feat_set_float (u->features, "int_f0_target_mean", r->mean > 0.0f ? r->mean : means[r->base]);
            feat_set_float (u->features, "int_f0_target_stddev", spreads[r->base] * r->spread * drama);
        }
        else feat_set_float (u->features, "int_f0_target_stddev", 11.0f * drama);
        if (utt_synth (u) != NULL && (w = utt_wave (u)) != NULL && w->num_samples > 0)
        {
            const int n = w->num_samples * (w->num_channels > 0 ? 1 : 0);
            for (it = relation_head (utt_relation (u, "Word")); it != NULL && *wordCount < maxWords; it = item_next (it))
            {
                const cst_item* seg = path_to_item (it, "R:SylStructure.daughter.daughter.R:Segment");
                float t = 0.0f;
                if (seg == NULL) continue;
                if (item_prev (seg) != NULL) t = item_feat_float (item_prev (seg), "end");
                words[(*wordCount)++] = (int) (t * (float) w->sample_rate);
            }
            *pcm = (short*) malloc (sizeof (short) * (size_t) n);
            if (*pcm != NULL) { memcpy (*pcm, w->samples, sizeof (short) * (size_t) n); *rate = w->sample_rate; result = n; }
        }
    }
    else result = 0;
    cst_errjmp = old;
    if (result > 0 && u != NULL) delete_utterance (u);      /* efter ett fel lämnas minnet: strukturen kan vara halvfärdig */
    return result;
}
void speechFree (short* pcm) { free (pcm); }

/* Rösterna använder de här fyra ur flite.c; resten av den filen (ljudutgång, filer) behövs inte. */
void flite_feat_set_int (cst_features* f, const char* name, int v) { feat_set_int (f, name, v); }
void flite_feat_set_float (cst_features* f, const char* name, float v) { feat_set_float (f, name, v); }
void flite_feat_set_string (cst_features* f, const char* name, const char* v) { feat_set_string (f, name, v); }
void flite_feat_set (cst_features* f, const char* name, const cst_val* v) { feat_set (f, name, v); }

/* Delar av Flite som är bortvalda (ljudutgång, nätverk, röster från fil). */
CST_VAL_REGISTER_TYPE(audio_streaming_info, cst_audio_streaming_info)
void delete_audio_streaming_info (cst_audio_streaming_info* a) { if (a) cst_free (a); }
int flite_munmap_clunit_voxdata (cst_voice* v) { (void) v; return 0; }
int cst_urlp (const char* u) { (void) u; return 0; }
cst_file cst_url_open (const char* u) { (void) u; return NULL; }
