// the inputs' events, after the systems and the tools they call

// a test run (--tst) reads no real keyboard (zox_keyboard_fake)
void process_arguments_inputs(ecs* world, char* args[], int count) {
    (void) world;
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "--tst") == 0) {
            zox_keyboard_fake = 1;
        }
    }
}

void process_launch_inputs(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "inputs"), argv)) {
            process_arguments_inputs(world, argv, 3);
        }
    }
}

static void inputs_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        inputs_settings(world, it->entities[i]);
    }
}

void zox_events_inputs(ecs* world) {
    zox_on_add(inputs_settings_on_dirty, [none] settings.Setting, [none] core.Dirty);
    zox_on_add(inputs_settings_event, [none] settings.Settings, [none] core.Initialize);
    zox_on_add(process_launch_inputs, [none] args.ArgInvoke);
}