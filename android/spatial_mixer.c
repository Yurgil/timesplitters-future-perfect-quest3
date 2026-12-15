#include "spatial_mixer.h"
#include "binaural.h"
#include "audio_output.h"
#include <SDL3/SDL_timer.h>

#include <math.h>
#include <pthread.h>
#include <string.h>

/* The SDL device callback owns the filter histories. Never acquire the
 * HLE/output locks or touch guest memory from that callback. Only unbound
 * streams enter this table. Detach before destroying a stream. */
typedef struct {
    SDL_AudioStream *stream;
    TsfpAudioSource source;
    TsfpEarState ears;
    unsigned tail;
    int rate;
} Voice;

static Voice voices[RECOMP_AUDIO_SLOT_MOVIE];
static pthread_mutex_t mixer_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t pose_lock = PTHREAD_MUTEX_INITIALIZER;
static float listener[16];
/* Bridge brief gaps in both view and head tracking, including a failed
 * frame wait. Explicit resets on recenter, focus loss and pause win. */
enum { POSE_GRACE_MS = 250 };
static Uint64 pose_expires;
static int device_rate;

void tsfp_audio_listener(const float head_from_anchor[16])
{
    if (head_from_anchor) {
        for (unsigned i = 0; i < 16; ++i)
            if (!isfinite(head_from_anchor[i]))
                return;
    }
    pthread_mutex_lock(&pose_lock);
    if (head_from_anchor) {
        memcpy(listener, head_from_anchor, sizeof listener);
        pose_expires = SDL_GetTicks() + POSE_GRACE_MS;
    } else {
        pose_expires = 0;
    }
    pthread_mutex_unlock(&pose_lock);
}

void tsfp_audio_source_update(uint32_t slot, const TsfpAudioSource *source)
{
    if (slot >= RECOMP_AUDIO_SLOT_MOVIE)
        return;
    pthread_mutex_lock(&mixer_lock);
    Voice *voice = &voices[slot];
    if (voice->source.enabled != source->enabled) {
        memset(&voice->ears, 0, sizeof voice->ears);
        voice->tail = 0;
    }
    voice->source = *source;
    pthread_mutex_unlock(&mixer_lock);
}

static bool set_rate(Voice *voice, SDL_AudioStream *stream, int rate)
{
    SDL_AudioSpec format = { .format = SDL_AUDIO_F32, .channels = 2, .freq = rate };
    if (!SDL_SetAudioStreamFormat(stream, NULL, &format))
        return false;
    voice->rate = rate;
    voice->tail = 0;
    memset(&voice->ears, 0, sizeof voice->ears);
    return true;
}

bool tsfp_audio_attach(unsigned slot, SDL_AudioStream *stream)
{
    if (slot >= RECOMP_AUDIO_SLOT_MOVIE)
        return false;
    pthread_mutex_lock(&mixer_lock);
    Voice *voice = &voices[slot];
    bool ok = set_rate(voice, stream, device_rate);
    if (ok)
        voice->stream = stream;
    pthread_mutex_unlock(&mixer_lock);
    return ok;
}

void tsfp_audio_detach(unsigned slot)
{
    if (slot >= RECOMP_AUDIO_SLOT_MOVIE)
        return;
    pthread_mutex_lock(&mixer_lock);
    voices[slot].stream = NULL;
    pthread_mutex_unlock(&mixer_lock);
}

enum { BLOCK = 512 };

static void mix_voice(Voice *voice, const float *head, float *output, unsigned frames)
{
    float pcm[2 * BLOCK];
    int bytes = SDL_GetAudioStreamData(voice->stream, pcm, frames * 2 * sizeof(float));
    unsigned read = bytes > 0 ? (unsigned)bytes / (2 * sizeof(float)) : 0;
    if (!voice->source.enabled) {
        for (unsigned i = 0; i < 2 * read; ++i)
            output[i] += pcm[i];
        return;
    }
    if (read)
        voice->tail = TSFP_AUDIO_HISTORY;
    if (!voice->tail)
        return;
    unsigned silence = frames - read;
    if (silence > voice->tail)
        silence = voice->tail;
    voice->tail -= silence;
    memset(pcm + 2 * read, 0, 2 * silence * sizeof(float));
    TsfpAudioCues cues = tsfp_audio_cues(&voice->source, head);
    tsfp_binaural_mix(&voice->ears, cues, voice->rate, pcm, output, read + silence);
    if (!voice->tail)
        memset(&voice->ears, 0, sizeof voice->ears);
}

static void SDLCALL mix(void *user, const SDL_AudioSpec *spec, float *output, int bytes)
{
    (void)user;
    float head[16];
    pthread_mutex_lock(&pose_lock);
    int valid = SDL_GetTicks() < pose_expires;
    memcpy(head, listener, sizeof head);
    pthread_mutex_unlock(&pose_lock);

    unsigned remaining = bytes / (sizeof(float) * spec->channels);
    while (remaining) {
        unsigned frames = remaining < BLOCK ? remaining : BLOCK;
        float stereo[2 * BLOCK] = {0};
        pthread_mutex_lock(&mixer_lock);
        device_rate = spec->freq;
        for (unsigned i = 0; i < RECOMP_AUDIO_SLOT_MOVIE; ++i) {
            Voice *voice = &voices[i];
            if (!voice->stream)
                continue;
            if (voice->rate != device_rate && !set_rate(voice, voice->stream, device_rate))
                continue;
            mix_voice(voice, valid ? head : NULL, stereo, frames);
        }
        pthread_mutex_unlock(&mixer_lock);
        for (unsigned frame = 0; frame < frames; ++frame) {
            if (spec->channels == 1) {
                *output += .5f * (stereo[2*frame] + stereo[2*frame+1]);
            } else {
                output[0] += stereo[2*frame];
                output[1] += stereo[2*frame+1];
            }
            output += spec->channels;
        }
        remaining -= frames;
    }
}

bool tsfp_audio_start(SDL_AudioDeviceID device)
{
    SDL_AudioSpec format;
    if (!SDL_GetAudioDeviceFormat(device, &format, NULL))
        return false;
    device_rate = format.freq;
    return SDL_SetAudioPostmixCallback(device, mix, NULL);
}
