// how far a head pitches: a little into its surface, up to straight out from it
#define turret_pitch_limits ((float2) { -0.35f, 0.5f * (float) M_PI })

entity prefab_turret_mount;
entity prefab_turret_head;

// a body on a hinge, under what it's jointed to: turned by torque alone (Alpha3D), its clock its terrain's
static void prefab_add_hinge(ecs* world, entity e, float3 axis, float2 limits) {
    zox_add(e, TurretPart);
    zox_add(e, Jointed);
    zox_add(e, JointHinge);
    zox_setv(e, JointAxis, axis);
    zox_setv(e, JointLimits, limits);
    zox_setv(e, TurretMotor, float2_zero);
    zox_setv(e, Omega3D, float3_zero);
    zox_setv(e, Alpha3D, float3_zero);
    zox_setv(e, LocalPosition3D, float3_zero);
    zox_setv(e, LocalRotation3D, quaternion_identity);
    zox_setv(e, ClockTime, 0);
    zox_setv(e, ClockDelta, 0);
}

// turns about its base's way out (+z, its back on its surface), all the way round
static entity spawn_prefab_turret_mount(ecs* world) {
    zox_prefab();
    zox_prefab_name("turret_mount");
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Rotation3D, quaternion_identity);
    prefab_add_hinge(world, e, (float3) { 0, 0, 1 }, (float2) { -(float) M_PI, (float) M_PI });
    return e;
}

// drawn, pitching on its mount
static entity spawn_prefab_turret_head(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("turret_head");
    zox_add(e, TurretHead);
    zox_setv(e, Scale1, 1);
    zox_setv(e, MeshFade, 1);
    zox_setv(e, Brightness, 1);
    zox_setv(e, BlockBrightness, 0);
    prefab_add_hinge(world, e, (float3) { 1, 0, 0 }, turret_pitch_limits);
    return e;
}

void spawn_prefabs_turrets(ecs* world) {
    prefab_turret_mount = spawn_prefab_turret_mount(world);
    prefab_turret_head = spawn_prefab_turret_head(world, prefab_vox_instanced);
}
