static entity prefab_skybox2;
static entity prefab_cloud2;

static entity spawn_prefab_skybox2(ecs* world) {
    zox_prefab();
    zox_prefab_name("skybox2");
    add_sky_components(world, e);
    zox_add(e, Skybox2);
    zox_setv(e, MaterialGPULink, 0);
    return e;
}

static entity spawn_prefab_cloud2(ecs* world) {
    zox_prefab();
    zox_prefab_name("cloud2");
    zox_add(e, Cloud);
    zox_setv(e, Position2, float2_zero);
    zox_setv(e, Rotation2, -90 * degrees_to_radians);       // upright, as a character's picture
    zox_setv(e, Scale1, 1);
    zox_setv(e, FlipX, 0);
    zox_setv(e, PictureDepth, 0);
    zox_setv(e, Brightness, 1);
    return e;
}

static void zox_prefabs_sky2(ecs* world) {
    prefab_skybox2 = spawn_prefab_skybox2(world);
    prefab_cloud2 = spawn_prefab_cloud2(world);
}
