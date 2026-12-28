// the scene's sky and fog are the world's now: its realm can come and go while it's open
//  - reached for in the game's camera: only that one has them, set once as a biome's entered
static void scene_sky_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const entity game = main_cameras[0];
    zox_sys_begin();
    zox_sys_out(FogColor);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(FogColor, fog);
        if (zox_valid(game) && zox_has(game, FogColor)) {
            fog->value = zox_getv(game, FogColor);
        }
        if (zox_valid(local_realm) && zox_get_link(world, e, RealmLink) != local_realm) {
            zox_set_link(world, e, RealmLink, local_realm);
        }
    }
    zox_sys_on_end();
} zoxd_system(scene_sky_system);
