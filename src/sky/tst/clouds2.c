// tst: clouds2, a 2D realm's clouds (sky2/ins/clouds.c, sky2/sys/clouds.c)
//  - as many as asked, as far back and up as asked, the further the bigger; the same seed the same clouds; once a realm
//  - its CloudCentre follows who its terrain's made round, a cloud left behind wraps to its other side
//  - run: bash bsh/tst.sh clouds2
static entity zox_tst_clouds2_realm(ecs* world, const Clouds2* clouds) {
    const entity realm = zox_new();
    zox_setv(realm, Seed, 7);
    spawn_clouds2(world, realm, texture_graph_fill, clouds);
    spawn_clouds2(world, realm, texture_graph_fill, clouds);
    return realm;
}

static void zox_tst_clouds2_check(ecs* world) {
    const Clouds2 clouds = { .count = 9, .looks = 3, .nearest = 10, .furthest = 20, .low = 2, .high = 6, .field = 50, .pixel = 0.1f, .view = 5 };
    const entity realm = zox_tst_clouds2_realm(world, &clouds), again = zox_tst_clouds2_realm(world, &clouds);
    entity_array_d* made = zox_children_collect(world, realm, zox_id(Cloud));
    entity_array_d* same = zox_children_collect(world, again, zox_id(Cloud));
    zox_tst_check(made->size == clouds.count && same->size == clouds.count, "[%i] clouds, not [%i]", (int) made->size, clouds.count);
    for (size_t i = 0; i < made->size && i < same->size; i++) {
        const entity e = made->data[i];
        const float2 at = zox_getv(e, Position2), other = zox_getv(same->data[i], Position2);
        const float back = -zox_getv(e, PictureDepth);
        zox_tst_check(at.x == other.x && at.y == other.y, "cloud [%i] is elsewhere by the same seed", (int) i);
        zox_tst_check(at.y >= clouds.low && at.y <= clouds.high && back >= clouds.nearest && back <= clouds.furthest && zox_getv(e, Scale1) > 0 &&
            zox_get_link(world, e, MeshTextureLink), "cloud [%i] is [%f] up, [%f] back", (int) i, at.y, back);
        zox_tst_check(!i || zox_getv(e, Scale1) > zox_getv(made->data[i - 1], Scale1), "cloud [%i], further, is no bigger", (int) i);
    }
    const entity terrain = zox_new(), streamer = zox_new();
    zox_set_parent(world, terrain, realm);
    zox_setv(streamer, Position2, ((float2) { 1030, 4 }));
    zox_setv(streamer, StreamerFar, 1);
    zox_set_link(world, streamer, StreamLink, terrain);
    zox_run(world, zox_id(cloud2_centre_system));
    zox_run(world, zox_id(cloud2_drift_system));
    zox_tst_check(zox_getv(realm, CloudCentre).x == 1030, "its centre is at [%f]", zox_getv(realm, CloudCentre).x);
    for (size_t i = 0; i < made->size; i++) {
        const float x = zox_getv(made->data[i], Position2).x;
        zox_tst_check(float_abs(x - 1030) <= clouds.field + 0.01f, "cloud [%i] was left at [%f]", (int) i, x);
    }
    dispose_entity_array_d(made);
    dispose_entity_array_d(same);
    zox_delete(streamer);
    zox_delete(realm);
    zox_delete(again);
}

static void zox_tsts_clouds2(void) {
    zox_tst_add("clouds2", zox_tst_maths_ready, zox_tst_clouds2_check, 10);
    zox_tst_set_setup("clouds2", NULL, 1);
}
