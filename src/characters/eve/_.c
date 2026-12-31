static void process_launch_characters(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "characters"), argv)) {
            process_arguments_characters(world, argv, 3);
        }
    }
}

void zox_events_characters(ecs* world) {
    zox_on_add(process_launch_characters, [none] args.ArgInvoke);
}
