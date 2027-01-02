zox_tag(EnvelopeNode);          // eases "from" one number "to" another, most of the way in "time" seconds, after "delay"

static void sound_node_envelope(const StackRun* run) {
    const SoundSignal from = sound_input(run, zox_id(PinFrom), 1);
    const SoundSignal to = sound_input(run, zox_id(PinTo), 0);
    const SoundSignal seconds = sound_input(run, zox_id(PinTime), 1);
    const SoundSignal delay = sound_input(run, zox_id(PinDelay), 0);
    SoundData* out = sound_output(run);
    for (uint j = 0; j < out->length; j++) {
        const float time = fmaxf(0, j / sample_rate_f - sound_signal_at(&delay, j));
        const float left = expf(-time / fmaxf(sound_signal_at(&seconds, j), 1 / sample_rate_f));
        const float end = sound_signal_at(&to, j);
        out->value[j] = end + (sound_signal_at(&from, j) - end) * left;
    }
}
