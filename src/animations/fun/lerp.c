// drawn to another by its place, a 2D one on its plane
void lerp_to_entity(ecs* world, entity e, entity target, float delay, float length) {
    const float2 flat = zox_has(e, Position2) ? zox_getv(e, Position2) : float2_zero;
    const float3 position = zox_has(e, Position2) ? (float3) { flat.x, flat.y, 0 } : zox_getv(e, Position3D);
    zox_set(e, AnimationStart, { zox_current_time });
    zox_set(e, AnimationDelay, { delay });
    zox_set(e, AnimationLength, { length });
    zox_set(e, AnimationState, { zox_animate_position_entity });
    zox_set(e, AnimationPositionStart, { position });
    zox_set(e, LerpToTarget, { target });
}

void lerp_to_position(ecs* world, entity e, float delay, float length, float3 start, float3 end) {
    zox_set(e, AnimationStart, { zox_current_time });
    zox_set(e, AnimationDelay, { delay });
    zox_set(e, AnimationLength, { length });
    zox_set(e, AnimationState, { zox_animate_position });
    zox_set(e, AnimationPositionStart, { start });
    zox_set(e, AnimationPositionEnd, { end });
}
