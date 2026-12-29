// --npc-range <chunks>: how far npcs spawn, the "Npc Range" setting, i.e. a whole town's for a picture of it
static void process_launch_npc_range(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "npcs"), argv) && !strcmp(argv[1], "--npc-range")) {
            character_spawn_distance = int_max(character_spawn_distance_limits.x, int_min(character_spawn_distance_limits.y, atoi(argv[2])));
            zox_settings_set_by_args("Npc Range");
        }
    }
}

static void spawn_npc_range_arg(ecs* world) {
    static const char* launch_args[] = { "--npc-range" };
    spawn_launch_args(world, zox_lookup(world, "npcs"), launch_args, 1);
    zox_on_add(process_launch_npc_range, [none] args.ArgInvoke);
}
