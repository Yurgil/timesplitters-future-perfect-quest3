#ifndef TSFP_SCOPE_CONTROLS_H
#define TSFP_SCOPE_CONTROLS_H

#include "recomp_pad.h"
#include "sniper_scope.h"

typedef struct {
    TsfpScopeTarget target;
    uint32_t previous_buttons;
    unsigned zoom;
    int requested;
} TsfpScopeControls;

static inline int tsfp_scope_controls_open(const TsfpScopeControls *scope)
{
    return scope->requested && scope->target.optic_present;
}

static inline uint32_t tsfp_scope_controls(TsfpScopeControls *scope, TsfpScopeTarget target,
                                           uint32_t buttons, int tracked, int calibrating)
{
    const uint32_t pressed = buttons & ~scope->previous_buttons;
    scope->previous_buttons = buttons;
    if (!tsfp_scope_same_target(target, scope->target) || !tracked)
        scope->requested = 0;
    scope->target = target;
    if (!target.model)
        return buttons;

    /* Block the guest's full-camera aim for these weapons even in the
     * pistol's primary mode. Otherwise a latched guest aim becomes a
     * flat scope the moment the player attaches the optic. */
    buttons &= ~RECOMP_PAD_RIGHT_THUMB;
    if (tracked && !calibrating && (pressed & RECOMP_PAD_RIGHT_THUMB)) {
        scope->requested = !scope->requested;
        scope->zoom = 0;
    }
    /* Keep the player's aim request on the same pistol when its optic is
     * removed. Refitting brings the lens back without another stick click. */
    if (!tsfp_scope_controls_open(scope))
        return buttons;

    const TsfpScopeProfile *profile = tsfp_scope_profile(target.id);
    if (profile && profile->optic_node) {
        /* Y still toggles the game's attachment. X cycles local zoom so
         * all steps remain reachable without intercepting the mode switch. */
        if (pressed & RECOMP_PAD_DPAD_DOWN)
            scope->zoom = (scope->zoom + TSFP_SCOPE_ZOOM_STEPS - 1) % TSFP_SCOPE_ZOOM_STEPS;
        return buttons & ~RECOMP_PAD_DPAD_DOWN;
    }
    if ((pressed & RECOMP_PAD_DPAD_UP) && scope->zoom + 1 < TSFP_SCOPE_ZOOM_STEPS)
        ++scope->zoom;
    if ((pressed & RECOMP_PAD_DPAD_DOWN) && scope->zoom)
        --scope->zoom;
    return buttons & ~(RECOMP_PAD_DPAD_UP | RECOMP_PAD_DPAD_DOWN);
}

#endif
