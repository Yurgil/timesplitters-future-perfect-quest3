#include "binaural.h"

#include <math.h>
#include <string.h>

static float dot(const float a[3], const float b[3])
{
    return a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
}

static int normalize(float v[3])
{
    float length = sqrtf(dot(v, v));
    if (!isfinite(length) || length < 1e-6f)
        return 0;
    for (int i = 0; i < 3; ++i)
        v[i] /= length;
    return 1;
}

static void cross(float out[3], const float a[3], const float b[3])
{
    out[0] = a[1]*b[2] - a[2]*b[1];
    out[1] = a[2]*b[0] - a[0]*b[2];
    out[2] = a[0]*b[1] - a[1]*b[0];
}

TsfpAudioSource tsfp_audio_source(const float relative[3], const float apparent[3],
                                  const float front[3], const float up[3],
                                  unsigned mode, float minimum, float maximum)
{
    TsfpAudioSource source = {0};
    if (mode > 1 || !isfinite(dot(relative, relative)))
        return source;

    /* DirectSound normal mode uses up x front for the right axis.
     * Head-relative coordinates are already in the listener's basis. */
    float right[3] = {1,0,0}, top[3] = {0,1,0}, forward[3] = {0,0,1};
    if (mode == 0) {
        memcpy(forward, front, sizeof forward);
        cross(right, up, forward);
        if (!normalize(forward) || !normalize(right))
            return source;
        cross(top, forward, right);
    }
    const float *axes[] = {right, top, forward};
    if (!isfinite(dot(apparent, apparent)))
        apparent = relative;
    for (int i = 0; i < 3; ++i) {
        float sign = i == 2 ? -1.f : 1.f;
        source.position[i] = sign * dot(relative, axes[i]);
        source.apparent[i] = sign * dot(apparent, axes[i]);
    }
    source.minimum = isfinite(minimum) && minimum > 0 ? fmaxf(.05f, minimum) : 1.f;
    source.maximum = isfinite(maximum) && maximum > source.minimum ? maximum : INFINITY;
    source.enabled = 1;
    source.head_relative = mode == 1;
    return source;
}

static void transform(float out[3], const float m[16], const float v[3])
{
    for (int i = 0; i < 3; ++i)
        out[i] = m[i]*v[0] + m[i+4]*v[1] + m[i+8]*v[2] + m[i+12];
}

static float clamped_range(const TsfpAudioSource *source, float distance)
{
    return fminf(source->maximum, fmaxf(source->minimum, distance));
}

TsfpAudioCues tsfp_audio_cues(const TsfpAudioSource *source, const float head[16])
{
    TsfpAudioCues cues = {.gain = 1};
    float direction[3];
    if (head && !source->head_relative) {
        float object[3];
        transform(object, head, source->position);
        transform(direction, head, source->apparent);
        /* XDK already attenuates at the game camera. Apply only the
         * change in distance due to room-scale head translation. */
        float before = sqrtf(dot(source->position, source->position));
        float after = sqrtf(dot(object, object));
        cues.gain = fminf(4.f, clamped_range(source, before) / clamped_range(source, after));
    } else {
        memcpy(direction, source->apparent, sizeof direction);
    }
    float distance = sqrtf(dot(direction, direction));
    if (!isfinite(distance) || distance < 1e-5f)
        return cues;
    /* Avoid an abrupt ear swap as a source crosses the centre of the head. */
    float scale = 1.f / fmaxf(distance, .18f);
    cues.side = direction[0] * scale;
    cues.back = fmaxf(0, direction[2] * scale);
    cues.elevation = direction[1] * scale;
    return cues;
}

static float history(const TsfpEarState *state, float delay)
{
    unsigned whole = (unsigned)delay;
    unsigned at = state->cursor - whole;
    float a = state->samples[at & (TSFP_AUDIO_HISTORY - 1)];
    float b = state->samples[(at - 1) & (TSFP_AUDIO_HISTORY - 1)];
    return a + (b - a) * (delay - whole);
}

static float interpolate(float from, float to, float weight)
{
    return from + (to - from) * weight;
}

/* Analytic binaural model. The far ear hears the signal later and loses
 * more high frequencies. A short pinna reflection shifts the spectral
 * notch with elevation. Rear sources have a darker high-frequency shelf. */
void tsfp_binaural_mix(TsfpEarState *state, TsfpAudioCues target, unsigned rate,
                       const float *stereo, float *output, unsigned frames)
{
    if (!frames || !rate)
        return;
    if (!state->started) {
        state->previous = target;
        state->started = 1;
    }
    TsfpAudioCues from = state->previous;
    float low_pass = 1.f - expf(-2.f * 3.14159265f * 1750.f / rate);
    float time_scale = fminf(rate, 192000.f);
    for (unsigned frame = 0; frame < frames; ++frame) {
        float t = (float)(frame + 1) / frames;
        float side = interpolate(from.side, target.side, t);
        float back = interpolate(from.back, target.back, t);
        float height = interpolate(from.elevation, target.elevation, t);
        float gain = interpolate(from.gain, target.gain, t);
        float reflection = time_scale * (.000065f - .000024f * height);
        state->samples[state->cursor] = .5f * (stereo[2*frame] + stereo[2*frame+1]);
        for (unsigned ear = 0; ear < 2; ++ear) {
            float toward = ear ? side : -side;
            float shadow = fmaxf(0, -toward);
            float delay = time_scale * .00065f * shadow;
            float direct = history(state, delay);
            float reflected = history(state, delay + reflection);
            float sample = .8f * direct + .2f * reflected;
            state->low[ear] += low_pass * (sample - state->low[ear]);
            float shade = .72f * shadow + .40f * back;
            sample += shade * (state->low[ear] - sample);
            float level = sqrtf(fmaxf(0, .5f + .35f * toward));
            output[2*frame + ear] += gain * level * sample;
        }
        state->cursor = (state->cursor + 1) & (TSFP_AUDIO_HISTORY - 1);
    }
    state->previous = target;
}
