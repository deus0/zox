// Reading an entity's ids generically, i.e. for the editor's inspector
//  - ids are components, tags and pairs (links, parents)

// how many ids e has
static inline int zox_get_ids_count(
    ecs* world,
    entity e)
{
    const ecs_type_t* type = ecs_get_type(world, e);
    return type ? type->count : 0;
}

// e's id at index, 0 past the end
static inline entity zox_get_id_at(
    ecs* world,
    entity e,
    int index)
{
    const ecs_type_t* type = ecs_get_type(world, e);
    return type && index >= 0 && index < type->count ? type->array[index] : 0;
}

// the component or tag on e that has component itself, 0 if none does: a thing's kind, by what's on its kinds' tags
static inline entity zox_get_id_with(
    ecs* world,
    entity e,
    entity component)
{
    const ecs_type_t* type = ecs_get_type(world, e);
    for (int i = 0; type && i < type->count; i++) {
        const entity id = type->array[i];
        if (!(id & ~ECS_COMPONENT_MASK) && ecs_has_id(world, id, component)) {
            return id;
        }
    }
    return 0;
}

// an id without its flags (i.e. override), the component itself
static inline entity zox_id_component(entity id) {
    return id & ECS_COMPONENT_MASK;
}

static inline byte zox_is_pair(entity id) {
    return ecs_id_is_pair(id);
}

static inline entity zox_pair_first(
    ecs* world,
    entity pair)
{
    return ecs_pair_first(world, pair);
}

static inline entity zox_pair_second(
    ecs* world,
    entity pair)
{
    return ecs_pair_second(world, pair);
}

// a component's size in bytes, 0 for tags
static inline uint zox_component_size(
    ecs* world,
    entity component)
{
    const EcsComponent* data = (const EcsComponent*) ecs_get(world, component, EcsComponent);
    return data ? data->size : 0;
}

// a component whose bytes are all of it, no hooks (no pointers it owns): copied and saved as they are. 0 for a tag
static inline byte zox_id_is_plain(
    ecs* world,
    entity component)
{
    const ecs_type_info_t* info = ecs_get_type_info(world, component);
    return info && !info->hooks.ctor && !info->hooks.copy && !info->hooks.dtor;
}

// how many tables (archetypes) the world has, fewer means faster queries
static inline int zox_get_tables_count(ecs* world) {
    const ecs_world_info_t* info = ecs_get_world_info(world);
    return info ? info->table_count : 0;
}

// frames since it began
static inline int64_t zox_get_frames_count(ecs* world) {
    return ecs_get_world_info(world)->frame_count_total;
}

// deletes the world's tables that are empty two walks in a row, from one of them on for some seconds
//  - gives back the table to go on from, 0 once a walk is done
int zox_tables_delete_empty(ecs* world, int from, double seconds) {
    return ecs_delete_empty_tables(world, &(ecs_delete_empty_tables_desc_t) {
        .delete_generation = 1,
        .offset = from,
        .stop_at_end = true,
        .time_budget_seconds = seconds
    });
}
