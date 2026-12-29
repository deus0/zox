// what's sensed becomes an action, and a reward another choice, in so many frames

// a sense, [between] neurons in a row, two outputs that want opposite things
static entity neural_reflex_brain(ecs* world, int between, entity* sense, entity* outputs) {
    const entity brain = spawn_brain(world, prefab_brain);
    zox_setm(brain, Rate, 0.0001f);     // one draw, so its action changes by what it hears alone
    zox_setm(brain, BrainCurious, 0);
    entity last = *sense = neural_sensor(world, brain);
    for (int i = 0; i < between; i++) {
        last = neural_hearer(world, brain, last, 1);
    }
    for (int i = 0; i < 2; i++) {
        outputs[i] = neural_hearer(world, brain, last, i ? 1 : -1);
        neuron_hear(world, brain, outputs[i], 0, 1);
    }
    return brain;
}

// tst: neural_reflex, how soon a brain acts on what's sensed: a frame a neuron and one to pick, however long it's been running
static void neural_reflex_check(ecs* world) {
    for (int between = 0; between < 4; between++) {
        entity sense;
        entity outputs[2];
        const entity brain = neural_reflex_brain(world, between, &sense, outputs);
        for (int turn = 0; turn < 6; turn++) {
            zox_setm(sense, NeuronSense, turn % 2 ? 100 : -100);
            int took = 0;
            do {
                neural_frame(world);
                took++;
            } while (took < 100 && turn && zox_getv(brain, BrainAction) != turn % 2);
            zox_tst_check(!turn || took == between + 3, "[%i] neurons between: it acted in [%i] frames", between, took);
            for (int i = 0; i < 7 + turn; i++) {
                neural_frame(world);
            }
        }
        zox_log("[tst] [metric] neural_reflex [%i] neurons between a sense and the outputs: acted in frame [%i]", between, between + 3);
        zox_delete(brain);
    }
}

// tst: neural_late_reward, a reward goes to what was lately done, by how long ago
//  - two senses to one yes or no output, each on for one frame, the second 5 frames after the first
//  - rewarded before the second is on only the first's link moves. After both the later one's moves more, each by its trace, which fades
//    by a half a frame
static void neural_late_reward_check(ecs* world) {
    for (int at = 1; at < 12; at++) {
        const entity brain = spawn_brain(world, prefab_brain);
        zox_setm(brain, Rate, 0.0001f);
        zox_setm(brain, TraceFade, 0.5f);
        zox_setv(brain, NeuronRate, 0.5f);
        const entity output = spawn_neuron(world, prefab_neuron, brain);
        entity senses[2];
        for (int i = 0; i < 2; i++) {
            senses[i] = neural_sensor(world, brain);
            neuron_hear(world, output, senses[i], 0, 0);
        }
        neuron_hear(world, brain, output, 0, 1);
        for (int i = 0; i < 10; i++) {
            neural_frame(world);
        }
        for (int frame = 0; frame < 16; frame++) {
            zox_setm(senses[0], NeuronSense, frame == 0);
            zox_setm(senses[1], NeuronSense, frame == 5);
            zox_setm(brain, BrainReward, frame == at);
            neural_frame(world);
        }
        // sensed in one frame, its part worked out in the next, a reward learnt the frame after it's given: half away for each since
        const float toward = zox_getv(brain, BrainAction) ? 0.5f : -0.5f;
        const float first = 0.5f * toward * powf(0.5f, at);
        const float second = at < 5 ? 0 : 0.5f * toward * powf(0.5f, at - 5);
        const NeuronLinks* links = zox_get(output, NeuronLinks);
        zox_tst_check(fabsf(links->value[0].weight - first) < 0.00001f && fabsf(links->value[1].weight - second) < 0.00001f,
            "rewarded in frame [%i] the weights are [%f] and [%f], not [%f] and [%f]", at, links->value[0].weight, links->value[1].weight,
            first, second);
        zox_delete(brain);
    }
}

// tst: neural_turns, how soon a reward changes the next choice: in its chances 4 frames after
static void neural_turns_check(ecs* world) {
    entity sense;
    entity outputs[2];
    const entity brain = neural_reflex_brain(world, 2, &sense, outputs);
    zox_setv(brain, NeuronRate, 0.1f);
    zox_setm(sense, NeuronSense, 0.1f);
    for (int i = 0; i < 60; i++) {
        neural_frame(world);
    }
    const int picked = zox_getv(brain, BrainAction);
    const float before = zox_get(brain, BrainChances)->value[picked];
    zox_setm(brain, BrainReward, -1);
    int took = 0;
    do {
        neural_frame(world);
        took++;
    } while (took < 100 && zox_get(brain, BrainChances)->value[picked] == before);
    zox_tst_check(took <= 4 && zox_get(brain, BrainChances)->value[picked] < before, "a punishment changed its chances after [%i] frames", took);
    int punished = 1;
    while (punished < 1000 && zox_getv(brain, BrainAction) == picked) {
        zox_setm(brain, BrainReward, -1);
        zox_setm(brain, BrainUsual, 0);
        neural_frame(world);
        punished++;
    }
    zox_log("[tst] [metric] neural_turns a reward is in its chances in frame [%i], [%i] punishments in a row turn a choice", took, punished);
    zox_tst_check(punished < 1000, "it never turned");
    zox_delete(brain);
}
