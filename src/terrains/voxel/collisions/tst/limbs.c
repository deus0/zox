// tst: limb_touches, a near body's arm is stopped by the ground and walls it touches, not only its box (BoneGround:
//  its cells from sys/intersect2.c, bones/muscles fun/touch.c turns its joints out of them)
//  - bare bodies on a floor (top y 2) by a wall (from z 1), a chest and an arm of three bones 0.6m long, at 10, 30 and 60 fps:
//      wall: its arm's asked straight ahead, 0.15m into the wall: its hand's stopped on it and stays still, pressing;
//          asked down again it comes off it
//      limp: its shoulder's lower than its arm is long: it folds on the floor and lies still
//  - each frame no corner of a bone is over a centimetre in
//  - run: bash bsh/tst.sh limb_touches
#define zox_tst_limb_bones 4
#define zox_tst_limb_wall 1.0f
#define zox_tst_limb_floor 2.0f

static inline byte zox_tst_limb_is_solid(const int3 block) {
    return block.y < 4 || block.z >= 2;
}

typedef struct {
    entity e, bones[zox_tst_limb_bones];    // chest, upper arm, forearm, hand
} zox_tst_limb_body;

static entity zox_tst_limb_bone(ecs* world, entity skeleton, entity parent, float3 at, float3 parent_at, float half) {
    const entity bone = spawn_body_bone(world, prefab_bone, skeleton, parent, at, parent == skeleton ? at : float3_sub(at, parent_at),
        (float3) { 0.04f, half, 0.04f });
    zox_setv(bone, BoneCentre, ((float3) { at.x, at.y - (parent == skeleton ? 0 : half), at.z }));
    add_to_BoneLinks(zox_getm(skeleton, BoneLinks), bone);
    return bone;
}

static zox_tst_limb_body zox_tst_limb_spawn(ecs* world, entity terrain, float3 at, float tall) {
    const zox_tst_tc_body body = { "limb", { at.x, zox_tst_limb_floor + tall, at.z }, float3_zero, 1, float3_zero, { 0.15f, tall, 0.15f } };
    zox_tst_limb_body b = { .e = zox_tst_tc_spawn_body(world, terrain, &body) };
    zox_add(b.e, SkeletonOwner);
    const entity skeleton = spawn_skeleton(world, b.e);
    const float3 places[zox_tst_limb_bones] = { { 0, 0.2f, 0 }, { 0.2f, 0.2f, 0 }, { 0.2f, -0.05f, 0 }, { 0.2f, -0.3f, 0 } };
    const float halves[zox_tst_limb_bones] = { 0.1f, 0.125f, 0.125f, 0.05f };
    for (int i = 0; i < zox_tst_limb_bones; i++) {
        b.bones[i] = zox_tst_limb_bone(world, skeleton, i ? b.bones[i - 1] : skeleton, places[i], places[i ? i - 1 : 0], halves[i]);
    }
    zox_add(b.bones[1], ShoulderBone);
    zox_run(world, zox_id(root_place3_system));
    bone_bodies_add(world, skeleton);
    return b;
}

static void zox_tst_limb_step(ecs* world, float dt) {
    const double delta = zox_delta_time;
    zox_delta_time = dt;
    zox_run(world, zox_id(gravity3_system));
    zox_run(world, zox_id(acceleration3_system));
    zox_run(world, zox_id(terrain_collision_system));
    zox_run(world, zox_id(bone_bodies_system));
    zox_run(world, zox_id(root_place3_system));
    zox_delta_time = delta;
}

// how far its arm's corners are in the wall or the floor, the most
static float zox_tst_limb_in(ecs* world, const zox_tst_limb_body* b) {
    float in = 0;
    for (int i = 1; i < zox_tst_limb_bones; i++) {
        const float3 middle = float3_sub(zox_getv(b->bones[i], BoneCentre), zox_getv(b->bones[i], BonePosition));
        for (int k = 0; k < 8; k++) {
            const float3 half = float3_multiply(zox_getv(b->bones[i], BoneSize), (float3) { k & 1 ? 1 : -1, k & 2 ? 1 : -1, k & 4 ? 1 : -1 });
            const float3 at = float3_add(zox_getv(b->bones[i], Position3D), float4_rotate_float3(zox_getv(b->bones[i], Rotation3D), float3_add(middle, half)));
            in = fmaxf(in, fmaxf(zox_tst_limb_floor - at.y, fminf(at.z - zox_tst_limb_wall, at.y - zox_tst_limb_floor)));
        }
    }
    return in;
}

typedef struct { float in, end, fastest; } zox_tst_limb_measure;

