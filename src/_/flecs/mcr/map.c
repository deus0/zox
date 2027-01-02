// flecs' own hashmap, 64 bit keys to 64 bit values (entities, IDs): it holds the whole key and grows by itself
//  - not locked: many may find together, one that puts or removes is alone (hold a spinlock)
//  - 0 is no value: what's found when the key isn't there
#define zox_map ecs_map_t

#define zox_map_begin(map) ecs_map_init(map, NULL)

#define zox_map_end(map) ecs_map_fini(map)

#define zox_map_put(map, key, value_) (*ecs_map_ensure(map, key) = (value_))

#define zox_map_remove(map, key) ecs_map_remove(map, key)

// a function: its key is looked for once
static inline ulong zox_map_find(const zox_map* map, ulong key) {
    const ecs_map_val_t* value = ecs_map_get(map, key);
    return value ? *value : 0;
}
