// sound: a ping made by a node graph, played each time G is pressed. G is an action of its own, a key bound to it
//  bash bsh/build.sh sound --run

zoxc_int(Pings);            // on the label: how many were played
zox_tag(ActionPing);        // what the player pressed, not which key: a pad's button could be bound to it too
zox_tag(Ping);              // the graph
zox_tag(PingLabel);         // the text that counts the pings
zox_tag(PingOutput);        // a link: the graph, or a preview of it, to the node whose sound is heard
zox_tag(Fresh);             // a preview not yet played

// a sine whose loudness is an envelope: one number falling to nothing, heard as a ping
static void spawn_ping_graph(ecs* world) {
    const entity graph = spawn_sound_graph(world, "ping");
    entity last = 0;
    const entity ring = sound_graph_envelope(world, graph, &last, 1, 0, 0.25f, 0);      // seconds to fall most of the way
    const entity tone = sound_graph_oscillator(world, graph, &last, 2, 0, 0);           // twice the base pitch
    // an input holds a number, or is wired to another node's output: the tone's loudness is the ring's
    wire_node_input(world, tone, zox_id(PinAmplitude), find_node_pin(world, ring, zox_id(NodeOutput), zox_id(PinSound)));
    zox_add(graph, Ping);
    zox_link(world, graph, PingOutput, sound_graph_output(world, graph, &last, tone));
}

// a press runs the graph to samples, kept as a preview: its snapshot of each node is the sound as far as it
static void spawn_ping_preview(ecs* world) {
    zox_each_begin(Ping);
    const entity preview = spawn_sound_preview(world, e, 0, 0);
    zox_add(preview, Fresh);
    zox_link(world, preview, PingOutput, zox_get_link(world, e, PingOutput));
    zox_set(preview, DestroyInTime, { 4 });     // its samples are kept while the sound plays
    zox_each_end();
}

static void count_ping(ecs* world) {
    zox_each_begin(PingLabel);
    const int pings = zox_getv(e, Pings) + 1;
    zox_setv(e, Pings, pings);
    char text[32];
    snprintf(text, sizeof(text), "G pings: %i", pings);
    set_entity_text(world, e, text);
    zox_each_end();
}

void ping_pressed_event(iter* it) {
    zox_sys_world();
    spawn_ping_preview(world);
    count_ping(world);
}

// the output node's snapshot is the sound heard: put on the effects mixer, it plays and is gone
void play_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, Fresh);
        play_sound(world, find_node_snapshot(world, e, zox_get_link(world, e, PingOutput)));
    }
    zox_sys_on_end();
} zoxd_system(play_system);

static void spawn_ping_window(ecs* world, entity canvas) {
    const byte font_size = 16 * ui_scale;
    const byte2 padding = byte2_single(6 * ui_scale);
    const entity style = zox_id(Button);
    const entity3 window = spawn_window(world, prefab_window, prefab_body, "Ping", canvas, int2_zero,
        int2_single(180 * ui_scale), float2_half, font_size, padding, NULL);
    const entity label = spawn_text(world, prefab_text, window.z, int2_zero, float2_half, font_size,
        zox_alignment_centre, padding, "G pings: 0", style_font(world, style), style_font_outline(world, style));
    zox_add(label, PingLabel);
    zox_setv(label, Pings, 0);
}

void ping_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_ping_window(world, zox_get_link(world, e, CanvasLink));
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "sound";
    zoxd_int(Pings);
    zoxd_tag(ActionPing);
    zoxd_tag(Ping);
    zoxd_tag(PingLabel);
    zoxd_nf_link(PingOutput);
    zoxd_tag(Fresh);
    spawn_ping_graph(world);
    add_input_action(world, zox_id(ActionPing), 1, 0);      // a button
    bind_key(world, zox_id(MapGlobal), zox_id(ActionPing), zox_key_g);
    zox_on_add(ping_pressed_event, [none] zoxgame.ActionPing, [none] inputs.KeyDown);
    zox_system_1(play_system, zoxp_spawn, [none] zoxgame.Fresh);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(ping_start_event, [none] apps.ScreenReady);
}

// It shows a window with the line "G pings: 0". Each press of G plays a short high ping and adds one to the count in the line
