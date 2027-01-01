static void process_launch_saves(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "saves"), argv)) {
            process_arguments_saves(world, argv, 3);
        }
    }
}

void zox_events_saves(ecs* world) {
    zox_on_add(process_launch_saves, [none] args.ArgInvoke);
}