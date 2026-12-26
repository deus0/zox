// tst: world_height, each realm's land goes by its own WorldHeight (realms), bare entities
//  - two realms, 2 and 8 chunks tall, a terrain each: the taller's land scales 4 times the other's
//  - another default (a new realm's) changes neither, only a terrain with no realm
//  - run: bash bsh/tst.sh world_height
static byte zox_tst_world_height_ready(ecs* world) {
    (void) world;
    return 1;
}

static entity zox_tst_world_height_terrain(ecs* world, byte height) {
    const entity realm = zox_new();
    zox_setv(realm, WorldHeight, height);
    const entity terrain = zox_new();
    zox_set_parent(world, terrain, realm);
    return terrain;
}

static void zox_tst_world_height_check(ecs* world) {
    const entity low = zox_tst_world_height_terrain(world, 2), tall = zox_tst_world_height_terrain(world, 8);
    const entity bare = zox_new();
    const byte before = world_height_default;
    for (byte height = 3; height <= 5; height += 2) {
        world_height_default = height;
        const float a = terrain_climate_begin(world, low, 666, 16).scale, b = terrain_climate_begin(world, tall, 666, 16).scale;
        zox_tst_check(world_height(world, low) == 2 && world_height(world, tall) == 8,
            "realms 2 and 8 tall read [%i] and [%i], a new one's [%i]", world_height(world, low), world_height(world, tall), height);
        zox_tst_check(a > 0 && b == a * 4, "their land scales by [%f] and [%f]", a, b);
        zox_tst_check(world_height(world, bare) == height, "a terrain with no realm is [%i] tall, not a new realm's [%i]", world_height(world, bare), height);
    }
    world_height_default = before;
    zox_delete(zox_get_parent(world, low));
    zox_delete(zox_get_parent(world, tall));
    zox_delete(bare);
}
