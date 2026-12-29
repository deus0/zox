// the ware each caster's ray is on (WareLook): a player's character's, a headset's hands' each its own. None while its player isn't playing
void ware_look_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity linked = zox_get_link(world, e, CharacterLink), user = zox_valid(linked) ? linked : e;
        const entity ware = ware_looker_plays(world, user) ? ware_aimed(world, e, user) : 0;
        if (ware != zox_get_link(world, e, WareLook)) {
            zox_set_link(world, e, WareLook, ware);
        }
    }
    zox_sys_on_end();
} zoxd_system(ware_look_system);

// a use on a ware takes it in the hand, what's carried already back to its place (one at a time, CarryLink). On the place of what's
//  carried it puts that back
void ware_take_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TriggerActionB);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TriggerActionB, trigger);
        const entity ware = zox_get_link(world, e, WareLook), linked = zox_get_link(world, e, CharacterLink);
        if (trigger->value == zox_dirty_active && zox_valid(ware)) {
            const entity user = zox_valid(linked) ? linked : e;
            zox_set_link(world, user, CarryLink, ware == zox_get_link(world, user, CarryLink) ? 0 : ware);
        }
    }
    zox_sys_on_end();
} zoxd_system(ware_take_system);

// one looked at turns about where it lies (its mesh: WareLookedAt)
#define ware_turn_speed 1.0     // radians a second
void ware_turn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_out(LocalRotation3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(LocalRotation3D, turn);
        turn->value = quaternion_from_axis_angle(float3_up, (float) fmod(zox_current_time * ware_turn_speed, 2 * M_PI));
    }
    zox_sys_on_end();
} zoxd_system(ware_turn_system);
