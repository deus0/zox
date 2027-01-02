zox_tag(SoundNoiseNode);        // noise of "amplitude" by its "seed" and the sample's index, the same each run

static void sound_node_noise(const SoundStep* step, float* samples) {
    const SoundSignal amplitude = sound_input(step, zox_id(PinAmplitude), 1);
    const SoundSignal seed = sound_input(step, zox_id(PinSeed), 0);
    for (uint j = 0; j < step->length; j++) {
        samples[j] = sound_signal_at(&amplitude, j) * ambient_noise_seeded(j / sample_rate_f, sound_signal_at(&seed, j));
    }
}
