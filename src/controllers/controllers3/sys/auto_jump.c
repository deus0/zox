// auto jump (setting auto_jump): a grounded player walking into a block with air over it, and over its head, jumps
//  (step_ahead, items/fun/step.c, as npcs hop)
#define auto_jump_min_speed 0.2f

void player_auto_jump_system(iter* it) {
    zox_sys_on_begin();
    if (!auto_jump) {
        zox_sys_on_end();
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value != zox_player_state_playing) {
            continue;
        }
        const entity character = zox_get_link(world, e, CharacterLink);
        if (!zox_valid(character) || !zox_has(character, Character3) || zox_has(character, DisableMovement) ||
            !zox_getv(character, CanJump) || zox_getv(character, Grounded) != ground_state_grounded || zox_has(character, InWater)) {
            continue;
        }
        // along the ground, under its gravity (any way: a gravity cube's flip)
        const float3 velocity = physics3_flatten(zox_getv(character, Velocity3D), character_up(world, character));
        const float speed = float3_length(velocity);
        if (speed > auto_jump_min_speed && step_ahead(world, character, float3_scale(velocity, 1 / speed))) {
            zox_setv(character, JumpState, jump_state_trigger);
        }
    }
    zox_sys_on_end();
} zoxd_system(player_auto_jump_system);
