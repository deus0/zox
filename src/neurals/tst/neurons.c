// small neurons, each an entity: a signal goes one of them a frame, all of them think every frame

static float neural_random(uint* seed, float limit) {
    return limit * (seed_next_range(seed, 0, 2001) - 1000) / 1000.0f;
}

static entity neural_sensor(ecs* world, entity brain) {
    const entity e = spawn_neuron(world, prefab_neuron, brain);
    zox_setv(e, NeuronSense, 0);
    return e;
}

static entity neural_hearer(ecs* world, entity brain, entity source, float weight) {
    const entity e = spawn_neuron(world, prefab_neuron, brain);
    neuron_hear(world, e, source, 0, weight);
    return e;
}

// tst: neuron_flow, what's sensed is one neuron further each frame, and a new sensing enters every frame
//  - a sense and three neurons in a row, each half as loud. Six sensings in six frames, each comes out whole at the end three later
static void neuron_flow_check(ecs* world) {
    const entity brain = spawn_brain(world, prefab_brain);
    entity row[4] = { neural_sensor(world, brain) };
    for (int i = 1; i < 4; i++) {
        row[i] = neural_hearer(world, brain, row[i - 1], 0.5f);
    }
    const float sensed[] = { 1, -2, 0, 4, 8, -16 };
    for (int frame = 0; frame < 9; frame++) {
        zox_setm(row[0], NeuronSense, frame < 6 ? sensed[frame] : 0);
        neural_frame(world);
        for (int i = 0; i < 4; i++) {
            const int from = frame - i;
            const float expected = from >= 0 && from < 6 ? sensed[from] / (1 << i) : 0;
            const float signal = neuron_signal(world, row[i], 0);
            zox_tst_check(signal == expected, "frame [%i] neuron [%i] says [%f] not [%f]", frame, i, signal, expected);
        }
    }
    zox_delete(brain);
    zox_tst_check(!zox_alive(row[0]) && !zox_alive(row[3]), "its neurons outlived the brain");
}

// tst: neuron_edits, neurons and links come and go while the brain runs
//  - what's added or heard at a new weight is heard the next frame, what's cut or deleted is silent the next
//  - the others say what they do in a brain left alone
static void neuron_edits_check(ecs* world) {
    entity brains[2];
    entity rows[2][3];
    for (int b = 0; b < 2; b++) {
        brains[b] = spawn_brain(world, prefab_brain);
        rows[b][0] = neural_sensor(world, brains[b]);
        rows[b][1] = neural_hearer(world, brains[b], rows[b][0], 1);
        rows[b][2] = neural_hearer(world, brains[b], rows[b][1], 1);
        neuron_hear(world, rows[b][1], rows[b][1], 0, 0.5f);    // hears itself
    }
    entity extra = 0;
    entity ear = 0;
    for (int frame = 0; frame < 20; frame++) {
        for (int b = 0; b < 2; b++) {
            zox_setm(rows[b][0], NeuronSense, frame % 5);
        }
        if (frame == 4) {
            extra = neural_sensor(world, brains[1]);
            zox_setm(extra, NeuronSense, 3);
            ear = neural_hearer(world, brains[1], extra, 2);
        }
        if (frame == 8) {
            neuron_hear(world, ear, extra, 0, 5);
        }
        if (frame == 10) {
            neuron_cut(world, ear, extra, 0);
        }
        if (frame == 12) {
            neuron_hear(world, ear, extra, 0, 2);
        }
        if (frame == 15) {
            zox_delete(extra);
        }
        neural_frame(world);
        for (int i = 0; i < 3; i++) {
            const float alone = neuron_signal(world, rows[0][i], 0);
            const float edited = neuron_signal(world, rows[1][i], 0);
            zox_tst_check(alone == edited, "frame [%i] neuron [%i] says [%f], left alone [%f]", frame, i, edited, alone);
        }
        const float heard = frame < 5 || frame >= 15 ? 0 : frame < 8 ? 6 : frame < 10 ? 15 : frame < 12 ? 0 : 6;
        const float signal = ear ? neuron_signal(world, ear, 0) : 0;
        zox_tst_check(signal == heard, "frame [%i] the new one says [%f] not [%f]", frame, signal, heard);
    }
    zox_delete(brains[0]);
    zox_delete(brains[1]);
}

// tst: neuron_maths, what one neuron says, worked out by hand
static void neuron_maths_check(ecs* world) {
    const entity brain = spawn_brain(world, prefab_brain);
    const entity a = neural_sensor(world, brain);
    const entity b = neural_sensor(world, brain);
    const entity e = neural_hearer(world, brain, a, 2);
    neuron_hear(world, e, b, 0, -0.5f);
    struct { const char* what; float a, b, bias, hold, threshold, first, second; byte kind; } cases[] = {
        { "sum", 1, 4, 0, 0, 0, 0, 0, neural_activation_linear },
        { "bias", 1, 2, 0.25f, 0, 0, 1.25f, 1.25f, neural_activation_linear },
        { "relu under 0", 0, 2, 0, 0, 0, 0, 0, neural_activation_relu },
        { "relu", 1, 0, 0, 0, 0, 2, 2, neural_activation_relu },
        { "tanh", 0.25f, 0, 0, 0, 0, 0.46211716f, 0.46211716f, neural_activation_tanh },
        { "hold", 1, 0, 0, 0.5f, 0, 2, 3, neural_activation_linear },
        { "under its threshold", 0.25f, 0, 0, 0, 0.75f, 0, 0, neural_activation_linear },
        { "at its threshold", 0.375f, 0, 0, 0, 0.75f, 0.75f, 0.75f, neural_activation_linear },
        { "too loud", 1000, -1000, 0, 0, 0, 1024, 1024, neural_activation_linear },
        { "not a number", NAN, 0, 0, 0, 0, 0, 0, neural_activation_linear },
    };
    for (int i = 0; i < (int) (sizeof(cases) / sizeof(cases[0])); i++) {
        zox_setm(a, NeuronSense, cases[i].a);
        zox_setm(b, NeuronSense, cases[i].b);
        zox_setv(e, NeuronBias, cases[i].bias);
        zox_setv(e, NeuronKind, cases[i].kind);
        zox_setv(e, NeuronHold, 0);
        zox_setv(e, NeuronThreshold, cases[i].threshold);
        memset(zox_getm(e, NeuronSignal), 0, sizeof(NeuronSignal));
        neural_frame(world);    // the senses, then twice the neuron
        memset(zox_getm(e, NeuronSignal), 0, sizeof(NeuronSignal));
        zox_setm(e, NeuronHold, cases[i].hold);
        neural_frame(world);
        const float first = neuron_signal(world, e, 0);
        neural_frame(world);
        const float second = neuron_signal(world, e, 0);
        zox_tst_check(float_abs(first - cases[i].first) < 0.000001f && float_abs(second - cases[i].second) < 0.000001f,
            "%s: [%f] then [%f], not [%f] and [%f]", cases[i].what, first, second, cases[i].first, cases[i].second);
    }
    zox_delete(brain);
}
