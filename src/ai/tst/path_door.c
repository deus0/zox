// tst: npc_path_door, an npc goes the way it has, through a shut door it opens and shuts behind it (sys/path.c, sys/doors.c)
//  - bare: a door in an all air chunk (vodes/doors, no walls), an npc with no body moved a step a frame towards its target, a way of three
//    points with the door between its first two
//  - it's never in the door's block while that's shut, and goes by each point; its way's gone at its end
//  - someone in the doorway behind it: the door stays open till they've gone
//  - back the same way with the door open already: it's left open
//  - run: bash bsh/tst.sh npc_path_door
#define zox_tst_path_door_step 0.05f    // blocks a frame
static byte zox_tst_path_door_stage;
static entity zox_tst_path_door_npc, zox_tst_path_door_other;
static int3 zox_tst_path_door_base;
static int zox_tst_path_door_passed;    // points of its way it's been by

// a point in blocks from the door's middle, on its floor
static float3 zox_tst_path_door_at(ecs* world, float x, float z) {
    const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
    const int3 b = zox_tst_path_door_base;
    return float3_scale((float3) { b.x + 0.5f + x, b.y, b.z + 0.5f + z }, scale);
}

static entity zox_tst_path_door_someone(ecs* world, float3 floor) {
    const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
    const entity e = zox_new();
    zox_add(e, Character);
    zox_setv(e, Bounds3D, ((float3) { 0.3f * scale, 0.8f * scale, 0.3f * scale }));
    zox_setv(e, Position3D, float3_add(floor, (float3) { 0, 0.8f * scale, 0 }));
    return e;
}

// the way through the door and off to its side, or back
static void zox_tst_path_door_go(ecs* world, byte back) {
    PathWaypoints way = { 0 };
    const float3 points[] = { zox_tst_path_door_at(world, 0, -3), zox_tst_path_door_at(world, 0, 3), zox_tst_path_door_at(world, 4, 3) };
    for (byte i = 0; i < 3; i++) {
        add_to_PathWaypoints(&way, points[back ? 2 - i : i]);
    }
    zox_set_ptr(zox_tst_path_door_npc, PathWaypoints, way);
    dispose_PathWaypoints(&way);
    zox_tst_path_door_passed = 0;
}

// a step along: 1 once its way's gone
static byte zox_tst_path_door_walk(ecs* world) {
    const entity e = zox_tst_path_door_npc;
    if (!zox_has(e, PathWaypoints)) {
        return 1;
    }
    zox_tst_path_door_passed = int_max(zox_tst_path_door_passed, 3 - zox_get(e, PathWaypoints)->length);
    if (zox_getv(e, Behaviour) != zox_behaviour_path) {
        return 0;
    }
    const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
    float3 at = zox_getv(e, Position3D), way = float3_sub(zox_getv(e, TargetPosition), at);
    way.y = 0;
    at = float3_add(at, float3_scale(float3_normalize(way), zox_tst_path_door_step * scale));
    zox_setv(e, Position3D, at);
    const int3 block = real_position_to_block_position(at, scale), base = zox_tst_path_door_base;
    if (block.x == base.x && block.z == base.z) {
        zox_tst_check(terrain_active_at(world, zox_tst_world_terrain, base), "it's in the door while that's shut");
    }
    return 0;
}

byte zox_tst_path_door_ready(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    const entity terrain = zox_tst_world_terrain, realm = zox_tst_world_realm;
    const byte open = zox_tst_path_door_stage && terrain_active_at(world, terrain, zox_tst_path_door_base);
    zox_tst_progress(zox_tst_path_door_stage * 10 + zox_tst_path_door_passed);
    switch (zox_tst_path_door_stage) {
        case 0: {
            const int length = octree_size(zox_getv(terrain, NodeDepth));
            const int3 c = zox_getv(chunk, ChunkPosition);
            zox_tst_path_door_base = (int3) { c.x * length + 8, c.y * length + 4, c.z * length + 7 };
            const byte door = zox_getv(zox_tst_fplace_block(world, realm, zox_id(BlockDoor)), BlockIndex);
            zox_tst_check(zox_tst_place_supported(world, terrain, realm, zox_tst_path_door_base, door, 1), "the door wasn't placed");
            const entity e = zox_tst_path_door_npc = zox_tst_path_door_someone(world, zox_tst_path_door_at(world, 0, -4));
            zox_add(e, Npc);
            zox_set_link(world, e, TerrainLink, terrain);
            zox_setv(e, CombatState, zox_combat_peace);
            zox_setv(e, Behaviour, zox_behaviour_idle);
            zox_setv(e, DefaultBehaviour, zox_behaviour_idle);
            zox_setv(e, TargetPosition, float3_zero);
            zox_setv(e, MoveToBuffer, 0);
            zox_setv(e, AttackAt, 0);
            zox_tst_path_door_other = zox_tst_path_door_someone(world, zox_tst_path_door_at(world, 0, 0.6f));
            zox_tst_path_door_go(world, 0);
            break;
        }
        case 1:
            zox_tst_waiting = "it going through the door";
            if (!zox_tst_path_door_walk(world)) {
                return 0;
            }
            zox_tst_check(open, "the door was shut on someone in it");
            zox_setv(zox_tst_path_door_other, Position3D, zox_tst_path_door_at(world, -8, 0));
            break;
        case 2:
            zox_tst_waiting = "the door shut behind it";
            if (open || zox_has(zox_tst_path_door_npc, DoorOpened)) {
                return 0;
            }
            zox_tst_check(door_toggle(world, terrain, realm, zox_tst_path_door_base), "the door didn't open");
            zox_tst_path_door_go(world, 1);
            break;
        case 3:
            zox_tst_waiting = "it going back through";
            if (!zox_tst_path_door_walk(world)) {
                return 0;
            }
            if (zox_getv(zox_tst_path_door_npc, Behaviour) == zox_behaviour_path) {
                return 0;
            }
            zox_tst_check(open, "a door it found open was shut");
            return 1;
    }
    zox_tst_path_door_stage++;
    return 0;
}

void zox_tst_path_door_check(ecs* world) {
    const float3 end = zox_tst_path_door_at(world, 0, -3), at = zox_getv(zox_tst_path_door_npc, Position3D);
    const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
    zox_tst_check(fabsf(at.x - end.x) < 0.5f * scale && fabsf(at.z - end.z) < 0.5f * scale, "it ended at [%.2f %.2f], not [%.2f %.2f]",
        at.x, at.z, end.x, end.z);
}
