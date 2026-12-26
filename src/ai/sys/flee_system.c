void flee_system(iter* it) {
    zox_sys_on_begin();
    const float flee_distance    = 4.0f;  // how far we want to flee
    const float flee_turn        = 0.4f;  // of its look to a side
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Behaviour);
    zox_sys_in(Position3D);
    zox_sys_out(TargetPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Behaviour, behaviour);
        zox_sys_i(Position3D, position);
        zox_sys_o(TargetPosition, target);
        // fleeing its attacker
        float3 threat;
        if (behaviour->value != zox_behaviour_flee || !npc_threat_position(world, e, &threat)) {
            continue;
        }
        // away, level, a little to the side it looks (npc_look_around)
        float3 away = float3_sub(position->value, threat);
        away.y = 0;
        const float turn = npc_look_around((uint) e, zox_current_time).x * flee_turn;
        const float3 flee_direction = float3_normalize(float4_rotate_float3(quaternion_from_euler((float3) { 0, turn, 0 }), away));
        float3 flee_target = float3_add(position->value, float3_scale(flee_direction, flee_distance));

        // Set new target position
        target->value = flee_target;

        if (is_debug_flee) {
            const float debug_length = 1.0f;
            float3 start = position->value;

            // Show flee direction
            debug_linec(world, start, float3_add(start, float3_scale(flee_direction, debug_length)), color_rgb_black);
            // Line to threat
            debug_linec(world, start, threat, color_rgb_white);
            // Target line
            debug_linec(world, start, target->value, color_rgb_red);

            // 3) World‑space axes for reference
            // X axis in red
            /*debug_linec(world, start, float3_add(start, (float3){debug_length,0,0}), color_rgb_red);
            // Z axis in blue
            debug_linec(world, start, float3_add(start, (float3){0,0,debug_length}), color_rgb_blue);

            // 4) Y‑up check (green)
            debug_linec(world, start, float3_add(start, (float3){0,debug_length,0}), color_rgb_green);*/
        }
    }
    zox_sys_on_end();
} zoxd_system(flee_system);