// tst: network_lan_door, a door is the same on every machine: opened by the host's villager, walked through by its copy, broken by a client
//  - each machine has the same bare land. The host puts a real door in a wall on it, each block an edit, and a villager 3 blocks before it with a way through
//  - on the client the door opens as it does there, the copy walks through it by its own move, never put on, and it's shut after both
//  - the client breaks its top half: the rest of it is gone on both, by each one's own rule. The host's drops nothing: it goes as what it heard of
//  - run: bash bsh/tst.sh network_lan_door
#define zox_tst_lan_door_wall 6     // blocks each side, or it goes round
static struct {
    entity character, player, npc;
    int3 base;
    float3 last;
    byte stage, opened, inside, own;     // own: a part went as this machine's, it would drop its item
    float put;          // the furthest it went in a frame, by the door
} zox_tst_lan_door;

static entity zox_tst_lan_door_npc(ecs* world) {
    entity found = 0;
    float nearest = 1e9f;
    zox_each_begin(NpcMade);
        const float far = float3_distance(zox_getv(e, Position3D), zox_getv(zox_tst_lan_door.character, Position3D));
        if (!zox_has(e, MeshFadeOut) && zox_has(e, Villager) && far < nearest) {
            nearest = far;
            found = e;
        }
    zox_each_end();
    return found;
}

// a place for the door, with 4 level blocks before it and after: 0 till the land's there. The same on each machine, as the land is
static byte zox_tst_lan_door_ground(ecs* world, entity terrain, entity realm, int3* base) {
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const byte door = zox_getv(zox_tst_air_block(world, zox_id(BlockDoor)), BlockIndex);
    for (int x = 0; x < length; x++) {
        *base = (int3) { x, 3 * length, length / 2 };
        while (base->y > -3 * length && !block_is_solid_at(world, terrain, realm, *base)) {
            base->y--;
        }
        base->y++;
        byte level = multi_block_fits(world, terrain, realm, *base, door, 0);
        for (int z = -4; z <= 4 && level; z++) {
            const int3 at = { x, base->y, base->z + z };
            level = block_is_solid_at(world, terrain, realm, (int3) { at.x, at.y - 1, at.z }) && !block_is_solid_at(world, terrain, realm, at) &&
                !block_is_solid_at(world, terrain, realm, (int3) { at.x, at.y + 1, at.z });
        }
        if (level) {
            return 1;
        }
    }
    return 0;
}

static float3 zox_tst_lan_door_at(ecs* world, float z, float height) {
    const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
    const int3 b = zox_tst_lan_door.base;
    return (float3) { (b.x + 0.5f) * scale, b.y * scale + height, (b.z + 0.5f + z) * scale };
}

static void zox_tst_lan_door_go(ecs* world) {
    const entity e = zox_tst_lan_door.npc;
    PathWaypoints way = { 0 };
    add_to_PathWaypoints(&way, zox_tst_lan_door_at(world, 4, 0));
    zox_set_ptr(e, PathWaypoints, way);
    dispose_PathWaypoints(&way);
}

static void zox_tst_lan_door_watch(ecs* world, entity terrain) {
    const float3 at = zox_getv(zox_tst_lan_door.npc, Position3D);
    if (float3_distance(at, zox_tst_lan_door_at(world, 0, at.y - zox_tst_lan_door_at(world, 0, 0).y)) < 1) {
        zox_tst_lan_door.put = float_max(zox_tst_lan_door.put, float3_distance(at, zox_tst_lan_door.last));
    }
    zox_tst_lan_door.last = at;
    const byte open = terrain_active_at(world, terrain, zox_tst_lan_door.base);
    zox_tst_lan_door.opened |= open;
    const int3 block = real_position_to_block_position(at, zox_getv(terrain, BlockScale));
    zox_tst_lan_door.inside |= open && block.x == zox_tst_lan_door.base.x && block.z == zox_tst_lan_door.base.z;
}

