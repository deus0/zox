#include "spatial.c"
#include "../mix/ease.c"
#include "../mix/muffle.c"
#include "../mix/doppler.c"
#include "spawn.c"
#include "effects.c"
#include "terminal.c"
#include "wave.c"
#include "synth_waves.c"
#include "signal.c"

void dispose_sounds(ecs *world, void *ctx) {
    (void) world;
    (void) ctx;
    dispose_files_sounds();
    // before the world frees the mixers (on_destroyed_MixerOutput)
    mixer_stream_play(NULL);
}
