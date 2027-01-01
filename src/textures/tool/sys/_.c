void zox_systems_textures_tool(ecs* world) {
    // off until a tool run is asked for (its launch argument): an immediate system is a merge a frame (tst pipeline_syncs)
    zox_system_immediate(texture_nodegraph_tool_system, zoxp_update, [none] textures.TextureNodegraphTool);
}