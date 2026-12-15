/* Exercise the actual sound-position hook with guest memory and two poses. */
#include "../stereo_probe.c"
#include "../binaural.h"
#include "../quest_guest_hooks.h"
#include <assert.h>

enum {
    PLAYER = 0x100, CAMERA = 0x1400, VIEW = 0x1800, OUTPUT = 0x1900,
    ENTITY = 0x2000, ACTOR = 0x2200, MAIN_PROP = 0x2600, MAIN_MODEL = 0x2700,
};
static uint8_t guest[0x2800];
static uint32_t current_player = PLAYER;
static XrVector3f grips[2];
static unsigned tracked = 3;
static int drawing;

static void *resolve(void *host, uint32_t address, uint32_t bytes, int write)
{
    (void)host;
    (void)write;
    if (address == 0x007B0C7Cu && bytes == 4)
        return &current_player;
    return address && address <= sizeof guest && bytes <= sizeof guest - address ? guest + address : NULL;
}

void xbox_GetGuestVirtualMemory(tsfp_guest_vm *vm)
{
    *vm = (tsfp_guest_vm){ .resolve = resolve };
}

int tsfp_xr_world_active(void)
{
    return drawing;
}

int tsfp_xr_touch_tracked(unsigned hand)
{
    return (tracked & (1u << hand)) != 0;
}

int tsfp_xr_hand_pose(unsigned hand, XrPosef *anchor, XrPosef *pose)
{
    *anchor = (XrPosef){ .orientation.w = 1, .position = {1, 1, 0} };
    *pose = (XrPosef){ .orientation.w = 1, .position = grips[hand] };
    return tsfp_xr_touch_tracked(hand);
}

static void put(uint32_t address, uint32_t value)
{
    memcpy(guest + address, &value, sizeof value);
}

/* Model the stock position helper overwriting the temporary point on
 * every call, including updates of the already playing sound. */
static uint32_t sound_record;

static void original_position(void)
{
    const XrVector3f original = {7, 8, 9};
    memcpy(guest + OUTPUT, &original, sizeof original);
}

void tsfp_quest_shot_effect_position(void)
{
    original_position();
    tsfp_stereo_flash_position(sound_record, OUTPUT, 1);
}

static XrVector3f sound_point(uint32_t record, TsfpGuestCallee position)
{
    sound_record = record;
    position();
    XrVector3f point;
    memcpy(&point, guest + OUTPUT, sizeof point);
    return point;
}

static XrVector3f shot(uint32_t record)
{
    return sound_point(record, RECOMP_DIRECT_CALLEE_AT(0x1C0EC0, original_position));
}

