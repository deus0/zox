// who and what stands on each switch, and what it powers with it
//  - a plate goes down as it's pressed
#define level_switch_high 0.5f      // metres over a plate one still stands on it

// is a body's bottom over a plate
static byte level_over(const float3 plate, const float3 half, const float3 at, const float bottom) {
    return fabsf(at.x - plate.x) < half.x && fabsf(at.z - plate.z) < half.z && at.y - bottom > plate.y - half.y - 0.1f &&
        at.y - bottom < plate.y + half.y + level_switch_high;
}

static byte level_switch_pressed(ecs* world, entity e, const float3 at, const float3 half) {
    byte crates = 0;
    int on = 0, all = 0;
    if (!zox_has(e, SwitchAll)) {
        zox_each_begin(Loose3D);
            crates |= level_over(at, half, zox_getv(e, Position3D), zox_getv(e, Bounds3D).y) && zox_getv(e, Grounded) == ground_state_grounded;
        zox_each_end();
    }
    if (!zox_has(e, SwitchCrate)) {
        zox_each_begin(CapsuleBody);
            if (zox_has(e, Character3) && !zox_has(e, Dead)) {
                all++;
                on += level_over(at, half, zox_getv(e, Position3D), zox_getv(e, Bounds3D).y);
            }
        zox_each_end();
    }
    return zox_has(e, SwitchAll) ? all && on == all : crates || on;
}

// are all the switches of a door or a lift on, this one being so
static byte level_switches_on(ecs* world, entity mover, entity sw, byte pressed) {
    byte on = 1;
    zox_each_linked(world, SwitchLinks, mover, e) {
        on &= e == sw ? pressed : zox_has(e, SwitchOn);
    }
    return on;
}

void level_switch_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    zox_sys_begin();
    zox_sys_in(LevelRest);
    zox_sys_in(Bounds3D);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LevelRest, rest);
        zox_sys_i(Bounds3D, half);
        zox_sys_o(Position3D, position);
        const byte was = zox_has(e, SwitchOn);
        const byte pressed = (was && zox_has(e, SwitchStays)) || level_switch_pressed(world, e, rest->value, half->value);
        if (pressed && !was) {
            zox_add(e, SwitchOn);
        } else if (!pressed && was) {
            zox_remove(e, SwitchOn);
        }
        const float to = rest->value.y - (pressed ? half->value.y * 1.5f : 0);
        position->value.y += (to - position->value.y) * fminf(1, (float) delta_time * 12);
        zox_each_link(world, e, SwitchLinks, mover) {
            const byte powered = level_switches_on(world, mover, e, pressed);
            if (powered && !zox_has(mover, LevelPowered)) {
                zox_add(mover, LevelPowered);
            } else if (!powered && zox_has(mover, LevelPowered)) {
                zox_remove(mover, LevelPowered);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(level_switch_system);
