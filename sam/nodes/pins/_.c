// pins: a pin of a graph's node wired to a variable. A texture's own value of it changes, and the graph runs again
//  bash bsh/build.sh pins --run
zox_tag(Tiles);         // the graph that draws the texture
zox_tag(Painted);       // a texture to copy to its cube each time it is drawn
zox_tag(CubeLink);      // a link: a texture to the cube that shows it

// a "fill" variable the fill node's colour pin is wired to. A texture's own value of "fill" is its FillColor
static entity spawn_tile_graph(ecs* world) {
    const entity graph = texture_graph(world, "tiles");
    texture_graph_color(world, graph, "fill", color_white);
    entity last = 0;
    const entity fill = texture_graph_node(world, graph, &last, zox_id(FillNode));
    texture_node_wire(world, graph, fill, zox_id(PinColor), "fill");
    const entity border = texture_graph_node(world, graph, &last, zox_id(BorderNode));
    texture_node_color(world, border, zox_id(PinColor), color_black);
    const entity width = spawn_node_input(world, border, zox_id(PinWidth), 0, 0);
    zox_setv(width, ByteValue, 1);
    texture_graph_node(world, graph, &last, zox_id(TextureOutputNode));
    return graph;
}

// each tick the texture's fill is a new colour and its graph runs again, by texture_recolor
void recolor_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TimerState);
    zox_sys_out(FillColor);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TimerState, ticked);
        zox_sys_o(FillColor, fill);
        if (!ticked->value) {
            continue;
        }
        fill->value = (color) { fill->value.g, fill->value.b, fill->value.r, 255 };     // the channels pass on
        texture_recolor(world, e);
    }
    zox_sys_on_end();
} zoxd_system(recolor_system);

// drawn: the cube gets a copy, and its upload is asked for
void copy_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (texture_generating(world, e)) {
            continue;
        }
        zox_remove(e, TextureDirty);
        const entity cube = zox_get_link(world, e, CubeLink);
        if (zox_valid(cube)) {
            clone_texture_data(world, cube, e);
            zox_add(cube, TextureDirty);
            continue;
        }
        const entity made = spawn_cube_textured(world, prefab_cube_textured, e, (float3) { 0, 0, 1.7f }, 1);
        add_eternal_euler(world, made, (float3) { 20, 45, 0 });     // degrees a second
        zox_link(world, e, CubeLink, made);
    }
    zox_sys_on_end();
} zoxd_system(copy_system);

static void spawn_tile_textures(ecs* world) {
    zox_each_begin(Tiles);
    const entity texture = spawn_texture(world, prefab_texture, int2_single(16));
    zox_add(texture, NodeGraphLinker);
    zox_link(world, texture, NodeGraphLink, e);
    zox_setv(texture, FillColor, ((color) { 220, 60, 60, 255 }));
    zox_add(texture, Generate);
    zox_add(texture, Painted);
    zox_setv(texture, TimerRate, 1.0);      // seconds between colours
    zox_setv(texture, TimerTime, 0.0);
    zox_setv(texture, TimerState, 0);
    zox_each_end();
}

void pins_start_event(iter* it) {
    zox_sys_world();
    spawn_tile_textures(world);
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "pins";
    zoxd_tag(Tiles);
    zoxd_tag(Painted);
    zoxd_nf_link(CubeLink);
    zox_game_camera_mode = zox_camera_state_first_person;
    zox_add(spawn_tile_graph(world), Tiles);
    zox_system(recolor_system, zoxp_update, [in] timing.TimerState, [out] rendering.FillColor, [none] zoxgame.Painted);
    zox_system_1(copy_system, zoxp_spawn, [none] zoxgame.Painted, [none] textures.TextureDirty);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(pins_start_event, [none] apps.ScreenReady);
}

// It shows a turning cube whose colour changes every second, red then green then blue, drawn again each time