static void check_voice(unsigned slot, unsigned hand, float x)
{
    /* Account for the grip calibration in this revision of the port.
     * Position the expected hand so its weapon grip starts at x. */
    const tsfp_guest_vm vm = { .resolve = resolve };
    const uint32_t id = guest_word(&vm, PLAYER + player_hand_state[slot] + TSFP_HAND_WEAPON_ID);
    const TsfpWeaponProfile *profile = tsfp_weapon_profile(id);
    XrMatrix4x4f mount;
    grips[hand] = (XrVector3f){1, 1, 0};
    assert(profile && tracked_weapon_target(id, hand, story_weapon_scene(&vm), &mount));
    XrVector3f offset;
    XrMatrix4x4f_TransformVector3f(&offset, &mount, &profile->grip);
    grips[hand] = (XrVector3f){1 + x - offset.x, .8f - offset.y, -.55f - offset.z};
    XrVector3f world = shot(PLAYER + player_hand_state[slot]);
    const uint32_t record = actor_hand_record(&vm, ENTITY, slot);
    XrVector3f actor_point = sound_point(record, RECOMP_DIRECT_CALLEE_AT(0x1BC470, original_position));
    assert(actor_point.x == world.x && actor_point.y == world.y && actor_point.z == world.z);
    grips[hand].x -= 2 * x;
    XrVector3f updated = sound_point(record, RECOMP_DIRECT_CALLEE_AT(0x1C31F3, original_position));
    XrMatrix4x4f view;
    memcpy(&view, guest + VIEW, sizeof view);
    XrVector3f local;
    XrMatrix4x4f_TransformVector3f(&local, &view, &world);
    assert(fabsf(local.x - x) < 1e-5f);
    assert(fabsf(local.y + .2f) < 1e-5f && fabsf(local.z + .55f) < 1e-5f);

    XrVector3f moved;
    XrMatrix4x4f_TransformVector3f(&moved, &view, &updated);
    assert(fabsf(moved.x + x) < 1e-5f && fabsf(moved.z - local.z) < 1e-5f);

    /* The guest projects the point into camera space and flips Z for XDK. */
    const float point[] = {moved.x, moved.y, -moved.z};
    const float front[] = {0,0,1}, up[] = {0,1,0};
    TsfpAudioSource source = tsfp_audio_source(point, point, front, up, 0, 1, 50);
    TsfpEarState ears = {0};
    float input[256] = {1,1}, output[256] = {0};
    tsfp_binaural_mix(&ears, tsfp_audio_cues(&source, NULL), 48000, input, output, 128);
    float energy[2] = {0};
    for (unsigned i = 0; i < 256; ++i)
        energy[i % 2] += output[i] * output[i];
    assert(energy[0] > .01f && energy[1] > .01f);
    if (x == 0)
        assert(fabsf(energy[0] - energy[1]) < 1e-5f);
    else
        assert((energy[1] - energy[0]) * moved.x > 0);
}

int main(void)
{
    put(PLAYER + 8, CAMERA);
    put(PLAYER + 0x114, 2);
    put(CAMERA + TSFP_CAMERA_VIEW, VIEW);
    const XrMatrix4x4f view = {{0,0,-1,0, 0,1,0,0, 1,0,0,0, 3,4,5,1}};
    memcpy(guest + VIEW, &view, sizeof view);
    put(PLAYER + TSFP_PLAYER_MAIN_HAND + TSFP_HAND_WEAPON_ID, TSFP_WEAPON_PISTOL_9MM);
    put(PLAYER + TSFP_PLAYER_OFF_HAND + TSFP_HAND_WEAPON_ID, TSFP_WEAPON_LX18);
    put(PLAYER + 0x14, ENTITY);
    put(ENTITY + 0x7c, ACTOR);
    put(ACTOR, ENTITY);
    put(PLAYER + TSFP_PLAYER_MAIN_HAND + TSFP_HAND_VIEW_ENTITY, MAIN_PROP);
    put(MAIN_PROP + 4, MAIN_MODEL);
    put(MAIN_MODEL, MAIN_PROP);
    const tsfp_guest_vm vm = { .resolve = resolve };
    identify_viewmodels(&vm, guest + PLAYER);
    for (drawing = 0; drawing <= 1; ++drawing) {
        for (int step = -1; step <= 1; ++step) {
            check_voice(TSFP_MAIN_HAND_SLOT, TSFP_AVATAR_RIGHT, .3f * step);
            check_voice(TSFP_OFF_HAND_SLOT, TSFP_AVATAR_LEFT, -.3f * step);
        }
    }
    /* The off-hand slot maps to the right controller when used alone. */
    put(PLAYER + TSFP_PLAYER_MAIN_HAND + TSFP_HAND_WEAPON_ID, UINT32_MAX);
    identify_viewmodels(&vm, guest + PLAYER);
    check_voice(TSFP_OFF_HAND_SLOT, TSFP_AVATAR_RIGHT, .2f);
    tracked = 0;
    assert(shot(PLAYER + TSFP_PLAYER_OFF_HAND).x == 7);
    tracked = 3;
    assert(shot(0x1300).x == 7);
    puts("PASS: voice start and live update, tracked palms, crossed and centred hands, both ears, tracking loss and foreign records");
}
