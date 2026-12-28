// tst: turret_joints, a mount and a head on their hinges under a bare base (no block, no world), stepped by hand
//  - on a floor, a wall and a ceiling, aimed at points all round and above it: its barrel ends on each, never over its
//    motor's speed, nor gaining it faster than the motor pulls, nor past its limits on the way
//  - a point behind its surface: the head stops at its limit, short of it
//  - knocked (a torque of a recoil's): it goes off its aim and comes back on it
//  - to a point behind it: straight round, its head low all the way
//  - its clock stopped (paused) as it turns: it stays
//  - run: bash bsh/tst.sh turret_joints
#define zox_tst_tjoint_steps 240
#define zox_tst_tjoint_dt (1.0f / 60)

typedef struct {
    entity base, mount, head;
    float fastest, hardest, past;   // over the motor's speed and pull, past its limits, radians
    float highest;                  // it pitched
} zox_tst_tjoints;

static entity zox_tst_tjoint_part(ecs* world, entity prefab, entity parent) {
    const entity e = zox_ins(world, prefab);
    zox_set_parent_non_fragment(world, e, parent);
    zox_setv(e, TurretMotor, zox_tst_turret_motor);
    zox_setv(e, ClockDelta, zox_tst_tjoint_dt);
    return e;
}

static zox_tst_tjoints zox_tst_tjoints_new(ecs* world, byte side) {
    zox_tst_tjoints t = { .base = zox_new() };
    zox_setv(t.base, Position3D, ((float3) { 3, 40, -2 }));
    zox_setv(t.base, Rotation3D, block_side_rotation(side));
    zox_setv(t.base, TargetPosition, float3_zero);
    t.mount = zox_tst_tjoint_part(world, prefab_turret_mount, t.base);
    t.head = zox_tst_tjoint_part(world, prefab_turret_head, t.mount);
    return t;
}

static void zox_tst_tjoints_step(ecs* world, zox_tst_tjoints* t, int steps) {
    const entity parts[2] = { t->mount, t->head };
    for (int i = 0; i < steps; i++) {
        float was[2];
        for (byte j = 0; j < 2; j++) {
            was[j] = float3_dot(zox_getv(parts[j], Omega3D), zox_getv(parts[j], JointAxis));
        }
        zox_run(world, zox_id(turret_aim_system));
        zox_run(world, zox_id(turret_turn_system));
        zox_run(world, zox_id(root_place3_system));
        for (byte j = 0; j < 2; j++) {
            const float spin = float3_dot(zox_getv(parts[j], Omega3D), zox_getv(parts[j], JointAxis));
            const float2 limits = zox_getv(parts[j], JointLimits);
            const float angle = turret_part_angle(zox_getv(parts[j], LocalRotation3D), zox_getv(parts[j], JointAxis));
            t->fastest = fmaxf(t->fastest, fabsf(spin) - zox_tst_turret_motor.x);
            // stopped at its limit isn't its motor
            const byte is_stopped = angle < limits.x + 0.001f || angle > limits.y - 0.001f;
            t->hardest = is_stopped ? t->hardest : fmaxf(t->hardest, fabsf(spin - was[j]) / zox_tst_tjoint_dt - zox_tst_turret_motor.y);
            t->past = fmaxf(t->past, fmaxf(limits.x - angle, angle - limits.y));
            t->highest = j ? fmaxf(t->highest, angle) : t->highest;
        }
    }
}

// degrees off its aim its barrel is
static float zox_tst_tjoints_off(ecs* world, const zox_tst_tjoints* t) {
    const float3 way = float3_sub(zox_getv(t->base, TargetPosition), zox_getv(t->head, Position3D));
    const float3 barrel = float4_rotate_float3(zox_getv(t->head, Rotation3D), turret_ahead);
    return acosf(clampf(float3_dot(barrel, float3_scale(way, 1 / float3_length(way))), -1, 1)) * 180 / (float) M_PI;
}

