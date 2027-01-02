#pragma once

#define zox_children(world, e) \
    ecs_children(world, e)

#define zox_lookup(world, name) \
    ecs_lookup(world, name)

// a parent's child of a name, 0 none
#define zox_lookup_child(world, parent, name) \
    ecs_lookup_child(world, parent, name)

#define zox_world_writable(world) \
    (!ecs_is_stage(world) && !ecs_stage_is_readonly(world))

#define zox_children_next(it) \
    ecs_children_next(&it)

#define zox_children_end(it) \
    ecs_iter_fini(&it)

// a parent's children, none if it's 0 (zox_children's are then the world's roots) or gone
static inline ecs_iter_t zox_children_alive(ecs_world_t* world, ecs_entity_t parent) {
    return parent && ecs_is_alive(world, parent) ? zox_children(world, parent) : (ecs_iter_t) { 0 };
}

/*
 * Iterates a parent's children of a kind (a component or tag's id), however many, i.e. a region's towns
 *
 *     zox_each_child(world, region, zox_id(Town), town) {
 *         ...
 *     }
 *
 *  - id 0: every child. A parent that's 0 or gone has none
 *  - continue works as normal, a break is only a continue, and don't return out of it: keep what's found in a variable, or loop
 *    zox_children, and zox_children_end it
 *  - what adds to, takes from, moves or deletes the children while it isn't deferred: zox_children_collect
 */
#define zox_each_child(world, parent, id, child) \
    for (iter children_it_##child = zox_children_alive(world, parent); zox_children_next(children_it_##child);) \
    for (int child_i_##child = 0; child_i_##child < children_it_##child.count; child_i_##child++) \
    for (entity child = children_it_##child.entities[child_i_##child]; child && (!(id) || zox_has_id(child, id)); child = 0)

#define zox_make_prefab(e)\
    ecs_add_id(world, e, EcsPrefab);

#define zox_prefab()\
    entity e = zox_new();\
    zox_make_prefab(e)

#define zox_instance(prefab) entity e = ecs_new_w_pair(world, EcsIsA, prefab);

#define zox_name(label)\
    zox_set_name_spawned(world, e, label);

#define zox_prefab_name(label)\
    zox_prefab_name2(label, "prefab_")

#define zox_prefab_name2(label, label2)\
    zox_set_name_spawned(world, e, label2 label);

#define zox_sys_e_name zox_sys_get_name(it->entities[i])

#ifdef zox_debug
    #define zox_get_name(e)\
        ((zox_valid(e) && zox_alive(e)) ? ecs_get_name(world, e) : (zox_valid(e) ? "Dead" : "Invalid"))
    #define zox_sys_get_name(e) \
        ((ecs_is_valid(it->world, e) && ecs_is_alive(it->world, e)) ?\
            ecs_get_name(it->world, e) : "Invalid")

#else
    #define zox_get_name(e) \
        ecs_get_name(world, e)
    #define zox_sys_get_name(e) \
        ecs_get_name(it->world, e)
#endif


extern unsigned char is_warn_capacity;
extern unsigned int zox_children_capacity;

#define zox_query_next(it) \
    ecs_query_next(&it)

#define zox_getp(world, e) \
    ecs_get_target(world, e, EcsIsA, 0)

#define zox_is_prefab(e) \
    ecs_has_id(world, e, EcsPrefab)

#define zox_type_string(e) \
    ecs_type_str(world, ecs_get_type(world, e))

#define zox_sys_name() \
    ecs_get_name(it->world, it->system)

#define zox_set_name(e, name) \
    ecs_set_name(world, e, name)

#define zox_get_name_type(type) \
    zox_get_name(ecs_id(type))

#define zox_get_namespace(e) \
    ecs_get_path(world, e)

#define zox_lookup_namespace(world, path) \
    ecs_lookup_path_w_sep(world, 0, path, ".", ".", false)

#define zox_set_unique_name(e, name) \
    zox_set_name_spawned(world, e, name)

#define zox_set_name_e(e, name) \
    zox_set_entity_name(world, e, name);

void zox_set_entity_name(ecs* world, ecs_entity_t e, const char* name);

#define zox_get_idv(e, id, T) \
    (((zox_##T*) ecs_get_id(world, e, id))->value)

#define zox_set_tag(e, T, is_tag) do { \
    if (is_tag) { zox_add(e, T); } \
    else { zox_remove(e, T); } } while (0)

#define zox_add_ordered_children(e) \
    ecs_add_id(world, e, EcsOrderedChildren)

void zox_each_add_id(ecs* world, ecs_entity_t with, ecs_entity_t tag);

#define zox_each(world, id) ecs_each(world, id)
#define zox_each_id(world, id) ecs_each_id(world, id)
#define zox_each_next(it) ecs_each_next(&it)

// before a return or break out of a zox_each_next loop
#define zox_each_leave(it) ecs_iter_fini(&it)

// Iterate every entity with T outside a system, including disabled entities but excluding prefabs.
#define zox_each_begin(T) \
    { iter each_it = zox_each(world, T); \
    while (zox_each_next(each_it)) { \
        for (int each_i = 0; each_i < each_it.count; each_i++) { \
            const entity e = each_it.entities[each_i]; \
            if (zox_is_prefab(e)) continue

#define zox_each_o(T, name) \
    T* name = &ecs_field(&each_it, T, 0)[each_i]

#define zox_each_end() } } }

#define zox_each_add(T, tag) zox_each_add_id(world, ecs_id(T), ecs_id(tag))
