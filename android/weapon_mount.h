#ifndef TSFP_WEAPON_MOUNT_H
#define TSFP_WEAPON_MOUNT_H

#include "avatar_pose.h"

typedef enum { TSFP_WEAPON_GUN, TSFP_WEAPON_PROP, TSFP_WEAPON_CUFF } TsfpWeaponMount;

typedef struct {
    const char *asset;
    unsigned node;
    TsfpWeaponMount mount;
    XrVector3f grip, forward, up, muzzle;
} TsfpWeaponProfile;

enum { TSFP_WEAPON_OFF_SLOT, TSFP_WEAPON_MAIN_SLOT };
enum {
    TSFP_WEAPON_NO_STORY = -1,
    TSFP_SCENE_MANSION = 1,
    TSFP_SCENE_TIME_TO_SPLIT = 2,
    TSFP_SCENE_SCOTLAND = 4,
    TSFP_SCENE_BREAKING_AND_ENTERING = 6,
    TSFP_SCENE_CATACOMBS = 17,
    TSFP_SCENE_RUSSIAN_CONNECTION = 18,
    TSFP_SCENE_U_GENIX = 22
};
enum {
    TSFP_WEAPON_PISTOL_9MM = 0,
    TSFP_WEAPON_KRUGER = 1,
    TSFP_WEAPON_LX18 = 2,
    TSFP_WEAPON_REVOLVER = 3,
    TSFP_WEAPON_FLARE_GUN = 4,
    TSFP_WEAPON_DISPERSION_GUN = 6,
    TSFP_WEAPON_SNIPER_BOLT = 8,
    TSFP_WEAPON_SNIPER_RIFLE = 9,
    TSFP_WEAPON_FLAMETHROWER = 10,
    TSFP_WEAPON_HARPOON = 11,
    TSFP_WEAPON_SOVIET_RIFLE = 12,
    TSFP_WEAPON_SCIFI_HANDGUN = 14,
    TSFP_WEAPON_FUTURE_SNIPER = 17,
    TSFP_WEAPON_GHOST_GUN = 18,
    TSFP_WEAPON_PLASMA_MACHINE_GUN = 19,
    TSFP_WEAPON_MAG_CHARGER = 20,
    TSFP_WEAPON_K_SMG = 30,
    TSFP_WEAPON_MACHINE_GUN = 31,
    TSFP_WEAPON_DOUBLE_BARREL = 32,
    TSFP_WEAPON_BASEBALL_BAT = 33,
    TSFP_WEAPON_INJECTOR = 38,
    TSFP_WEAPON_SBP500 = 39
};

/* Landmarks in the local coordinates of each Xbox XBR housing mesh. The
 * rifle convention is not shared across assets. Empty entries are unarmed
 * or use a scripted prop rather than a standard weapon model. */
