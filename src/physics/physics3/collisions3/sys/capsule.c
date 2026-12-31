// a body with a capsule and no terrain: solid boxes are all it stands on and bumps into, a level made of them
//  - one on a terrain is its terrain's, which hands these boxes over with its own ground (terrains/poly/collisions)
void capsule_box_collision_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Position3D);
    zox_sys_out(Velocity3D);
    zox_sys_out(Grounded);
    const float dt = zox_delta_time > zox_physics_max_delta_time ? 0 : (float) zox_delta_time;
    collider_ground3 ground = { .boxes = collider_boxes3_gather(world) };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        physics3_capsule capsule;
        if (zox_valid(zox_get_link(world, e, TerrainLink)) || !physics3_capsule_of(world, e, &capsule)) {
            continue;
        }
        zox_sys_o(Position3D, position);
        zox_sys_o(Velocity3D, velocity);
        zox_sys_o(Grounded, grounded);
        if (zox_has(e, ColliderHole)) {
            collider_ground3 open = { .boxes = collider_boxes3_open(&ground.boxes, &zox_get(e, ColliderHole)->value) };
            physics3_capsule_frame(world, e, &open, &capsule, dt, &position->value, &velocity->value, &grounded->value);
            collider_boxes3_dispose(&open.boxes);
        } else {
            physics3_capsule_frame(world, e, &ground, &capsule, dt, &position->value, &velocity->value, &grounded->value);
        }
    }
    collider_boxes3_dispose(&ground.boxes);
    zox_sys_on_end();
} zoxd_system(capsule_box_collision_system);
