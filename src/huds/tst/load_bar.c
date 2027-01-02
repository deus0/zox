// tst: load_bar_progress, the loading bar follows actual near-chunk completion, incrementally and clamped
static byte zox_tst_load_bar_ready(ecs* world) {
    (void) world;
    return 1;
}

// a bare realm's terrain, 25 near chunks to load
static entity zox_tst_load_terrain(ecs* world, entity realm) {
    terrain_lod_near = 2;
    world_height_default = 0;
    const entity terrain = zox_new();
    zox_set_parent(world, terrain, realm);
    zox_setv(terrain, StreamLoaded, 0);
    return terrain;
}

static void zox_tst_load_bar_check(ecs* world) {
    const byte old_near = terrain_lod_near, old_height = world_height_default;
    const entity realm = zox_new(), terrain = zox_tst_load_terrain(world, realm);
    const entity bar = zox_new();
    zox_add(bar, LoadUIBar);
    zox_setv(bar, BarLevel, 1);
    zox_link(world, bar, RealmLink, realm);
    const uint steps[5] = { 0, 1, 5, 25, 50 };
    const float expected[5] = { 0, 0.04f, 0.2f, 1, 1 };
    for (int i = 0; i < 5; i++) {
        zox_setv(terrain, StreamLoaded, steps[i]);
        zox_run(world, zox_id(load_ui_bar_system));
        zox_tst_check(fabsf(zox_getv(bar, BarLevel) - expected[i]) < 0.0001f,
            "loaded [%u/25] gave bar [%.3f], expected [%.2f]", steps[i], zox_getv(bar, BarLevel), expected[i]);
    }
    zox_delete(terrain);
    zox_run(world, zox_id(load_ui_bar_system));
    zox_tst_check(zox_getv(bar, BarLevel) == 0, "with no terrain the bar is at [%.3f], not 0", zox_getv(bar, BarLevel));
    terrain_lod_near = old_near;
    world_height_default = old_height;
    zox_delete(bar);
    zox_delete(realm);
}

// tst: load_chunks_text, the load ui's second line says the near chunks loaded of those it waits for
//  - a text with LoadUIChunks, its terrain's count set by hand: one run writes Chunks [loaded/near] and asks for its draw (Refresh)
//  - the counts the same again asks for nothing: a run each frame leaves the text alone
static void zox_tst_load_chunks_check(ecs* world) {
    const byte old_near = terrain_lod_near, old_height = world_height_default;
    const entity realm = zox_new(), other_realm = zox_new();
    const entity terrain = zox_tst_load_terrain(world, realm), other = zox_tst_load_terrain(world, other_realm);
    zox_setv(other, StreamLoaded, 9);      // another realm's: not the one its text waits for
    const entity text = zox_new();
    zox_add(text, LoadUIChunks);
    zox_add(text, TextData);
    zox_link(world, text, RealmLink, realm);
    zox_setv(terrain, StreamLoaded, 3);
    zox_run(world, zox_id(load_ui_chunks_system));
    char* shown = get_zext_text(zox_get(text, TextData));
    zox_tst_check(shown && !strcmp(shown, "Chunks [3/25]"), "the text says [%s], not Chunks [3/25]", shown ? shown : "");
    free(shown);
    zox_tst_check(zox_has(text, Refresh), "the text changed and asked for no draw");
    zox_remove(text, Refresh);
    zox_run(world, zox_id(load_ui_chunks_system));
    zox_tst_check(!zox_has(text, Refresh), "the same counts asked for a draw again");
    terrain_lod_near = old_near;
    world_height_default = old_height;
    zox_delete(text);
    zox_delete(terrain);
    zox_delete(other);
    zox_delete(realm);
    zox_delete(other_realm);
}

void zox_tsts_load_bar(ecs* world) {
    (void) world;
    zox_tst_add("load_bar_progress", zox_tst_load_bar_ready, zox_tst_load_bar_check, 30);
    zox_tst_set_setup("load_bar_progress", NULL, 1);
    zox_tst_add("load_chunks_text", zox_tst_load_bar_ready, zox_tst_load_chunks_check, 30);
    zox_tst_set_setup("load_chunks_text", NULL, 1);
    zox_tst_set_manual("load_chunks_text");
}
