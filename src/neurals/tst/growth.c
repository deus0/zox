// a brain that's given room grows what it lacks

// outputs that hear only the sense that's always on, none of the three that say what to do
static neural_pupil neural_unwired_pupil(ecs* world, uint seed, int room) {
    neural_pupil p = { .brain = spawn_brain(world, prefab_brain), .seed = seed_stream(seed, 5), .learnt = -1, .asked = -1 };
    zox_setm(p.brain, Seed, seed_stream(seed, 99));
    zox_setm(p.brain, ClockDelta, 1 / 60.0f);
    zox_setv(p.brain, NeuronRate, 0.01f);
    uint random = seed_stream(seed, 7);
    for (int i = 0; i < 4; i++) {
        p.senses[i] = neural_sensor(world, p.brain);
    }
    for (int i = 0; i < 3; i++) {
        const entity output = spawn_neuron(world, prefab_neuron, p.brain);
        neuron_hear(world, output, p.senses[3], 0, neural_random(&random, 0.1f));
        neuron_hear(world, p.brain, output, 0, 1);
    }
    if (room) {
        zox_setv(p.brain, BrainRoom, room);
    }
    return p;
}

// a frame of the program for brains that grow
static void neural_growing_frame(ecs* world) {
    neural_frame(world);
    zox_run(world, zox_id(neuron_prune_system));
    zox_run(world, zox_id(cluster_prune_system));
    zox_run(world, zox_id(brain_prune_system));
    zox_run(world, zox_id(brain_progress_system));
    zox_run(world, zox_id(brain_grow_system));
}

// its neurons are told in one frame and let go in the next
static void neural_prune(ecs* world, entity brain) {
    zox_add(brain, BrainPrunes);
    neural_growing_frame(world);
    neural_growing_frame(world);
}

// tst: brain_grows, choice by brains that don't hear what they'd need to: left as they are they can't learn it, with room they grow the way
//  - 6 seeds, most of them learn it: what's grown is by luck, so one can fill its room with nothing it needs
//  - never more neurons than there's room for, and as many as ever with none
//  - one that's grown changes nothing the brain does till it's learnt by
static void brain_grows_check(ecs* world) {
    enum { seeds = 6, room = 24, most = 4000 };
    int learnt[2] = { 0, 0 };
    const neural_pupil still = neural_unwired_pupil(world, 1, room);
    zox_setm(still.senses[0], NeuronSense, 1);
    zox_setm(still.senses[3], NeuronSense, 1);
    const entity output = zox_get(still.brain, NeuronLinks)->value[0].source;
    float says[2];
    for (int grown = 0; grown < 2; grown++) {
        if (grown) {
            zox_add(still.brain, BrainGrows);
        }
        for (int i = 0; i < 6; i++) {
            neural_growing_frame(world);
        }
        says[grown] = neuron_signal(world, output, 0);
    }
    zox_tst_check(zox_get_ordered_children(world, still.brain).length == 8 && says[0] == says[1],
        "[%i] neurons, an output says [%f], [%f] before one was grown", zox_get_ordered_children(world, still.brain).length, says[1], says[0]);
    zox_delete(still.brain);
    for (int grows = 0; grows < 2; grows++) {
        neural_pupil pupils[seeds];
        int neurons = 0;
        int left = seeds;
        for (int i = 0; i < seeds; i++) {
            pupils[i] = neural_unwired_pupil(world, i + 1, grows ? room : 0);
        }
        for (int frame = 0; left && pupils[0].rewards < most && frame < most * 30; frame++) {
            for (int i = 0; i < seeds; i++) {
                neural_pupil* p = &pupils[i];
                if (p->learnt < 0) {
                    neural_pupil_step(world, neural_task_choice, p);
                    left -= p->learnt >= 0;
                }
            }
            neural_growing_frame(world);
        }
        for (int i = 0; i < seeds; i++) {
            const int count = zox_get_ordered_children(world, pupils[i].brain).length;
            neurons = int_max(neurons, count);
            learnt[grows] += pupils[i].learnt >= 0;
            zox_log("[tst] [metric] brain_grows, %s, seed [%i]: [%i] neurons, learnt after [%i] rewards", grows ? "with room" : "with none",
                i + 1, count, pupils[i].learnt);
            zox_delete(pupils[i].brain);
        }
        zox_tst_check(grows ? neurons > 7 && neurons <= room : neurons == 7, "[%i] neurons with %s", neurons, grows ? "room" : "none");
    }
    zox_tst_check(learnt[0] == 0 && learnt[1] * 2 > seeds, "[%i] learnt with no room, [%i] of [%i] with it", learnt[0], learnt[1], seeds);
}

