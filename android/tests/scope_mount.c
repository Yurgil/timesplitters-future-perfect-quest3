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
    *pose = (XrPosef){.orientation = {.5f,.5f,.5f,.5f},
                      .position = {hand == TSFP_AVATAR_RIGHT ? .28f : -.28f, -.35f, -.51f}};
    return 1;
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

/* The room offset belongs only to the body pass. With and without the
 * body palette the same profile must land at the same tracked point. */
static void check_palm_mounts(void)
{
    const tsfp_guest_vm vm = {.resolve = resolve};
    const unsigned modes[] = {0, 4, 14};
    tsfp_stereo_begin_frame();
    for (unsigned hand = 0; hand < TSFP_AVATAR_HANDS; ++hand) {
        const unsigned bit = 1u << hand;
        kept.hand_hold[hand] = tsfp_avatar_default_hand_hold(hand);
        kept.hand_hold_valid |= bit;
        kept.palm[hand] = (XrVector3f){hand ? .13f : .078f, -.012f, hand ? .02f : -.02f};
        XrPosef anchor, controller;
        assert(tsfp_xr_hand_pose(hand, &anchor, &controller));
        avatar.camera_aim[hand] = controller.orientation;
        XrMatrix4x4f tracked, *bone = &avatar.posed[hand][TSFP_ARM_HAND];
        XrMatrix4x4f_CreateFromRigidTransform(&tracked, &controller);
        XrMatrix4x4f_Multiply(bone, &tracked, &kept.hand_hold[hand]);
        avatar.body_offset = (XrVector3f){.12f, .01f, -.20f};
        const XrVector3f shift = avatar.body_offset;
        XrVector3f expected;
        XrMatrix4x4f_TransformVector3f(&expected, bone, &kept.palm[hand]);
        XrVector3f local;
        XrVector3f_Sub(&local, &expected, &shift);
        XrVector3f pos;
        XrVector3f_Sub(&pos, &controller.position, &shift);
        tsfp_matrix_set_position(bone, pos);
        for (unsigned m = 0; m < sizeof modes / sizeof modes[0]; ++m) {
            story = modes[m];
            for (unsigned id = 0; id < 64; ++id) {
                const TsfpWeaponProfile *p = tsfp_weapon_profile(id);
                if (!p || p->mount == TSFP_WEAPON_CUFF)
                    continue;
                for (unsigned body = 0; body < 2; ++body) {
                    avatar.posed_hands = avatar.wrist_valid = body ? bit : 0;
                    XrMatrix4x4f target;
                    XrVector3f offset, grip, delta;
                    assert(weapon_target(&vm, id, hand, &target, &offset));
                    XrMatrix4x4f_TransformVector3f(&grip, &target, &p->grip);
                    XrVector3f_Sub(&delta, &grip, body ? &local : &expected);
                    const XrVector3f edit = tsfp_weapon_grip_shift(tsfp_weapon_grip_edit(id), controller.orientation);
                    XrVector3f_Sub(&delta, &delta, &edit);
                    assert(XrVector3f_Length(&delta) < .00001f);
                    assert(offset.x == (body ? avatar.body_offset.x : 0));
                }
            }
        }

        /* A real index offset on a rotated controller must move both
         * the visible and culled-body mounts by the same amount. */
        kept.index_offset[hand] = (XrVector3f){.09f, -.032f, hand ? .024f : -.024f};
        XrVector3f tip, pad;
        XrVector3f_Add(&tip, &kept.palm[hand], &kept.index_offset[hand]);
        XrMatrix4x4f_TransformVector3f(&pad, bone, &tip);
        for (unsigned body = 0; body < 2; ++body) {
            avatar.posed_hands = avatar.wrist_valid = body ? bit : 0;
            XrMatrix4x4f target;
            XrVector3f offset, contact, delta;
            const XrVector3f point = {0, .012f, .083f}; /* pistol9mm in model space */
            assert(weapon_target(&vm, TSFP_WEAPON_PISTOL_9MM, hand, &target, &offset));
            XrMatrix4x4f_TransformVector3f(&contact, &target, &point);
            XrVector3f_Add(&contact, &contact, &offset);
            XrVector3f_Sub(&delta, &contact, &shift);
            XrVector3f_Sub(&delta, &delta, &pad);
            assert(XrVector3f_Length(&delta) < .00001f);
        }
        kept.index_offset[hand] = (XrVector3f){0};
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
    check_palm_mounts();
    return 0;
}
