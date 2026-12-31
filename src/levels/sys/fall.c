// what falls out of a level is back where it was put (a crate), or where its character starts again (its LevelRest, the game's to say)
#define level_fall_depth -20.0f     // metres

void level_fall_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(LevelRest);
    zox_sys_out(Position3D);
    zox_sys_out(Velocity3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(LevelRest, rest);
        zox_sys_o(Position3D, position);
        zox_sys_o(Velocity3D, velocity);
        if (position->value.y < level_fall_depth) {
            position->value = rest->value;
            velocity->value = float3_zero;
        }
    }
    zox_sys_on_end();
} zoxd_system(level_fall_system);