// tst: brain_prunes, a link that does nothing goes, by hand: one a neuron each time, the weakest. Never one that's fixed, the last or steers
static void brain_prunes_check(ecs* world) {
    const entity brain = spawn_brain(world, prefab_brain);
    zox_setv(brain, NeuronRate, 0.01f);
    const entity senses[] = { neural_sensor(world, brain), neural_sensor(world, brain), neural_sensor(world, brain) };
    entity hearers[6];
    for (int i = 0; i < 6; i++) {
        hearers[i] = neural_hearer(world, brain, senses[0], 0.001f);
    }
    for (int i = 0; i < 4; i++) {           // the last two have only that one
        neuron_hear(world, hearers[i], senses[1], 0, 1);
    }
    neuron_hear(world, hearers[1], senses[0], 0, 0.02f);
    neuron_hear(world, hearers[1], senses[2], 0, 0.06f);
    zox_setv(hearers[2], NeuronRate, 0);
    neuron_steer_by(world, hearers[0], hearers[3], 0, neuron_steer_hold, 0.1f);
    const entity grown = neural_hearer(world, brain, senses[0], 1);
    zox_add(grown, NeuronGrown);
    neuron_hear(world, hearers[4], grown, 0, 1);
    neuron_cut(world, hearers[4], senses[0], 0);
    for (int i = 0; i < 3; i++) {
        neural_frame(world);
    }
    static const int expected[] = { 1, 2, 2, 2, 1, 1 };
    for (int look = 0; look < 3; look++) {
        neural_prune(world, brain);
        for (int i = 0; i < 6; i++) {
            const int links = zox_get(hearers[i], NeuronLinks)->length;
            zox_tst_check(links == expected[i], "look [%i], [%i] has [%i] links, not [%i]", look, i, links, expected[i]);
        }
    }
    neuron_cut(world, hearers[4], grown, 0);
    neural_frame(world);
    neural_prune(world, brain);
    zox_tst_check(!zox_alive(grown) && zox_alive(hearers[4]), "a grown neuron none hears stays, or one that was there went");
    zox_delete(brain);
}

// tst: brain_genome, a brain born of a genome has its weights, two of one are alike and learn apart, the genome stays
static void brain_genome_check(ecs* world) {
    const byte dna[] = { 1, 144, 96, 128 };
    const entity genome = spawn_genome(world, dna, sizeof(dna));
    const entity brains[] = { spawn_genome_brain(world, genome), spawn_genome_brain(world, genome) };
    zox_tst_check(brains[0] && brains[1] && zox_get_link(world, brains[0], GenomeLink) == genome, "no brain of the genome");
    float chances[2];
    for (int learns = 0; learns < 2; learns++) {
        for (int b = 0; b < 2; b++) {
            const ordered_children all = zox_get_ordered_children(world, brains[b]);
            zox_setm(all.value[0], NeuronSense, 1);
            zox_setm(all.value[1], NeuronSense, 0.5f);
            zox_setm(brains[b], ClockDelta, 1 / 60.0f);
        }
        if (learns) {
            zox_setv(brains[0], NeuronRate, 0.1f);
        }
        for (int frame = 0; frame < 60; frame++) {
            if (learns && frame > 10) {
                zox_setm(brains[0], BrainReward, zox_getv(brains[0], BrainAction) ? 1 : -1);
            }
            neural_frame(world);
        }
        for (int b = 0; b < 2; b++) {
            chances[b] = zox_get(brains[b], BrainChances)->value[1];
        }
        zox_tst_check(learns ? chances[0] > 0.6f && chances[1] == 0.5f : chances[0] == 0.5f && chances[1] == 0.5f,
            "chances of a yes are [%f] and [%f]", chances[0], chances[1]);
    }
    zox_tst_check(zox_get(genome, Genome)->value[1] == 144, "learning changed the genome");
    const byte wrong[] = { 2, 128 };
    zox_tst_check(!spawn_genome_brain(world, spawn_genome(world, wrong, 2)) && !spawn_genome_brain(world, 0), "a genome of no kind it knows has a brain");
    zox_delete(brains[0]);
    zox_delete(brains[1]);
}
