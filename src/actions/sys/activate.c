// NOTE: Starts Warmups when action equiped
void action_activate_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TriggerActionA);
    zox_sys_in(ActiveAction);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TriggerActionA, trigger);
        zox_sys_i(ActiveAction, action);
        if (trigger->value != zox_dirty_active) {
            continue;
        }
        entity e2 = action->value;
        if (!zox_valid(e2)) {
            if (dbg_log) {
                zox_log("[%s]'s Active Action is empty", zox_getn(e));
            }
            continue;
        }
        if (zox_has(e2, ActionOwnUse)) {
            continue;
        }
        // playing dead, only play dead is used (getting up)
        if (zox_has(e, PlayingDead) && !zox_has(e2, PlayDead)) {
            continue;
        }
        // a weapon's skill, its weapon not drawn yet (reaching for it: fun/wield.c), waits for it
        const entity slot = wield_slot(world, e, e2);
        if (slot && !zox_has(slot, SlotDrawn)) {
            continue;
        }
        if (timer_busy(world, e2)) {
            continue;
        }
        zox_set(e2, ActivateBegin, { zox_dirty_trigger });
        if (dbg_log) {
            zox_log(" - [%s] Action [%s] Begins", zox_get_name(e), zox_get_name(e2));
        }
    }
    zox_sys_on_end();
} zoxd_system(action_activate_system);
