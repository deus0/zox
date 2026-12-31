// a 2D realm's CloudCentre is on who its terrain's made round (a player's), 3D's on its listening camera
void cloud2_centre_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position2);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position2, position);
        const entity terrain = zox_get_link(world, e, StreamLink), realm = zox_valid(terrain) ? zox_get_parent(world, terrain) : 0;
        if (zox_valid(realm) && zox_has(realm, CloudField)) {
            zox_setv(realm, CloudCentre, ((float3) { position->value.x, position->value.y, 0 }));
        }
    }
    zox_sys_on_end();
} zoxd_system(cloud2_centre_system);

// 2D clouds drift with the wind (zox_wind), wrapping round their realm's CloudCentre
void cloud2_drift_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in_up(CloudCentre);
    zox_sys_in_up(CloudField);
    zox_sys_out(Position2);
    const float width = 2 * up_CloudField->value, left = up_CloudCentre->value.x - up_CloudField->value;
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Position2, position);
        const float at = position->value.x + zox_wind.x * (float) zox_delta_time - left;
        position->value.x = left + at - width * floorf(at / width);
    }
    zox_sys_on_end();
} zoxd_system(cloud2_drift_system);
