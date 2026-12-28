// file: a graph saved to a file, deleted, and loaded back: the same graph, drawing the same tiles
//  bash bsh/build.sh file --run

zox_tag(Showing);       // a texture the cube waits for
zox_tag(Tiles);        // the graph that draws it

// a node is a step and its inputs are its settings, one value each. A step draws on the texture the one before it did
static entity spawn_tile_graph(ecs* world) {
    const entity graph = texture_graph(world, "tiles");
    entity last = 0;
    const entity fill = texture_graph_node(world, graph, &last, zox_id(FillNode));
    texture_node_color(world, fill, zox_id(PinColor), (color) { 70, 110, 200, 255 });
    const entity vary = texture_graph_node(world, graph, &last, zox_id(VaryNode));
    const entity amount = spawn_node_input(world, vary, zox_id(PinAmount), 0, 0);
    const entity seed = spawn_node_input(world, vary, zox_id(PinSeed), 0, 0);
    zox_setv(amount, ByteValue, 14);        // how far each pixel's colour strays
    zox_setv(seed, IntValue, 7);
    const entity border = texture_graph_node(world, graph, &last, zox_id(BorderNode));
    texture_node_color(world, border, zox_id(PinColor), (color) { 20, 30, 70, 255 });
    const entity width = spawn_node_input(world, border, zox_id(PinWidth), 0, 0);
    zox_setv(width, ByteValue, 3);          // pixels
    texture_graph_node(world, graph, &last, zox_id(TextureOutputNode));
    return graph;
}

// each graph tagged Tiles, found by an each query, draws a texture
static void spawn_graph_textures(ecs* world) {
    zox_each_begin(Tiles);
    const entity texture = spawn_texture(world, prefab_texture, int2_single(16));
    zox_add(texture, NodeGraphLinker);      // it is drawn by the graph it links
    zox_link(world, texture, NodeGraphLink, e);
    zox_add(texture, Generate);             // queued: the graph draws it within a frame or two
    zox_add(texture, Showing);
    zox_each_end();
}

// once drawn, the cube copies it
void show_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (texture_generating(world, e)) {
            continue;
        }
        zox_remove(e, Showing);
        const entity cube = spawn_cube_textured(world, prefab_cube_textured, e, (float3) { 0, 0, 1.7f }, 1);
        add_eternal_euler(world, cube, (float3) { 20, 45, 0 });     // degrees a second
    }
    zox_sys_on_end();
} zoxd_system(show_system);

void file_start_event(iter* it) {
    zox_sys_world();
    spawn_graph_textures(world);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "file";
    zoxd_tag(Showing);
    zoxd_tag(Tiles);
    // a graph is built here, not in an observer: what is spawned in one is not there for the next spawn till it ends
    const char* path = "tiles.nodegraph";
    const entity built = spawn_tile_graph(world);
    save_nodegraph(world, built, path);     // every node and pin, any module's, in a file a user could edit or ship
    zox_delete(built);
    zox_add(load_nodegraph(world, 0, path), Tiles);
    remove(path);
    zox_game_camera_mode = zox_camera_state_first_person;
    zox_system_1(show_system, zoxp_spawn, [none] zoxgame.Showing, [none] textures.TextureDirty);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(file_start_event, [none] apps.ScreenReady);
}

// It shows a turning cube of blue tiles, each pixel its own shade, with a wide dark border on every face
