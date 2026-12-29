static void brain_redraw_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        nodegraph_preview_redraw(world, it->entities[i]);
    }
}

static void zox_events_brains(ecs* world) {
    zox_on_add(brain_redraw_event, [none] brains.BrainRedraw, [none] editor.NodegraphUI);
}
