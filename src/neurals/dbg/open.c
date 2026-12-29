// a brain that's looked into as it runs, by its text or in a window: its neurons have numbers, and lines can be asked of it
void brain_open(ecs* world, entity brain) {
    if (!zox_has(brain, BrainNumbers)) {
        BrainNumbers numbers = { 0 };
        brain_number_neurons(world, brain, &numbers);
        zox_set_ptr(brain, BrainNumbers, numbers);
        dispose_BrainNumbers(&numbers);
        zox_add(brain, BrainLines);
    }
}

// a line done to it now, by its own numbers
//  - they're off it meanwhile: a line can move the brain to another table, and what's read of it there is gone
byte brain_do(ecs* world, entity brain, char* line) {
    BrainNumbers numbers = *zox_get(brain, BrainNumbers);
    *zox_getm(brain, BrainNumbers) = (BrainNumbers) { 0 };
    const byte done = brain_do_line(world, brain, &numbers, line);
    *zox_getm(brain, BrainNumbers) = numbers;
    return done;
}

static void brain_do_lines(ecs* world, entity brain) {
    BrainLines lines = *zox_get(brain, BrainLines);
    *zox_getm(brain, BrainLines) = (BrainLines) { 0 };
    for (int from = 0, to = 0; to < lines.length; to++) {
        if (lines.value[to] == '\n') {
            char line[256];
            snprintf(line, sizeof(line), "%.*s", to - from, lines.value + from);
            from = to + 1;
            if (!brain_do(world, brain, line)) {
                zox_log("[brain] a line of it makes no sense [%s]", line);
            }
        }
    }
    brain_number_neurons(world, brain, zox_getm(brain, BrainNumbers));
    dispose_BrainLines(&lines);
}

// what was asked of each, then it's off again: immediate, a merge a frame
//  - all are gone through first, a line can move its brain to another table
void brain_lines_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    entity_array_d* brains = create_entity_array_d(initial_dynamic_array_size);
    while (zox_sys_next()) {
        for (int i = 0; i < it->count; i++) {
            entity_array_d_add(brains, it->entities[i]);
        }
    }
    for (size_t i = 0; i < brains->size; i++) {
        brain_do_lines(world, brains->data[i]);
    }
    dispose_entity_array_d(brains);
    zox_disable(it->system);
    zox_sys_on_end();
} zoxd_system(brain_lines_system);

// a line done between two frames, from anywhere on the main thread
void brain_ask(ecs* world, entity brain, const char* line) {
    BrainLines* lines = zox_getm(brain, BrainLines);
    for (const char* at = line; *at; at++) {
        add_to_BrainLines(lines, *at);
    }
    add_to_BrainLines(lines, '\n');
    zox_enable(zox_id(brain_lines_system));
}
