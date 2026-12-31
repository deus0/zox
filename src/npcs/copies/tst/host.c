// tst: network_lan_host_npcs, a room's npcs go on when its host is gone, and nobody's there twice
//  - as network_lan_npcs, then the host's program ends. Peer 1 or 2, whichever is next, hosts: what it had copies of are the same things as
//    before with a brain again, all of them, and once its chunks have spawned theirs no home has two
//  - the other one has them all as copies of the new host's, where they stand
//  - run: bash bsh/tst.sh network_lan_host_npcs
static entity zox_tst_lan_host_npcs_had[256];
static int zox_tst_lan_host_npcs_count = 0;

// every zone here that isn't air has spawned what it does, and there's one
static byte zox_tst_lan_host_npcs_spawned(ecs* world) {
    int zones = 0, waits = 0;
    zox_each_begin(NpcSpawnZone);
        const VoxelNode* voxels = zox_has(e, VoxelNode) ? zox_get(e, VoxelNode) : NULL;
        const byte on = zox_getv(e, NpcSpawnZone) && voxels && octree_is_open(*voxels) && octree_value(*voxels);
        zones += on;
        waits += (on && !zox_has(e, CharactersSpawned)) || zox_has(e, NpcSpawnZoneDirty) || zox_has(e, NpcSpawnZoneUpdate);
    zox_each_end();
    return zones && !waits;
}

// npcs of one place to spawn at, in a frame none is leaving
static int zox_tst_lan_host_npcs_doubles(ecs* world) {
    float3 homes[256];
    int count = 0, doubles = 0;
    zox_each_begin(NpcMade);
        if (!zox_has(e, HomePosition) || zox_has(e, MeshFadeOut) || count == 256) {
            continue;
        }
        homes[count] = zox_getv(e, HomePosition);
        for (int i = 0; i < count; i++) {
            doubles += float3_equals(homes[i], homes[count]);
        }
        count++;
    zox_each_end();
    return doubles;
}

static byte zox_tst_network_lan_host_npcs_ready(ecs* world) {
    if (!zox_tst_lan_npcs_begun(world)) {
        return 0;
    }
    zox_tst_lan_npc npcs[256];
    int brains;
    const int count = zox_tst_lan_npcs_here(world, npcs, 256, &brains);
    if (zox_tst_lan_npcs_stage == 2) {
        zox_tst_waiting = "npcs round the clients, on every machine";
        if (count < 8 || !zox_tst_meet("there")) {
            return 0;
        }
        if (!zox_tst_machine()) {
            zox_tst_host_killed();
        }
        zox_each_begin(NpcMade);
            const entity chunk = zox_get_link(world, e, ChunkLink);
            if (zox_valid(chunk) && zox_getv(chunk, RenderDistance) <= 1 && !zox_has(e, Dead) && zox_tst_lan_host_npcs_count < 256) {
                zox_tst_lan_host_npcs_had[zox_tst_lan_host_npcs_count++] = e;
            }
        zox_each_end();
        zox_tst_lan_npcs_stage = 5;
        return 0;
    }
    const byte hosts = zox_has(zox_tst_lan_npcs_link, NetRoom);
    if (zox_tst_lan_npcs_stage == 5) {
        zox_tst_waiting = "one of them to host, and its chunks to spawn";
        zox_tst_host_silent(world, zox_tst_lan_npcs_link);
        if (!zox_getv(zox_tst_lan_npcs_link, NetRoomTurn) || (hosts && !zox_tst_lan_host_npcs_spawned(world)) || !zox_tst_meet_from("taken", 1)) {
            return 0;
        }
        if (hosts) {
            int gone = 0;
            for (int i = 0; i < zox_tst_lan_host_npcs_count; i++) {
                const entity e = zox_tst_lan_host_npcs_had[i];
                gone += !zox_valid(e) || !zox_has(e, Npc) || share_is_copy(world, e);
            }
            const int doubles = zox_tst_lan_host_npcs_doubles(world);
            zox_log("[tst] [metric] network_lan_host_npcs [%i] taken over, [%i] not, [%i] here after, [%i] twice",
                zox_tst_lan_host_npcs_count, gone, count, doubles);
            zox_tst_check(zox_tst_lan_host_npcs_count > 3 && !gone, "[%i] of [%i] npcs near it aren't its own now", gone, zox_tst_lan_host_npcs_count);
            zox_tst_check(!doubles, "[%i] homes have two", doubles);
            zox_tst_lan_npcs_stop(world);
        }
        zox_tst_lan_npcs_stage = 3;
        return 0;
    }
    return zox_tst_lan_npcs_same(world, hosts, 1);
}

static void zox_tst_network_lan_host_npcs_check(ecs* world) {
    zox_tst_network_lan_npcs_check(world);
}
