// tst: brain_text, a brain written out and read back is the same one
//  - neurons of every setting, a cluster, links in every way between them: its text, and what it says and learns after
//  - a line that makes no sense is refused and does nothing
//  - lines asked of one that's looked into are done by its own numbers, though they move it to another table
static entity neural_read_text(ecs* world, FILE* file, BrainNumbers* numbers) {
    const entity brain = spawn_brain(world, prefab_brain);
    zox_setm(brain, Rate, 0.0001f);
    dispose_BrainNumbers(numbers);
    add_to_BrainNumbers(numbers, brain);
    char line[256];
    int at = 0;
    rewind(file);
    while (fgets(line, sizeof(line), file)) {
        at++;
        zox_tst_check(brain_do_line(world, brain, numbers, line), "line [%i] makes no sense", at);
    }
    return brain;
}

static void brain_asked_check(ecs* world) {
    const entity brain = spawn_brain(world, prefab_brain);
    brain_open(world, brain);
    brain_ask(world, brain, "neuron 1-3 sense 1");
    brain_ask(world, brain, "act 1-3");
    brain_ask(world, brain, "brain rate 0.1 room 9 thinks 15");
    brain_ask(world, brain, "cluster 4 2 thinks 5");
    brain_ask(world, brain, "steer 3 1 sense 0.5");
    brain_ask(world, brain, "pendulum late 0.05 pushes 0 by told");
    zox_run(world, zox_id(brain_lines_system));
    const BrainNumbers* numbers = zox_get(brain, BrainNumbers);
    zox_tst_check(numbers->length == 5 && zox_get(brain, NeuronLinks)->length == 3 && zox_has(numbers->value[3], NeuronSteers),
        "of lines asked for it has [%i] numbers and [%i] outputs", numbers->length, zox_get(brain, NeuronLinks)->length);
    FILE* file = tmpfile();
    zox_tst_check(file, "no file to write it in");
    if (file) {
        char line[256];
        int rates = 0;
        write_brain(world, brain, numbers, neural_last(), 1, file);
        rewind(file);
        while (fgets(line, sizeof(line), file)) {
            rates += strstr(line, "brain") == line && strstr(line, " thinks 15 ");
            rates += strstr(line, "cluster") == line && strstr(line, " thinks 5 ");
            rates += strstr(line, "pendulum height 0.9 late 0.05 pushes 0 by told") == line;
        }
        zox_tst_check(rates == 3, "[%i] of [3] rates and its pendulum are written", rates);
        fclose(file);
    }
    zox_delete(brain);
}

static void brain_text_check(ecs* world) {
    brain_asked_check(world);
    static const char* made[] = {
        "brain rate 0.02 fade 0.7 seed 9", "neuron 1-3 sense 0.5", "neuron 4-7 tanh bias 0.1 hold 0.4 threshold 0.05", "cluster 8 6 rate 0.01 attention 0.5",
        "neuron 8.0-3 relu bias 0.2", "neuron 9 rate 0", "neuron 10-11", "hear 4-7 1-3 ~0.8", "hear 8 4-7 ~0.8", "hear 8.2 8.0-5 ~0.5",
        "hear 9 8.1-2 0.5", "hear 4 9 -0.3", "hear 10-11 8 ~0.3", "hear 10-11 9 ~0.3", "act 10-11", "cut 8.3 4-5", "cut 10 8.1", "remove 6", "steer 4-5 9 sense 0.5", "steer 8 4 activity -0.25", "steer 8 8.1 hold 0.1", "brain attention 1",
        "neuron 2 sense 1",
    };
    FILE* files[2] = { tmpfile(), tmpfile() };
    zox_tst_check(files[0] && files[1], "no files to write it in");
    if (!files[0] || !files[1]) {
        return;
    }
    for (int i = 0; i < (int) (sizeof(made) / sizeof(*made)); i++) {
        fprintf(files[0], "%s\n", made[i]);
    }
    BrainNumbers numbers[2] = { { 0 }, { 0 } };
    entity brains[2];
    brains[0] = neural_read_text(world, files[0], &numbers[0]);
    neural_frame(world);
    write_brain(world, brains[0], &numbers[0], neural_last(), 1, files[1]);
    brains[1] = neural_read_text(world, files[1], &numbers[1]);
    // from the same silence, rewarded once what was before is forgotten
    for (int b = 0; b < 2; b++) {
        char quiet[] = "say 1-11 0";
        zox_tst_check(brain_do_line(world, brains[b], &numbers[b], quiet), "it can't be silenced");
        zox_setm(brains[b], Seed, 7);
        *zox_getm(brains[b], BrainLuck) = (BrainLuck) { 0 };
    }
    for (int frame = 0; frame < 100; frame++) {
        zox_setm(brains[0], BrainReward, frame > 50 && frame % 9 == 8);
        zox_setm(brains[1], BrainReward, frame > 50 && frame % 9 == 8);
        neural_frame(world);
    }
    char lines[2][256];
    FILE* after[2] = { tmpfile(), tmpfile() };
    for (int b = 0; b < 2 && after[b]; b++) {
        write_brain(world, brains[b], &numbers[b], neural_last(), 0, after[b]);
        rewind(after[b]);
    }
    int count = 0;
    while (after[0] && after[1] && fgets(lines[0], 256, after[0])) {
        count++;
        zox_tst_check(fgets(lines[1], 256, after[1]) && !strcmp(lines[0], lines[1]), "it was [%s] read back it's [%s]", lines[0], lines[1]);
    }
    zox_tst_check(count == 1 + 10 + 6 + 47 + 4 + 2, "[%i] lines of it", count);
    static const char* wrong[] = { "neuron", "neuron 0", "neuron 4 tanhh", "neuron 4 bias", "hear 4 40 1", "hear 4 1", "hear 8.9 1 1", "cluster 4 6",
        "cluster 20 0", "say 40 1", "brain rate", "act 6", "steer 4 5", "steer 4 5 sence 1", "steer 8.1 5 sense 1", "steer 40 5 sense 1", "neuron 4 attention 1", "think 4" };
    for (int i = 0; i < (int) (sizeof(wrong) / sizeof(*wrong)); i++) {
        char line[64];
        snprintf(line, sizeof(line), "%s", wrong[i]);
        zox_tst_check(!brain_do_line(world, brains[0], &numbers[0], line), "[%s] was taken", wrong[i]);
    }
    for (int i = 0; i < 2; i++) {
        zox_delete(brains[i]);
        dispose_BrainNumbers(&numbers[i]);
        fclose(files[i]);
        if (after[i]) {
            fclose(after[i]);
        }
    }
}
