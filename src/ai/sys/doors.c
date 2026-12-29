// npcs open a shut door on their way and shut it behind them, by what a player's use does (doors, door_switch)
//  - it swings for a while before one can walk through it (door_swing_time), so it's opened a little before they're there
//  - one they found open they leave, and one door at a time: the next waits for the last
#define npc_door_reach 1.25f    // blocks from its middle a door's opened from
#define npc_door_behind 2.0f    // and shut from
#define npc_door_room 1.0f      // nobody this close to its middle as it shuts

// the shut door one's about to walk into, from its feet to a point: its base
static byte npc_door_ahead(ecs* world, entity terrain, float3 feet, float3 to, int3* base) {
    const entity realm = zox_get_parent(world, terrain);
    const float scale = zox_getv(terrain, BlockScale);
    float3 way = float3_sub(to, feet);
    way.y = 0;
    const float reach = float_min(npc_door_reach * scale, float3_length(way));
    way = float3_normalize(way);
    for (float along = 0; along <= reach; along += 0.25f * scale) {
        int3 at = real_position_to_block_position(float3_add(feet, float3_scale(way, along)), scale);
        for (byte up = 0; up < 2; up++, at.y++) {    // from a step under it too
            if (door_at(world, terrain, realm, at, base) && !terrain_active_at(world, terrain, *base)) {
                return 1;
            }
        }
    }
    return 0;
}

void npc_door_open_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Behaviour);
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    zox_sys_in(PathWaypoints);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Behaviour, behaviour);
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, bounds);
        zox_sys_i(PathWaypoints, way);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        if (behaviour->value != zox_behaviour_path || !way->length || !zox_valid(terrain)) {
            continue;
        }
        const float3 feet = { position->value.x, position->value.y - bounds->value.y + 0.05f, position->value.z };
        int3 base;
        if (npc_door_ahead(world, terrain, feet, way->value[0], &base)) {
            door_switch(world, terrain, zox_get_parent(world, terrain), base, 1);
            zox_setv(e, DoorOpened, base);
        }
    }
    zox_sys_on_end();
} zoxd_system(npc_door_open_system);

// a door's middle, over its base
static float3 npc_door_middle(int3 base, float scale) {
    return float3_scale((float3) { base.x + 0.5f, base.y + 1, base.z + 0.5f }, scale);
}

static byte npc_is_by(float3 position, float3 middle, float reach) {
    const float x = position.x - middle.x, z = position.z - middle.z;
    return x * x + z * z < reach * reach && fabsf(position.y - middle.y) < reach * 2;
}

void npc_door_shut_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(DoorOpened);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(DoorOpened, base);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        if (!zox_valid(terrain)) {
            continue;
        }
        if (!terrain_active_at(world, terrain, base->value)) {   // shut already, or its chunk gone
            zox_remove(e, DoorOpened);
            continue;
        }
        const float scale = navi_reader(world, terrain).scale;
        const float3 middle = npc_door_middle(base->value, scale);
        byte by = npc_is_by(position->value, middle, npc_door_behind * scale);
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(Position3D);
            for (int j = 0; j < it2.count && !by; j++) {
                zox_sys_i_2(Position3D, other);
                by = npc_is_by(other->value, middle, npc_door_room * scale);
            }
        }
        zox_sys_query_end();
        if (!by) {
            door_switch(world, terrain, zox_get_parent(world, terrain), base->value, 0);
            zox_remove(e, DoorOpened);
        }
    }
    zox_sys_on_end();
} zoxd_system(npc_door_shut_system);
