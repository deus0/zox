// tst: bone_sway, a chain of bones in the wind (sys/sway.c), the last the thinnest
//  - 4 seconds, 20 a second: every bone stays as far from the one it's on as at rest and within its joint's limits
//  - it moves, its end more than its start
//  - run: bash bsh/tst.sh bone_sway
#define zox_tst_sway_bones 5
#define zox_tst_sway_apart 0.5f

byte zox_tst_bone_sway_ready(ecs* world) {
    return zox_valid(prefab_bone);
}

void zox_tst_bone_sway_check(ecs* world) {
    const entity owner = zox_new();
    zox_setv(owner, Position3D, float3_zero);
    zox_setv(owner, Rotation3D, quaternion_identity);
    const entity skeleton = spawn_skeleton(world, owner);
    entity bones[zox_tst_sway_bones];
    float3 low[zox_tst_sway_bones], high[zox_tst_sway_bones];
    for (int i = 0; i < zox_tst_sway_bones; i++) {
        const float3 at = { 0, i * zox_tst_sway_apart, 0 };
        bones[i] = spawn_body_bone(world, prefab_bone, skeleton, i ? bones[i - 1] : skeleton, at,
            i ? (float3) { 0, zox_tst_sway_apart, 0 } : float3_zero, float3_single(bone_sway_bend / (0.03f * (i + 1))));
        zox_setv(bones[i], JointAxis, ((float3) { 0, 1, 0 }));
        zox_setv(bones[i], JointLimits, ((float2) { -0.2f, 0.2f }));
        zox_setv(bones[i], JointCone, 0.1f);
        zox_add(bones[i], BoneSway);     // the last would bend past its cone
        low[i] = float3_single(100);
        high[i] = float3_single(-100);
    }
    const double time = zox_current_time;
    float stretched = 0, past = 0;
    for (int frame = 0; frame < 80; frame++) {
        zox_current_time = frame / 20.0;
        zox_run(world, zox_id(bone_sway_system));
        zox_run(world, zox_id(transform3_children_system));
        for (int i = 0; i < zox_tst_sway_bones; i++) {
            const float3 at = zox_getv(bones[i], Position3D);
            const float4 turn = zox_getv(bones[i], LocalRotation3D);
            past = fmaxf(past, zox_tst_loco_angle(turn, bone_joint_limit(world, bones[i], turn)));
            low[i] = (float3) { fminf(low[i].x, at.x), fminf(low[i].y, at.y), fminf(low[i].z, at.z) };
            high[i] = (float3) { fmaxf(high[i].x, at.x), fmaxf(high[i].y, at.y), fmaxf(high[i].z, at.z) };
            if (i) {
                const float apart = float3_length(float3_sub(at, zox_getv(bones[i - 1], Position3D)));
                stretched = fmaxf(stretched, fabsf(apart - zox_tst_sway_apart));
            }
        }
    }
    zox_current_time = time;
    zox_tst_check(stretched < 0.0005f, "a bone moved [%f] from the one it's on", stretched);
    zox_tst_check(past < 0.1f, "a bone bent [%f] degrees past its joint", past);
    float before = 0;
    for (int i = 1; i < zox_tst_sway_bones; i++) {
        const float moved = float3_length(float3_sub(high[i], low[i]));
        zox_tst_check(moved > before + 0.001f, "bone [%i] moved [%f], the one before it [%f]", i, moved, before);
        before = moved;
    }
    zox_delete(owner);
}
