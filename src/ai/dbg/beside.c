// --npc-view-beside <kind>: a picture tool's cameras (CameraViewport) go along with one npc, the closest of a kind in the open
//  under them: critter, monster or villager. One on its way somewhere (PathWaypoints) before one that's only about,
//  and on to the next once it's there
#define npc_beside_fov 55.0f
static const float3 npc_beside_from = { -5, 8, -9 };     // blocks from it to the camera

zox_tag(NpcBeside);         // on its system the kind asked for, on a camera the one it goes with

// one on the ground with nothing between it and the camera beside it: not on a roof nor indoors
static byte npc_beside_clear(ecs* world, entity terrain, float3 at, float scale) {
    const int3 block = real_position_to_block_position(at, scale);
    TerrainHeights heights;
    if (!terrain_heights_begin(world, terrain, &heights) || block.y > terrain_height_at(&heights, (int2) { block.x, block.z }) + navi_drop) {
        return 0;
    }
    for (byte i = 1; i <= 16; i++) {
        const float3 seen = float3_add(at, float3_scale(npc_beside_from, scale * i / 16));
        if (terrain_voxel_at(world, terrain, real_position_to_block_position(seen, scale)) > 0) {
            return 0;
        }
    }
    return 1;
}

static inline byte npc_beside_on_way(ecs* world, entity e) {
    return zox_getv(e, Behaviour) == zox_behaviour_path;
}

static entity npc_beside_find(ecs* world, entity kind, float3 by) {
    entity found = 0;
    float best = 0;
    byte on_way = 0;
    iter it = zox_each_id(world, kind);
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            const entity terrain = zox_has(e, Npc) && !zox_is_prefab(e) ? zox_get_link(world, e, TerrainLink) : 0;
            if (!zox_valid(terrain) || !zox_has(e, TargetPosition)) {
                continue;
            }
            const float3 at = zox_getv(e, Position3D);
            const float scale = zox_getv(terrain, BlockScale);
            const byte heat = navi_heat_at(world, terrain, real_position_to_block_position(at, scale));
            const float away = float3_length((float3) { at.x - by.x, 0, at.z - by.z });
            if (heat != navi_unknown && heat != navi_none && npc_beside_on_way(world, e) >= on_way &&
                (!found || away < best || npc_beside_on_way(world, e) > on_way) && npc_beside_clear(world, terrain, at, scale))
            {
                on_way = npc_beside_on_way(world, e);
                found = e;
                best = away;
            }
        }
    }
    return found;
}

void npc_beside_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Position3D);
    zox_sys_out(Rotation3D);
    zox_sys_out(FieldOfView);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Position3D, position);
        zox_sys_o(Rotation3D, rotation);
        zox_sys_o(FieldOfView, fov);
        entity npc = zox_get_link(world, e, NpcBeside);
        const byte lost = !zox_valid(npc) || zox_has(npc, Dead);
        if (lost || !npc_beside_on_way(world, npc)) {
            const entity found = npc_beside_find(world, zox_get_link(world, it->system, NpcBeside), position->value);
            if (found && (lost || npc_beside_on_way(world, found))) {
                npc = found;
                zox_set_link(world, e, NpcBeside, npc);
            } else if (lost) {
                continue;
            }
        }
        const entity terrain = zox_get_link(world, npc, TerrainLink);
        const float3 at = zox_getv(npc, Position3D);
        const float3 eye = float3_add(at, float3_scale(npc_beside_from, zox_getv(terrain, BlockScale)));
        position->value = eye;
        rotation->value = camera_look_at(eye, at);
        fov->value = npc_beside_fov;
    }
    zox_sys_on_end();
} zoxd_system(npc_beside_system);