// a while of it: the deepest it goes, how fast its hand still moves over the last half second
static zox_tst_limb_measure zox_tst_limb_run(ecs* world, const zox_tst_limb_body* b, float seconds, int fps) {
    zox_tst_limb_measure m = { 0 };
    const int frames = seconds * fps;
    float3 was = zox_getv(b->bones[3], Position3D);
    for (int f = 0; f < frames; f++) {
        zox_tst_limb_step(world, 1.0f / fps);
        const float3 at = zox_getv(b->bones[3], Position3D);
        m.end = zox_tst_limb_in(world, b);
        m.in = fmaxf(m.in, m.end);
        m.fastest = f > frames - fps / 2 ? fmaxf(m.fastest, float3_distance(at, was) * fps) : 0;
        was = at;
    }
    return m;
}

static void zox_tst_limb_touches_check(ecs* world) {
    const int3 chunks[] = { { 0, 0, 0 } };
    const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_limb_is_solid);
    const int rates[] = { 10, 30, 60 };
    for (int r = 0; r < 3; r++) {
        const int fps = rates[r];
        zox_tst_limb_body b = zox_tst_limb_spawn(world, terrain, (float3) { 2, 0, 0.55f }, 0.45f);
        zox_tst_limb_run(world, &b, 0.2f, fps);      // stood there: it is weighed and its ground known from its first frame on
        zox_setv(b.bones[1], JointPose, quaternion_from_axis_angle(float3_right, -90 * degreesToRadians));
        zox_tst_limb_measure m = zox_tst_limb_run(world, &b, 1.5f, fps);
        const float off = zox_tst_limb_wall - zox_getv(b.bones[3], Position3D).z;
        zox_log("[tst] [metric] limb_touches: at [%i] a second, a wall: in it [%.4f] at most, [%.4f] after, its hand moving [%.4f] metres a second, its wrist [%.3f] off it", fps, m.in, m.end, m.fastest, off);
        zox_tst_check(m.in < 0.01f, "at [%i] a second its arm went [%.4f] into the wall", fps, m.in);
        zox_tst_check(m.fastest < 0.01f, "at [%i] a second its hand on the wall goes [%.4f] metres a second", fps, m.fastest);
        zox_tst_check(off < 0.15f, "at [%i] a second its hand isn't on the wall, its wrist [%.3f] off it", fps, off);
        zox_setv(b.bones[1], JointPose, quaternion_identity);
        zox_setv(b.bones[2], JointPose, quaternion_identity);
        zox_setv(b.bones[3], JointPose, quaternion_identity);
        m = zox_tst_limb_run(world, &b, 1.5f, fps);
        const float3 hangs = float3_sub(zox_getv(b.bones[1], Position3D), zox_getv(b.bones[3], Position3D));
        zox_tst_check(hangs.y > 0.49f, "at [%i] a second its arm didn't come down again, its wrist [%.3f] under its shoulder", fps, hangs.y);
        zox_delete(b.e);
        b = zox_tst_limb_spawn(world, terrain, (float3) { 4, 0, 0.5f }, 0.15f);
        zox_add(get_skeleton(world, b.e), Limp);
        m = zox_tst_limb_run(world, &b, 3, fps);
        zox_log("[tst] [metric] limb_touches: at [%i] a second, limp: in the floor [%.4f] at most, [%.4f] after, its hand moving [%.4f] metres a second", fps, m.in, m.end, m.fastest);
        zox_tst_check(m.end < 0.01f, "at [%i] a second its limp arm lies [%.4f] in the floor", fps, m.end);
        zox_tst_check(m.fastest < 0.01f, "at [%i] a second its limp hand goes [%.4f] metres a second", fps, m.fastest);
        zox_delete(b.e);
    }
    zox_delete(terrain);
}

