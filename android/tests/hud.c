/* Link with quest_guest_hooks.c and stereo_probe.c, with dead stripping.
 * Exercise the real call-site dispatch, guest batch boundaries and TLS. */
#include "quest_guest_hooks.h"
#include "recomp/gen/recomp_funcs.h"
#include "stereo_probe.h"
#include <assert.h>
#include <stdio.h>

extern void tsfp_quest_chapter_title(void (*draw)(void));

ptrdiff_t g_xbox_mem_offset;
RECOMP_TLS tsfp_status_flags g_status_flags;
RECOMP_TLS uint32_t g_eax, g_ecx, g_edx, g_esp, g_seh_ebp;
static uint32_t memory[64];
static int stereo, flushes, draws;

int tsfp_xr_world_active(void) { return stereo; }

void sub_00022FF0(void)
{
    assert(!MEM32(g_esp));
    assert(tsfp_stereo_hud_draw() == flushes);
    ++flushes;
    g_eax = g_ecx = g_edx = g_seh_ebp = 0;
    g_status_flags = (tsfp_status_flags){0};
    g_esp += 4;
}

static void widget(void)
{
    assert(tsfp_stereo_hud_draw() == stereo && flushes == stereo);
    assert(g_eax == 1 && g_ecx == 2 && g_edx == 3 && g_seh_ebp == 4);
    assert(g_status_flags.value == TSFP_FLAG_CF);
    assert(g_esp == 128 && MEM32(g_esp) == 0x1234);
    ++draws;
    g_eax = 5;
    g_status_flags.value = TSFP_FLAG_ZF;
    g_esp += 4;
}

void sub_0014FF20(void) { widget(); }
void sub_000C9DE0(void) { widget(); }
void sub_0014D480(void)
{
    /* 14D480 tail-calls the wrapped chapter title on the Story path. */
    tsfp_quest_chapter_title(widget);
}

static void check(TsfpGuestCallee draw)
{
    for (stereo = 0; stereo <= 1; ++stereo) {
        draws = flushes = 0;
        g_esp = 128;
        MEM32(g_esp) = 0x1234;
        g_eax = 1;
        g_ecx = 2;
        g_edx = 3;
        g_seh_ebp = 4;
        g_status_flags = (tsfp_status_flags){TSFP_FLAG_CF, TSFP_STATUS_FLAGS};
        draw();
        assert(draws == 1 && flushes == 2 * stereo && !tsfp_stereo_hud_draw());
        assert(g_esp == 132 && g_eax == 5 && g_seh_ebp == 4);
        assert(g_status_flags.value == TSFP_FLAG_ZF && g_status_flags.known == TSFP_STATUS_FLAGS);
    }
}

int main(void)
{
    g_xbox_mem_offset = (ptrdiff_t)(uintptr_t)memory;
    check(RECOMP_DIRECT_CALLEE_AT(0x1CE9D1, sub_0014FF20));
    check(RECOMP_DIRECT_CALLEE_AT(0x3C858, sub_000C9DE0));
    check(RECOMP_DIRECT_CALLEE_AT(0x1CF35D, sub_0014D480));
    check(RECOMP_DIRECT_CALLEE_AT(0x1CF51E, sub_0014D480));
    /* The inset source copy and frame transitions stay outside the panel. */
    assert(RECOMP_DIRECT_CALLEE_AT(0xC9DCE, widget) == widget);
    assert(RECOMP_DIRECT_CALLEE_AT(0x1CF424, widget) == widget);
    assert(RECOMP_DIRECT_CALLEE_AT(0x1CF5E0, widget) == widget);
    puts("HUD: per-view, inset, both shared paths, nested title and flat mode passed");
    return 0;
}
