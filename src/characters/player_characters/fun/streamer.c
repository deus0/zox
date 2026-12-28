// a player with no screen (--headless): no camera to stream their land round, they're its streamer themselves, kept
//  where their character is (sys/streamer.c)
void player_add_streamer(ecs* world, entity player) {
    prefab_add_streamer(world, player);
    zox_setv(player, Position3D, float3_zero);
}

// what a player's land streams round: their camera, or themselves with none, 0 neither
static inline entity player_streamer(ecs* world, entity player) {
    const entity camera = zox_get_link(world, player, CameraLink);
    return zox_valid(camera) ? camera : zox_has(player, Streamer) ? player : 0;
}
