// tst: realm_blocks_long, a bare realm of 300 blocks, more than a byte counts
//  - the 300th's material, glow and collider asked for by its place, none of them another block's
//  - only those with pictures get a place in its tilemap (realm_tilemap_system, by hand): not the 3rd, which has none, nor the last, a
//    liquid. There are 255, the blocks past those have none
//  - run: bash bsh/tst.sh realm_blocks_long
static byte zox_tst_rb_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_rb_check(ecs* world) {
    enum { count = 300 };
    const entity realm = zox_ins(world, prefab_realm);
    zox_setv(realm, BlockLinks, 0);
    entity last = 0;
    for (int i = 1; i <= count; i++) {
        last = zox_ins(world, prefab_block);
        zox_set_parent(world, last, realm);
        zox_setv(last, BlockMaterial, i < count ? zox_block_material_solid : zox_block_material_liquid);
        zox_setv(last, BlockGlow, i < count ? 0 : 200);
        zox_setv(last, BlockCollider, i < count ? zox_block_solid : zox_block_stairs);
        zox_add(last, BlockBaked);
        if (i != 3) {
            const entity picture = zox_new();
            zox_add(picture, Texture);
            zox_set_parent(world, picture, last);
        }
    }
    zox_add(realm, BlocksDirty);
    zox_run(world, zox_id(realm_blocks_dirty_system));
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    zox_tst_check(blocks->length == count && blocks->value[count - 1] == last, "the realm has [%i] blocks, not [%i] in order",
        blocks->length, count);
    if (blocks->length != count) {
        return;
    }
    entity_table materials = { 0 }, glows = { 0 }, cells = { 0 };
    entity_table_of(&materials, world, block_material_of);
    entity_table_of(&glows, world, block_glow_of);
    entity_table_of(&cells, world, block_cell_of);
    const int places[3] = { count, count - 256, count - 1 };       // the last, where a byte would wrap to, and beside it
    for (int i = 0; i < 3; i++) {
        const int place = places[i];
        const entity block = blocks->value[place - 1];
        const byte material = i ? zox_block_material_solid : zox_block_material_liquid, glow = i ? 0 : 200;
        const byte cell = collider_cell_solid | (i ? 0 : collider_cell_step);
        zox_tst_check(entity_table_get(&materials, block) == material && entity_table_get(&glows, block) == glow &&
            entity_table_get(&cells, block) == cell, "block [%i]: material [%i], glow [%i], cell [%i], not [%i], [%i], [%i]", place,
            entity_table_get(&materials, block), entity_table_get(&glows, block), entity_table_get(&cells, block), material, glow, cell);
    }
    const entity tilemap = zox_new();
    zox_link(world, realm, Tilemap, tilemap);
    zox_run(world, zox_id(realm_tilemap_system));
    blocks = zox_get(realm, BlockLinks);    // the realm has moved
    int wrong = 0;
    for (int i = 0, next = 1; i < count; i++) {
        const entity block = blocks->value[i];
        const int expected = i == 2 || i == count - 1 || next > tilemap_looks_max ? 0 : next++;
        wrong += (zox_has(block, TilemapIndex) ? zox_getv(block, TilemapIndex) : 0) != expected;
    }
    zox_tst_check(!wrong, "[%i] blocks have another's place in the tilemap", wrong);
    zox_delete(tilemap);
    zox_delete(realm);
}
