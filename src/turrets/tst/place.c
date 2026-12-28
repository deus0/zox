// tst: turret_place, a turret's item placed on each of a block's 6 sides by its user's aim, in an air chunk (air_chunk.c)
//  - its block goes in the cell aimed at, its base's way out the side's; its mount and head under it, drawn in its place
//  - its side is its block's data, what its chunk saves; dug, its parts go with it
//  - run: bash bsh/tst.sh turret_place
#define zox_tst_tplace_middle ((int3) { 8, 8, 8 })

static inline byte3 zox_tst_tplace_at(byte side) {
    return int3_to_byte3(int3_add(zox_tst_tplace_middle, block_side_way(side)));
}

static entity zox_tst_tplace_vode(ecs* world, entity chunk, byte side) {
    const VoxelNode* node = get_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), zox_tst_tplace_at(side));
    return node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
}

// its user 3 blocks off a side, a little askew, so its look isn't what turns it
static void zox_tst_tplace_aim(ecs* world, const zox_tst_turret* t, entity chunk) {
    const int3 way = block_side_way(t->index);
    const float3 middle = zox_tst_air_position(world, chunk, int3_to_float3(zox_tst_tplace_middle));
    const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
    const float3 askew = { way.x ? 0 : 3.2f, way.y ? 0 : 3.4f, way.z ? 0 : 0.2f };
    zox_setv(t->user, Position3D, float3_add(middle, float3_scale(float3_add(int3_to_float3(int3_scale(way, 3)), askew), scale)));
    zox_setv(t->user, RaycastAim, float3_add(middle, float3_scale(int3_to_float3(way), 0.45f * scale)));
}

static void zox_tst_tplace_build(ecs* world, zox_tst_turret* t, entity chunk) {
    t->block = zox_tst_turret_kind(world, zox_tst_world_realm, 6);
    a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) {
        .value = zox_tst_ground_voxel(world, zox_tst_world_realm), .position = int3_to_byte3(zox_tst_tplace_middle) });
    t->item = zox_new();
    zox_setv(t->item, Quantity, 99);
    zox_link(world, t->item, BlockLink, t->block);
    t->user = zox_new();
    zox_add(t->user, Character);
    zox_setv(t->user, RaycastRange, 8 * zox_getv(zox_tst_world_terrain, BlockScale));
    zox_add(t->user, RaycastVoxelData);
    zox_setv(t->user, RaycastType, zox_raycast_type_place);
    zox_setv(t->user, ActiveAction, t->item);
    zox_setv(t->user, Rotation3D, quaternion_identity);
    zox_link(world, t->user, TerrainLink, zox_tst_world_terrain);
}

// its ray on the side it's to place on
static byte zox_tst_tplace_aimed(ecs* world, const zox_tst_turret* t, entity chunk) {
    const RaycastVoxelData* ray = raycast_of(world, t->user);
    return ray && ray->result == rayhit_terrain && ray->chunk_last == chunk && byte3_equals(ray->positionl_last, zox_tst_tplace_at(t->index));
}

static void zox_tst_tplace_check_side(ecs* world, entity chunk, byte side) {
    const entity vode = zox_tst_tplace_vode(world, chunk, side), head = zox_tst_turret_head(world, vode);
    const float3 way = int3_to_float3(block_side_way(side));
    const float3 out = float4_rotate_float3(zox_getv(vode, Rotation3D), (float3) { 0, 0, 1 });
    zox_tst_check(float3_distance(out, way) < 0.01f, "on side [%i] its way out is [%.1f %.1f %.1f]", side, out.x, out.y, out.z);
    const byte data = get_block_data(zox_get(chunk, BlockDatas), zox_tst_tplace_at(side));
    zox_tst_check(data == block_pointing(float3_scale(way, -1)), "on side [%i] its block's data is [%i]", side, data);
    const float4x4 matrix = zox_getv(head, TransformMatrix);
    const float3 at = zox_getv(vode, Position3D);
    zox_tst_check(float3_distance((float3) { matrix.w.x, matrix.w.y, matrix.w.z }, at) < 0.001f, "on side [%i] its head isn't drawn in it", side);
    zox_tst_check(float_abs(zox_getv(head, Scale1) - zox_getv(vode, Scale1)) < 0.001f, "on side [%i] its head is [%.2f] of its size",
        side, zox_getv(head, Scale1) / zox_getv(vode, Scale1));
}

static byte zox_tst_turret_place_ready(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    zox_tst_turret* t = chunk ? zox_tst_turret_state(world, zox_tst_world_realm) : NULL;
    if (!t) {
        return 0;
    }
    zox_tst_progress(t->stage * 10 + t->index);
    if (t->stage == 0) {
        zox_tst_tplace_build(world, t, chunk);
        zox_tst_tplace_aim(world, t, chunk);
        t->stage = 1;
    } else if (t->stage == 1) {
        zox_tst_waiting = "its user's ray on the side";
        if (zox_tst_tplace_aimed(world, t, chunk)) {
            item_place(world, t->item, t->user);
            t->stage = 2;
        }
    } else if (t->stage == 2) {
        zox_tst_waiting = "the turret and its parts, faded in";
        const entity head = zox_tst_turret_head(world, zox_tst_tplace_vode(world, chunk, t->index));
        if (!zox_valid(head) || !zox_valid(zox_get_link(world, head, InstanceLink)) || zox_getv(head, MeshFade) > 0) {
            return 0;
        }
        zox_tst_tplace_check_side(world, chunk, t->index);
        t->head = head;
        t->index++;
        t->stage = t->index < block_sides_count ? 1 : 3;
        if (t->stage == 1) {
            zox_tst_tplace_aim(world, t, chunk);
        } else {
            a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = 0,
                .position = zox_tst_tplace_at(block_sides_count - 1) });
        }
    } else {
        zox_tst_waiting = "a dug turret's head gone";
        return !zox_valid(t->head);
    }
    return 0;
}

static void zox_tst_turret_place_check(ecs* world) {
    const zox_tst_turret* t = &zox_get(zox_tst_world_realm, TstTurret)->value;
    zox_tst_check(t->stage == 3 && !zox_valid(t->head), "stopped at stage [%i] of side [%i]", t->stage, t->index);
    zox_tst_check(zox_getv(t->item, Quantity) == 99 - block_sides_count, "[%i] turrets left of 99, 6 placed", zox_getv(t->item, Quantity));
}
