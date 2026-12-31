// whether one holds a shared value or link. What it links to gets an ID, it's said by that
static byte share_holds(ecs* world, const entity_array_d* definitions, entity member) {
    byte holds = 0;
    for (size_t i = 0; i < definitions->size; i++) {
        const entity definition = definitions->data[i];
        if (share_is_often(world, definition) && !zox_has(member, SharedRoot)) {
            continue;   // where its parts are is its body's own doing
        }
        holds |= zox_has_id(member, definition);
        if (zox_component_size(world, definition)) {
            continue;
        }
        entity target;
        for (int j = 0; (target = zox_get_link_index_internal(world, member, definition, j)); j++) {
            holds = 1;
            if (!zox_is_prefab(target)) {
                assign_entity_id(world, target);
            }
        }
    }
    return holds;
}

// those that hold any get one, and who they're under up to member. 1 if any did
static byte share_identify_branch(ecs* world, const entity_array_d* definitions, entity member) {
    byte holds = share_holds(world, definitions, member);
    entity_array_d* children = share_children(world, member);
    for (size_t i = 0; i < children->size; i++) {
        if (!zox_has(children->data[i], SharedRoot) && !zox_has(children->data[i], ShareApart) && !zox_is_prefab(children->data[i])) {
            holds |= share_identify_branch(world, definitions, children->data[i]);
        }
    }
    dispose_entity_array_d(children);
    return holds && assign_entity_id(world, member);
}

// one asked for: a thing and its members, a member that came, or what a link is to. In a writable world
static void share_identify(ecs* world, const entity_array_d* definitions, entity e) {
    const entity root = share_root(world, e);
    if (!root || root == e) {
        assign_entity_id(world, e);
    }
    if (root && share_identify_branch(world, definitions, e)) {
        for (entity above = zox_get_parent(world, e); above && above != root; above = zox_get_parent(world, above)) {
            assign_entity_id(world, above);
        }
    }
    const ShareNotes* notes = root == e ? zox_get(e, ShareNotes) : NULL;
    if (notes && notes->value) {
        notes->value->known = 1;
        share_often_begin(world, e);
        zox_add(e, ShareDirty);     // who wanted it is told now
    }
}
