// how a tree is written for a file: what's marked Saved, under a Saver, names and IDs in full
static trees_form save_file_form(void) {
    return (trees_form) {
        .tag = zox_id(Saved),
        .root = zox_id(Saver),
        .link = zox_id(SavedLink),
        .slot = zox_id(SavePrefabSource),
        .detail = zox_id(SaveLod),
        .apart = zox_id(SaveApart),
    };
}

// Nested Savers establish their own file boundary.
entity save_tree_owner(ecs* world, entity target) {
    return trees_root(world, target, zox_id(Saver));
}

static byte save_detail_level(ecs* world, entity target) {
    const trees_form form = save_file_form();
    return trees_detail_level(world, &form, target);
}

byte save_definition_at_lod(ecs* world, entity root, entity definition) {
    const trees_form form = save_file_form();
    return trees_definition_eligible(world, &form, root, definition, 0);
}

// A child made under a persistent tree (its parent in a Saver's, or waiting for its ID) waits for its own ID
//  - an ID alone is no reason: one that's shared has one too, and is in no file
//  - spawn functions call it, so gameplay decides what persists; others (npcs) stay unidentified
void save_identify_child(ecs* world, entity child, entity parent) {
    if (save_tree_owner(world, parent) || zox_has(parent, SaveIdentify)) {
        zox_add(child, SaveIdentify);
    }
}
