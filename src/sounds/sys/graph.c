// Makes the sounds that have a graph (NodeGraphLink) by it, all at once on a worker (nodes/fun/run.c, each kind's function in nod/): an
//  instrument's base sound, the others' are instrument_generate_system's, a graph's preview (preview.c) and one to play (play_sound_graph)
void sound_graph_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_budget(sound_graph, zox_disable_process_skips ? 1000000 : zox_instrument_budget_ms);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SoundFrequency);
    zox_sys_in(SoundData);
    zox_sys_in(InstrumentType);
    zox_sys_out(SoundPeaks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SoundFrequency, frequency);
        zox_sys_i(SoundData, soundData);
        zox_sys_i(InstrumentType, instrumentType);
        zox_sys_o(SoundPeaks, peaks);
        if (zox_sys_budget_spent(sound_graph)) {
            continue;
        }
        zox_sys_budget_start(sound_graph);
        const byte ran = node_run(world, e);
        if (!ran) {
            zox_loge("[sound_graph_system] [%s]'s graph didn't run", zox_getn(e));
        }
        if (zox_has(e, StackSnapshots)) {
            sound_preview_level(world, e);
            zox_remove(e, Generating);
        } else {
            node_run_end(world, e);
            if (ran && !instrumentType) {
                zox_add(e, Dirty);      // played (sound_play_event): play_sound_graph's
            }
        }
        if (instrumentType && !ran) {       // made by its function
            instrument_base_samples(instrumentType->value, frequency->value, soundData->value, soundData->length);
        }
        if (peaks) {
            sound_block_peaks(peaks, soundData->value, soundData->length);
        }
        zox_remove(e, GenerateSoundGraph);
        zox_sys_budget_end(sound_graph);
        zox_sys_increment();
    }
    zox_sys_on_end();
} zoxd_system(sound_graph_system);
