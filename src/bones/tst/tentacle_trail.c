// tst: tentacle_trail, a tentacle of five bones (TentacleBone, bones/muscles) under a body of one, no terrain
//  - still, it hangs down from it
//  - carried along it trails behind, its tip after its middle, as far at 10, 30 and 60 frames a second
//  - stopped, it swings down and comes to rest
//  - run: bash bsh/tst.sh tentacle_trail
#define zox_tst_trail_bones 5
#define zox_tst_trail_length 0.12f
#define zox_tst_trail_speed 0.6f

typedef struct {
    entity owner, skeleton, bones[zox_tst_trail_bones];
} zox_tst_trail_body;

static zox_tst_trail_body zox_tst_trail_spawn(ecs* world) {
    zox_tst_trail_body b = { .owner = zox_new() };
    zox_setv(b.owner, Position3D, float3_zero);
    zox_setv(b.owner, Rotation3D, quaternion_identity);
    zox_setv(b.owner, Velocity3D, float3_zero);
    zox_add(b.owner, SkeletonOwner);
    b.skeleton = spawn_skeleton(world, b.owner);
    const entity body = spawn_body_bone(world, prefab_bone, b.skeleton, b.skeleton, float3_zero, float3_zero, float3_single(0.1f));
    add_to_BoneLinks(zox_getm(b.skeleton, BoneLinks), body);
    for (int i = 0; i < zox_tst_trail_bones; i++) {
        const float3 at = { 0, -0.1f - i * zox_tst_trail_length, 0 };
        const entity e = spawn_body_bone(world, prefab_bone, b.skeleton, i ? b.bones[i - 1] : body, at,
            i ? (float3) { 0, -zox_tst_trail_length, 0 } : at, (float3) { 0.01f, zox_tst_trail_length * 0.5f, 0.01f });
        zox_setv(e, BoneCentre, float3_add(at, (float3) { 0, -zox_tst_trail_length * 0.5f, 0 }));
        zox_add(e, JointBall);
        zox_setv(e, JointAxis, ((float3) { 0, -1, 0 }));
        zox_setv(e, JointLimits, ((float2) { -0.2f, 0.2f }));
        zox_setv(e, JointCone, 0.6f);
        if (!i) {
            zox_add(e, TentacleBone);
        }
        add_to_BoneLinks(zox_getm(b.skeleton, BoneLinks), e);
        b.bones[i] = e;
    }
    return b;
}

static float3 zox_tst_trail_end(ecs* world, entity bone) {
    return float3_add(zox_getv(bone, Position3D), float4_rotate_float3(zox_getv(bone, Rotation3D), (float3) { 0, -zox_tst_trail_length, 0 }));
}

// carried at a speed for seconds: how fast its tip still goes against its body as it ends
static float zox_tst_trail_run(ecs* world, const zox_tst_trail_body* b, float speed, float seconds, double dt) {
    const double delta = zox_delta_time;
    const entity tip = b->bones[zox_tst_trail_bones - 1];
    zox_delta_time = dt;
    float goes = 0;
    for (float t = 0; t < seconds; t += dt) {
        const float3 was = float3_sub(zox_tst_trail_end(world, tip), zox_getv(b->owner, Position3D));
        zox_getm(b->owner, Position3D)->value.x += speed * dt;
        zox_run(world, zox_id(bone_bodies_system));
        zox_run(world, zox_id(root_place3_system));
        goes = float3_distance(was, float3_sub(zox_tst_trail_end(world, tip), zox_getv(b->owner, Position3D))) / dt;
    }
    zox_delta_time = delta;
    return goes;
}

void zox_tst_tentacle_trail_check(ecs* world) {
    const int rates[] = { 10, 30, 60 };
    float trails[3];
    for (byte r = 0; r < 3; r++) {
        const double dt = 1.0 / rates[r];
        const zox_tst_trail_body b = zox_tst_trail_spawn(world);
        zox_run(world, zox_id(root_place3_system));
        bone_bodies_add(world, b.skeleton);
        const entity middle = b.bones[zox_tst_trail_bones / 2], tip = b.bones[zox_tst_trail_bones - 1];
        zox_tst_trail_run(world, &b, 0, 1, dt);
        const float hangs = zox_tst_trail_end(world, tip).x;
        zox_tst_check(fabsf(hangs) < 0.01f, "still, its tip hangs [%.2f] off", hangs);
        zox_tst_trail_run(world, &b, zox_tst_trail_speed, 4, dt);
        const float x = zox_getv(b.owner, Position3D).x;
        const float back = x - zox_tst_trail_end(world, tip).x, half = x - zox_tst_trail_end(world, middle).x;
        trails[r] = back;
        zox_tst_check(half > 0.03f && back > half + 0.05f, "carried, its tip's [%.2f] behind and its middle [%.2f]", back, half);
        const float goes = zox_tst_trail_run(world, &b, 0, 8, dt);
        const float ends = zox_getv(b.owner, Position3D).x - zox_tst_trail_end(world, tip).x;
        zox_log("[tentacle_trail] at [%i] a second its tip trails [%.3f], its middle [%.3f], and stopped ends [%.3f] off at [%.4f] a second",
            rates[r], back, half, ends, goes);
        zox_tst_check(fabsf(ends) < 0.04f && goes < 0.01f, "stopped, it's [%.2f] off and goes [%.3f] a second", ends, goes);
        zox_delete(b.owner);
    }
    zox_tst_check(fabsf(trails[0] - trails[2]) < 0.05f, "it trails [%.2f] at 10 a second and [%.2f] at 60", trails[0], trails[2]);
}
