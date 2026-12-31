#define tile_way_turns 4        // eighths of a turn off its way, at most

// the way for a body on tiles to go to get on: the way it wants if it's open a tile ahead, else the first that is, turning to one side
//  (its own, so one going along a lake goes on along it). None open, the way it wants
float2 find_way2(ecs* world, entity e, float2 way, byte left) {
    const entity terrain = zox_get_link(world, e, TerrainLink);
    if (!zox_valid(terrain) || !zox_has(e, Size2) || zox_has(e, NoClip)) {
        return way;
    }
    collider_tree2 trees[zox_get_children_count(world, terrain) + 1];
    collider_grid2 ground = tile_ground(world, terrain, trees);
    if (!(ground.scale > 0)) {
        return way;
    }
    const float2 at = zox_getv(e, Position2), size = zox_getv(e, Size2);
    const float2 half = { size.x / 2, size.y / 2 };
    const float length = float2_length(way);
    for (int i = 0; length > 0 && i <= tile_way_turns; i++) {
        const float turn = (left ? 1 : -1) * i * 45 * degrees_to_radians;
        const float2 turned = { way.x * cosf(turn) - way.y * sinf(turn), way.x * sinf(turn) + way.y * cosf(turn) };
        const float2 to = { at.x + turned.x / length * ground.scale, at.y + turned.y / length * ground.scale };
        byte2 hit = byte2_zero;
        collider_grid2_sweep(&ground, at, to, half, &hit);
        if (!hit.x && !hit.y) {
            return turned;
        }
    }
    return way;
}
