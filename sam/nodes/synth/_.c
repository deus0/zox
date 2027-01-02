// synth: a synth's sound built a node at a time in code. Each press of G plays it with one part more, so each is heard at work
//  bash bsh/build.sh synth --run

#define synth_parts 4
zoxc_int(Parts);            // on a graph: how many parts it has. On the label: what's heard
zox_tag(ActionListen);      // what the player pressed
zox_tag(Synth);             // a graph
zox_tag(SynthLabel);        // the text that names what's heard

// a node is made, its numbers given, then wired to those before it. Pitches and cutoffs are times the note's, whatever note it is
static void spawn_synth_graph(ecs* world, int parts) {
    const entity graph = spawn_sound_graph(world, "synth");
    entity last = 0;        // the chain: each node comes after those it reads
    // 1: a saw, its harmonic, loudness and phase
    entity sound = sound_graph_saw(world, graph, &last, 1, 0.5f, 0);
    if (parts > 1) {        // 2: another a little higher, so the two beat, and a mix of both
        const entity second = sound_graph_saw(world, graph, &last, 1.008f, 0.5f, 1);
        sound = sound_graph_mix(world, graph, &last, sound, second, 0, 1);
    }
    if (parts > 2) {        // 3: an envelope is a number that moves, from 9 to 1 here. Wired to the filter's cutoff, it closes it
        const entity closing = sound_graph_envelope(world, graph, &last, 9, 1, 0.2f, 0);
        sound = sound_graph_low_pass(world, graph, &last, sound, 1, 1.4f);
        sound_node_wire(world, sound, zox_id(PinCutoff), closing);
    }
    if (parts > 3) {        // 4: another, wired to how loud a mix is, so the note dies away
        const entity fading = sound_graph_envelope(world, graph, &last, 1, 0, 0.3f, 0);
        sound = sound_graph_mix(world, graph, &last, sound, 0, 0, 1);
        sound_node_wire(world, sound, zox_id(PinAmplitude), fading);
    }
    sound_graph_output(world, graph, &last, sound);     // the last node's is the graph's
    zox_add(graph, Synth);
    zox_setv(graph, Parts, parts);
}

// the next one's turn: how many parts it has
static int next_parts(ecs* world) {
    static const char* const names[synth_parts] = { "1 a saw", "2 two saws", "3 filtered", "4 fading" };
    int parts = 0;
    zox_each_begin(SynthLabel);
    parts = zox_getv(e, Parts) % synth_parts + 1;
    zox_setv(e, Parts, parts);
    set_entity_text(world, e, names[parts - 1]);
    zox_each_end();
    return parts;
}

void listen_pressed_event(iter* it) {
    zox_sys_world();
    const int parts = next_parts(world);
    zox_each_begin(Synth);
    if (zox_getv(e, Parts) == parts) {
        play_sound_graph(world, e, 110, 1.5f);      // at 110 hertz, for 1.5 seconds
    }
    zox_each_end();
}

static void spawn_synth_window(ecs* world, entity canvas) {
    const byte font_size = 16 * ui_scale;
    const byte2 padding = byte2_single(6 * ui_scale);
    const entity style = zox_id(Button);
    const entity3 window = spawn_window(world, prefab_window, prefab_body, "Synth", canvas, int2_zero,
        int2_single(180 * ui_scale), float2_half, font_size, padding, NULL);
    const entity label = spawn_text(world, prefab_text, window.z, int2_zero, float2_half, font_size,
        zox_alignment_centre, padding, "press G", style_font(world, style), style_font_outline(world, style));
    zox_add(label, SynthLabel);
    zox_setv(label, Parts, 0);
}

void synth_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_synth_window(world, zox_get_link(world, e, CanvasLink));
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "synth";
    zoxd_int(Parts);
    zoxd_tag(ActionListen);
    zoxd_tag(Synth);
    zoxd_tag(SynthLabel);
    for (int parts = 1; parts <= synth_parts; parts++) {
        spawn_synth_graph(world, parts);
    }
    add_input_action(world, zox_id(ActionListen), 1, 0);      // a button
    bind_key(world, zox_id(MapGlobal), zox_id(ActionListen), zox_key_g);
    zox_on_add(listen_pressed_event, [none] zoxgame.ActionListen, [none] inputs.KeyDown);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(synth_start_event, [none] apps.ScreenReady);
}

// It shows a window with the line "press G". Each press plays a note with one part more and says which: a plain buzz, a thicker one
//  that beats, the same closing to a hum, then a plucked note that dies away. Then the first again
