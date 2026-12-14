/* Exercise the production guest reader and mount with one Vulkan-style
 * matrix upload, before the first-person model reaches its optic node. */
#include "../stereo_probe.c"
#include "scope_controls.h"

#include <assert.h>

enum {
    PLAYER = 0x100, ENTITY = 0x1000, MODEL = 0x1200,
    NODES = 0x1400, PALETTE = 0x2000, COUNT = 8,
    HEADER = NODES + COUNT * TSFP_XBR_NODE_BYTES,
};
static uint8_t guest[0x2400];
static uint32_t player = PLAYER, story = 4, scene = TSFP_SCENE_RUSSIAN_CONNECTION;
static TsfpScopeControls controls;

static void *resolve(void *host, uint32_t address, uint32_t size, int write)
{
    (void)host;
    (void)write;
    if (size == sizeof(uint32_t)) {
        if (address == 0x007B0C7Cu) return &player;
        if (address == 0x0078AD20u) return &story;
        if (address == 0x0079094Cu) return &scene;
    }
    return address && address <= sizeof guest && size <= sizeof guest - address ? guest + address : NULL;
}

void xbox_GetGuestVirtualMemory(tsfp_guest_vm *vm)
{
    *vm = (tsfp_guest_vm){.resolve = resolve};
}

int tsfp_xr_hand_pose(unsigned hand, XrPosef *anchor, XrPosef *pose)
{
    *anchor = (XrPosef){.orientation.w = 1};
    *pose = (XrPosef){.orientation.w = 1, .position = {.28f, -.35f, -.51f}};
    return hand == TSFP_AVATAR_RIGHT;
}

int tsfp_xr_touch_tracked(unsigned hand)
{
    return hand == TSFP_AVATAR_RIGHT;
}

static void put(uint32_t address, uint32_t value)
{
    memcpy(guest + address, &value, sizeof value);
}

static void check_frame(unsigned mode, int optic_visible, uint32_t buttons, uint32_t expected_buttons,
                        int expected_lens)
{
    put(PLAYER + TSFP_PLAYER_MAIN_HAND + TSFP_HAND_FIRE_MODE, mode);
    put(MODEL + TSFP_XBR_MODEL_DRAW_FLAGS, 0x1fu | (optic_visible ? 0x60u : 0));
    tsfp_stereo_begin_frame();
    identify_viewmodels(&(tsfp_guest_vm){.resolve = resolve}, guest + PLAYER);
    const TsfpScopeTarget target = tsfp_stereo_scope_target();
    assert(target.id == TSFP_WEAPON_PISTOL_9MM && target.model == MODEL);
    assert(tsfp_scope_controls(&controls, target, buttons, 1, 0) == expected_buttons);

    /* Node 1 requests tracked constants. Vulkan caches the upload for this
     * hand, so later node draws must not be needed to produce a lens. */
    XrMatrix4x4f correction;
    XrVector3f offset;
    assert(tsfp_stereo_weapon_attachment(TSFP_MODEL_RIGHT_WEAPON, &offset, &correction));
    TsfpScopeGeometry lens;
    assert((tsfp_scope_controls_open(&controls) &&
            tsfp_stereo_scope_lens(target, &lens, &offset)) == expected_lens);
    if (expected_lens) {
        const TsfpScopeProfile *profile = tsfp_scope_profile(target.id);
        XrVector3f aperture = {.x = .01f - profile->center.z, .y = .12f + profile->center.y,
                               .z = .05f + profile->center.x}, center;
        XrMatrix4x4f_TransformVector3f(&center, &correction, &aperture);
        XrVector3f_Sub(&center, &center, &lens.center);
        assert(XrVector3f_Length(&center) < .0001f);
    }
}

int main(void)
{
    put(PLAYER + 0x114u, 2); /* First-person gameplay, after Tipper hands over the pistol. */
    put(PLAYER + TSFP_PLAYER_OFF_HAND + TSFP_HAND_WEAPON_ID, UINT32_MAX);
    put(PLAYER + TSFP_PLAYER_MAIN_HAND + TSFP_HAND_WEAPON_ID, TSFP_WEAPON_PISTOL_9MM);
    put(PLAYER + TSFP_PLAYER_MAIN_HAND + TSFP_HAND_VIEW_ENTITY, ENTITY);
    put(ENTITY + 4, MODEL);
    put(MODEL, ENTITY);
    put(MODEL + 4, HEADER);
    put(MODEL + 0x20u, PALETTE);
    put(HEADER, COUNT);
    put(HEADER + 4, COUNT);
    for (unsigned n = 0; n < COUNT; ++n) {
        guest[NODES + n * TSFP_XBR_NODE_BYTES + TSFP_XBR_MATRIX] = n;
        put(NODES + n * TSFP_XBR_NODE_BYTES + TSFP_XBR_NODE_DRAW_MASK, 1u << n);
    }
    XrMatrix4x4f receiver;
    XrMatrix4x4f_CreateIdentity(&receiver);
    const XrMatrix4x4f optic = {{0,0,1,0, 0,1,0,0, -1,0,0,0, .01f,.12f,.05f,1}};
    memcpy(guest + PALETTE + sizeof receiver, &receiver, sizeof receiver);
    memcpy(guest + PALETTE + 6 * sizeof optic, &optic, sizeof optic);

    const uint32_t aim = RECOMP_PAD_RIGHT_THUMB, alt = RECOMP_PAD_DPAD_UP;
    check_frame(1, 1, aim, 0, 1); /* Optic already installed at handover. */
    check_frame(1, 1, alt, alt, 1);
    check_frame(0, 1, 0, 0, 0); /* Mode changed first, the old mesh is still visible. */
    check_frame(0, 0, alt, alt, 0);
    check_frame(1, 0, 0, 0, 0); /* Mode is selected but equip animation is not finished. */
    check_frame(1, 1, 0, 0, 1); /* Refitted without pressing R3 again. */
    check_frame(1, 1, aim, 0, 0);
    return 0;
}
