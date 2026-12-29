// one's children, to change them after. The caller disposes it
static entity_array_d* share_children(ecs* world, entity parent) {
    entity_array_d* children = create_entity_array_d(initial_dynamic_array_size);
    iter it = zox_children(world, parent);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) entity_array_d_add(children, it.entities[i]);
    }
    return children;
}

// a thing is shared from now on, with its children that hold shared values: in its spawn function
void share(ecs* world, entity thing) {
    zox_add(thing, SharedRoot);
}

// things made from a prefab can be shared: its children are known as its own on every machine, so only what differs from them goes
//  - by name: it and its children have one, the same on each
void share_kind(ecs* world, entity prefab) {
    zox_add(prefab, SharedKind);
    for (entity base = prefab; base; base = zox_getp(world, base)) {
        entity_array_d* children = share_children(world, base);
        for (size_t i = 0; i < children->size; i++) {
            const entity child = children->data[i];
            zox_link(world, child, SharedSource, child);
            share_kind(world, child);
        }
        dispose_entity_array_d(children);
    }
}

// the shared thing one is or is in, 0 if none
static entity share_root(ecs* world, entity member) {
    while (zox_alive(member) && !zox_has(member, SharedRoot)) member = zox_get_parent(world, member);
    return zox_alive(member) ? member : 0;
}

// another machine runs it: what's done to it here is that one's to do
byte share_is_copy(ecs* world, entity e) {
    return zox_valid(e) && zox_is_linked_any(world, e, OwnerLink);
}

// whether what a peer says is taken, asked for everything that comes: a thing by its owner alone
//  - what: a definition it changes, 0 the thing itself, or a prefab it's to be made of
//  - how far a player is trusted goes here later: a level, against the least a definition needs. Below it a change is asked for
byte share_takes(ecs* world, entity from, entity thing, entity what) {
    if (what && zox_is_prefab(what)) {
        for (entity prefab = what; prefab; prefab = zox_getp(world, prefab)) if (zox_has(prefab, SharedKind)) return 1;
        return 0;
    }
    const entity owner = zox_get_link(world, thing, OwnerLink);
    return owner == from || (!owner && zox_has(thing, Loading));    // it's being made of what they say
}

// whether a thing's own value of a definition goes in small packets. Its members' aren't said
static byte share_is_often(ecs* world, entity definition) {
    return zox_has(definition, SharedOften) && (definition == zox_id(Position3D) || definition == zox_id(Rotation3D));
}

// a copy has nothing that's its owner's alone, nor has what's under it: no system that asks for one finds it
static void share_leave_owners(ecs* world, const entity_array_d* definitions, entity member) {
    for (size_t i = 0; i < definitions->size; i++) {
        if (zox_has_id(member, definitions->data[i])) {
            zox_remove_id(member, definitions->data[i]);
        }
        if (!zox_component_size(world, definitions->data[i])) {
            zox_unlink_all_internal(world, member, definitions->data[i]);
        }
    }
    entity_array_d* children = share_children(world, member);
    for (size_t i = 0; definitions->size && i < children->size; i++) {
        if (!zox_has(children->data[i], SharedRoot)) {
            share_leave_owners(world, definitions, children->data[i]);
        }
    }
    dispose_entity_array_d(children);
}

static void share_make_copy(ecs* world, entity root) {
    entity_array_d* definitions = zox_each_collect(world, zox_id(OwnerOnly));
    share_leave_owners(world, definitions, root);
    dispose_entity_array_d(definitions);
}

static trees_form share_form(trees_numbers* numbers, entity from) {
    return (trees_form) {
        .tag = zox_id(Shared), .root = zox_id(SharedRoot), .slot = zox_id(SharedSource), .numbers = numbers,
        .from = from, .takes = share_takes
    };
}
