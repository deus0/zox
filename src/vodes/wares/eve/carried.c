// a ware taken in the hand is gone from its display and on the actionbar, let go of it's back
void ware_carried_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        set_children_render_disabled(world, zox_get_link(world, e, CarryLink), 1);
        carry_slot_show(world, e);
    }
}

// CarryLink's one unlink callback, a frame's all together: paid for (deleted, 0), put back, or another taken in its place
//  (shown as it was taken). Run while the workers are (unlink_system): it makes no entity
void ware_let_go(ecs* world, entity character, entity ware) {
    if (zox_valid(ware) && !ware_carried(world, ware)) {
        set_children_render_disabled(world, ware, 0);
    }
    if (zox_valid(character)) {
        if (!zox_is_linked_any(world, character, CarryLink)) {
            carry_slot_hide(world, character);
        }
        if (zox_has(character, ActiveActionDirty)) {
            zox_setv(character, ActiveActionDirty, zox_dirty_trigger);  // out of its hand (actions/sys/hold.c)
        }
    }
}

// dead with one
void ware_carrier_died_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_set_link(world, it->entities[i], CarryLink, 0);
    }
}

// a player's actionbar opened (paused and back) with one in hand
void carry_bar_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity canvas = zox_get_parent(world, it->entities[i]), player = zox_valid(canvas) ? zox_get_link(world, canvas, PlayerLink) : 0;
        const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
        if (zox_valid(character)) {
            carry_slot_show(world, character);
        }
    }
}
