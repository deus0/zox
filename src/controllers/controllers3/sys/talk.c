// a use finds who a player's character talks to, its target (Target), and asks to (TriggerTalk, dialogues answers)
//  - first person who its ray is on, an XR hand (a caster for a character: CharacterLink) who its own is on
//  - its body seen (third person, from above, a platformer) who its ray is on too, else the closest in front of it; no one
//    when its ray's on a block with a use, a door: that's what it uses (block_activate_system)
//  - no one while it's on a ware (WareLook): that's what it takes (ware_take_system)
void player_talk_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TriggerActionB);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TriggerActionB, trigger);
        if (trigger->value != zox_dirty_active || zox_is_linked_any(world, e, WareLook)) {
            continue;
        }
        const entity linked = zox_get_link(world, e, CharacterLink);
        const entity character = zox_valid(linked) ? linked : e;
        if (!zox_valid(zox_get_link(world, character, PlayerLink))) {
            continue;
        }
        const RaycastVoxelData* ray = raycast_of(world, e);
        entity target = ray && ray->result == rayhit_character ? ray->chunk : 0;
        if (character == e && player3_camera_mode(world, character) != zox_camera_state_first_person &&
            !(zox_valid(target) && zox_is_linked_any(world, target, Dialogue))) {
            target = block_use_aimed(world, e) ? 0 : talk_closest(world, character);
        }
        if (target) {
            zox_setv(character, Target, target);
            zox_add(character, TriggerTalk);
        }
    }
    zox_sys_on_end();
} zoxd_system(player_talk_system);
