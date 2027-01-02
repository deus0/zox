// The sound nodes' kinds: a file each or a few that belong together, its tag and what it does. Here each is defined with its function (nodes' NodeStep)
//  - given only the run (nodes/fun/run.c): its inputs by its links and the sound it makes (fun/signal.c)
//  - it may be making one of those it reads: a sample of all its inputs is read before that one is written
//  - a new one: its file, its line here, how its file says it (io/lines.c), one in the editor's create menu (ins/graph.c) and its case in tst sound_kinds
// makes a wave
#include "oscillator.c"
#include "saw.c"
#include "noise.c"
#include "envelope.c"
// changes others'
#include "filter.c"
#include "mix.c"
#include "output.c"

void zox_nodes_sounds(ecs* world) {
    zox_node_step(OscillatorNode, sound_node_oscillator);
    zox_node_step(WobbleNode, sound_node_wobble);
    zox_node_step(SawNode, sound_node_saw);
    zox_node_step(PulseNode, sound_node_pulse);
    zox_node_step(SoundNoiseNode, sound_node_noise);
    zox_node_step(EnvelopeNode, sound_node_envelope);
    zox_node_step(SoundLowPassNode, sound_node_low_pass);
    zox_node_step(SoundBandPassNode, sound_node_band_pass);
    zox_node_step(SoundMixNode, sound_node_mix);
    zox_node_step(SoundOutputNode, sound_node_output);
}
