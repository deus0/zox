// What a sound's file can say (nodes/io/lines.c reads it, doc/patterns/sounds.md): the kinds of its nodes (nod/) with their inputs
//  - an input is a number, a value of the file by its name, or the line before it whose sound it is: cutoff=pluck
#define sound_line_in(name, role, is) { name, &zox_id(role), tool_float, .value = is, .from = &zox_id(PinSound) }
#define sound_line_sound { "sound", &zox_id(PinSound), tool_float, .flags = node_line_needed, .from = &zox_id(PinSound) }
#define sound_line_makes { "name", &zox_id(PinSound), .value = "", .flags = node_line_output, .from = &zox_id(PinSound) }
#define sound_line_tone sound_line_makes, sound_line_in("harmonic", PinHarmonic, "1"), \
    sound_line_in("amplitude", PinAmplitude, "1"), sound_line_in("phase", PinPhase, "0")

static const NodeLineInput sound_line_tones[] = { sound_line_tone };
static const NodeLineInput sound_line_pulse[] = { sound_line_tone, sound_line_in("width", PinPulseWidth, "0.5") };
static const NodeLineInput sound_line_noise[] = { sound_line_makes, sound_line_in("amplitude", PinAmplitude, "1"), sound_line_in("seed", PinSeed, "0") };
static const NodeLineInput sound_line_wobble[] = { sound_line_makes, sound_line_in("hertz", PinHertz, "5"),
    sound_line_in("amplitude", PinAmplitude, "1"), sound_line_in("phase", PinPhase, "0") };
static const NodeLineInput sound_line_envelope[] = { sound_line_makes, sound_line_in("from", PinFrom, "1"), sound_line_in("to", PinTo, "0"),
    sound_line_in("time", PinTime, "0.3"), sound_line_in("delay", PinDelay, "0") };
static const NodeLineInput sound_line_filter[] = { sound_line_makes, sound_line_sound, sound_line_in("cutoff", PinCutoff, "1"),
    sound_line_in("resonance", PinResonance, "1") };
static const NodeLineInput sound_line_mix[] = { sound_line_makes, sound_line_in("a", PinA, "0"), sound_line_in("b", PinB, "0"),
    sound_line_in("c", PinC, "0"), sound_line_in("amplitude", PinAmplitude, "1") };
static const NodeLineInput sound_line_output[] = { sound_line_sound };

// its output is its line's to make: nothing made in an observer can be read to find it
static entity sound_line_node(ecs* world, entity kind) {
    const entity e = spawn_node_leaf(world, prefab_node);
    char word[32];
    node_kind_word(world, kind, word, sizeof(word));
    zox_add_id(e, kind);
    set_ZoxName(world, e, word);
    return e;
}

#define sound_line(kind, list) zox_set(zox_id(kind), NodeLine, { &zox_id(SoundGraph), list, sizeof(list) / sizeof(*list) })

static void set_sound_lines(ecs* world) {
    zox_set(zox_id(SoundGraph), NodeLine, { &zox_id(SoundGraph), .word = "sound", .begin = spawn_sound_graph, .node = sound_line_node, .values = 1 });
    sound_line(OscillatorNode, sound_line_tones);
    sound_line(SawNode, sound_line_tones);
    sound_line(PulseNode, sound_line_pulse);
    sound_line(SoundNoiseNode, sound_line_noise);
    sound_line(WobbleNode, sound_line_wobble);
    sound_line(EnvelopeNode, sound_line_envelope);
    sound_line(SoundLowPassNode, sound_line_filter);
    sound_line(SoundBandPassNode, sound_line_filter);
    sound_line(SoundMixNode, sound_line_mix);
    sound_line(SoundOutputNode, sound_line_output);
}

// a sound graph by its name, a file's or one made in code, 0 if there's none. A preview's copy isn't one
entity find_sound_graph(ecs* world, const char* name) {
    entity_array_d* graphs = zox_each_collect(world, zox_id(SoundGraph));
    entity found = 0;
    for (size_t i = 0; i < graphs->size; i++) {
        const entity graph = graphs->data[i];
        if (zox_has(graph, ZoxName) && !strcmp(zox_get(graph, ZoxName)->value, name) && !zox_get_link(world, graph, NodePreviewOriginalLink)) {
            found = graph;
        }
    }
    dispose_entity_array_d(graphs);
    return found;
}
