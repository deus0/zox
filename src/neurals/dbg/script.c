// --brain <file>: a brain made, run, shown things and edited by the lines of a file, then quits (bsh/tools/brain.sh)
//  - a line that isn't about time or paper is brain_do_line's. All up to the next run or play are done between two frames
//  - its frames are the program's, 1/60 of a second each, thought through on all the workers as in a game

static void brain_script_print(ecs* world, BrainScript* script, byte all, FILE* stream) {
    BrainNumbers* numbers = zox_getm(script->brain, BrainNumbers);
    brain_number_neurons(world, script->brain, numbers);
    write_brain(world, script->brain, numbers, neural_now(), all, stream);
}

static byte brain_file_has(FILE* file, const char* wanted) {
    char line[256];
    rewind(file);
    while (fgets(line, sizeof(line), file)) {
        if (!strcmp(line, wanted)) {
            return 1;
        }
    }
    return 0;
}

static void brain_print_missing(FILE* from, FILE* in, const char* mark) {
    char line[256];
    rewind(from);
    while (fgets(line, sizeof(line), from)) {
        const long at = ftell(from);
        if (!brain_file_has(in, line)) {
            printf("%s %s", mark, line);
        }
        fseek(from, at, SEEK_SET);
    }
}

// each line that's not as it was at the last print or changes, before and after
static void brain_script_changes(ecs* world, BrainScript* script, byte shown) {
    FILE* now = tmpfile();
    if (!now) {
        return;
    }
    brain_script_print(world, script, 0, now);
    if (shown && script->before) {
        brain_print_missing(script->before, now, "-");
        brain_print_missing(now, script->before, "+");
    }
    if (script->before) {
        fclose(script->before);
    }
    script->before = now;
}

static FILE* brain_script_open(const BrainScript* script, const char* name, const char* mode) {
    char path[512];
    snprintf(path, sizeof(path), "%s%s", *name == '/' ? "" : script->folder, name);
    return fopen(path, mode);
}

// the next line of what it's shown: frames, what each sense gets in order, and = the action wanted at the end of them
static byte brain_script_show(ecs* world, BrainScript* script) {
    char line[256];
    char* what = NULL;
    while (!what) {
        if (!fgets(line, sizeof(line), script->inputs)) {
            script->played++;
            if (script->asked && script->played * 10 / script->times != (script->played - 1) * 10 / script->times) {
                printf("# played %i of %i: %i of %i right, the usual reward %.3f\n", script->played, script->times, script->right,
                    script->asked, zox_getv(script->brain, BrainUsual));
                script->asked = script->right = 0;
            }
            if (script->played == script->times) {
                fclose(script->inputs);
                script->inputs = NULL;
                return 1;
            }
            rewind(script->inputs);
            continue;
        }
        line[strcspn(line, "#\r\n")] = 0;
        char* save;
        what = strtok_r(line, " ", &save);
        if (!what) {
            continue;
        }
        script->run = atoi(what);
        script->wanted = -1;
        const BrainNumbers* numbers = zox_get(script->brain, BrainNumbers);
        int number = 1;
        while ((what = strtok_r(NULL, " ", &save)) && *what != '=') {
            while (number < numbers->length && !(zox_alive(numbers->value[number]) && zox_has(numbers->value[number], NeuronSense))) {
                number++;
            }
            float value;
            if (number >= numbers->length || !brain_read_number(what, &value)) {
                return 0;
            }
            zox_setm(numbers->value[number++], NeuronSense, value);
        }
        if (what) {
            const char* wanted = what[1] ? what + 1 : strtok_r(NULL, " ", &save);
            script->wanted = wanted ? atoi(wanted) : -1;
        }
        return script->run > 0;
    }
    return 0;
}

static void brain_script_judge(ecs* world, BrainScript* script) {
    if (script->wanted < 0) {
        return;
    }
    const byte right = zox_getv(script->brain, BrainAction) == script->wanted;
    script->asked++;
    script->right += right;
    zox_setm(script->brain, BrainReward, right ? 1 : -1);
    script->wanted = -1;
}

