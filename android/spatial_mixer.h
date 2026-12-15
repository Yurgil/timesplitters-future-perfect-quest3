#ifndef TSFP_SPATIAL_MIXER_H
#define TSFP_SPATIAL_MIXER_H

#include <SDL3/SDL_audio.h>

bool tsfp_audio_start(SDL_AudioDeviceID device);
bool tsfp_audio_attach(unsigned slot, SDL_AudioStream *stream);
void tsfp_audio_detach(unsigned slot);

#endif
