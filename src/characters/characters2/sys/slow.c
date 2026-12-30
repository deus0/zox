// a slow wears off, not while its terrain's clock stands (paused)
void character2_slow_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Slowed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Slowed, slow);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        slow->value.y -= zox_valid(terrain) && zox_has(terrain, ClockDelta) ? zox_getv(terrain, ClockDelta) : (float) zox_delta_time;
        if (slow->value.y <= 0) {
            zox_remove(e, Slowed);
        }
    }
    zox_sys_on_end();
} zoxd_system(character2_slow_system);
