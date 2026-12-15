#ifndef TSFP_SPATIAL_AUDIO_H
#define TSFP_SPATIAL_AUDIO_H

#include <stdint.h>

/* Anchor coordinates in metres, +X right, +Y up, -Z forward. A portal
 * changes the apparent direction, not the range to the emitting object. */
typedef struct {
    float position[3], apparent[3];
    float minimum, maximum;
    int enabled, head_relative;
} TsfpAudioSource;

TsfpAudioSource tsfp_audio_source(const float relative[3], const float apparent[3],
                                  const float front[3], const float up[3],
                                  unsigned mode, float minimum, float maximum);
void tsfp_audio_source_update(uint32_t slot, const TsfpAudioSource *source);
void tsfp_audio_listener(const float head_from_anchor[16]);

#endif
