// lerp_to_entity_system's 2D twin
void lerp_to_entity2_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(AnimationState);
    zox_sys_in(AnimationPositionStart);
    zox_sys_in(LerpToTarget);
    zox_sys_in(AnimationStart);
    zox_sys_in(AnimationDelay);
    zox_sys_in(AnimationLength);
    zox_sys_out(Position2);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(AnimationState, state);
        zox_sys_i(AnimationPositionStart, from);
        zox_sys_i(LerpToTarget, target);
        zox_sys_i(AnimationStart, start);
        zox_sys_i(AnimationDelay, delay);
        zox_sys_i(AnimationLength, length);
        zox_sys_o(Position2, position);
        if (state->value != zox_animate_position_entity || !zox_valid(target->value) || !zox_has(target->value, Position2)) {
            continue;
        }
        const float2 to = zox_getv(target->value, Position2);
        const float turn = clampf((zox_current_time - (start->value + delay->value)) / length->value, 0, 1);
        position->value = (float2) { from->value.x + (to.x - from->value.x) * turn, from->value.y + (to.y - from->value.y) * turn };
    }
    zox_sys_on_end();
} zoxd_system(lerp_to_entity2_system);
