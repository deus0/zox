zox_tag(SoundNoiseNode);        // noise of "amplitude" by its "seed" and the sample's index, the same each run

static void sound_node_noise(const StackRun* run) {
    const SoundSignal amplitude = sound_input(run, zox_id(PinAmplitude), 1);
    const SoundSignal seed = sound_input(run, zox_id(PinSeed), 0);
    SoundData* out = sound_output(run);
    for (uint j = 0; j < out->length; j++) {
        out->value[j] = sound_signal_at(&amplitude, j) * ambient_noise_seeded(j / sample_rate_f, sound_signal_at(&seed, j));
    }
}
