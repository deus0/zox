// A tree with fixed IDs and one of each record a journal has writes the bytes it always did: a file from before is read
//  by what comes after. Changed on purpose, the format has: say so in doc/modules/saves.md, then the numbers here
//  - one saved thing a member and one child each: which of two is first is flecs' to say
enum { save_test_bytes_size = 674 };
#define save_test_bytes_sum UINT64_C(0x765a67031c1febf6)

static byte zox_tst_save_tree_bytes_flush(ecs* world, entity root) {
    return save_journal_flush(world, root, zox_getv(root, FileLink), zox_getv(root, SaveJournal));
}

static void zox_tst_save_tree_bytes_check(ecs* world) {
    const char* path = zox_tst_path("tree-bytes.zox");
    remove(path);
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "save_bytes_fixture");
    zox_setv(prefab, SaveTestInt, 3);
    const entity kept = zox_tst_save_slot(world, prefab, "kept_slot");
    zox_setv(kept, SaveTestFloat, 1.5f);
    const entity gone = zox_tst_save_slot(world, prefab, "gone_slot");
    zox_add(gone, SaveTestTag);

    const entity root = zox_new();
    zox_add(root, Saver);
    zox_add(root, SaveTestTag);
    const entity child = zox_ins(world, prefab);
    zox_set_parent(world, child, root);
    const entity slot = zox_get_child_by_id(world, child, zox_id(SaveTestFloat));
    zox_delete(zox_get_child_by_id(world, child, zox_id(SaveTestTag)));
    const entity leaf = zox_new();
    zox_set_parent(world, leaf, slot);
    byte ok = restore_entity_id(world, root, 0x1101) && restore_entity_id(world, child, 0x2202) &&
        restore_entity_id(world, slot, 0x3303) && restore_entity_id(world, leaf, 0x4404);
    zox_setv(child, SaveTestInt, 17);
    zox_setv(slot, SaveTestFloat, 2.5f);
    zox_link(world, leaf, SaveTestTreeLink, root);
    ok = ok && save_journal_bind(world, root, path) && zox_tst_save_tree_bytes_flush(world, root);
    zox_tst_check(ok, "the tree's first bytes weren't written");

    // values, a tag, a link and one gone. One made, one moved, one removed, in the same write
    const entity made = zox_new();
    zox_set_parent(world, made, leaf);
    ok = ok && restore_entity_id(world, made, 0x5505);
    zox_setv(made, SaveTestDouble, 0.125);
    zox_set_parent(world, leaf, root);
    zox_delete(slot);
    zox_setv(child, SaveTestInt, 18);
    zox_setv(child, SaveTestUint, 9);
    zox_add(leaf, SaveTestTag);
    zox_link(world, leaf, SaveTestTreeLink, made);
    ok = ok && zox_tst_save_tree_bytes_flush(world, root);
    // back to what its prefab has, and one it no longer has
    zox_setv(child, SaveTestInt, 3);
    zox_setv(child, SaveTestUint, 10);
    zox_remove(child, SaveTestUint);
    ok = ok && zox_tst_save_tree_bytes_flush(world, root);
    zox_tst_check(ok, "the tree's changes weren't written");
    zox_delete(root);

    byte bytes[4096];
    FILE* file = fopen(path, "rb");
    const size_t size = file ? fread(bytes, 1, sizeof(bytes), file) : 0;
    if (file) fclose(file);
    const ulong sum = save_frame_checksum(bytes, size);
    zox_tst_check(size == save_test_bytes_size && sum == save_test_bytes_sum,
        "a tree writes other bytes than it did: [%zu] of sum [0x%lx]", size, sum);
    zox_delete(prefab);
    remove(path);
}
