// a realm's day: its sun, low in the sky of sunset's colour, and its game's skybox of a palette by day and in the menus
void spawn_day_sky(ecs* world, entity realm, color_rgb sunset, SkyPalette day) {
    spawn_sun(world, realm, sunset);
    const entity game = zox_get_link(world, realm, GameLink);
    initialize_game_sky(world, game, spawn_skybox(world, game, shader_skybox), day, day);
}
