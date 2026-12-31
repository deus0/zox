#define bodies_again_a_frame 2      // a body's combine and mesh are a few milliseconds of a worker each

// an item's models, all of its builds, to be as fine as its part is now
static void item_models_refine(ecs* world, entity item, byte coarser) {
    const entity model = zox_is_linked_any(world, item, ModelLink) ? get_model_first(world, zox_get_link(world, item, ModelLink)) : 0;
    const entity group = part_build_group(world, model);
    if (!group) {
        if (zox_valid(model)) {
            zox_set(model, RefinePart, { coarser });
        }
        return;
    }
    iter builds = zox_children(world, group);
    while (zox_children_next(builds)) {
        for (int i = 0; i < builds.count; i++) {
            zox_set(builds.entities[i], RefinePart, { coarser });
        }
    }
}

// Character Res changed (its setting's Dirty): every part and body to be made at it (sys/refine.c)
void parts_character_res_changed(iter* it) {
    zox_sys_world();
    // (a realm's items are prefabs, a character's own head's isn't)
    iter each_it = zox_each(world, PartCoarser);
    while (zox_each_next(each_it)) {
        for (int each_i = 0; each_i < each_it.count; each_i++) {
            zox_each_o(PartCoarser, coarser);
            item_models_refine(world, each_it.entities[each_i], coarser->value);
        }
    }
    // a body grown whole, its parts cut from it again
    zox_each_begin(BodySet);
        const entity whole = zox_get_child_by_id(world, e, zox_id(ModelLimbs));
        if (whole) {
            zox_set(whole, RefinePart, { 0 });
        }
    zox_each_end();
    int bodies = 0;
    zox_each_begin(BodyDirty);
        if (zox_has(e, SkeletonOwner)) {
            zox_set(e, BodyAgain, { bodies++ / bodies_again_a_frame });
        }
    zox_each_end();
}

// a cloth made round a body: the average one's lists are listed again (its parts are finer), and what was made round others goes, made
//  again as they're put together
static void wear_model_refine(ecs* world, entity model, byte depth) {
    iter it = zox_children(world, zox_get_parent(world, model));
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Model) && it.entities[i] != model) {
                zox_delete(it.entities[i]);
            }
        }
    }
    zox_remove(model, CombineList);
    model_refine(world, model, depth);
}

// then each model made again at it, once every observer of the setting is done (settings.c's sets character_res)
void part_refine_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RefinePart);
    zox_sys_in(NodeDepth);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RefinePart, coarser);
        zox_sys_i(NodeDepth, node_depth);
        zox_remove(e, RefinePart);
        // (clothes and a whole body are one finer than a chest)
        const byte wear = zox_has(e, WearModel), depth = part_depth_now(coarser->value) + (wear || zox_has(e, ModelLimbs));
        if (node_depth->value == depth || (!zox_valid(zox_get_link(world, e, NodeGraphLink)) && !zox_valid(zox_get_link(world, e, ModelWholeLink)))) {
            continue;
        }
        if (wear) {
            wear_model_refine(world, e, depth);
        } else {
            model_refine(world, e, depth);
        }
    }
}
