// a flow of group, called name, rate its frames a second, its frames its children in the order given
entity spawn_flow(ecs* world, entity group, const char* name, float rate, float stride, const entity* frames, int count) {
    const entity e = zox_new();
    zox_add(e, Flow);
    set_ZoxName(world, e, name);
    zox_setv(e, Rate, rate / count);
    zox_setv(e, FlowStride, stride);
    AnimationLinks links = { 0 };
    initialize_AnimationLinks(&links, count);
    for (int i = 0; i < count; i++) {
        links.value[i] = frames[i];
        zox_set_parent(world, frames[i], e);
    }
    zox_set_ptr(e, AnimationLinks, links);
    dispose_AnimationLinks(&links);
    zox_set_parent(world, e, group);
    return e;
}

// the flow called name of group, 0 if it has none
entity find_flow(ecs* world, entity group, const char* name) {
    iter children = zox_children(world, group);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity e = children.entities[i];
            if (zox_has(e, Flow) && !strcmp(zox_get(e, ZoxName)->value, name)) {
                zox_children_end(children);
                return e;
            }
        }
    }
    return 0;
}

// e plays group, standing still on the first frame till it's told a flow (play_flow)
void add_flow_player(ecs* world, entity e, entity group) {
    zox_link(world, e, FlowGroupLink, group);
    zox_setv(e, FlowTurn, 0);
    zox_setv(e, FlowSpeed, 0);
}

// e goes on with the flow of its group called name, from its start; its first one if there's none called that
void play_flow(ecs* world, entity e, const char* name) {
    const entity group = zox_get_link(world, e, FlowGroupLink);
    const entity named = group ? find_flow(world, group, name) : 0;
    const entity flow = named || !group ? named : zox_get_child_by_id(world, group, zox_id(Flow));
    if (flow && flow != zox_get_link(world, e, FlowLink)) {
        zox_link(world, e, FlowLink, flow);
        zox_setv(e, Rate, zox_getv(flow, Rate));
        zox_setv(e, FlowStride, zox_getv(flow, FlowStride));
        zox_set_ptr(e, AnimationLinks, *zox_get(flow, AnimationLinks));
        zox_setv(e, FlowTurn, 0);
    }
}
