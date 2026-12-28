// tst: npc_glance, an npc's head looks at whom it sees, and ahead again once it doesn't (ai/sys/glance.c)
//  - a bare npc with a skeleton and a head bone, a bare player's character it sees (its Target), npc_glance_system run by hand
//  - seeing it, its skeleton's LookTarget is it; not seeing, none; the look around it does alone is its own for a while
//  - following someone it looks at none, asleep it looks around no more, with no head bone nothing changes
//  - bones/tst balance_steady checks the head turns to its LookTarget
static entity zox_tst_glance_npc(ecs* world, entity* skeleton) {
    const entity npc = zox_new(), head = zox_new();
    *skeleton = zox_new();
    zox_add(npc, Npc);
    zox_setv(npc, Target, 0);
    zox_set_link(world, npc, SkeletonLink, *skeleton);
    zox_set_link(world, *skeleton, HeadBoneLink, head);
    zox_setv(*skeleton, LookTarget, 0);
    zox_setv(*skeleton, LookAround, float2_zero);
    return npc;
}

static void zox_tst_npc_glance_check(ecs* world) {
    entity skeleton;
    const entity npc = zox_tst_glance_npc(world, &skeleton), seen = zox_new();
    const entity reader = zox_id(npc_glance_system);
    zox_setv(npc, Target, seen);
    zox_run(world, reader);
    zox_tst_check(zox_getv(skeleton, LookTarget) == seen, "its head doesn't look at whom it sees");
    zox_setv(npc, Target, 0);
    zox_run(world, reader);
    zox_tst_check(!zox_getv(skeleton, LookTarget), "its head still looks at whom it no longer sees");
    // alone it looks around, a way of its own that changes with time
    const double time = zox_current_time;
    zox_current_time = 0;
    zox_run(world, reader);
    const float2 first = zox_getv(skeleton, LookAround);
    float2 most = first;
    for (byte i = 1; i < 20; i++) {
        zox_current_time = i * 1.3;
        zox_run(world, reader);
        const float2 now = zox_getv(skeleton, LookAround);
        if (fabsf(now.x - first.x) > fabsf(most.x - first.x)) {
            most = now;
        }
    }
    zox_current_time = time;
    zox_tst_check(fabsf(most.x - first.x) > 0.1f, "alone, its head never looks around");
    // asleep (a bed's on_sleeping takes Sleeping off one with no bed to lie on, so it has a block and a terrain)
    // at a time its awake head is turned, found here so the seed it has can't decide
    const entity terrain = zox_new();
    zox_setv(terrain, BlockScale, 1);
    zox_set_link(world, npc, TerrainLink, terrain);
    zox_setv(npc, Position3D, float3_zero);
    zox_setv(npc, Rotation3D, quaternion_identity);
    zox_setv(npc, SleepBlock, int3_zero);
    double turned_at = -1;
    for (byte i = 0; i < 60 && turned_at < 0; i++) {
        zox_current_time = i * 0.5;
        zox_run(world, reader);
        if (fabsf(zox_getv(skeleton, LookAround).x) > 0.1f) {
            turned_at = zox_current_time;
        }
    }
    zox_tst_check(turned_at >= 0, "awake, its head is never turned to a side");
    zox_add(npc, Sleeping);
    zox_tst_check(zox_has(npc, Sleeping), "it never fell asleep");
    zox_run(world, reader);
    zox_tst_check(zox_has(npc, Sleeping), "it woke up before the head was read");
    zox_tst_check(zox_getv(skeleton, LookAround).x == 0 && zox_getv(skeleton, LookAround).y == 0, "asleep, its head looks around");
    zox_remove(npc, Sleeping);
    const entity friend = zox_new();
    zox_add(friend, Character);
    zox_set_link(world, npc, FollowTarget, friend);
    zox_setv(npc, Target, seen);
    zox_setv(skeleton, LookTarget, 0);
    zox_run(world, reader);
    zox_tst_check(!zox_getv(skeleton, LookTarget), "following someone, its head glances at whom it sees");
    zox_tst_check(zox_getv(skeleton, LookAround).x == 0 && zox_getv(skeleton, LookAround).y == 0, "following someone, its head looks around");
    zox_current_time = time;
}

static byte zox_tst_npc_glance_ready(ecs* world) {
    (void) world;
    return 1;
}
