static void process_launch_musics(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "musics"), argv)) {
            process_arguments_musics(world, argv, 3);
        }
    }
}

void zox_events_musics(ecs* world) {
    zox_on_add(realm_instruments_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_on_add(process_launch_musics, [none] args.ArgInvoke);
}