// tst: limbs_rest, a limp body lying still is left alone (LimbsRest, bones/muscles sys/rest.c) till something moves it
//  - limb_touches' limp one: its limbs lie still and it rests; one with its muscles never does
//  - pushed it wakes and its arm goes on by its weight, then it rests again; so does one beside whose chunk another's edited,
//    and one with its muscles back
//  - run: bash bsh/tst.sh limbs_rest
static void zox_tst_limbs_rest_check(ecs* world) {
    const int3 chunks[] = { { 0, 0, 0 } };
    const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_limb_is_solid);
    zox_tst_limb_body b = zox_tst_limb_spawn(world, terrain, (float3) { 4, 0, 0.5f }, 0.15f);
    const entity skeleton = get_skeleton(world, b.e);
    zox_tst_limb_run(world, &b, 2, 60);
    zox_tst_check(!zox_has(skeleton, LimbsRest), "one with its muscles was left alone");
    zox_add(skeleton, Limp);
    zox_tst_limb_run(world, &b, 3, 60);
    zox_tst_check(zox_has(skeleton, LimbsRest), "limp and lying still it isn't left alone");
    const float3 lay = zox_getv(b.bones[3], Position3D);
    zox_setv(b.e, Position3D, float3_add(zox_getv(b.e, Position3D), (float3) { 0.3f, 0, 0 }));
    zox_setv(b.e, Velocity3D, ((float3) { 1, 0, 0 }));
    zox_tst_limb_run(world, &b, 0.1f, 60);
    zox_tst_check(!zox_has(skeleton, LimbsRest), "pushed it still rests");
    zox_setv(b.e, Velocity3D, float3_zero);
    zox_tst_limb_run(world, &b, 3, 60);
    zox_tst_check(float3_distance(zox_getv(b.bones[3], Position3D), lay) > 0.05f, "pushed its hand went nowhere");
    zox_tst_check(zox_has(skeleton, LimbsRest), "lying still it doesn't rest again");
    zox_tst_check(zox_tst_limb_in(world, &b) < 0.01f, "it rests [%.4f] in the floor", zox_tst_limb_in(world, &b));
    const entity beside = zox_new(), edited = zox_new();
    zox_add(beside, ChunkEntities);
    add_to_ChunkEntities(zox_getm(beside, ChunkEntities), b.e);
    zox_add(edited, Chunk3);
    zox_set(edited, ChunkNeighbors, { { beside } });
    zox_add(edited, ChunkUpdate);
    zox_run(world, zox_id(limbs_wake_chunk_system));
    zox_tst_check(!zox_has(skeleton, LimbsRest), "the chunk beside it was edited and it still rests");
    zox_tst_limb_run(world, &b, 1, 60);
    zox_tst_check(zox_has(skeleton, LimbsRest), "nothing moved, it doesn't rest again");
    zox_remove(skeleton, Limp);
    zox_run(world, zox_id(limbs_wake_system));
    zox_tst_check(!zox_has(skeleton, LimbsRest), "its muscles back it still rests");
    zox_delete(beside);
    zox_delete(edited);
    zox_delete(b.e);
    zox_delete(terrain);
}

// tst: perf_limbs, what a near body's arms cost a frame: its collisions (terrain_collision_system) and its muscles
//  (bone_bodies_system), for one body and for 30, its arm in the air, on a wall, and limp on the floor
//  - run: bash bsh/tst.sh perf_limbs --release
#define zox_tst_limb_crowd 30
static void zox_tst_limb_perf(ecs* world, entity terrain, int count, const char* name, byte wall, byte limp) {
    zox_tst_limb_body bodies[zox_tst_limb_crowd];
    for (int i = 0; i < count; i++) {
        bodies[i] = zox_tst_limb_spawn(world, terrain, (float3) { 0.4f + 0.24f * i, 0, 0.55f }, limp ? 0.15f : 0.45f);
        if (wall) {
            zox_setv(bodies[i].bones[1], JointPose, quaternion_from_axis_angle(float3_right, -90 * degreesToRadians));
        }
        if (limp) {
            zox_add(get_skeleton(world, bodies[i].e), Limp);
        }
    }
    for (int f = 0; f < 120; f++) {
        zox_tst_limb_step(world, 1.0f / 60);
    }
    zox_tst_bench collides = { 0 }, muscles = { 0 };
    const double delta = zox_delta_time;
    zox_delta_time = 1.0 / 60;
    for (int f = 0; f < 200; f++) {
        double begin = get_time_ms();
        zox_run(world, zox_id(terrain_collision_system));
        zox_tst_bench_add(&collides, get_time_ms() - begin, 1);
        begin = get_time_ms();
        zox_run(world, zox_id(bone_bodies_system));
        zox_tst_bench_add(&muscles, get_time_ms() - begin, 1);
        zox_run(world, zox_id(root_place3_system));
    }
    zox_delta_time = delta;
    char what[64];
    snprintf(what, sizeof(what), "%s_%i_collisions", name, count);
    zox_tst_perf(what, zox_tst_bench_average(&collides), "ns a frame, all of them");
    snprintf(what, sizeof(what), "%s_%i_muscles", name, count);
    zox_tst_perf(what, zox_tst_bench_average(&muscles), "ns a frame, all of them");
    for (int i = 0; i < count; i++) {
        zox_delete(bodies[i].e);
    }
}

static void zox_tst_perf_limbs_check(ecs* world) {
    const int3 chunks[] = { { 0, 0, 0 } };
    const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_limb_is_solid);
    const int counts[] = { 1, zox_tst_limb_crowd };
    for (int i = 0; i < 2; i++) {
        zox_tst_limb_perf(world, terrain, counts[i], "air", 0, 0);
        zox_tst_limb_perf(world, terrain, counts[i], "wall", 1, 0);
        zox_tst_limb_perf(world, terrain, counts[i], "limp", 0, 1);
    }
    zox_delete(terrain);
}

static byte zox_tst_limbs_ready(ecs* world) {
    (void) world;
    return 1;
}