static const TsfpWeaponProfile tsfp_weapon_profiles[] = {
    [TSFP_WEAPON_PISTOL_9MM] = { "pistol9mm_anim", 1, TSFP_WEAPON_GUN, {0,-.037f,-.015f}, {0,0,1}, {0,1,0}, {0,.060f,.301f} },
    [1]  = { "luger_anim", 1, TSFP_WEAPON_GUN, {0,-.084f,-.067f}, {0,0,1}, {0,1,0}, {0,.0353f,.2168f} },
    [TSFP_WEAPON_LX18] = { "glock_anim", 1, TSFP_WEAPON_GUN, {0,-.043f,-.011f}, {0,0,1}, {0,1,0}, {0,.045f,.176f} },
    [3]  = { "magnum_anim", 1, TSFP_WEAPON_GUN, {0,-.061f,-.029f}, {0,0,1}, {0,1,0}, {0,.059f,.368f} },
    [4]  = { "flaregun_anim", 1, TSFP_WEAPON_GUN, {-.030f,-.027f,0}, {.886f,-.464f,0}, {0,1,0}, {.407f,-.106f,0} },
    [5]  = { "assaultshotgun_anim", 1, TSFP_WEAPON_GUN, {0,-.085f,-.019f}, {0,0,1}, {0,1,0}, {0,.073f,.994f} },
    [TSFP_WEAPON_DISPERSION_GUN] = { "futureshotgun_anim", 1, TSFP_WEAPON_GUN, {0,-.067f,-.025f}, {0,0,1}, {0,1,0}, {0,.102f,.637f} },
    [7]  = { "minigun_anim", 1, TSFP_WEAPON_GUN, {.002f,.084f,-.079f}, {0,0,1}, {0,1,0}, {.006f,.042f,1.181f} },
    [TSFP_WEAPON_SNIPER_BOLT] = { "sniperbolt_anim", 1, TSFP_WEAPON_GUN, {-.347f,0,-.110f}, {1,0,0}, {0,0,1}, {.6507f,0,0} },
    [TSFP_WEAPON_SNIPER_RIFLE] = { "sniperrifle_anim", 1, TSFP_WEAPON_GUN, {-.309f,0,-.078f}, {1,0,0}, {0,0,1}, {.6507f,0,0} },
    [TSFP_WEAPON_FLAMETHROWER] = { "flamethrower_anim", 1, TSFP_WEAPON_GUN, {0,.128f,.029f}, {0,0,-1}, {0,-1,0}, {0,.003f,-.835f} },
    [TSFP_WEAPON_HARPOON] = { "harpoon_anim", 1, TSFP_WEAPON_GUN, {0,-.140f,-.022f}, {0,0,1}, {0,1,0}, {0,.070f,.563f} },
    [12] = { "assaultrifle_anim", 1, TSFP_WEAPON_GUN, {0,-.097f,-.008f}, {0,0,1}, {0,1,0}, {0,-.0111f,1.3223f} },
    [13] = { "electrogun_anim", 1, TSFP_WEAPON_GUN, {0,-.142f,-.089f}, {0,0,1}, {0,1,0}, {0,-.024f,.638f} },
    [TSFP_WEAPON_SCIFI_HANDGUN] = { "scifihandgun_anim", 1, TSFP_WEAPON_GUN, {0,-.074f,-.027f}, {0,0,1}, {0,1,0}, {0,.0743f,.4822f} },
    [15] = { "rocketlauncher_anim", 2, TSFP_WEAPON_GUN, {0,-.081f,.030f}, {0,0,1}, {0,1,0}, {0,.089f,.617f} },
    [16] = { "homingrocketlauncher_anim", 1, TSFP_WEAPON_GUN, {0,-.052f,.307f}, {0,0,1}, {0,1,0}, {-.003f,.067f,.526f} },
    [TSFP_WEAPON_FUTURE_SNIPER] = { "fsniper_anim", 1, TSFP_WEAPON_GUN, {0,-.041f,.029f}, {0,0,1}, {0,1,0}, {0,.0501f,1.1209f} },
    [TSFP_WEAPON_GHOST_GUN] = { "ghostgun_anim", 1, TSFP_WEAPON_GUN, {0,-.136f,-.392f}, {0,0,1}, {0,1,0}, {0,-.022f,.765f} },
    [TSFP_WEAPON_PLASMA_MACHINE_GUN] = { "plasmamachinegun_anim", 1, TSFP_WEAPON_GUN, {0,-.143f,.115f}, {0,0,1}, {0,1,0}, {0,.043f,.954f} },
    [TSFP_WEAPON_MAG_CHARGER] = { "magcharger_anim", 1, TSFP_WEAPON_GUN, {0,-.065f,.016f}, {0,0,1}, {0,1,0}, {0,-.007f,.282f} },
    [21] = { "monkeygun_anim", 1, TSFP_WEAPON_GUN, {0,-.065f,.016f}, {0,0,1}, {0,1,0}, {0,-.007f,.282f} },
    [22] = { "grenade_cl", 0, TSFP_WEAPON_PROP, {0,-.017f,-.044f}, {0,0,1}, {0,1,0}, {0} },
    [23] = { "grenade_cl", 0, TSFP_WEAPON_PROP, {0,-.017f,-.044f}, {0,0,1}, {0,1,0}, {0} },
    [24] = { "brick_anim", 1, TSFP_WEAPON_PROP, {-.095f,-.020f,.002f}, {1,0,0}, {0,1,0}, {0} },
    [25] = { "proxmine_anim", 1, TSFP_WEAPON_PROP, {.037f,-.038f,-.056f}, {0,0,1}, {0,1,0}, {0} },
    [26] = { "timedmine_anim", 1, TSFP_WEAPON_PROP, {0,-.038f,-.060f}, {0,0,1}, {0,1,0}, {0} },
    [27] = { "detonator_anim", 1, TSFP_WEAPON_PROP, {0,.006f,.002f}, {0,0,1}, {0,1,0}, {0} },
    [28] = { "remotemine_anim", 1, TSFP_WEAPON_PROP, {0,-.036f,-.078f}, {0,0,1}, {0,1,0}, {0} },
    [29] = { "tnt_anim", 1, TSFP_WEAPON_PROP, {.018f,-.041f,-.050f}, {0,0,1}, {0,1,0}, {0} },
    [TSFP_WEAPON_K_SMG] = { "nemosmg_anim", 1, TSFP_WEAPON_GUN, {0,-.075f,-.070f}, {0,0,1}, {0,1,0}, {0,.041f,.849f} },
    [TSFP_WEAPON_MACHINE_GUN] = { "machinepistol_anim", 1, TSFP_WEAPON_GUN, {0,-.131f,-.032f}, {0,0,1}, {0,1,0}, {0,.003f,.531f} },
    [32] = { "doublebarrelshotgun_anim", 1, TSFP_WEAPON_GUN, {0,-.088f,-.216f}, {0,0,1}, {0,1,0}, {0,.030f,.590f} },
    [33] = { "baseballbat_anim", 1, TSFP_WEAPON_PROP, {.005f,.118f,-.007f}, {0,1,0}, {0,0,-1}, {0} },
    [34] = { "timegrenade", 0, TSFP_WEAPON_PROP, {0,-.008f,-.031f}, {0,0,1}, {0,1,0}, {0} },
    /* The wrist opening is at the positive-X end of the housing. */
    [36] = { "mapboy_anim", 1, TSFP_WEAPON_CUFF, {.087f,0,.0004f}, {1,0,0}, {0,1,0}, {0} },
    [37] = { "mapboy_anim", 1, TSFP_WEAPON_CUFF, {.087f,0,.0004f}, {1,0,0}, {0,1,0}, {0} },
    [TSFP_WEAPON_INJECTOR] = { "dartgun_anim", 1, TSFP_WEAPON_GUN, {0,-.072f,-.175f}, {0,0,1}, {0,1,0}, {0,.068f,.341f} },
    [TSFP_WEAPON_SBP500] = { "sbp500_anim", 1, TSFP_WEAPON_GUN, {.095f,-.053f,0}, {1,0,0}, {0,1,0}, {1.038f,.005f,-.002f} },
    [62] = { "machinepistol_anim", 1, TSFP_WEAPON_GUN, {0,-.131f,-.032f}, {0,0,1}, {0,1,0}, {0,.003f,.531f} },
};

