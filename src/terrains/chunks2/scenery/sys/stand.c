#define scenery2_room 2         // columns either side of a spot with none

static uint scenery2_roll(lint seed, int x) {
    return (uint) seed_of(seed, "scenery", (uint) x);
}

// a column with a spot: its roll the least of those round it, so there's room between them, and a chunk knows it of the columns
//  past its side without them being there
static byte scenery2_spot(lint seed, int x) {
    const uint roll = scenery2_roll(seed, x);
    for (int i = 1; i <= scenery2_room; i++) {
        if (scenery2_roll(seed, x - i) <= roll || scenery2_roll(seed, x + i) < roll) {
            return 0;
        }
    }
    return 1;
}

// the kind for a spot on block, 0 none: each its chance of a hundred
static entity scenery2_kind(ecs* world, const entity_array_d* kinds, byte block, uint roll) {
    int part = roll % 100;
    for (size_t i = 0; i < kinds->size; i++) {
        if (zox_getv(kinds->data[i], TilemapIndex) == block) {
            part -= zox_getv(kinds->data[i], SceneryChance);
            if (part < 0) {
                return kinds->data[i];
            }
        }
    }
    return 0;
}

static void scenery2_clear(ecs* world, entity chunk) {
    iter children = zox_children(world, chunk);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            if (zox_has(children.entities[i], Scenery2)) {
                zox_delete(children.entities[i]);
            }
        }
    }
}

// a chunk's scenery again, on each spot whose tile has nothing over it
//  - the tile over its top row is the chunk's above, as it is now: it's told if that changes (chunks2's Dirty)
void scenery2_stand_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TileNode);
    zox_sys_in(Chunk2Position);
    zox_sys_in_up(Scale1);
    zox_sys_in_up(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TileNode, tiles);
        zox_sys_i(Chunk2Position, position);
        const entity terrain = zox_get_parent(world, e), realm = terrain ? zox_get_parent(world, terrain) : 0;
        zox_remove(e, GenerateScenery2);
        if (!realm) {
            continue;
        }
        entity_array_d* kinds = zox_children_collect(world, realm, zox_id(SceneryKind2));
        scenery2_clear(world, e);
        const entity above = chunk2_neighbor(world, e, (int2) { 0, 1 });
        for (byte x = 0; x < chunk2_length; x++) {
            const int2 column = chunk2_local_to_world(position->value, (int2) { x, 0 });
            if (!scenery2_spot(up_Seed->value, column.x)) {
                continue;
            }
            byte over = above ? chunk2_read_tile(world, above, (int2) { x, 0 }) : 0;
            for (int y = chunk2_length - 1; y >= 0; y--) {
                const byte block = getv_TileNode(tiles, chunk2_depth, (byte2) { x, y });
                const uint roll = (uint) seed_of(up_Seed->value, "scenery_kind", scenery2_roll(up_Seed->value, column.x));
                const entity kind = block && !over ? scenery2_kind(world, kinds, block, roll) : 0;
                if (kind) {
                    spawn_scenery2(world, e, kind, (int2) { column.x, column.y + y }, up_Scale1->value, roll / 100);
                }
                over = block;
            }
        }
        dispose_entity_array_d(kinds);
    }
    zox_sys_on_end();
} zoxd_system(scenery2_stand_system);
