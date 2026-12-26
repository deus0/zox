// tst: light_step, what flood and dark need of light's fall through air (lights3/fun/solidity.c), whatever its curve
//  - each channel, every light: a step on it's dimmer, never under darklight, and never brighter than a brighter
//    light's step (else the dark takes light it shouldn't, or floods never settle)
//  - run: bash bsh/tst.sh light_step
static void zox_tst_light_step_check(ecs* world) {
    (void) world;
    for (byte channel = zox_light_sky; channel <= zox_light_block; channel++) {
        int stuck = 0, crossed = 0, steps = 0;
        for (int light = darklight + 1; light <= 255; light++) {
            const byte next = light_step(light, channel);
            stuck += next >= light || next < darklight;
            crossed += next < light_step(light - 1, channel);
        }
        for (byte light = 255; light > darklight && steps < 255; steps++) {
            light = light_step(light, channel);
        }
        zox_log("[tst] [metric] light_step channel [%i], from full to dark in [%i] steps", channel, steps);
        zox_tst_check(!stuck, "channel [%i], [%i] lights aren't dimmer a step on", channel, stuck);
        zox_tst_check(!crossed, "channel [%i], [%i] lights are dimmer a step on than a dimmer one's", channel, crossed);
    }
}
