// A tree as a peer gets it, in memory: another tag's definitions, another mark on its root, numbers for names and IDs.
//  Written with a change to it, taken away and read back. Cut short or with a wrong number it's refused, or one its link is to is missing
zox_tag(TreesTestMark);
zox_tag(TreesTestLinks);       // marks what a link is
zox_tag(TreesTestLink);
zox_tag(TreesTestSlot);
zoxc_int(TreesTestInt);
zoxc_int(TreesTestOther);     // not marked

static trees_form zox_tst_trees_form(trees_numbers* numbers) {
    return (trees_form) {
        .tag = zox_id(TreesTestMark), .root = zox_id(TreesTestMark), .link = zox_id(TreesTestLinks),
        .slot = zox_id(TreesTestSlot), .numbers = numbers
    };
}

// the tree made again from its names and its bytes, 0 if they're refused
static entity zox_tst_read_numbers(ecs* world, trees_numbers* numbers, const trees_buffer* names, const trees_buffer* tree, size_t length)
{
    const trees_form form = zox_tst_trees_form(numbers);
    trees_replay_links links = { 0 };
    entity root = 0;
    const byte ok = trees_take_names(world, (trees_cursor) { names->data, names->length, form }) &&
        trees_replay(world, (trees_cursor) { tree->data, length, form }, &root, &links) &&
        trees_replay_links_resolve(world, &links, &form) && !links.count;
    free(links.records);
    if (root && !ok) zox_delete(root);
    return ok ? root : 0;
}

static byte zox_tst_numbers_refused(ecs* world, const trees_buffer* names, const trees_buffer* tree, size_t length)
{
    trees_numbers numbers = { 0 };
    const entity root = zox_tst_read_numbers(world, &numbers, names, tree, length);
    trees_numbers_free(&numbers);
    if (root) zox_delete(root);
    return !root;
}

static void zox_tst_trees_numbers_check(ecs* world) {
    const entity peer = zox_id(TreesTestMark);
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "trees_numbers_fixture");
    const entity root = zox_ins(world, prefab);
    const entity child = zox_new();
    const entity leaf = zox_new();
    zox_add_id(root, peer);
    zox_set_parent(world, child, root);
    zox_set_parent(world, leaf, child);
    const ulong root_id = assign_entity_id(world, root);
    const ulong child_id = assign_entity_id(world, child);
    const ulong leaf_id = assign_entity_id(world, leaf);
    zox_setv(child, TreesTestInt, 17);
    zox_setv(child, TreesTestOther, 3);
    zox_setv(leaf, TreesTestInt, 5);
    zox_link(world, root, TreesTestLink, leaf);

    trees_numbers told = { 0 };
    trees_buffer tree = { .form = zox_tst_trees_form(&told) }, changes = tree;
    byte ok = trees_encode(world, &tree, root, root, 0, 0, 0);
    const trees_buffer names = told.fresh;      // sent: the next ones are fresh again
    told.fresh = (trees_buffer) { 0 };
    // its value, one that comes with its own and one that goes
    trees_notes notes = { 0 };
    const entity made = zox_new();
    zox_set_parent(world, made, root);
    const ulong made_id = assign_entity_id(world, made);
    zox_setv(made, TreesTestInt, 9);
    zox_setv(child, TreesTestInt, 18);
    ok = ok && trees_note_branch(world, &notes, peer, made, 0, 0, 0) && trees_note_field(world, &notes, child, zox_id(TreesTestInt)) &&
        trees_note_branch(world, &notes, peer, leaf, 1, 0, 0);
    zox_link(world, root, TreesTestLink, made);
    ok = ok && trees_note_field(world, &notes, root, zox_id(TreesTestLink));
    zox_delete(leaf);
    trees_sort_notes(&notes);
    ok = ok && trees_encode_changes(world, &changes, root, &notes, 0);
    zox_tst_check(ok && tree.length && changes.length, "a tree wasn't written with numbers");
    zox_tst_check(!told.fresh.length, "a name went twice: [%zu] bytes", told.fresh.length);
    zox_delete(root);

    trees_numbers heard = { 0 };
    const trees_form form = zox_tst_trees_form(&heard);
    entity loaded = zox_tst_read_numbers(world, &heard, &names, &tree, tree.length);
    const entity again = resolve_entity_id(world, child_id);
    zox_tst_check(loaded && resolve_entity_id(world, root_id) == loaded && zox_getp(world, loaded) == prefab && again &&
        zox_get_parent(world, again) == loaded && zox_has(again, TreesTestInt) && zox_getv(again, TreesTestInt) == 17 &&
        zox_get_link(world, loaded, TreesTestLink) == resolve_entity_id(world, leaf_id), "a tree came back other than it was");
    zox_tst_check(loaded && again && !zox_has(again, TreesTestOther) && zox_has(loaded, TreesTestMark),
        "what isn't marked for a peer went to it");
    if (loaded && again) {
        trees_replay_links links = { 0 };
        const byte applied = trees_apply_patch(world, (trees_cursor) { changes.data, changes.length, form }, &loaded, &links) &&
            trees_replay_links_resolve(world, &links, &form);
        free(links.records);
        const entity came = resolve_entity_id(world, made_id);
        zox_tst_check(applied && came && zox_get_parent(world, came) == loaded && zox_getv(came, TreesTestInt) == 9 &&
            zox_getv(again, TreesTestInt) == 18 && !resolve_entity_id(world, leaf_id) &&
            zox_get_link(world, loaded, TreesTestLink) == came, "its changes came other than they were");
    }
    if (loaded) zox_delete(loaded);

    size_t taken = 0;
    for (size_t length = 0; length < tree.length; length++) taken += !zox_tst_numbers_refused(world, &names, &tree, length);
    zox_tst_check(!taken, "[%zu] trees cut short were taken", taken);
    const trees_buffer none = { 0 };
    zox_tst_check(zox_tst_numbers_refused(world, &none, &tree, tree.length), "a name that never came was taken");
    // the root's own number, then its parent's, which it has none of
    const byte first = tree.data[0], parent = tree.data[9];
    tree.data[0] = 0;
    const byte zero = zox_tst_numbers_refused(world, &names, &tree, tree.length);
    tree.data[0] = first;
    tree.data[9] = 99;
    zox_tst_check(zero && zox_tst_numbers_refused(world, &names, &tree, tree.length), "a wrong number was taken");
    tree.data[9] = parent;
    zox_tst_check(!zox_tst_numbers_refused(world, &names, &tree, tree.length), "a whole one was refused after them");
    zox_tst_check(!resolve_entity_id(world, root_id) && !resolve_entity_id(world, child_id), "one refused left something behind");

    trees_numbers_free(&told);
    trees_numbers_free(&heard);
    free(names.data);
    free(tree.data);
    free(changes.data);
    free(notes.fields);
    free(notes.branches);
    zox_delete(prefab);
}

static void zox_tsts_trees(ecs* world) {
    zoxd_tag(TreesTestMark);
    zoxd_tag(TreesTestLinks);
    zoxd_nf_links(TreesTestLink);
    zoxd_nf_link(TreesTestSlot);
    zoxd_int(TreesTestInt);
    zoxd_int(TreesTestOther);
    zox_add(zox_id(TreesTestInt), TreesTestMark);
    zox_add(zox_id(TreesTestLink), TreesTestMark);
    zox_add(zox_id(TreesTestLink), TreesTestLinks);
    zox_tst_add("trees_numbers", zox_tst_identity_ready, zox_tst_trees_numbers_check, 30);
    zox_tst_set_manual("trees_numbers");
}
