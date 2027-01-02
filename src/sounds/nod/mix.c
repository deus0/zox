zox_tag(SoundMixNode);          // its a, b and c summed, times "amplitude"

static void sound_node_mix(const StackRun* run) {
    const SoundSignal amplitude = sound_input(run, zox_id(PinAmplitude), 1);
    const SoundSignal a = sound_input(run, zox_id(PinA), 0);
    const SoundSignal b = sound_input(run, zox_id(PinB), 0);
    const SoundSignal c = sound_input(run, zox_id(PinC), 0);
    SoundData* out = sound_output(run);
    for (uint j = 0; j < out->length; j++) {
        out->value[j] = sound_signal_at(&amplitude, j) *
            (sound_signal_at(&a, j) + sound_signal_at(&b, j) + sound_signal_at(&c, j));
    }
}
