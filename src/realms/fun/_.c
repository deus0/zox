// is a realm generating, or held to start again: what waits on a done realm asks this
byte realm_generating(ecs* world, entity realm) {
    return zox_has(realm, Generating) || zox_has(realm, RealmGeneratePending);
}

// A realm starts generating (core Generating, src/_/fun/generate.c): each step's observer adds its work, a game's
//  steps in the game (zoxel's src/<module>/sys)
//  - one still generating is held (RealmGeneratePending) and starts again once it's done
void realm_generate_start(ecs* world, entity realm) {
    if (realm_generating(world, realm)) {
        zox_add(realm, RealmGeneratePending);
        return;
    }
    zox_add(realm, Generating);
}

// a realm's WorldHeight; one without (none, or a test's bare one) is as a new realm's
static inline byte realm_world_height(ecs* world, entity realm) {
    return zox_valid(realm) && zox_has(realm, WorldHeight) ? zox_getv(realm, WorldHeight) : world_height_default;
}

// a terrain's, its realm's
static inline byte world_height(ecs* world, entity terrain) {
    return realm_world_height(world, zox_valid(terrain) ? zox_get_parent(world, terrain) : 0);
}

// what's picked for a realm before it's made, given to another (the new realm menu's made again by a typed seed, a room's)
void realm_copy_choices(ecs* world, entity from, entity to) {
    zox_setv(to, WorldHeight, realm_world_height(world, from));
    if (zox_has(from, WorldBlockTrees)) {
        zox_add(to, WorldBlockTrees);
    } else {
        zox_remove(to, WorldBlockTrees);
    }
}

// the land's scale: its heights, hills' spread, biomes and lakes grow with its world's height, the sea with them
//  (heights/sys/landfill.c), so a taller world feels the same, bigger; 1 at 4
static inline float terrain_world_scale(byte height) {
    return height / 4.0f;
}
