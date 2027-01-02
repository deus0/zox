// The sound nodes' kinds: a file each or a few that belong together, its tag and what it does. Here each is defined with its function (SoundNodeStep)
//  - a function makes its node's samples from its inputs' (fun/signal.c), its graph's runner calls it (sys/graph.c)
//  - a new one: its file, its line here, one in the editor's create menu (ins/graph.c) and its case in tst sound_kinds
// makes a wave
#include "oscillator.c"
#include "saw.c"
#include "noise.c"
#include "envelope.c"
// changes others'
#include "filter.c"
#include "mix.c"
#include "output.c"

#define zox_sound_node(kind, does) \
    zoxd_tag(kind); \
    zox_set(zox_id(kind), SoundNodeStep, { does })

void zox_nodes_sounds(ecs* world) {
    zox_sound_node(OscillatorNode, sound_node_oscillator);
    zox_sound_node(WobbleNode, sound_node_wobble);
    zox_sound_node(SawNode, sound_node_saw);
    zox_sound_node(PulseNode, sound_node_pulse);
    zox_sound_node(SoundNoiseNode, sound_node_noise);
    zox_sound_node(EnvelopeNode, sound_node_envelope);
    zox_sound_node(LowPassNode, sound_node_low_pass);
    zox_sound_node(BandPassNode, sound_node_band_pass);
    zox_sound_node(SoundMixNode, sound_node_mix);
    zox_sound_node(SoundOutputNode, sound_node_output);
}
