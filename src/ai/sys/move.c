// an npc says how it moves, as a player's input does: the move (characters3/sys/move.c) walks and turns it by that, as fast
//  as its speed stat makes it
//  - MoveDirection: to its target, level, shorter over the last metre, till it's MoveToBuffer from it. A Stroll shortens it,
//    but not in a hurry (running, a fight)
//  - FaceDirection: the way it goes; in a fight its threat (RaycastAim), it backs off facing it
//  - Running: to flee, and at its threat: it backs off at a walk. Whoever leads a follower says (pals/sys/follow.c)
//  - a step in its way it hops up (no pathing yet, it got stuck in dips, tst npc_leash)
#define npc_turn_min 0.05f      // metres: this close to its target, no way to face
void npc_move_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Behaviour);
    zox_sys_in(Position3D);
    zox_sys_in(TargetPosition);
    zox_sys_in(MoveToBuffer);
    zox_sys_out(MoveDirection);
    zox_sys_out(FaceDirection);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Behaviour, behaviour);
        zox_sys_i(Position3D, position);
        zox_sys_i(TargetPosition, target);
        zox_sys_i(MoveToBuffer, buffer);
        zox_sys_o(MoveDirection, move);
        zox_sys_o(FaceDirection, face);
        if (behaviour->value == zox_behaviour_path && zox_has(e, WaySteered) && zox_has(e, PathWaypoints) &&
            zox_get(e, WaySteered)->stuck <= zox_get(e, WaySteered)->patience) {
            continue;       // its brain steers it (steer.c)
        }
        const float3 to = physics3_flatten(float3_sub(target->value, position->value), character_up(world, e));
        const float distance = behaviour->value == zox_behaviour_idle ? 0 : float3_length(to);
        const byte rounds = behaviour->value == zox_behaviour_path && zox_has(e, WayRound);
        const float3 round = rounds ? zox_get(e, WayRound)->way : float3_zero;
        const float3 way = rounds ? float3_normalize(round) : distance > npc_turn_min ? float3_scale(to, 1 / distance) : float3_zero;
        const byte attacks = behaviour->value == zox_behaviour_attack;
        face->value = attacks && zox_has(e, RaycastAim) ? float3_sub(zox_getv(e, RaycastAim), position->value) : way;
        const byte runs = behaviour->value == zox_behaviour_flee || (attacks && float3_dot(way, face->value) > 0);
        if (behaviour->value != zox_behaviour_follow && runs != zox_has(e, Running)) {
            zox_set_tag(e, Running, runs);
        }
        const float length = clampf(distance - buffer->value, 0, 1) * (rounds ? float3_length(round) : 1);
        const byte strolls = zox_has(e, Stroll) && !runs && !attacks && !zox_has(e, Running);
        move->value = float3_scale(way, length * (strolls ? zox_getv(e, Stroll) : 1));
        if (length && get_character_can_jump(world, e) && step_ahead(world, e, way)) {
            zox_add(e, TriggerJump);
        }
    }
    zox_sys_on_end();
} zoxd_system(npc_move_system);