static inline const TsfpWeaponProfile *tsfp_weapon_profile(uint32_t id)
{
    return id < sizeof tsfp_weapon_profiles / sizeof tsfp_weapon_profiles[0] &&
        tsfp_weapon_profiles[id].asset ? &tsfp_weapon_profiles[id] : NULL;
}

static inline unsigned tsfp_weapon_hand(unsigned slot, int main_weapon)
{
    return slot == TSFP_WEAPON_OFF_SLOT && main_weapon ? TSFP_AVATAR_LEFT : TSFP_AVATAR_RIGHT;
}

static inline int tsfp_weapon_basis(XrMatrix4x4f *basis, XrVector3f forward, XrVector3f up)
{
    XrVector3f right;
    XrVector3f_Cross(&right, &up, &forward);
    if (!(XrVector3f_Length(&right) > .001f))
        return 0;
    XrVector3f_Normalize(&right);
    XrVector3f_Normalize(&forward);
    XrVector3f_Cross(&up, &forward, &right);
    *basis = (XrMatrix4x4f){{ right.x,right.y,right.z,0, up.x,up.y,up.z,0,
                            forward.x,forward.y,forward.z,0, 0,0,0,1 }};
    return 1;
}

/* Visual index contacts relative to each grip, in the mounted frame
 * (forward, up in mm). Some XBRs only model the opening. Do not guess
 * for props or models without a distinct contact region. */
