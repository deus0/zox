/*
 * +--------------------------------------------------------------+
 * | Zox Module: Beds                                             |
 * |                                                              |
 * |  Sleep - Lie Down - Eyes Close - Wake                        |
 * |                                                              |
 * |  Uses: Characters - Cameras - Huds - Activations             |
 * |                                                              |
 * +--------------------------------------------------------------+
 *
 *  - a right click on a bed (BlockBed, activations) puts its character to sleep: character_sleep, Sleeping
 *  - asleep (on_sleeping): lying on the bed, its head on the pillow, still (DisableMovement, DisableGravity, NoClip);
 *    a player's eyes close (its camera's CameraLids), its mouse is let go and a window with "Wake" shows
 *  - a player asleep is in its sleeping state (zox_player_state_sleeping): its controls off, its window navigated
 *  - "Wake" (or character_wake, npcs later, or dying) adds Waking: on_waking stands it beside the bed, opens the eyes
 *  - getting on and off is a climb (SleepMotion, sleep_motion_system): up onto the mattress, then down onto its back
 *  - a player's respawn point (HomePosition, a toast when it moves), healing faster asleep (sleep_regen_mul)
 *  - later: skipping the night (day and night), saving the respawn point
 */
#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_beds(ecs* world) {
    zox_module(beds);
    zox_components_beds(world);
    zox_systems_beds(world);
    zox_events_beds(world);
#if defined(zox_tests) && !defined(zox_module_universe)
    zox_tsts_beds(world);
#endif
}
