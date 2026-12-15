#ifndef TSFP_BINAURAL_H
#define TSFP_BINAURAL_H

#include "spatial_audio.h"

typedef struct {
    float side, back, elevation, gain;
} TsfpAudioCues;

enum { TSFP_AUDIO_HISTORY = 256 };
typedef struct {
    float samples[TSFP_AUDIO_HISTORY];
    float low[2];
    unsigned cursor;
    int started;
    TsfpAudioCues previous;
} TsfpEarState;

TsfpAudioCues tsfp_audio_cues(const TsfpAudioSource *source, const float head[16]);
void tsfp_binaural_mix(TsfpEarState *state, TsfpAudioCues target, unsigned rate,
                       const float *stereo, float *output, unsigned frames);

#endif
