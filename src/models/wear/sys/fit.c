// a cloth's model some body wants made round it: another in its group, its graph's, or in other colours the shape of the one its colours
//  are put on
void wear_fit_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(WearFit);
    zox_sys_in(Seed);
    zox_sys_in(Color);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(WearFit, wanted);
        zox_sys_i(Seed, seed);
        zox_sys_i(Color, tint);
        zox_remove(e, WearFit);
        const entity group = zox_get_parent(world, e), source = wear_source(world, e), graph = zox_get_link(world, e, NodeGraphLink);
        wear_body body, worn;
        if (!zox_valid(group) || !zox_valid(graph) || !zox_valid(wanted->body) || !wear_body_read(world, wanted->body, &body)) {
            continue;
        }
        int3 corner;
        wear_select(world, zox_get_link(world, source, NodeGraphLink), source, &body, &worn, &corner);
        if (wear_fit_find(world, e, &worn)) {
            continue;       // (made since it was asked for)
        }
        const entity shape = source == e ? 0 : wear_fit_find(world, source, &worn);
        if (!worn.count || (source != e && !shape)) {
            continue;
        }
        // (no meshes: it's only ever seen on a body)
        const entity fit = spawn_vox_unmeshed(world, group, zox_get_name(group), wear_body_depth(world, &worn));
        zox_setv(fit, Seed, seed->value);
        zox_setv(fit, Color, tint->value);
        wear_body_write(world, fit, &worn);
        model_run_copy_colors(world, e, fit, graph);
        model_graph_run_shape(world, graph, fit, shape);
    }
    zox_sys_on_end();
} zoxd_system(wear_fit_spawn_system);
