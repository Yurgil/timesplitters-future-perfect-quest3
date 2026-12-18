/* Host bridge for mount_preview.py. Keep model selection and transforms in C. */
#include "weapon_mount.h"
#include <assert.h>

static const XrQuaternionf neutral = {0, 0, 1, 0};

int preview_hand(const uint8_t *nodes, unsigned count, unsigned matrices, unsigned hand,
                 XrMatrix4x4f *pose, XrVector3f *palm)
{
    TsfpAvatarArm arms[TSFP_AVATAR_HANDS];
    unsigned chest = tsfp_avatar_spine_end(nodes, count);
    if (!chest || !tsfp_avatar_arm_rig(nodes, count, chest, matrices, arms))
        return -1;

    const XrVector3f local = tsfp_avatar_palm(nodes, &arms[hand]);
    const XrMatrix4x4f hold = tsfp_avatar_default_hand_hold(hand);
    XrMatrix4x4f aim;
    XrMatrix4x4f_CreateFromQuaternion(&aim, &neutral);
    XrMatrix4x4f_Multiply(pose, &aim, &hold);
    XrMatrix4x4f_TransformVector3f(palm, pose, &local);
    return arms[hand].hand_node;
}

void preview_index(const uint8_t *nodes, unsigned index, const XrMatrix4x4f *pose, XrVector3f *offset)
{
    const TsfpAvatarArm arm = {.hand_node = index};
    const XrVector3f local = tsfp_avatar_index_offset(nodes, &arm);
    XrMatrix4x4f_TransformVector3f(offset, pose, &local);
}

void preview_fit(unsigned id, const XrVector3f *palm, const XrVector3f *offset,
                 XrVector3f *origin, XrVector3f *contact)
{
    const XrVector3f local = tsfp_weapon_contact(id);
    XrQuaternionf_RotateVector3f(contact, &neutral, &local);
    *origin = tsfp_weapon_fit(id, *palm, neutral, *offset);
}

void preview_shift(unsigned id, XrVector3f *shift)
{
    *shift = tsfp_weapon_grip_shift(tsfp_weapon_grip_edit(id), neutral);
}

const char *preview_model(unsigned id, unsigned *node, int *cuff, XrVector3f *grip)
{
    const TsfpWeaponProfile *p = tsfp_weapon_profile(id);
    if (!p)
        return NULL;
    *node = p->node;
    *cuff = p->mount == TSFP_WEAPON_CUFF;
    *grip = p->grip;
    return p->asset;
}

void preview_target(unsigned id, unsigned hand, int scene, const XrVector3f *palm, XrMatrix4x4f *target)
{
    const TsfpWeaponProfile *p = tsfp_weapon_profile(id);
    if (p->mount == TSFP_WEAPON_CUFF) {
        /* Straight reference forearm from the elbow to the origin. */
        const XrMatrix4x4f forearm = {{0,0,-1,0, 0,1,0,0, 1,0,0,0, 0,0,.26f,1}};
        assert(tsfp_weapon_cuff_target(p, (XrVector3f){0}, &forearm, hand, target));
    } else {
        assert(tsfp_weapon_target(id, scene, *palm, neutral, target));
    }
}
