// tst: sound_kinds, every kind of sound node (nod/_.c) tried: a new kind without a case here fails it
//  - a graph a kind: an oscillator, the kind as the editor's menu makes it, its sound input wired to that, and the output
//  - it has its function on its tag, makes a sound, the same one each run, and one that reads another changes it
//  - what they make is checked by sound_graph_nodes
//  - run: bash bsh/tst.sh sound_kinds
#define zox_tst_kinds_length 4410
typedef struct {
    const entity* kind;
    entity (*spawn)(ecs*);
    const entity* reads;    // its input wired to the oscillator, NULL it makes its own
} zox_tst_sound_kind;

static const zox_tst_sound_kind* zox_tst_sound_kinds_cases(int* count) {
    static const zox_tst_sound_kind cases[] = {
        { &zox_id(OscillatorNode), spawn_oscillator_default },
        { &zox_id(WobbleNode), spawn_wobble_default },
        { &zox_id(SawNode), spawn_saw_default },
        { &zox_id(PulseNode), spawn_pulse_default },
        { &zox_id(SoundNoiseNode), spawn_noise_default },
        { &zox_id(EnvelopeNode), spawn_envelope_default },
        { &zox_id(LowPassNode), spawn_low_pass_default, &zox_id(PinSound) },
        { &zox_id(BandPassNode), spawn_band_pass_default, &zox_id(PinSound) },
        { &zox_id(SoundMixNode), spawn_sound_mix_default, &zox_id(PinA) },
        { &zox_id(SoundOutputNode), spawn_sound_output_default, &zox_id(PinSound) },
    };
    *count = sizeof(cases) / sizeof(cases[0]);
    return cases;
}
static entity zox_tst_sound_kinds_graphs[32];

static byte zox_tst_sound_kinds_ready(ecs* world) {
    if (zox_tst_sound_kinds_graphs[0]) {
        return 1;
    }
    int count;
    const zox_tst_sound_kind* cases = zox_tst_sound_kinds_cases(&count);
    for (int i = 0; i < count; i++) {
        const entity graph = spawn_sound_graph(world, "tst_sound_kind");
        entity last = 0;
        const entity from = sound_graph_oscillator(world, graph, &last, 1, 0.5f, 0);
        const entity node = cases[i].spawn(world);
        new_link_single_node(world, last, node);
        last = node;
        if (cases[i].reads) {
            sound_node_wire(world, node, *cases[i].reads, from);
        }
        if (*cases[i].kind != zox_id(SoundOutputNode)) {
            sound_graph_output(world, graph, &last, node);
        }
        zox_tst_sound_kinds_graphs[i] = graph;
    }
    return 0;
}

static void zox_tst_sound_kinds_check(ecs* world) {
    int count, tried = 0;
    const zox_tst_sound_kind* cases = zox_tst_sound_kinds_cases(&count);
    float again[zox_tst_kinds_length];
    for (int i = 0; i < count; i++) {
        const char* name = zox_get_name(*cases[i].kind);
        const byte has = zox_has(*cases[i].kind, SoundNodeStep);
        zox_tst_check(has, "[%s] has no function on its tag", name);
        tried += has;
        graph_stack(world, zox_tst_sound_kinds_graphs[i]);
        float* signals = sound_graph_signals(world, zox_tst_sound_kinds_graphs[i], 441, zox_tst_kinds_length);
        zox_tst_check(signals != NULL, "[%s]'s graph didn't run", name);
        if (!signals) {
            continue;
        }
        const float* made = signals + zox_tst_kinds_length;     // the second node's
        const double loud = zox_tst_rms(made, zox_tst_kinds_length);
        zox_log("[tst] [metric] sound_kinds [%s] [%.4f] loud", name, loud);
        zox_tst_check(loud > 0.01 && loud < 2, "[%s] is [%.4f] loud", name, loud);
        zox_tst_check(sound_graph_samples(world, zox_tst_sound_kinds_graphs[i], 441, again, zox_tst_kinds_length) &&
            !memcmp(again, made, sizeof(again)), "[%s] makes another sound when run again", name);
        const byte same = !memcmp(signals, made, sizeof(again));
        zox_tst_check(same == (*cases[i].kind == zox_id(SoundMixNode) || *cases[i].kind == zox_id(SoundOutputNode)),
            "[%s] [%s] what it's wired to", name, same ? "makes" : "doesn't pass on");
        free(signals);
    }
    const int kinds = zox_count_types(SoundNodeStep);
    zox_tst_check(kinds == tried, "[%i] kinds have a function, [%i] of them are tried here", kinds, tried);
}

static void zox_tsts_sound_kinds() {
    zox_tst_add("sound_kinds", zox_tst_sound_kinds_ready, zox_tst_sound_kinds_check, 30);
    zox_tst_set_setup("sound_kinds", NULL, 1);
}