static byte zox_tst_network_lan_door_ready(ecs* world) {
    const byte me = zox_tst_machine();
    byte* stage = &zox_tst_lan_door.stage;
    entity realm, terrain;
    if (!zox_tst_npcs_ready(world, &realm, &terrain)) {
        return 0;
    }
    if (*stage == 0) {
        zox_set_persistent_name(world, realm, "lan_door");
        zox_set_link(world, realm, TerrainLink, terrain);
        npc_kinds_share(world);
        max_npcs = 1;
        zox_tst_lan_door.player = zox_new();
        zox_tst_lan_door.character = zox_new();
        zox_setv(zox_tst_lan_door.character, Position3D, zox_tst_lan_npcs_at(world, 0));
        zox_setv(zox_tst_lan_door.character, Rotation3D, float4_identity);
        *stage = 1;
        return 0;
    } else if (*stage == 1) {
        const entity link = zox_tst_room_ready(world, zox_tst_lan_door.player, zox_tst_lan_door.character);
        if (!link) {
            return 0;
        }
        zox_set_parent(world, link, realm);
        const entity streamer = spawn_streamer(world, prefab_streamer, terrain, zox_getv(zox_tst_lan_door.character, Position3D));
        zox_setv(streamer, StreamerLevel, stream_level_tunk);
        zox_setv(streamer, StreamerFar, 2);
        *stage = 2;
        return 0;
    }
    const int3 base = zox_tst_lan_door.base, top = { base.x, base.y + 1, base.z };
    if (*stage == 2) {
        zox_tst_waiting = "land and a villager on both";
        zox_tst_lan_door.npc = zox_tst_lan_door_npc(world);
        if (!zox_tst_lan_door.npc || !zox_tst_lan_door_ground(world, terrain, realm, &zox_tst_lan_door.base) || !zox_tst_meet("land")) {
            return 0;
        }
        if (!me) {
            const entity e = zox_tst_lan_door.npc;
            max_npcs = 0;
            zox_each_begin(NpcMade);
                if (e != zox_tst_lan_door.npc) {
                    zox_delete(e);
                }
            zox_each_end();
            const byte door = zox_getv(zox_tst_air_block(world, zox_id(BlockDoor)), BlockIndex);
            zox_tst_check(multi_block_place(world, terrain, realm, zox_tst_lan_door.base, door, 0, 0), "the door wasn't placed");
            const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
            for (int x = -zox_tst_lan_door_wall; x <= zox_tst_lan_door_wall; x++) for (int y = 0; x && y < 3; y++) {
                const int3 at = { zox_tst_lan_door.base.x + x, zox_tst_lan_door.base.y + y, zox_tst_lan_door.base.z };
                terrain_queue_voxel_from(world, terrain, at, bricks, 0, zox_voxel_origin_player);
            }
        }
        *stage = 3;
    } else if (*stage == 3) {
        zox_tst_waiting = "the door and the villager before it on both";
        zox_tst_lan_door.npc = zox_tst_lan_door_npc(world);
        if (!me && zox_tst_lan_door.npc) {      // held, or it strolls off
            const float height = zox_getv(zox_tst_lan_door.npc, Bounds3D).y + 0.02f;
            zox_setv(zox_tst_lan_door.npc, Position3D, zox_tst_lan_door_at(world, -3, height));
            zox_setv(zox_tst_lan_door.npc, Velocity3D, float3_zero);
        }
        const byte there = zox_tst_lan_door.npc && float3_distance(zox_getv(zox_tst_lan_door.npc, Position3D),
            zox_tst_lan_door_at(world, -3, zox_getv(zox_tst_lan_door.npc, Bounds3D).y)) < 0.5f;
        int3 found;
        if (!there || !door_at(world, terrain, realm, top, &found) || !int3_equals(found, base) || !zox_tst_meet("before")) {
            return 0;
        }
        zox_tst_check(!terrain_active_at(world, terrain, base), "the door was open to begin with");
        zox_tst_lan_door.last = zox_getv(zox_tst_lan_door.npc, Position3D);
        if (!me) {
            zox_tst_lan_door_go(world);
        }
        *stage = 4;
    } else if (*stage == 4) {
        zox_tst_waiting = "the villager through and the door shut after it";
        if (!zox_valid(zox_tst_lan_door.npc)) {
            return 1;
        }
        zox_tst_lan_door_watch(world, terrain);
        if (!me && zox_has(zox_tst_lan_door.npc, PathWaypoints)) {
            zox_setv(zox_tst_lan_door.npc, CombatState, zox_combat_peace);      // it was in a fight: that comes first
        }
        const float past = zox_getv(zox_tst_lan_door.npc, Position3D).z - zox_tst_lan_door_at(world, 0, 0).z;
        zox_tst_progress(past * 10);
        if (past < 3 * zox_getv(terrain, BlockScale) || terrain_active_at(world, terrain, base) || terrain_active_at(world, terrain, top) ||
            !zox_tst_meet("through"))
        {
            return 0;
        }
        if (me) {
            terrain_queue_voxel_from(world, terrain, top, 0, 0, zox_voxel_origin_player);
        }
        *stage = 5;
    } else {
        zox_tst_waiting = "all of the door gone";
        byte3 local;
        const VoxelNodeQueue* queue = zox_get(terrain_chunk_local(world, terrain, base, &local), VoxelNodeQueue);
        for (size_t i = 0; i < queue->count; i++) {
            zox_tst_lan_door.own |= byte3_equals(queue->ptr[i].position, local) && queue->ptr[i].origin != zox_voxel_origin_net;
        }
        return !terrain_voxel_at(world, terrain, base) && !terrain_voxel_at(world, terrain, top) && zox_tst_meet("gone");
    }
    return 0;
}

static void zox_tst_network_lan_door_check(ecs* world) {
    const byte me = zox_tst_machine();
    zox_log("[tst] [metric] network_lan_door machine [%i] the furthest in a frame [%.3f] metres", me, zox_tst_lan_door.put);
    zox_tst_check(zox_tst_lan_door.opened && zox_tst_lan_door.inside, "the door %s, the villager %s through it",
        zox_tst_lan_door.opened ? "opened" : "stayed shut", zox_tst_lan_door.inside ? "walked" : "didn't walk");
    zox_tst_check(zox_tst_lan_door.put < 0.3f, "it was put [%.2f] metres on in a frame", zox_tst_lan_door.put);
    zox_tst_check(me || !zox_tst_lan_door.own, "the rest of a door the client broke went as the host's own");
}
