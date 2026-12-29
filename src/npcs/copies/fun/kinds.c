// a kind and its stats named the same each session and on every machine, by its name and seed (from its realm's): what's saved of
//  one, or told of it, names its kind by that
void npc_kind_named(ecs* world, entity kind) {
    char key[56];
    snprintf(key, sizeof(key), "%.32s_%lli", zox_getv(kind, ZoxName), (long long) zox_getv(kind, Seed));
    zox_set_persistent_name(world, kind, key);
    entity_array_d* stats = zox_children_collect(world, kind, zox_id(Stat));
    for (size_t i = 0; i < stats->size; i++) {
        const entity base = zox_getp(world, stats->data[i]);
        if (base && zox_get_name(base)) {
            zox_set_persistent_name(world, stats->data[i], zox_get_name(base));
        }
    }
    dispose_entity_array_d(stats);
}

// every realm's kinds: npcs made from them can be told of. In a writable world, before any is spawned
void npc_kinds_share(ecs* world) {
    entity_array_d* kinds = create_entity_array_d(initial_dynamic_array_size);
    zox_each_begin(Realm);
        zox_each_link(world, e, CharacterLinks, kind) {
            if (!zox_has(kind, SharedKind)) {
                entity_array_d_add(kinds, kind);
            }
        }
    zox_each_end();
    for (size_t i = 0; i < kinds->size; i++) {
        npc_kind_named(world, kinds->data[i]);
        share_kind(world, kinds->data[i]);
    }
    dispose_entity_array_d(kinds);
}
