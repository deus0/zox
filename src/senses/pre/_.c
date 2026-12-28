entity prefab_sensed;

void zox_prefabs_senses(ecs* world) {
    zox_prefab();
    zox_prefab_name("sensed");
    zox_add(e, Sensed);
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Clarity, 0);
    zox_setv(e, SeenAt, sense_never);
    zox_setv(e, HeardAt, sense_never);
    prefab_sensed = e;
}
