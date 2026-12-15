/* clang -std=c11 -Iandroid android/{binaural,tests/spatial_audio}.c -lm */
#include "binaural.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static const float front[] = {0,0,1}, up[] = {0,1,0}, right[] = {1,0,0};
static const float turn_right[] = {0,0,-1,0, 0,1,0,0, 1,0,0,0, 0,0,0,1};

static TsfpAudioSource positioned(const float point[3])
{
    return tsfp_audio_source(point, point, front, up, 0, 1, 20);
}

static void directions(void)
{
    TsfpAudioSource source = positioned(front);
    assert(source.enabled);
    TsfpAudioCues cues = tsfp_audio_cues(&source, NULL);
    assert(cues.side == 0 && cues.back == 0 && cues.gain == 1);
    assert(tsfp_audio_cues(&source, turn_right).side == -1);
    source = positioned(right);
    cues = tsfp_audio_cues(&source, turn_right);
    assert(cues.side == 0 && cues.back == 0);
    source = tsfp_audio_source(front, front, right, up, 0, 1, 20);
    assert(tsfp_audio_cues(&source, NULL).side == -1);
    source = tsfp_audio_source(front, front, front, up, 1, 1, 20);
    assert(tsfp_audio_cues(&source, turn_right).side == 0);
    assert(!tsfp_audio_source(front, front, front, up, 2, 1, 20).enabled);
    assert(!tsfp_audio_source(front, front, up, up, 0, 1, 20).enabled);
    assert(!positioned((float[]){NAN,0,0}).enabled);
    source = positioned((float[]){0,0,0});
    assert(tsfp_audio_cues(&source, NULL).side == 0);
    source = positioned((float[]){0,0,-1});
    assert(tsfp_audio_cues(&source, NULL).back == 1);
    source = positioned(up);
    assert(tsfp_audio_cues(&source, NULL).elevation == 1);
}

static void distance(void)
{
    float head[] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    const float object[] = {0,0,2};
    TsfpAudioSource source = tsfp_audio_source(object, right, front, up, 0, 1, 20);
    /* Apparent direction is through an opening to the right. */
    assert(tsfp_audio_cues(&source, head).side == 1);
    assert(tsfp_audio_cues(&source, head).gain == 1);
    head[14] = -2;
    assert(tsfp_audio_cues(&source, head).gain == .5f);
    head[14] = 1.75f;
    assert(tsfp_audio_cues(&source, head).gain == 2);
    head[14] = -100;
    assert(fabsf(tsfp_audio_cues(&source, head).gain - .1f) < 1e-6f);
    source.head_relative = 1;
    assert(tsfp_audio_cues(&source, head).gain == 1);
}

static void impulse(void)
{
    float input[256] = {1,1}, output[256] = {0};
    TsfpEarState ears = {0};
    TsfpAudioSource source = positioned(right);
    TsfpAudioCues cues = tsfp_audio_cues(&source, NULL);
    tsfp_binaural_mix(&ears, cues, 48000, input, output, 16);
    tsfp_binaural_mix(&ears, cues, 48000, input+32, output+32, 112);
    assert(output[1] > .7f);
    for (int i = 0; i < 31; ++i)
        assert(output[2*i] == 0);
    assert(output[62] > 0 && output[62] < output[1]);
    float mirror[256] = {0};
    ears = (TsfpEarState){0};
    cues.side = -1;
    tsfp_binaural_mix(&ears, cues, 48000, input, mirror, 128);
    for (int i = 0; i < 256; ++i)
        assert(output[i] == mirror[i ^ 1]);

    /* During a continuous sound the next block starts at the old ear
     * balance and reaches the new direction without restarting the voice. */
    float constant[256], moving[256] = {0};
    for (unsigned i = 0; i < 256; ++i)
        constant[i] = .5f;
    tsfp_binaural_mix(&ears, cues, 48000, constant, moving, 128);
    cues.side = 1;
    for (unsigned i = 0; i < 256; ++i)
        moving[i] = 0;
    tsfp_binaural_mix(&ears, cues, 48000, constant, moving, 128);
    assert(moving[0] > moving[1] && moving[254] < moving[255]);

    float upper[256] = {0}, lower[256] = {0}, rear[256] = {0};
    ears = (TsfpEarState){0};
    cues = (TsfpAudioCues){.gain=1, .elevation=1};
    tsfp_binaural_mix(&ears, cues, 48000, input, upper, 128);
    ears = (TsfpEarState){0};
    cues.elevation = -1;
    tsfp_binaural_mix(&ears, cues, 48000, input, lower, 128);
    assert(upper[4] > lower[4] && lower[8] > upper[8]);
    ears = (TsfpEarState){0};
    cues = (TsfpAudioCues){.gain=1, .back=1};
    tsfp_binaural_mix(&ears, cues, 48000, input, rear, 128);
    assert(rear[0] < upper[0]);
}

int main(void)
{
    directions();
    distance();
    impulse();
    puts("Spatial audio: listener, routing, distance and binaural impulse checks passed");
}
