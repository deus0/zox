// Persistent identities: each ID to the live entity it's on, and back, in a map the world holds (IDMap, on its own component's entity)
//  - an ID is in the map from the moment it's given, its component comes with the merge when that's deferred: two given
//    in one frame can't be the same, nor one entity get two
//  - a prefab never has one, its instances have their own
static id_map* identities(ecs* world) {
    const IDMap* map = zox_get(zox_id(IDMap), IDMap);
    return map ? map->value : NULL;    // gone with the world's end
}

// whose it is, 0 if nobody living. Under its lock
static entity id_map_holder(ecs* world, const id_map* map, ulong id) {
    const entity e = zox_map_find(&map->entities, id);
    return zox_alive(e) && !zox_is_prefab(e) ? e : 0;
}

static void id_map_forget(id_map* map, entity e) {
    const ulong id = zox_map_find(&map->ids, e);
    if (!id) return;
    zox_map_remove(&map->ids, e);
    if (zox_map_find(&map->entities, id) == e) zox_map_remove(&map->entities, id);
}

static void id_map_put(id_map* map, entity e, ulong id) {
    id_map_forget(map, e);
    zox_map_put(&map->entities, id, e);
    zox_map_put(&map->ids, e, id);
}

// Persistent identities are resolved against live entities in this world.
entity resolve_entity_id(ecs* world, ulong id) {
    id_map* map = identities(world);
    if (!id || !map) return 0;
    spin_lock_read(&map->lock);
    const entity e = id_map_holder(world, map, id);
    spin_unlock_read(&map->lock);
    return e;
}

byte restore_entity_id(ecs* world, entity target, ulong id) {
    id_map* map = identities(world);
    if (!id || !map || !zox_alive(target) || ecs_is_stage(world) ||
        ecs_stage_is_readonly(world) || zox_is_prefab(target)) return 0;
    spin_lock(&map->lock);
    const ulong current = zox_map_find(&map->ids, target);
    const byte given = !current && !id_map_holder(world, map, id);
    if (given) id_map_put(map, target, id);
    spin_unlock(&map->lock);
    if (given) zox_setv(target, ID, id);    // after the lock, its observer takes it
    return given || current == id;
}

// Its own random numbers (splitmix64): rand() is world generation's, reseeded by each realm's seed, so it gave a realm
//  the same IDs every session (a continued game's new members took ones its journal already had), and drawing
//  from it changed what generation made. Seeded once a world, from the time and an address. Under its lock
static ulong id_map_random(id_map* map) {
    ulong z = (map->random += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

// Assign on demand; callers that have a saved identity use restore_entity_id.
ulong assign_entity_id(ecs* world, entity target) {
    id_map* map = identities(world);
    if (!map || !zox_alive(target) || ecs_is_stage(world) ||
        ecs_stage_is_readonly(world) || zox_is_prefab(target)) return 0;
    spin_lock(&map->lock);
    ulong id = zox_map_find(&map->ids, target);
    const byte given = !id;
    while (!id || (given && id_map_holder(world, map, id))) {
        id = id_map_random(map);
    }
    if (given) id_map_put(map, target, id);
    spin_unlock(&map->lock);
    if (given) zox_setv(target, ID, id);
    return id;
}

// an ID set by hand is known too, unless another living one has it
static void identity_set_event(iter* it) {
    zox_sys_world();
    id_map* map = identities(world);
    if (!map) return;
    zox_sys_begin();
    zox_sys_in(ID);
    spin_lock(&map->lock);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ID, id);
        const entity holder = id->value ? id_map_holder(world, map, id->value) : 0;
        if (!id->value || (holder && holder != e)) {
            id_map_forget(map, e);
        } else {
            id_map_put(map, e, id->value);
        }
    }
    spin_unlock(&map->lock);
}

static void identity_gone_event(iter* it) {
    zox_sys_world();
    id_map* map = identities(world);
    if (!map) return;
    spin_lock(&map->lock);
    for (int i = 0; i < it->count; i++) {
        id_map_forget(map, it->entities[i]);
    }
    spin_unlock(&map->lock);
}

static void on_destroyed_IDMap(iter* it) {
    zox_sys_begin();
    zox_sys_out(IDMap);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(IDMap, map);
        if (map->value) {
            zox_map_end(&map->value->entities);
            zox_map_end(&map->value->ids);
            free(map->value);
            map->value = NULL;
        }
    }
}

void initialize_identities(ecs* world) {
    zox_observe_disabled(on_destroyed_IDMap, EcsOnRemove, [out] core.IDMap);
    zox_observe_disabled(identity_set_event, EcsOnSet, [in] core.ID);
    zox_observe_disabled(identity_gone_event, EcsOnRemove, [in] core.ID);
    id_map* map = calloc(1, sizeof(id_map));
    if (!map) {
        zox_loge("no memory for the map of persistent IDs");
        return;
    }
    zox_map_begin(&map->entities);
    zox_map_begin(&map->ids);
    spinlock_init(&map->lock);
    map->random = ((ulong) time(NULL) << 21) ^ (ulong) clock() ^ (ulong) (size_t) map;
    zox_setv(zox_id(IDMap), IDMap, map);
}
