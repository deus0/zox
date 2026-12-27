void zox_apps_boot(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_help_arg(world, e);
        zox_add(e, Booted);
    }
}
