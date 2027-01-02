// What the sound nodes' kinds share (nod/): their sounds are entities (SoundData), found by their links, the runner the one the graph makes
static inline float sound_signal_at(const SoundSignal* signal, uint j) {
    return signal->samples ? signal->samples[j] : signal->value;
}

// run's step's input: the samples of the sound passed to it, else its number
static SoundSignal sound_input(const StackRun* run, entity role, float fallback) {
    ecs* world = run->world;
    const entity sound = stack_input_link(run, role);
    const SoundData* data = sound ? zox_get(sound, SoundData) : NULL;
    if (data && data->value) {
        return (SoundSignal) { data->value, 0 };
    }
    const float* value = stack_input(run, role, zox_id(FloatValue));
    return (SoundSignal) { NULL, value ? *value : fallback };
}

// the sound run's step makes, as long as the runner's
static SoundData* sound_output(const StackRun* run) {
    ecs* world = run->world;
    SoundData* data = zox_getm(node_run_making(run), SoundData);
    if (!data->value) {
        data->length = zox_get(run->own, SoundData)->length;
        data->value = soundpool_alloc(data->length);
    }
    return data;
}

// the pitch the runner's made at
static float sound_run_frequency(const StackRun* run) {
    ecs* world = run->world;
    return zox_get(run->own, SoundFrequency)->value;
}
