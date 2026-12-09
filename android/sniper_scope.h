#ifndef TSFP_SNIPER_SCOPE_H
#define TSFP_SNIPER_SCOPE_H

#include "stereo_math.h"
#include "weapon_mount.h"

enum { TSFP_SCOPE_ZOOM_STEPS = 3 };

typedef struct TsfpScopeGeometry {
    XrVector3f center, muzzle, forward, right, up;
    float radius;
} TsfpScopeGeometry;

typedef struct {
    XrVector3f center;
    float radius;
    /* Zero uses the receiver in either mode. The two detachable scopes
     * use their own XBR node and exist only with alternate fire selected. */
    unsigned optic_node;
} TsfpScopeProfile;

typedef struct TsfpScopeTarget {
    uint32_t id, model;
    unsigned hand;
    int optic_present;
} TsfpScopeTarget;

static inline const TsfpScopeProfile *tsfp_scope_profile(uint32_t id)
{
    /* From the Xbox housing meshes: above the bolt rifle's rear sight,
     * behind the Sniper Rifle's rear glass and the Future Sniper's optic. */
    static const TsfpScopeProfile bolt = {{-.270f, -.001f, .052f}, .031f, 0};
    static const TsfpScopeProfile rifle = {{-.329f, -.0003f, .0598f}, .030f, 0};
    static const TsfpScopeProfile future = {{.001f, .140f, .207f}, .038f, 0};
    /* Rear apertures measured in the animated nodes of pistol9mm_anim and
     * glock_anim. Their local optical axes are X, not the receiver's Z. */
    static const TsfpScopeProfile pistol = {{-.007f, .00346f, -.00185f}, .023f, 6};
    static const TsfpScopeProfile lx18 = {{-.122f, .027f, .0335f}, .0095f, 5};
    switch (id) {
    case TSFP_WEAPON_PISTOL_9MM: return &pistol;
    case TSFP_WEAPON_LX18: return &lx18;
    case TSFP_WEAPON_SNIPER_BOLT: return &bolt;
    case TSFP_WEAPON_SNIPER_RIFLE: return &rifle;
    case TSFP_WEAPON_FUTURE_SNIPER: return &future;
    default: return NULL;
    }
}

static inline int tsfp_scope_optic_present(const TsfpScopeProfile *profile, uint32_t fire_mode)
{
    /* Xbox 1B9B80 writes the committed mode. 1B7DF0 checks for value 1
     * on definitions with an alternate-only scope. */
    return profile && (!profile->optic_node || fire_mode == 1);
}

static inline int tsfp_scope_same_target(TsfpScopeTarget a, TsfpScopeTarget b)
{
    return a.model == b.model && a.id == b.id && a.hand == b.hand;
}

static inline TsfpScopeGeometry tsfp_scope_geometry(uint32_t id, const TsfpScopeProfile *scope,
                                                    int story_scene, const XrMatrix4x4f *mount)
{
    const TsfpWeaponProfile *weapon = tsfp_weapon_profile(id);
    TsfpScopeGeometry result = {.radius = scope->radius};
    tsfp_weapon_bore(weapon, mount, &result.muzzle, &result.forward);
    XrVector3f center = scope->center;
    /* The water-tower pickup reports Xbox weapon ID 8 with the
     * sniperrifle_anim housing. Its rear rim is at X = -0.3242 m. */
    if (id == TSFP_WEAPON_SNIPER_BOLT && story_scene == TSFP_SCENE_RUSSIAN_CONNECTION)
        center = (XrVector3f){-.334f, -.0003f, .0598f};
    if (id == TSFP_WEAPON_FUTURE_SNIPER && story_scene == TSFP_SCENE_TIME_TO_SPLIT)
        center.y += .005f;
    if (!scope->optic_node)
        XrMatrix4x4f_TransformVector3f(&result.center, mount, &center);
    const XrVector3f origin = tsfp_matrix_position(mount);
    XrMatrix4x4f_TransformVector3f(&result.up, mount, &weapon->up);
    XrVector3f_Sub(&result.up, &result.up, &origin);
    XrVector3f_Cross(&result.right, &result.forward, &result.up);
    XrVector3f_Normalize(&result.right);
    XrVector3f_Cross(&result.up, &result.right, &result.forward);
    return result;
}

static inline int tsfp_scope_place_animated_lens(TsfpScopeGeometry *scope, const TsfpScopeProfile *profile,
                                                const XrMatrix4x4f *optic)
{
    if (!XrMatrix4x4f_IsAffine(optic, 1e-4f))
        return 0;
    const float *m = optic->m;
    XrVector3f forward = {m[0], m[1], m[2]}, right;
    if (XrVector3f_Dot(&forward, &scope->forward) < 0)
        forward = (XrVector3f){-m[0], -m[1], -m[2]};
    XrVector3f_Cross(&right, &forward, &scope->up);
    const float length = XrVector3f_Length(&right);
    if (!isfinite(length) || length < 1e-4f)
        return 0;
    XrMatrix4x4f_TransformVector3f(&scope->center, optic, &profile->center);
    if (!isfinite(scope->center.x) || !isfinite(scope->center.y) || !isfinite(scope->center.z))
        return 0;
    /* Keep the reticle upright relative to the gun while following the optic
     * plane. The magnified camera still follows the trajectory of the shot. */
    XrVector3f_Normalize(&right);
    XrVector3f_Normalize(&forward);
    scope->right = right;
    XrVector3f_Cross(&scope->up, &right, &forward);
    return 1;
}

static inline XrView tsfp_scope_view(uint32_t id, const TsfpScopeGeometry *scope, unsigned zoom,
                                    const XrPosef *anchor)
{
    /* A 6 cm lens at arm's length subtends about 6 degrees. The view must
     * be narrower than that to enlarge the scene even at the first step. */
    static const float half_angles[TSFP_SCOPE_ZOOM_STEPS] = {.032f, .019f, .011f};
    const TsfpScopeProfile *profile = tsfp_scope_profile(id);
    /* Keep pistol optics lower-powered at a comparable apparent size, while
     * still magnifying through the smaller physical apertures. */
    const float scale = profile && profile->optic_node ? 1.4f * profile->radius / .030f : 1.f;
    const float angle = half_angles[zoom] * scale;
    const XrVector3f r = scope->right, u = scope->up, f = scope->forward;
    const XrMatrix4x4f rotation = {{
        r.x, r.y, r.z, 0, u.x, u.y, u.z, 0, -f.x, -f.y, -f.z, 0, 0, 0, 0, 1
    }};
    XrPosef camera = {.position = scope->muzzle};
    XrMatrix4x4f_GetRotation(&camera.orientation, &rotation);
    XrView view = {.type = XR_TYPE_VIEW, .fov = {-angle, angle, angle, -angle}};
    XrPosef_Multiply(&view.pose, anchor, &camera);
    return view;
}

#endif
