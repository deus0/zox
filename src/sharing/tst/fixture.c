// A bare kind of thing to share, with a part of its prefab's, and values of each sort
zoxc_int(ShareTestInt);
zoxc_int(ShareTestOwn);                 // not shared
zoxc_float3(ShareTestPlace);
zoxc_fixed_string(ShareTestText, 16);
zoxc_bytes(ShareTestList);
zox_tag(ShareTestTag);
zox_tag(ShareTestOwner);                // only an owner has it (tst/taken.c)
zox_tag(ShareTestAll);                  // for everyone, near or not (tst/near.c)
zox_tag(ShareTestLink);
zox_tag(ShareTestLinks);

static void zox_tst_sharing_components(ecs* world) {
    zoxd_int(ShareTestInt);
    zoxd_int(ShareTestOwn);
    zoxd_float3(ShareTestPlace);
    zoxd_fixed_string(ShareTestText);
    zoxd_bytes(ShareTestList);
    zoxd_tag(ShareTestTag);
    zoxd_tag(ShareTestOwner);
    zoxd_tag(ShareTestAll);
    zoxd_nf_link(ShareTestLink);
    zoxd_nf_links(ShareTestLinks);
}

// marked by the tests that share them, so no other pays for it
static entity zox_tst_sharing_kind(ecs* world) {
    const entity shared[] = { zox_id(ShareTestInt), zox_id(ShareTestPlace), zox_id(ShareTestText), zox_id(ShareTestTag),
        zox_id(ShareTestLink), zox_id(ShareTestLinks), zox_id(ShareTestList) };
    for (byte i = 0; i < 7; i++) {
        zox_add_id(shared[i], zox_id(Shared));
    }
    const entity prefab = zox_new(), part = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "sharing_fixture");
    zox_setv(prefab, ShareTestInt, 1);
    zox_make_prefab(part);
    zox_set_parent(world, part, prefab);
    zox_set_name(part, "part");
    zox_setv(part, ShareTestInt, 2);
    share_kind(world, prefab);
    return prefab;
}

// the shared thing here with a number of its own, 0 if none
static entity zox_tst_sharing_find(ecs* world, int number) {
    entity found = 0;
    iter it = zox_each(world, SharedRoot);
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, ShareTestInt) && zox_getv(e, ShareTestInt) == number) {
                found = e;
            }
        }
    }
    return found;
}

// a bare land of one chunk a column, along x: its columns' chunks into chunks
static entity zox_tst_sharing_land(ecs* world, entity* chunks, int count) {
    const entity terrain = zox_new();
    zox_setv(terrain, NodeDepth, 4);
    zox_setv(terrain, BlockScale, 1);
    zox_set(terrain, TunkLinks, { .value = create_int2_hashmap(32) });
    for (int i = 0; i < count; i++) {
        const entity tunk = zox_new(), chunk = chunks[i] = zox_new();
        zox_set_parent(world, chunk, terrain);
        zox_setv(chunk, ChunkPosition, ((int3) { i, 0, 0 }));
        zox_setv(chunk, ChunkEntities, 0);
        zox_set_parent(world, tunk, terrain);
        Chunk3Stack stack = { 0 };
        initialize_Chunk3Stack(&stack, 1);
        stack.value[0] = chunk;
        zox_set_ptr(tunk, Chunk3Stack, stack);
        dispose_Chunk3Stack(&stack);
        int2_hashmap_add(zox_getm(terrain, TunkLinks)->value, (int2) { i, 0 }, tunk);
    }
    return terrain;
}

static void zox_tst_sharing_put(ecs* world, entity thing, entity chunk) {
    zox_set_link(world, thing, ChunkLink, chunk);   // out of its last one's by itself
    add_to_ChunkEntities(zox_getm(chunk, ChunkEntities), thing);
}

// the middle of a column of it
static float3 zox_tst_sharing_column(int column) {
    return (float3) { column * 16 + 8, 8, 8 };
}
