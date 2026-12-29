void place_blocks_add(ecs* world, PlaceBlocks* blocks, entity block) {
    const byte index = zox_getv(block, BlockIndex);
    if (!index) {   // past what a voxel holds (block_index_max)
        return;
    }
    const PlaceRules* rules = zox_get(block, PlaceRules);
    blocks->blocks[index] = block;
    blocks->solid[index] = zox_getv(block, BlockCollider) == zox_block_solid;
    if (rules && rules->length) {
        blocks->rules[index] = rules;
        blocks->any = 1;
    }
}

static byte place_ask_holds(ecs* world, const PlaceBlocks* blocks, const PlaceAsk* ask, byte own, byte there) {
    switch (ask->is) {
        case place_open: return !blocks->solid[there];
        case place_solid: return blocks->solid[there];
        case place_same: return there == own;
        case place_other: return blocks->solid[there] && there != own;
        case place_tagged: return blocks->blocks[there] && zox_has_id(blocks->blocks[there], ask->tag);
    }
    return 0;
}

// the look of a block by its rules, or of a part of it
//  - around: the indices round it, 3 to an axis, x then y then z, its own in the middle
//  - way: each axis 1 or -1, the corner of it that asks. A rule is written for the upper right one and holds for each
//  - seed: its place's, the same for all its parts
byte place_look(ecs* world, const PlaceBlocks* blocks, const byte around[27], int3 way, uint seed) {
    const byte own = around[13];
    const PlaceRules* rules = blocks->rules[own];
    for (int i = 0; rules && i < rules->length; i++) {
        const PlaceRule* rule = &rules->value[i];
        byte holds = !rule->chance || seed_stream(seed, i) % 100 < rule->chance;
        for (byte a = 0; a < rule->count && holds; a++) {
            const int3 at = rule->asks[a].at;
            holds = place_ask_holds(world, blocks, &rule->asks[a], own, around[13 + at.x * way.x + 3 * at.y * way.y + 9 * at.z * way.z]);
        }
        if (holds) {
            return rule->look;
        }
    }
    return 0;
}
