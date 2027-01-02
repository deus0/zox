// a sound graph's preview (add_node_preview: the editor's graph view, the nodegraph tool): a second of it at a3, what each node made
//  its snapshot (SoundData), the last the sound; 0 for another graph, or one with a node that isn't a sound's
//  - made by sound_graph_system, Generating till it has
//  - the editor draws and plays them (editor/ins/nodegraph_wave.c), the tool saves them (tool/_.c)
#define sound_preview_frequency 220.0f
#define sound_preview_fade 0.01f    // seconds, in and out: a base sound has no envelope of its own
#define sound_preview_full 0.95f

entity spawn_sound_preview(ecs* world, entity graph, entity holder, lint seed) {
    (void) seed;
    if (!zox_valid(graph) || !zox_has(graph, SoundGraph) || !zox_has(graph, GraphStack) || !node_graph_runs(world, graph)) {
        return 0;
    }
    const entity e = spawn_sound_run(world, graph, sound_preview_frequency, sound_sample_rate, 1);
    zox_add(e, Generating);
    zox_add(e, GenerateSoundGraph);
    if (holder) {
        zox_set_parent_non_fragment(world, e, holder);
    }
    return e;
}

// once it's run: one past full scale (an envelope for a cutoff) is brought down to it, so it plays and saves uncut
static void sound_preview_level(ecs* world, entity e) {
    zox_each_child(world, e, zox_id(NodeSnapshot), snapshot) {
        SoundData* data = zox_getm(snapshot, SoundData);
        float peak = 0;
        for (uint j = 0; j < data->length; j++) {
            peak = fmaxf(peak, fabsf(data->value[j]));
        }
        const float level = peak > 1 ? sound_preview_full / peak : 1;
        for (uint j = 0; j < data->length; j++) {
            data->value[j] *= level;
        }
        const uint fade = sound_preview_fade * sound_sample_rate;
        for (uint j = 0; j < fade && data->length > fade; j++) {
            data->value[j] *= (float) j / fade;
            data->value[data->length - 1 - j] *= (float) j / fade;
        }
    }
}
