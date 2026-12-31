// doors and lifts move by their power: a door up while it has it and down again without, a lift up and down while it has it, waiting at
//  each end so one can step on and off, down and there without
//  - neither comes down on someone or something under it, nor does a door's half shut on them
#define level_lift_waits 3.0f       // seconds at each end
#define level_mover_under 0.15f     // metres under it that have to be clear

static byte level_mover_on_someone(ecs* world, const obb* under) {
    byte found = 0;
    float3 normal;
    float depth;
    zox_each_begin(Loose3D);
        const obb box = obb_new(zox_getv(e, Position3D), zox_getv(e, Rotation3D), zox_getv(e, Bounds3D));
        found |= obb_contact(under, &box, &normal, &depth);
    zox_each_end();
    zox_each_begin(CapsuleBody);
        const float3 half = zox_getv(e, Bounds3D);
        const obb box = obb_aligned(zox_getv(e, Position3D), (float3) { half.x, half.y, half.x });
        found |= obb_contact(under, &box, &normal, &depth);
    zox_each_end();
    return found;
}

// a lift's phase: 0 down, 1 up, on to 2 down again; the waits are the first and last of each way
static float level_lift_height(float phase, float seconds) {
    const float wait = level_lift_waits / (level_lift_waits + seconds);
    const float way = phase > 1 ? 2 - phase : phase;
    const float t = clampf((way - wait * 0.5f) / (1 - wait), 0, 1);
    return t * t * (3 - 2 * t);
}

void level_move_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    zox_sys_begin();
    zox_sys_in(LevelRest);
    zox_sys_in(LevelRise);
    zox_sys_in(LevelSeconds);
    zox_sys_in(Bounds3D);
    zox_sys_out(LevelPhase);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LevelRest, rest);
        zox_sys_i(LevelRise, rise);
        zox_sys_i(LevelSeconds, seconds);
        zox_sys_i(Bounds3D, half);
        zox_sys_o(LevelPhase, phase);
        zox_sys_o(Position3D, position);
        const byte powered = zox_has(e, LevelPowered), lift = zox_has(e, LevelLift);
        const float dt = (float) delta_time, takes = seconds->value + (lift ? level_lift_waits : 0);
        float next = phase->value;
        if (lift) {
            // without power the shorter way down, by where it is
            next = powered ? next + dt / takes : next > 1 ? fminf(2, next + dt / takes) : fmaxf(0, next - dt / takes);
            next = next >= 2 ? next - 2 : next;
        } else {
            next = clampf(next + (powered ? dt : -dt) / takes, 0, 1);
        }
        const float up = lift ? level_lift_height(next, seconds->value) : next;
        const float3 to = float3_add(rest->value, float3_scale(rise->value, up));
        if (next < phase->value && (rise->value.x || rise->value.z)) {
            const obb there = obb_aligned(to, float3_scale(half->value, 0.98f));      // not the floor nor its other half
            if (level_mover_on_someone(world, &there)) {
                continue;
            }
        }
        if (to.y < position->value.y) {
            obb under = obb_aligned(position->value, half->value);
            under.centre.y -= half->value.y + level_mover_under * 0.5f;
            under.half.y = level_mover_under * 0.5f;
            if (level_mover_on_someone(world, &under)) {
                continue;
            }
        }
        phase->value = next;
        position->value = to;
    }
    zox_sys_on_end();
} zoxd_system(level_move_system);