static byte zox_tst_turret_joints_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_turret_joints_check(ecs* world) {
    const byte sides[3] = { 2, 4, 3 };      // under it, behind it, over it
    const char* const names[3] = { "a floor", "a wall", "a ceiling" };
    // in its base's frame, its surface's way out +z
    const float3 points[6] = { { 0, 5, 1 }, { 4, -3, 2 }, { -5, 0.5f, 0 }, { 0.5f, -6, 0.5f }, { 0.2f, 0.1f, 5 }, { 3, 3, -1 } };
    for (byte s = 0; s < 3; s++) {
        zox_tst_tjoints t = zox_tst_tjoints_new(world, sides[s]);
        const float3 middle = zox_getv(t.base, Position3D);
        const float4 turned = zox_getv(t.base, Rotation3D);
        float worst = 0;
        for (byte i = 0; i < 6; i++) {
            zox_setv(t.base, TargetPosition, float3_add(middle, float4_rotate_float3(turned, points[i])));
            zox_tst_tjoints_step(world, &t, zox_tst_tjoint_steps);
            worst = fmaxf(worst, zox_tst_tjoints_off(world, &t));
        }
        zox_tst_check(worst < 1, "on %s its barrel ended [%.2f] degrees off a point", names[s], worst);
        // from ahead to behind it: round, not over the top
        zox_setv(t.base, TargetPosition, float3_add(middle, float4_rotate_float3(turned, points[0])));
        zox_tst_tjoints_step(world, &t, zox_tst_tjoint_steps);
        zox_setv(t.base, TargetPosition, float3_add(middle, float4_rotate_float3(turned, (float3) { 0.1f, -5, 0.5f })));
        t.highest = 0;
        zox_tst_tjoints_step(world, &t, zox_tst_tjoint_steps);
        zox_tst_check(t.highest < 0.25f, "on %s it pitched up [%.2f] on its way round to a point behind it", names[s], t.highest);
        // knocked off it and back
        zox_setv(t.head, Alpha3D, ((float3) { 4 / zox_tst_tjoint_dt, 0, 0 }));
        zox_tst_tjoints knocked = t;     // faster than its motor
        zox_tst_tjoints_step(world, &knocked, 4);
        const float off = zox_tst_tjoints_off(world, &t);
        zox_tst_tjoints_step(world, &knocked, zox_tst_tjoint_steps);
        const float back = zox_tst_tjoints_off(world, &t);
        zox_tst_check(off > 3 && back < 1, "on %s a knock put it [%.2f] degrees off, then [%.2f]", names[s], off, back);
        // behind its surface: 60 degrees under it, its limit is 20
        zox_setv(t.base, TargetPosition, float3_add(middle, float4_rotate_float3(turned, (float3) { 0, 2, -3.5f })));
        zox_tst_tjoints_step(world, &t, zox_tst_tjoint_steps);
        const float pitch = turret_part_angle(zox_getv(t.head, LocalRotation3D), zox_getv(t.head, JointAxis));
        zox_tst_check(fabsf(pitch - turret_pitch_limits.x) < 0.001f, "on %s it pitched to [%.2f], not its limit", names[s], pitch);
        // knocked at its limit
        zox_setv(t.head, Alpha3D, ((float3) { -4 / zox_tst_tjoint_dt, 0, 0 }));
        zox_tst_tjoints_step(world, &knocked, 4);
        t.past = fmaxf(t.past, knocked.past);
        zox_tst_check(t.fastest < 0.001f, "on %s it turned [%.3f] over its motor's speed", names[s], t.fastest);
        zox_tst_check(t.hardest < 0.01f, "on %s it sped up [%.3f] over its motor's pull", names[s], t.hardest);
        zox_tst_check(t.past < 0.001f, "on %s it went [%.3f] past a limit", names[s], t.past);
        // paused
        zox_setv(t.base, TargetPosition, float3_add(middle, float4_rotate_float3(turned, points[1])));
        zox_tst_tjoints_step(world, &t, 10);
        zox_setv(t.mount, ClockDelta, 0);
        zox_setv(t.head, ClockDelta, 0);
        const float3 was = float4_rotate_float3(zox_getv(t.head, Rotation3D), turret_ahead);
        zox_tst_tjoints_step(world, &t, 30);
        zox_tst_check(float3_distance(was, float4_rotate_float3(zox_getv(t.head, Rotation3D), turret_ahead)) < 0.0001f, "on %s it turned with its clock stopped", names[s]);
        zox_log("[tst] [metric] turret_joints on %s: worst [%.3f] degrees, knocked [%.2f], back [%.3f]", names[s], worst, off, back);
        zox_delete(t.base);
    }
}
