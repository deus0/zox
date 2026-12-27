const float talk_tiles2 = 2.5f;      // a 2D character talks to who is this many of its terrain's tiles away, or closer

// the way a character faces and how far it reaches, 3D (its ray's reach) or 2D (from above, or a platformer's: its flip)
static float3 talk_facing(ecs* world, entity character, float* reach) {
    if (zox_has(character, Character3)) {
        *reach = raycast_range_of(world, character);
        return float4_rotate_float3(zox_getv(character, Rotation3D), float3_forward);
    }
    const entity terrain = zox_get_link(world, character, TerrainLink);
    *reach = talk_tiles2 * (zox_valid(terrain) && zox_has(terrain, Scale1) ? zox_getv(terrain, Scale1) : 1);
    if (zox_has(character, Gravity2D)) {
        return (float3) { zox_getv(character, FlipX) ? -1 : 1, 0, 0 };
    }
    const float turned = zox_getv(character, Rotation2);
    return (float3) { cosf(turned), -sinf(turned), 0 };
}

static float3 talk_place(ecs* world, entity e) {
    if (zox_has(e, Position3D)) {
        return zox_getv(e, Position3D);
    }
    const float2 position = zox_has(e, Position2) ? zox_getv(e, Position2) : (float2) { INFINITY, INFINITY };
    return (float3) { position.x, position.y, 0 };
}

// the closest one with something to say in front of a character (60 degrees to each side), within its reach, 0 if none
entity talk_closest(ecs* world, entity character) {
    float closest;
    const float3 facing = talk_facing(world, character, &closest);
    const float3 from = talk_place(world, character);
    entity found = 0;
    iter it = zox_each_id(world, zox_relationship_pattern(zox_id(Dialogue)));
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (e == character || zox_is_prefab(e)) {
                continue;
            }
            const float3 to = float3_sub(talk_place(world, e), from);
            const float distance = float3_length(to);
            if (distance <= closest && float3_dot(to, facing) >= distance * 0.5f) {
                closest = distance;
                found = e;
            }
        }
    }
    return found;
}
