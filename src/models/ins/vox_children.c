// Vox data children of an owner entity, linked with VoxLink
//  - the owner keeps transform and RenderDepth, its children render or hold voxels

// The lod mesh an owner renders at a depth, its own vox if it has one, otherwise its model
entity get_owner_lod_mesh(
    ecs* world,
    entity e,
    byte depth)
{
    if (depth >= model_lods_max_length) {
        return 0;
    }
    entity source = zox_get_link(world, e, VoxLink);
    if (!zox_valid(source) || !zox_has(source, VoxLods)) {
        source = zox_get_link(world, e, ModelLink);
    }
    if (!zox_valid(source) || !zox_has(source, VoxLods)) {
        return 0;
    }
    return get_model_lod_mesh(world, source, depth);
}

// Spawns a child vox to combine voxes into
entity spawn_vox_combined_child(
    ecs* world,
    entity parent)
{
    entity e = zox_ins(world, prefab_vox_combined);
    zox_set_unique_name(e, "vox_combined");
    initialize_voxel_lock(world, e);
    // non fragmenting: a ChildOf child made ~14 tables a character as it built (tst tables_stream)
    zox_set_parent_non_fragment(world, e, parent);
    zox_set_link(world, parent, VoxLink, e);
    return e;
}

// Spawns a child copy of a model with its own lod meshes, so it can be changed
//  - lods are returned as VoxLink is deferred
entity spawn_vox_cloned_child(
    ecs* world,
    entity parent,
    entity model,
    ModelLods* lods)
{
    if (!zox_valid(model) || !zox_has(model, VoxelNode)) {
        zox_loge("Cannot clone invalid model for [%s]", zox_getn(parent));
        return 0;
    }
    byte max_depth = zox_has(model, MaxRenderDepth) ?
        zox_getv(model, MaxRenderDepth) :
        zox_getv(model, NodeDepth);
    entity e = spawn_vox_lods(world, parent, "clone", max_depth, lods);
    zox_set_link(world, e, CloneVoxLink, model);
    zox_setv(e, CloneVox, 1);
    zox_set_link(world, parent, VoxLink, e);
    return e;
}

// one of a group's models by a number: the one whose seed goes best with it, whatever order the group's in (theirs changes
//  as they generate), the same each time
entity get_model_variant(
    ecs* world,
    entity e,
    uint random)
{
    if (!zox_valid(e) || !zox_has(e, ModelGroup)) {
        return e;
    }
    entity best = 0;
    uint most = 0, place = 0;
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity model = it.entities[i];
            if (!zox_has(model, Model)) {
                continue;
            }
            const uint seed = zox_has(model, Seed) ? (uint) zox_getv(model, Seed) : 0;
            const uint score = seed_stream(random, seed ? seed : ++place);
            if (!best || score > most) {
                best = model;
                most = score;
            }
        }
    }
    return best ? best : e;
}
