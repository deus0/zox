zox_tag(SoundOutputNode);       // a sound graph's last node: its "sound" input is the sound

static void sound_node_output(const StackRun* run) {
    const SoundSignal sound = sound_input(run, zox_id(PinSound), 0);
    SoundData* out = sound_output(run);
    for (uint j = 0; j < out->length; j++) {
        out->value[j] = sound_signal_at(&sound, j);
    }
}
