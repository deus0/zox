// A ware carried: linked by its carrier (CarryLink), drawn in its hand, hidden on its display. Nothing about it is saved and its
//  place isn't sold, so let go of, saved, died with or its display gone, it's back in its place

static byte ware_carried(ecs* world, entity ware) {
    byte carried = 0;
    zox_each_linked(world, CarryLink, ware, carrier) {
        carried |= carrier != 0;
    }
    return carried;
}

// a player looks at wares only while it plays, anyone else always
static byte ware_looker_plays(ecs* world, entity user) {
    const entity player = zox_get_link(world, user, PlayerLink);
    return !zox_valid(player) || !zox_has(player, PlayerState) || zox_getv(player, PlayerState) == zox_player_state_playing;
}

// what a caster can take of what its ray's on, 0 none: the ware its ray passes closest to the middle of, in its user's reach, nothing before it
//  - what its user carries too, where it lay: that's where it's put back
//  - a ware's no block and stands clear of its display, so a block's ray goes by it
#define ware_aim_width 0.3f     // blocks from a ware's middle that's still on it, a flat one's hard to hit
#define ware_aim_behind 0.6f    // blocks a ware can be past what the ray hit: its shelf's front
static entity ware_aimed(ecs* world, entity caster, entity user) {
    const RaycastVoxelData* ray = raycast_of(world, caster);
    const entity terrain = zox_get_link(world, user, TerrainLink);
    if (!ray || !zox_valid(terrain)) {
        return 0;
    }
    float3 origin, normal;
    raycast_aim(world, raycaster_of(world, caster), &origin, &normal);
    const entity carried = zox_get_link(world, user, CarryLink);
    const float block = zox_getv(terrain, BlockScale), range = raycast_range_of(world, user);
    const float reach = ray->result ? fminf(range, ray->distance + ware_aim_behind * block) : range;
    float closest = 1;
    entity found = 0;
    zox_each_begin(Ware);
        const float3 to = float3_sub(zox_getv(e, Position3D), origin);
        const float along = float3_dot(to, normal);
        const float off = float3_distance(to, float3_scale(normal, along)) / fmaxf(zox_getv(e, Bounds3D).y, ware_aim_width * block);
        if (along > 0 && along < reach && off < closest && (e == carried || !ware_carried(world, e))) {
            closest = off;
            found = e;
        }
    zox_each_end();
    return found;
}

// what a character carries paid for: its coins taken, it's theirs, its place sold. 0 if they're short, nothing changed
byte ware_pay(ecs* world, entity character) {
    const entity ware = zox_get_link(world, character, CarryLink);
    if (!zox_valid(ware) || !zox_has(ware, Ware)) {
        return 0;
    }
    const entity item = zox_get_link(world, ware, ItemLink), vode = zox_get_parent(world, ware);
    const entity chunk = zox_get_link(world, vode, ChunkLink), terrain = zox_get_parent(world, chunk);
    if (!user_pay(world, character, zox_get_parent(world, item), ware_price(world, ware))) {
        return 0;
    }
    const int3 block = chunk_block_position(world, chunk, zox_getv(vode, VoxelLocalPosition));
    terrain_set_active(world, terrain, block, terrain_active_at(world, terrain, block) | 1 << zox_getv(ware, ChildIndex));
    give_or_drop_item(world, character, item, zox_getv(ware, Quantity));
    game_log_add_name(world, character, zox_id(GameLogItem), "Bought: %s", item);
    zox_delete(ware);
    return 1;
}
