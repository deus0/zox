static void texture_tool_launch_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "textures"), argv) && !strcmp(argv[1], "--textures-nodegraph-tool")) {
            nodegraph_tool_launch(world, &texture_tool, zox_id(TextureNodegraphTool), argv[2]);
            zox_enable(zox_id(texture_nodegraph_tool_system));
        }
    }
}

void zox_events_textures_tool(ecs* world) {
    zox_on_add(texture_tool_launch_event, [none] args.ArgInvoke);
}