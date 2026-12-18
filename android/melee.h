#ifndef TSFP_MELEE_H
#define TSFP_MELEE_H

#include "weapon_mount.h"

enum {
    TSFP_SWING_MAX_GAP_NS = 70000000,
    TSFP_SWING_EDGE_NS = 100000000,
    TSFP_SWING_COOLDOWN_NS = 280000000,
    TSFP_SWING_HIT_WINDOW_NS = 550000000
};

static inline int tsfp_melee_weapon(uint32_t id)
{
    const TsfpWeaponProfile *profile = tsfp_weapon_profile(id);
    return id == TSFP_WEAPON_BASEBALL_BAT || (profile && profile->mount == TSFP_WEAPON_GUN);
}

typedef struct {
    XrVector3f grip, tip;
} TsfpMeleeSegment;

typedef struct {
    XrTime time, rearm;
    TsfpMeleeSegment last, start;
    unsigned fast_frames;
    int sweeping, spent;
} TsfpSwing;

static inline TsfpMeleeSegment tsfp_melee_segment(uint32_t id, const XrMatrix4x4f *pose)
{
    const TsfpWeaponProfile *profile = tsfp_weapon_profile(id);
    /* Indexed vertices of baseballbat_anim node 1 end at local Y = .94936 m.
     * Use the mounted matrix so both the story pitch and grip edit apply. */
    const XrVector3f end = id == TSFP_WEAPON_BASEBALL_BAT ?
        (XrVector3f){.005f, .94936f, -.007f} : profile->muzzle;
    TsfpMeleeSegment segment;
    XrMatrix4x4f_TransformVector3f(&segment.grip, pose, &profile->grip);
    XrMatrix4x4f_TransformVector3f(&segment.tip, pose, &end);
    return segment;
}

static inline float tsfp_melee_distance(XrVector3f a, XrVector3f b)
{
    XrVector3f delta;
    XrVector3f_Sub(&delta, &a, &b);
    return XrVector3f_Length(&delta);
}

/* Only anchor-relative controller movement counts. Walking, turning the
 * game camera and looking around must not accumulate swing distance. */
static inline int tsfp_swing_step(TsfpSwing *swing, XrTime time, TsfpMeleeSegment pose,
                                  int bat, TsfpMeleeSegment *from)
{
    const TsfpMeleeSegment old = swing->last;
    const XrTime elapsed = time - swing->time;
    const int continuous = swing->time && elapsed >= 3000000 && elapsed <= TSFP_SWING_MAX_GAP_NS;
    swing->last = pose;
    swing->time = time;
    if (!continuous) {
        *swing = (TsfpSwing){.last = pose, .time = time};
        return 0;
    }
    const float dt = (float)elapsed * 1e-9f;
    const float hand = tsfp_melee_distance(old.grip, pose.grip) / dt;
    const float tip = tsfp_melee_distance(old.tip, pose.tip) / dt;
    if (!(hand <= 10.f && tip <= 22.f)) {
        *swing = (TsfpSwing){.last = pose, .time = time};
        return 0;
    }
    /* Require a slow interval between strikes. A fast aim correction with
     * a long gun should not count just because the muzzle moved quickly. */
    const float speed = fmaxf(hand, tip);
    if (speed < .85f)
        swing->spent = 0;
    if (swing->spent || time < swing->rearm || speed < (swing->fast_frames ? 1.1f : 1.8f) ||
        (!bat && hand < .65f)) {
        swing->fast_frames = 0;
        swing->sweeping = 0;
        return 0;
    }
    if (!swing->fast_frames++)
        swing->start = old;
    if (!swing->sweeping && (swing->fast_frames < 2 ||
        fmaxf(tsfp_melee_distance(swing->start.grip, pose.grip),
              tsfp_melee_distance(swing->start.tip, pose.tip)) < .10f))
        return 0;
    /* Include the run-up on the first qualifying sample, then only the
     * latest interval. Never bridge the entire arc with a single chord. */
    swing->sweeping = 1;
    *from = swing->start;
    swing->start = pose;
    return 1;
}

static inline TsfpMeleeSegment tsfp_melee_world(const XrMatrix4x4f *world, TsfpMeleeSegment s)
{
    TsfpMeleeSegment result;
    XrMatrix4x4f_TransformVector3f(&result.grip, world, &s.grip);
    XrMatrix4x4f_TransformVector3f(&result.tip, world, &s.tip);
    return result;
}

/* Sweep the shaft against the actor's vertical capsule. Sample along its
 * length, with continuous travel between frames even for a fast tip. */
static inline float tsfp_melee_contact(TsfpMeleeSegment from, TsfpMeleeSegment to,
                                       XrVector3f base, XrVector3f upper)
{
    float nearest = INFINITY;
    for (int i = 0; i <= 10; ++i) {
        XrVector3f a, b, delta;
        XrVector3f_Lerp(&a, &from.grip, &from.tip, i * .1f);
        XrVector3f_Lerp(&b, &to.grip, &to.tip, i * .1f);
        XrVector3f_Sub(&delta, &b, &a);
        const float horizontal = delta.x * delta.x + delta.z * delta.z;
        /* Test the closest approach to the vertical axis and each end cap. */
        for (int j = 0; j < 3; ++j) {
            const float y = j == 2 ? upper.y : base.y;
            const float dy = j ? delta.y : 0.f;
            const float t = ((base.x - a.x) * delta.x + (y - a.y) * dy +
                             (base.z - a.z) * delta.z) / fmaxf(1e-9f, horizontal + dy * dy);
            XrVector3f p;
            XrVector3f_Lerp(&p, &a, &b, fminf(1.f, fmaxf(0.f, t)));
            const XrVector3f axis = {base.x, fminf(upper.y, fmaxf(base.y, p.y)), base.z};
            nearest = fminf(nearest, tsfp_melee_distance(p, axis));
        }
    }
    return nearest;
}

#endif
