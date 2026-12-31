// a body's capsule on a smooth terrain and the solid boxes on it: gathers them, physics3 moves it (physics3_capsule_frame)
void poly_capsule_collision_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Position3D);
    zox_sys_out(Velocity3D);
    zox_sys_out(Grounded);
    const float dt = zox_delta_time > zox_physics_max_delta_time ? 0 : (float) zox_delta_time;
    collider_ground3 ground = { 0 };
    if (it->count) {
        ground.boxes = collider_boxes3_gather(world);
    }
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity terrain = zox_get_link(world, e, TerrainLink);
        physics3_capsule capsule;
        if (!physics3_capsule_of(world, e, &capsule) || !poly_ground(world, terrain, &ground.heights)) {
            continue;
        }
        const Position3D* origin = zox_get(terrain, Position3D);
        if (!origin) {
            continue;
        }
        zox_sys_o(Position3D, position);
        zox_sys_o(Velocity3D, velocity);
        zox_sys_o(Grounded, grounded);
        ground.origin = origin->value;
        physics3_capsule_frame(world, e, &ground, &capsule, dt, &position->value, &velocity->value, &grounded->value);
        poly_feet(world, e, ground.heights, ground.origin, position->value.y + capsule.offset.y - capsule.height * 0.5f);
    }
    collider_boxes3_dispose(&ground.boxes);
    zox_sys_on_end();
} zoxd_system(poly_capsule_collision_system);
