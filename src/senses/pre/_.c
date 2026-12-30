entity prefab_sensed;
entity prefab_sensed2;      // its 2D twin

static void set_prefab_sensed(ecs* world, entity e) {
    zox_add(e, Sensed);
    zox_setv(e, Clarity, 0);
    zox_setv(e, SeenAt, sense_never);
    zox_setv(e, HeardAt, sense_never);
}

static entity spawn_prefab_sensed2(ecs* world) {
    zox_prefab();
    zox_prefab_name("sensed2");
    set_prefab_sensed(world, e);
    zox_setv(e, Position2, float2_zero);
    return e;
}

void zox_prefabs_senses(ecs* world) {
    zox_prefab();
    zox_prefab_name("sensed");
    set_prefab_sensed(world, e);
    zox_setv(e, Position3D, float3_zero);
    prefab_sensed = e;
    prefab_sensed2 = spawn_prefab_sensed2(world);
    zox_add(prefab_character2, Sensable);
}
