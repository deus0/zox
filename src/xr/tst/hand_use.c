// tst: xr_hand_use, a character's use is its left hand's, on bare entities (xr_hand_use_event)
//  - its rays its hands' (RaycastHanded): told to use (TriggerActionB), its left controller is too, the same moment: a
//    frame late the door it aimed at never opened (tst xr_door, 2026-12-28)
//  - its rays its head's, or the controller another's: the controller's told nothing
//  - run: bash bsh/tst.sh xr_hand_use
static byte zox_tst_xr_hand_use_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_xr_hand_use_check(ecs* world) {
    const entity kept = xr_controllers[xr_hand_left];
    const entity device = xr_controllers[xr_hand_left] = zox_new();
    const entity character = zox_new(), other = zox_new();
    zox_setv(device, TriggerActionB, 0);
    zox_set_link(world, device, CharacterLink, character);
    zox_setv(character, TriggerActionB, zox_dirty_trigger);
    zox_tst_check(!zox_getv(device, TriggerActionB), "its head's rays: its hand was told to use");
    zox_setv(character, TriggerActionB, 0);
    zox_add(character, RaycastHanded);
    zox_add(other, RaycastHanded);
    zox_setv(other, TriggerActionB, zox_dirty_trigger);
    zox_tst_check(!zox_getv(device, TriggerActionB), "another's use told its hand to");
    zox_setv(character, TriggerActionB, zox_dirty_trigger);
    zox_tst_check(zox_getv(device, TriggerActionB) == zox_dirty_trigger, "told to use, its hand wasn't");
    xr_controllers[xr_hand_left] = kept;
    zox_delete(device);
    zox_delete(character);
    zox_delete(other);
}

static void zox_tsts_xr_hand_use(ecs* world) {
    zox_tst_add("xr_hand_use", zox_tst_xr_hand_use_ready, zox_tst_xr_hand_use_check, 30);
    zox_tst_set_setup("xr_hand_use", NULL, 1);
}