static inline XrVector3f tsfp_weapon_contact(uint32_t id)
{
    static const struct { int16_t forward, up; } points[] = {
        [TSFP_WEAPON_PISTOL_9MM] = {98,49}, [TSFP_WEAPON_KRUGER] = {101,42},
        [TSFP_WEAPON_LX18] = {93,46}, [TSFP_WEAPON_REVOLVER] = {89,31},
        [TSFP_WEAPON_FLARE_GUN] = {95,46}, [5] = {99,44},
        [TSFP_WEAPON_SNIPER_BOLT] = {130,26}, [TSFP_WEAPON_SNIPER_RIFLE] = {93,-7},
        [TSFP_WEAPON_HARPOON] = {108,43}, [TSFP_WEAPON_SOVIET_RIFLE] = {94,19},
        [13] = {77,20}, [15] = {52,29}, [TSFP_WEAPON_FUTURE_SNIPER] = {130,15},
        [TSFP_WEAPON_PLASMA_MACHINE_GUN] = {85,15}, [TSFP_WEAPON_K_SMG] = {99,6},
        [TSFP_WEAPON_MACHINE_GUN] = {105,48}, [TSFP_WEAPON_DOUBLE_BARREL] = {127,20},
        [TSFP_WEAPON_INJECTOR] = {80,58}, [62] = {105,48},
    };
    if (id >= sizeof points / sizeof points[0])
        return (XrVector3f){0};
    return (XrVector3f){0, -.001f * points[id].up, -.001f * points[id].forward};
}

/* Both offsets are vectors. Never add the wrist translation twice.
 * Keep the palm mount for incompatible proportions or custom holds. */
static inline XrVector3f tsfp_weapon_fit(uint32_t id, XrVector3f palm, XrQuaternionf aim,
                                       XrVector3f index_offset)
{
    const XrVector3f contact = tsfp_weapon_contact(id);
    if (!contact.z || XrVector3f_Dot(&index_offset, &index_offset) < 1e-8f)
        return palm;
    XrVector3f mounted, delta, result;
    XrQuaternionf_RotateVector3f(&mounted, &aim, &contact);
    XrVector3f_Sub(&delta, &index_offset, &mounted);
    if (!(XrVector3f_Dot(&delta, &delta) <= .065f * .065f))
        return palm;
    XrVector3f_Add(&result, &palm, &delta);
    return result;
}

/* Shared left/right editor adjustments from revision df613c272a4c9373.
 * Offsets use the unpitched preview axes, after the per-hand index fit. */
typedef struct { float up_mm, forward_mm, pitch_deg; } TsfpGripEdit;

static inline TsfpGripEdit tsfp_weapon_grip_edit(uint32_t id)
{
    switch (id) {
    case TSFP_WEAPON_SCIFI_HANDGUN: return (TsfpGripEdit){-47, -30, 0};
    case TSFP_WEAPON_GHOST_GUN:     return (TsfpGripEdit){24, 0, -12.5f};
    case TSFP_WEAPON_DOUBLE_BARREL: return (TsfpGripEdit){-13, -59, 0};
    case TSFP_WEAPON_BASEBALL_BAT:  return (TsfpGripEdit){0, 0, -18};
    case TSFP_WEAPON_INJECTOR:      return (TsfpGripEdit){0, -13, 0};
    default:                        return (TsfpGripEdit){0};
    }
}

static inline XrVector3f tsfp_weapon_grip_shift(TsfpGripEdit edit, XrQuaternionf aim)
{
    const XrVector3f local = {0, -.001f * edit.up_mm, -.001f * edit.forward_mm};
    XrVector3f shift;
    XrQuaternionf_RotateVector3f(&shift, &aim, &local);
    return shift;
}

