// tst: map_position, a map's pieces follow the tunk its player's camera streams at (sys/update.c)
//  - a terrain of two bare tunks, a map of one piece over it, its player's camera at the first tunk
//  - the system runs on it: the piece is linked to that tunk and asked for its texture, the map's position is the camera's
//  - the camera moves to the second: the piece is linked to it only. Run again with nothing moved it asks for nothing more
static byte zox_tst_map_position_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_map_position_check(ecs* world) {
    const entity terrain = zox_new();
    TunkLinks links = { .value = create_int2_hashmap(32) };
    zox_set_ptr(terrain, TunkLinks, links);
    dispose_TunkLinks(&links);
    const entity tunks[2] = { zox_new(), zox_new() };
    for (int i = 0; i < 2; i++) {
        int2_hashmap_add(zox_getm(terrain, TunkLinks)->value, (int2) { i, 0 }, tunks[i]);
    }
    const entity camera = zox_new(), player = zox_new(), map = zox_new(), body = zox_new(), piece = zox_new();
    zox_setv(camera, StreamPosition2, ((int2) { 0, 0 }));
    zox_link(world, player, CameraLink, camera);
    zox_add(map, Map);
    zox_setv(map, MapPosition, ((int2) { 99, 99 }));
    zox_link(world, map, PlayerLink, player);
    zox_link(world, map, TerrainLink, terrain);
    zox_add(body, WindowBody);
    zox_set_parent(world, body, map);
    zox_setv(piece, MapPiecePosition, int2_zero);
    zox_set_parent(world, piece, body);
    zox_run(world, zox_id(map_position_system));
    zox_tst_check(zox_get_link(world, piece, TunkLink) == tunks[0], "the piece is not on the tunk the camera is at");
    zox_tst_check(zox_has(piece, GenerateTunkTexture), "the piece was not asked for its texture");
    zox_tst_check(int2_equals(zox_getv(map, MapPosition), int2_zero), "the map is not where the camera is");
    zox_remove(piece, GenerateTunkTexture);
    zox_run(world, zox_id(map_position_system));
    zox_tst_check(!zox_has(piece, GenerateTunkTexture), "nothing moved but the piece was asked for its texture again");
    zox_setv(camera, StreamPosition2, ((int2) { 1, 0 }));
    zox_run(world, zox_id(map_position_system));
    zox_tst_check(zox_get_link(world, piece, TunkLink) == tunks[1] && !zox_is_linked(world, piece, TunkLink, tunks[0]),
        "the piece did not move to the next tunk");
    zox_delete(map);
    zox_delete(terrain);
    zox_delete(player);
    zox_delete(camera);
}