// 0 if the line makes no sense
static byte brain_script_line(ecs* world, BrainScript* script, char* line) {
    char word[16] = "";
    char name[200] = "";
    int number = 0;
    const int words = sscanf(line, "%15s %199s %i", word, name, &number);
    if (!strcmp(word, "run")) {
        script->run = atoi(name);
        return script->run > 0;
    }
    if (!strcmp(word, "play")) {
        script->inputs = brain_script_open(script, name, "r");
        script->times = words == 3 ? number : 1;
        script->played = script->asked = script->right = 0;
        return script->inputs && script->times > 0;
    }
    if (!strcmp(word, "show")) {
        if (script->watched) {
            snprintf(script->show, sizeof(script->show), "%s", line + strcspn(line, " \n"));
        }
        return 1;
    }
    if (!strcmp(word, "print")) {
        printf("# frame %i\n", script->frame);
        brain_script_print(world, script, !strcmp(name, "all"), stdout);
        brain_script_changes(world, script, 0);
        return 1;
    }
    if (!strcmp(word, "changes")) {
        printf("# frame %i, changed since:\n", script->frame);
        brain_script_changes(world, script, 1);
        return 1;
    }
    if (!strcmp(word, "save") || !strcmp(word, "graph")) {
        FILE* file = brain_script_open(script, name, "w");
        if (file && *word == 'g') {
            brain_number_neurons(world, script->brain, zox_getm(script->brain, BrainNumbers));
            write_brain_graph(world, script->brain, zox_get(script->brain, BrainNumbers), neural_now(), file);
        } else if (file) {
            brain_script_print(world, script, 1, file);
        }
        if (file) {
            fclose(file);
        }
        return file != NULL;
    }
    return brain_do(world, script->brain, line);
}

static void brain_script_end(BrainScript* script, byte good) {
    if (!good) {
        zox_loge("the brain's line [%i] makes no sense, or what it names isn't there", script->line);
        zox_exit_code = EXIT_FAILURE;
    }
    fclose(script->lines);
    if (script->before) {
        fclose(script->before);
    }
    if (script->inputs) {
        fclose(script->inputs);
    }
    *script = (BrainScript) { .brain = script->brain, .watched = script->watched };
    if (!script->watched) {
        engine_end();
    }
}

void brain_script_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        BrainScript* script = zox_getm(e, BrainScript);
        if (!script->lines) {
            continue;
        }
        if (script->run) {
            script->run--;
            script->frame++;
        }
        byte good = 1;
        while (good && !script->run && !script->show[0]) {
            if (script->inputs) {
                brain_script_judge(world, script);
                good = brain_script_show(world, script);
                continue;
            }
            char line[512];
            if (!fgets(line, sizeof(line), script->lines)) {
                break;
            }
            script->line++;
            good = brain_script_line(world, script, line);
        }
        if (!script->run && !script->show[0]) {
            fflush(stdout);
            brain_script_end(script, good);
        }
    }
    zox_sys_on_end();
} zoxd_system(brain_script_system);

entity spawn_brain_script(ecs* world, const char* path, byte watched) {
    BrainScript script = { .lines = fopen(path, "r"), .wanted = -1, .watched = watched };
    if (!script.lines) {
        zox_loge("no brain at [%s]", path);
        zox_exit_code = EXIT_FAILURE;
        engine_end();
        return 0;
    }
    const char* slash = strrchr(path, '/');
    snprintf(script.folder, sizeof(script.folder), "%.*s", slash ? (int) (slash - path) + 1 : 0, path);
    zox_module_loop_requested = 1;
    script.brain = spawn_brain(world, prefab_brain);
    const entity e = zox_new();
    zox_set_ptr(e, BrainScript, script);
    brain_open(world, script.brain);
    zox_setv(e, FastStep, 1 / 60.0f);
    zox_setv(e, FastLeft, 1e9);
    zox_enable(zox_id(brain_script_system));
    return e;
}

static void process_launch_brain(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "neurals"), argv)) {
            spawn_brain_script(world, argv[2], 0);
        }
    }
}
