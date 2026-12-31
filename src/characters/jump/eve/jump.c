// a jump asked for (TriggerJump): from the ground it crouches first, then it's pushed off (sys/force.c, sys/force2.c)
//  - a 2D one leaps out at the surface, shore or not
//  - in water it's a stroke up, one a frame it's asked; on the bottom or by a shore it jumps too, at once (nothing to push off,
//    it drifts), pushed on while it's asked, one Jumped for them all
static void jump_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        zox_remove(e, TriggerJump);
        if (!get_character_can_jump(world, e)) {
            continue;
        }
        const byte swims = zox_has(e, InWater);
        if (swims && zox_has(e, Acceleration3D)) {
            swim_stroke(world, e);
        }
        const byte swims2 = swims && zox_has(e, Gravity2D);
        if (swims2) {
            swim2_stroke(world, e);
        }
        if (swims && !(zox_has(e, Grounded) && zox_getv(e, Grounded)) && !(swims2 ? swim2_at_surface(world, e) : swim_at_shore(world, e))) {
            continue;
        }
        const byte pushed = zox_has(e, Jump) && zox_getv(e, Jump) > 0;
        // (off an edge there's nothing to crouch on, and what it fell so far is taken back)
        const byte late = !swims && zox_has(e, Grounded) && !zox_getv(e, Grounded);
        if (late && zox_has(e, Velocity3D) && zox_has(e, Gravity3D)) {
            const float3 up = physics3_up(zox_getv(e, Gravity3D));
            physics3_kick(world, e, float3_scale(up, fmaxf(0, -float3_dot(zox_getv(e, Velocity3D), up))));
        }
        zox_setv(e, Jump, zox_jump_time + (swims || late ? 0 : zox_jump_crouch_time));
        zox_remove(e, JumpLetGo);
        const entity skeleton = zox_get_link(world, e, SkeletonLink);
        if (!swims && !late && zox_valid(skeleton) && zox_has(skeleton, JumpCrouch)) {
            // through the frame it springs on, a frame after the crouch's last
            zox_setv(skeleton, JumpCrouch, (float) (zox_jump_crouch_time + zox_delta_time));
        }
        if (!pushed) {
            zox_add(e, Jumped);
        }
    }
}

static void jump_sound_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        spawn_sound_effect(world, sound_effect_jump, it->entities[i]);
    }
}

static void jumped_cleanup_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], Jumped);
    }
}
