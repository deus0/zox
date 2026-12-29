// tst: realm_blocks_long, a bare realm of 300 blocks, more than a voxel holds
//  - the 300th's material, glow and collider asked for by its place, none of them another block's; past the 300th none
//  - numbered (realm_blocks_dirty_system, by hand): each has its index up to block_index_max, those past it none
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
    }
    zox_add(realm, BlocksDirty);
    zox_run(world, zox_id(realm_blocks_dirty_system));
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    zox_tst_check(blocks->length == count && blocks->value[count - 1] == last, "the realm has [%i] blocks, not [%i] in order",
        blocks->length, count);
    if (blocks->length != count) {
        return;
    }
    link_table materials = { 0 }, glows = { 0 }, cells = { 0 };
    block_table(materials, realm, block_material_of);
    block_table(glows, realm, block_glow_of);
    block_table(cells, realm, block_cell_of);
    const int places[3] = { count, count - 256, count - 1 };       // the last, where a byte would wrap to, and beside it
    for (int i = 0; i < 3; i++) {
        const int place = places[i];
        const byte material = i ? zox_block_material_solid : zox_block_material_liquid, glow = i ? 0 : 200;
        const byte cell = collider_cell_solid | (i ? 0 : collider_cell_step);
        zox_tst_check(link_table_get(&materials, place) == material && link_table_get(&glows, place) == glow &&
            link_table_get(&cells, place) == cell, "block [%i]: material [%i], glow [%i], cell [%i], not [%i], [%i], [%i]", place,
            link_table_get(&materials, place), link_table_get(&glows, place), link_table_get(&cells, place), material, glow, cell);
    }
    zox_tst_check(!link_table_get(&cells, count + 1) && !link_table_get(&glows, count + 1), "past the last there's a block");
    int wrong = 0;
    for (int i = 0; i < count; i++) {
        wrong += zox_getv(blocks->value[i], BlockIndex) != (i < block_index_max ? i + 1 : 0);
    }
    zox_tst_check(!wrong, "[%i] blocks have another's index", wrong);
    zox_delete(realm);
}
