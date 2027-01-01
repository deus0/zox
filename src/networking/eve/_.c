static void process_launch_networking(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "networking"), argv)) {
            process_arguments_networking(world, argv, 3);
        }
    }
}

void zox_events_networking(ecs* world) {
    zox_on_add(process_launch_networking, [none] args.ArgInvoke);
    zox_on_add(networking_boot_event, [none] core.Booted);
}