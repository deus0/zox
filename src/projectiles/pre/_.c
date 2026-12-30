entity spawn_prefab_projectile(ecs* world, entity prefab) {
    entity e = zox_prefab_from_parent(world, prefab);
    zox_add(e, Projectile);
    zox_set(e, DestroyInTime, { 3 });
    zox_set(e, Damage, { 0 });
    // Add Physics and Forward Vector
    zox_add(e, Moveable);
    zox_set(e, Velocity3D, { float3_zero });
    zox_setv(e, ClockTime, 0);      // its terrain's (ClockLink, as it's shot)
    zox_setv(e, ClockDelta, 0);
    zox_set(e, Acceleration3D, { float3_zero });
    zox_set(e, Gravity3D, { float3_scale(zox_default_gravity, 0.2f) });
    // its trail (coloured as it's shot)
    add_prefab_particle3_streamer(world, e, 50, 0.35f, float3_single(0.04f), 0.4f);
    return e;
}

entity prefab_projectile;
entity prefab_projectile_model;     // one drawn as a model (spawn_projectile_model)

static entity spawn_prefab_projectile_model(ecs* world, entity prefab) {
    const entity e = spawn_prefab_projectile(world, prefab);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Scale1, 1);
    zox_setv(e, Color, color_white);
    zox_setv(e, Brightness, 1);
    zox_setv(e, MeshFade, 0);       // there at once: it is gone before it would have faded in
    zox_setv(e, MaxRenderDepth, 0);
    return e;
}

// a 2D one: a quad in its colour, on its way till it meets a body (skills' projectile2_hit_system)
entity prefab_projectile2;

static entity spawn_prefab_projectile2(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("projectile2");
    zox_add(e, Projectile);
    zox_setv(e, Damage, 0);
    return e;
}

void zox_define_prefabs_projectiles(ecs* world) {
    prefab_projectile2 = spawn_prefab_projectile2(world, prefab_particle2_quad);
    prefab_projectile = spawn_prefab_projectile(world, prefab_cube);
    prefab_projectile_model = spawn_prefab_projectile_model(world, prefab_vox_instanced);
}
