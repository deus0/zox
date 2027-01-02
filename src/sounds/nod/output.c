zox_tag(SoundOutputNode);       // a sound graph's last node: its "sound" input is the sound

static void sound_node_output(const SoundStep* step, float* samples) {
    const SoundSignal sound = sound_input(step, zox_id(PinSound), 0);
    for (uint j = 0; j < step->length; j++) {
        samples[j] = sound_signal_at(&sound, j);
    }
}