static inline int tsfp_weapon_target(uint32_t id, int story_scene, XrVector3f palm,
                                     XrQuaternionf aim, XrMatrix4x4f *target)
{
    const TsfpWeaponProfile *profile = tsfp_weapon_profile(id);
    if (!profile || profile->mount == TSFP_WEAPON_CUFF)
        return 0;
    const int story = story_scene != TSFP_WEAPON_NO_STORY;
    const int u_genix = story_scene == TSFP_SCENE_BREAKING_AND_ENTERING || story_scene == TSFP_SCENE_U_GENIX;

    const TsfpGripEdit edit = tsfp_weapon_grip_edit(id);
    if (edit.up_mm || edit.forward_mm) {
        const XrVector3f shift = tsfp_weapon_grip_shift(edit, aim);
        XrVector3f_Add(&palm, &palm, &shift);
    }
    XrVector3f aim_forward = {0,0,-1}, aim_up = {0,-1,0};
    if (edit.pitch_deg) {
        /* The neutral editor's +X is -X in the controller frame. Rotate
         * the parent frame so the story bat keeps its extra quarter turn. */
        const float angle = edit.pitch_deg * .01745329252f;
        const float s = sinf(angle), c = cosf(angle);
        aim_forward = (XrVector3f){0,-s,-c};
        aim_up = (XrVector3f){0,-c,s};
    }
    XrVector3f forward, up;
    XrQuaternionf_RotateVector3f(&forward, &aim, &aim_forward);
    XrQuaternionf_RotateVector3f(&up, &aim, &aim_up);
    XrVector3f model_up = profile->up;
    if (u_genix && id == TSFP_WEAPON_SBP500)
        model_up = (XrVector3f){-model_up.x, -model_up.y, -model_up.z};
    XrMatrix4x4f model_basis, hand_basis, from_model_basis;
    if (!tsfp_weapon_basis(&model_basis, profile->forward, model_up) ||
        !tsfp_weapon_basis(&hand_basis, forward, up))
        return 0;
    XrMatrix4x4f_InvertRigidBody(&from_model_basis, &model_basis);
    if (story && id == TSFP_WEAPON_BASEBALL_BAT) {
        /* Pitch toward the top of the hand, around the grip. */
        const XrMatrix4x4f pitch_up = {{1,0,0,0, 0,0,-1,0, 0,1,0,0, 0,0,0,1}};
        XrMatrix4x4f pitched_hand;
        XrMatrix4x4f_Multiply(&pitched_hand, &hand_basis, &pitch_up);
        XrMatrix4x4f_Multiply(target, &pitched_hand, &from_model_basis);
    } else {
        XrMatrix4x4f_Multiply(target, &hand_basis, &from_model_basis);
    }
    /* Apply the translation last so any scene-specific rotation pivots
     * about the same point, even on the off hand and in dual wield. */
    XrVector3f grip, center;
    XrMatrix4x4f_TransformVector3f(&grip, target, &profile->grip);
    XrVector3f_Sub(&center, &palm, &grip);
    tsfp_matrix_set_position(target, center);
    return 1;
}

