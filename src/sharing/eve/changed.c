static void share_value_changed(iter* it) {
    zox_sys_world();
    const byte link = zox_has_id_flag(it->event_id, PAIR) != 0;
    const entity definition = link ? zox_pair_first(world, it->event_id) : it->event_id;
    const entity target = link ? zox_pair_second(world, it->event_id) : 0;
    for (int i = 0; i < it->count; i++) {
        share_note_value(world, it->entities[i], definition, target, it->event == EcsOnRemove);
    }
}

// an ID given or gone with its entity, a parent given or taken
static void share_structure_changed(iter* it) {
    zox_sys_world();
    const entity parent = zox_has_id_flag(it->event_id, PAIR) ? zox_pair_second(world, it->event_id) : 0;
    for (int i = 0; i < it->count; i++) {
        const entity member = it->entities[i];
        share_note_branch(world, member, parent ? parent : zox_get_parent(world, member), it->event == EcsOnRemove);
    }
}

static void share_parent_replaced(iter* it) {
    zox_sys_world();
    const ParentChanged* change = it->param;
    for (int i = 0; change && i < it->count; i++) {
        share_note_branch(world, it->entities[i], change->value.x, 1);
        share_note_branch(world, it->entities[i], change->value.y, 0);
    }
}

// one with no ID yet has no ParentChanged
static void share_parent_set(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity member = it->entities[i];
        if (!share_id(world, member)) {
            share_note_branch(world, member, zox_get_parent(world, member), 0);
        }
    }
}

// in another chunk, or in none: near others now
static void share_chunk_changed(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        if (zox_has(it->entities[i], SharedRoot)) {
            zox_add(it->entities[i], ShareDirty);
        }
    }
}

static void share_id_given(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ID);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(ID, id);
        share_links_came(world, id->value, it->entities[i]);
    }
}

// every shared definition's changes are heard of. In a writable world
void share_watch(ecs* world) {
    if (!zox_has(zox_id(SharedRoot), SharedWatched)) {
        zox_add(zox_id(SharedRoot), SharedWatched);
        zox_observe_id_changes(world, zox_id(ID), EcsOnSet, share_structure_changed);
        zox_observe_id_changes(world, zox_relationship_pattern(EcsChildOf), EcsOnAdd, share_structure_changed);
        zox_observe_disabled(share_parent_replaced, zox_id(ParentChanged), [none] flecs.core.Parent);
        zox_observe_disabled(share_parent_set, EcsOnSet, [none] flecs.core.Parent);
        zox_observe_disabled(share_structure_changed, EcsOnRemove, [none] flecs.core.Parent);
        zox_observe_id_changes(world, zox_relationship_pattern(zox_id(ChunkLink)), EcsOnAdd, share_chunk_changed);
        zox_observe_disabled(share_id_given, EcsOnSet, [in] core.ID);
    }
    entity_array_d* definitions = zox_each_collect(world, zox_id(Shared));
    for (size_t i = 0; i < definitions->size; i++) {
        const entity definition = definitions->data[i];
        if (zox_has(definition, SharedWatched)) {
            continue;
        }
        zox_add(definition, SharedWatched);
        if (zox_has(definition, OwnerOnly)) {
            zox_loge("[share] [%s] is OwnerOnly, it can't be Shared too: nobody's told of it", zox_getn(definition));
            zox_remove(definition, Shared);
            continue;
        }
        if (share_is_often(world, definition)) {
            continue;   // looked at as it moves (sys/moves.c)
        }
        if (zox_has(definition, SharedOften)) {
            zox_loge("[share] only a place and a turn can be SharedOften, [%s] goes as any other", zox_getn(definition));
        }
        const byte value = zox_component_size(world, definition) != 0;
        zox_observe_id_changes(world, definition, value ? EcsOnSet : EcsOnAdd, share_value_changed);
        if (!value) {   // a tag or a link, whichever it's used as
            zox_observe_id_changes(world, zox_relationship_pattern(definition), EcsOnAdd, share_value_changed);
        }
    }
    dispose_entity_array_d(definitions);
}
