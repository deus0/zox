// --npc-view-beside <kind>: a picture tool's cameras (CameraViewport) go along with one npc, the closest of a kind in the open
//  under them: critter, monster, villager or a kind's own name (its system's ZoxName). One on its way somewhere (PathWaypoints) before one that's only about,
//  and on to the next once it's there or indoors. The camera goes round it to where no wall is between
#define npc_beside_fov 55.0f
#define npc_beside_side 7.4f        // blocks from it to the camera, to the side and up
#define npc_beside_up 6.0f
#define npc_beside_close 0.4f       // of that, by a kind's own name: to see how it looks
#define npc_beside_words 4          // blocks over it that are to be seen too: its words
#define npc_beside_turn 1.5f        // radians a second round it

zox_tag(NpcBeside);         // on its system the kind asked for. A camera's NpcViewed is the one it goes with

static inline float3 npc_beside_eye(float3 at, float yaw, float scale) {
    return float3_add(at, float3_scale((float3) { sinf(yaw) * npc_beside_side, npc_beside_up, cosf(yaw) * npc_beside_side }, scale));
}

// nothing between it and its words and a camera round there
static byte npc_beside_open(ecs* world, entity terrain, float3 at, float yaw, float scale) {
    const float3 eye = npc_beside_eye(at, yaw, scale);
    for (byte up = 0; up <= npc_beside_words; up += npc_beside_words) {
        const float3 from = { at.x, at.y + up * scale, at.z };
        for (byte i = 0; i <= 16; i++) {
            if (terrain_voxel_at(world, terrain, real_position_to_block_position(float3_lerp(from, eye, i / 16.0f), scale)) > 0) {
                return 0;
            }
        }
    }
    return 1;
}

// the way round it that's open and least of a turn from yaw, as a turn, false if none is
static byte npc_beside_round(ecs* world, entity terrain, float3 at, float yaw, float scale, float* turn) {
    for (byte i = 0; i <= 12; i++) {
        *turn = (i % 2 ? 1 : -1) * ((i + 1) / 2) * (float) M_PI / 6;
        if (npc_beside_open(world, terrain, at, yaw + *turn, scale)) {
            return 1;
        }
    }
    return 0;
}

// one on the ground that can be seen from somewhere round it: not on a roof nor indoors
static byte npc_beside_clear(ecs* world, entity terrain, float3 at, float scale) {
    const int3 block = real_position_to_block_position(at, scale);
    TerrainHeights heights;
    if (!terrain_heights_begin(world, terrain, &heights) || block.y > terrain_height_at(&heights, (int2) { block.x, block.z }) + navi_drop) {
        return 0;
    }
    float turn;
    return npc_beside_round(world, terrain, at, 0, scale, &turn);
}

static inline byte npc_beside_on_way(ecs* world, entity e) {
    return zox_getv(e, Behaviour) == zox_behaviour_path;
}

// whether it's of the kind of that name, any if none is asked for
static byte npc_beside_named(ecs* world, entity system, entity e) {
    if (!zox_has(system, ZoxName)) {
        return 1;
    }
    const entity kind = zox_get_prefab(world, e);
    return zox_valid(kind) && zox_has(kind, ZoxName) && name_is(zox_getv(kind, ZoxName), zox_getv(system, ZoxName));
}

static entity npc_beside_find(ecs* world, entity system, float3 by) {
    entity found = 0;
    float best = 0;
    byte on_way = 0;
    iter it = zox_each_id(world, zox_get_link(world, system, NpcBeside));
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            const entity terrain = zox_has(e, Npc) && !zox_is_prefab(e) ? zox_get_link(world, e, TerrainLink) : 0;
            if (!zox_valid(terrain) || !zox_has(e, TargetPosition) || !npc_beside_named(world, system, e)) {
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
        const entity last = zox_get_link(world, e, NpcViewed);
        entity npc = last;
        const entity ground = zox_valid(npc) ? zox_get_link(world, npc, TerrainLink) : 0;
        const byte lost = !zox_valid(ground) || zox_has(npc, Dead) || !npc_beside_clear(world, ground, zox_getv(npc, Position3D), zox_getv(ground, BlockScale));
        if (lost || !npc_beside_on_way(world, npc)) {
            const entity found = npc_beside_find(world, it->system, position->value);
            if (found && (lost || npc_beside_on_way(world, found))) {
                npc = found;
                zox_set_link(world, e, NpcViewed, npc);
            } else if (!zox_valid(ground)) {
                continue;
            }
        }
        const entity terrain = zox_get_link(world, npc, TerrainLink);
        const float3 at = zox_getv(npc, Position3D);
        const float scale = zox_getv(terrain, BlockScale), yaw = atan2f(position->value.x - at.x, position->value.z - at.z);
        const float most = npc == last ? npc_beside_turn * zox_delta_time : (float) M_PI;
        float turn;
        if (!npc_beside_round(world, terrain, at, yaw, scale, &turn)) {
            turn = 0;
        }
        const float3 eye = npc_beside_eye(at, yaw + clampf(turn, -most, most), scale * (zox_has(it->system, ZoxName) ? npc_beside_close : 1));
        position->value = eye;
        rotation->value = camera_look_at(eye, at);
        fov->value = npc_beside_fov;
    }
    zox_sys_on_end();
} zoxd_system(npc_beside_system);
