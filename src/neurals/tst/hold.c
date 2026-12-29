// tst: brain_held, one that's held and let go goes on as it would have
//  - two alike that learn, with a cluster that rests at times. One is held for a while, odd and even frames, then let go for some at a time
//  - after as many frames of their own they say, remember and weigh the same to the digit, and what it was given while held it learns by after
//  - one born while it's held is silent till it goes on
static entity neural_held_brain(ecs* world, BrainNumbers* numbers) {
    static const char* made[] = {
        "brain rate 0.05 seed 5 attention 1", "neuron 1-3 sense 0.5", "neuron 4-6 tanh hold 0.3", "hear 4-6 1-3 ~0.8", "hear 5 6 0.4", "hear 6 5 -0.6",
        "cluster 7 8 attention 0.5", "cluster 8 8 attention 0.5", "hear 7-8 4-6 ~0.5", "neuron 9-10", "hear 9-10 7-8 ~0.3", "act 9-10",
    };
    const entity brain = spawn_brain(world, prefab_brain);
    add_to_BrainNumbers(numbers, brain);
    for (int i = 0; i < (int) (sizeof(made) / sizeof(*made)); i++) {
        char line[80];
        snprintf(line, sizeof(line), "%s", made[i]);
        zox_tst_check(brain_do_line(world, brain, numbers, line), "[%s] makes no sense", made[i]);
    }
    return brain;
}

static void neural_held_frames(ecs* world, entity brain, int from, int to) {
    for (int i = from; i < to; i++) {
        if (i % 20 == 19) {
            zox_setm(brain, BrainReward, zox_getv(brain, BrainAction) ? 1 : -1);
        }
        neural_frame(world);
    }
}

static void brain_held_check(ecs* world) {
    enum { before = 41, after = 60 };
    FILE* texts[2] = { tmpfile(), tmpfile() };
    zox_tst_check(texts[0] && texts[1], "no files to write it in");
    if (!texts[0] || !texts[1]) {
        return;
    }
    for (int held = 0; held < 2; held++) {
        BrainNumbers numbers = { 0 };
        const entity brain = neural_held_brain(world, &numbers);
        neural_held_frames(world, brain, 0, before);
        if (held) {
            const entity heard = numbers.value[9];
            brain_hold(world, brain, 1);
            const float said = neuron_signal(world, heard, 0);
            const entity born = spawn_neuron(world, prefab_neuron, brain);
            zox_setv(born, NeuronSense, 1);
            for (int i = 0; i < 7; i++) {
                neural_frame(world);
                zox_tst_check(neuron_signal(world, heard, 0) == said && !neuron_signal(world, born, 0), "held, it goes on");
            }
            neuron_remove(world, born);
            brain_step(world, brain, 3);
            for (int i = 0; i < 6; i++) {
                neural_frame(world);
            }
            zox_tst_check(zox_has(brain, NeuronHeld) && !zox_has(brain, BrainSteps), "let go for [3] frames it isn't held after");
            zox_setm(brain, BrainReward, 0);
            brain_hold(world, brain, 0);
        } else {
            neural_held_frames(world, brain, before, before + 3);
        }
        neural_held_frames(world, brain, before + 3, before + after);
        write_brain(world, brain, &numbers, neural_last(), 1, texts[held]);
        rewind(texts[held]);
        dispose_BrainNumbers(&numbers);
        zox_delete(brain);
    }
    char lines[2][256];
    int count = 0;
    while (fgets(lines[0], 256, texts[0])) {
        count++;
        zox_tst_check(fgets(lines[1], 256, texts[1]) && !strcmp(lines[0], lines[1]), "it's [%s] held it was [%s]", lines[0], lines[1]);
    }
    zox_tst_check(count > 50, "only [%i] lines", count);
    fclose(texts[0]);
    fclose(texts[1]);
}