static inline int tsfp_weapon_cuff_target(const TsfpWeaponProfile *profile, XrVector3f wrist,
                                         const XrMatrix4x4f *forearm, unsigned hand, XrMatrix4x4f *target)
{
    XrVector3f toward_wrist;
    const XrVector3f elbow = tsfp_matrix_position(forearm);
    XrVector3f_Sub(&toward_wrist, &wrist, &elbow);
    if (!(XrVector3f_Length(&toward_wrist) > .05f))
        return 0;
    XrVector3f_Normalize(&toward_wrist);

    /* Cortez's mirrored forearm meshes have their outer surface on +/-Z.
     * Use the posed forearm so wrist flexion cannot roll the cuff. */
    const float side = hand == TSFP_AVATAR_RIGHT ? 1.f : -1.f;
    const XrVector3f outside = {side * forearm->m[8], side * forearm->m[9], side * forearm->m[10]};
    XrMatrix4x4f cuff_basis, arm_basis, from_cuff_basis;
    if (!tsfp_weapon_basis(&cuff_basis, profile->forward, profile->up) ||
        !tsfp_weapon_basis(&arm_basis, toward_wrist, outside))
        return 0;
    XrMatrix4x4f_InvertRigidBody(&from_cuff_basis, &cuff_basis);
    /* Allow room around the glove while keeping the housing short along the arm. */
    /* In the mount frame, turn -90 degrees around X and roll 180 around
     * the cuff's resulting long axis. Translate below to keep its opening fixed. */
    const XrMatrix4x4f turn = {{-1,0,0,0, 0,0,1,0, 0,1,0,0, 0,0,0,1}};
    XrMatrix4x4f turned_arm, scale, scaled_arm;
    XrMatrix4x4f_Multiply(&turned_arm, &arm_basis, &turn);
    XrMatrix4x4f_CreateScale(&scale, 1.35f, 1.35f, .70f);
    XrMatrix4x4f_Multiply(&scaled_arm, &turned_arm, &scale);
    XrMatrix4x4f_Multiply(target, &scaled_arm, &from_cuff_basis);

    /* In the forearm basis, +Y points outward and +Z points toward the wrist. */
    const XrVector3f placement = {0, .050f, -.165f};
    XrVector3f opening, offset, center;
    XrMatrix4x4f_TransformVector3f(&opening, target, &profile->grip);
    XrMatrix4x4f_TransformVector3f(&offset, &arm_basis, &placement);
    XrVector3f_Add(&center, &wrist, &offset);
    XrVector3f_Sub(&center, &center, &opening);
    tsfp_matrix_set_position(target, center);
    return 1;
}

static inline int tsfp_weapon_correction(const XrMatrix4x4f *source, const XrMatrix4x4f *target,
                                        XrMatrix4x4f *camera_move)
{
    const float *m = source->m;
    const XrVector3f x = {m[0],m[1],m[2]}, y = {m[4],m[5],m[6]}, z = {m[8],m[9],m[10]};
    XrVector3f cross;
    XrVector3f_Cross(&cross, &x, &y);
    if (!XrMatrix4x4f_IsAffine(source, 1e-4f) || !(fabsf(XrVector3f_Dot(&cross, &z)) > 1e-6f))
        return 0;
    XrMatrix4x4f from_source;
    XrMatrix4x4f_Invert(&from_source, source);
    XrMatrix4x4f_Multiply(camera_move, target, &from_source);
    for (unsigned i = 0; i < 16; ++i)
        if (!isfinite(camera_move->m[i]))
            return 0;
    return 1;
}

static inline void tsfp_weapon_bore(const TsfpWeaponProfile *profile, const XrMatrix4x4f *target,
                                   XrVector3f *muzzle, XrVector3f *direction)
{
    XrMatrix4x4f_TransformVector3f(muzzle, target, &profile->muzzle);
    const XrVector3f origin = tsfp_matrix_position(target);
    XrMatrix4x4f_TransformVector3f(direction, target, &profile->forward);
    XrVector3f_Sub(direction, direction, &origin);
    XrVector3f_Normalize(direction);
}

static inline void tsfp_weapon_world_bore(const XrMatrix4x4f *world_from_camera,
                                         XrVector3f camera_muzzle, XrVector3f camera_direction,
                                         XrVector3f *muzzle, XrVector3f *direction)
{
    XrMatrix4x4f rotation = *world_from_camera;
    tsfp_matrix_set_position(&rotation, (XrVector3f){0});
    XrMatrix4x4f_TransformVector3f(muzzle, world_from_camera, &camera_muzzle);
    XrMatrix4x4f_TransformVector3f(direction, &rotation, &camera_direction);
    XrVector3f_Normalize(direction);
}

/* Keep the game's relative projectile and tracer directions around the bore. */
static inline void tsfp_weapon_aim_shot(XrVector3f ray, XrVector3f directions[3])
{
    const XrVector3f old_ray = directions[0];
    if (XrVector3f_Length(&old_ray) > .001f) {
        const XrQuaternionf rotation = tsfp_arm_rotation(old_ray, ray, (XrVector3f){0,1,0});
        for (unsigned i = 1; i < 3; ++i) {
            const XrVector3f direction = directions[i];
            XrQuaternionf_RotateVector3f(&directions[i], &rotation, &direction);
        }
    }
    directions[0] = ray;
}

#endif
