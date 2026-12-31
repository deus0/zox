// A fit: a cloth's model made round a body, kept with the cloth's others (its model group's) and worn by every body that has
//  the same parts at the same places

static byte wear_body_same(ecs* world, entity fit, const wear_body* worn) {
    if (!zox_has(fit, CombineList) || !zox_has(fit, CombineSlots)) {
        return 0;
    }
    const CombineList* voxes = zox_get(fit, CombineList);
    const CombinePositions* positions = zox_get(fit, CombinePositions);
    const CombineHeights* heights = zox_get(fit, CombineHeights);
    const CombineSlots* slots = zox_get(fit, CombineSlots);
    byte same = voxes->length == worn->count && positions->length == worn->count && heights->length == worn->count &&
        slots->length == worn->count;
    for (int i = 0; i < worn->count && same; i++) {
        same = voxes->value[i] == worn->voxes[i] && slots->value[i] == worn->slots[i] && heights->value[i] == worn->heights[i] &&
            int3_equals(ushort3_to_int3(positions->value[i]), worn->at[i]);
    }
    return same;
}

// among a cloth's (model its own), the one made round those parts, 0 if none is yet
static entity wear_fit_find(ecs* world, entity model, const wear_body* worn) {
    if (wear_body_same(world, model, worn)) {
        return model;
    }
    const entity group = zox_get_parent(world, model);
    iter it = zox_children(world, group);
    while (zox_valid(group) && zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity fit = it.entities[i];
            if (zox_has(fit, Model) && wear_body_same(world, fit, worn)) {
                zox_children_end(it);
                return fit;
            }
        }
    }
    return 0;
}

// the model whose graph makes it: itself, or for one in other colours the one it has the shape of
static inline entity wear_source(ecs* world, entity model) {
    const entity shape = zox_get_link(world, model, ShapeModelLink);
    return zox_valid(shape) ? shape : model;
}

// a cloth's fit for a body with its parts listed on vox: corner where it goes on it. 0 if there's none yet: it's asked for
entity wear_fit(ecs* world, entity model, entity vox, int3* corner) {
    wear_body body, worn;
    const entity source = wear_source(world, model), graph = zox_get_link(world, source, NodeGraphLink);
    // (its graph is read once it's run, for its item's own)
    const GraphStack* stack = zox_valid(graph) && zox_has(graph, GraphStack) ? zox_get(graph, GraphStack) : NULL;
    if (!stack || !stack->count || !wear_body_read(world, vox, &body)) {
        return 0;
    }
    wear_select(world, graph, source, &body, &worn, corner);
    if (!worn.count) {
        return model;       // (it has nothing of what this covers: none of it goes on)
    }
    const entity shape = wear_fit_find(world, source, &worn);
    const entity fit = !shape || source == model ? shape : wear_fit_find(world, model, &worn);
    if (!fit) {
        zox_set(shape ? model : source, WearFit, { vox });
    }
    return fit;
}
