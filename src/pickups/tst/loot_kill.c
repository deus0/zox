// tst: loot_kill, a character killed drops its kind's loot group (character_item_drop_system, sys/drops.c)
//  - bare: a kind (a prefab) linked to a group of one item, and one of a kind with no group: the first dead
//    drops the item, the second nothing
//  - run: bash bsh/tst.sh loot_kill
static entity zox_tst_lk_realms[2], zox_tst_lk_item;

static byte zox_tst_loot_kill_ready(ecs* world) {
    if (zox_tst_lk_item) {
        zox_run(world, zox_id(character_item_drop_system));
        return 1;
    }
    zox_tst_waiting = "the shader a dropped thing's cube is drawn with";
    if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady)) {
        return 0;
    }
    zox_tst_lk_item = zox_tst_bd_item(world);
    for (byte i = 0; i < 2; i++) {
        zox_tst_lk_realms[i] = zox_new();
        const entity kind = zox_new();
        zox_make_prefab(kind);
        zox_add(kind, Character);
        zox_setv(kind, Position3D, float3_zero);
        if (!i) {
            const entity group = spawn_loot_group(world, zox_tst_lk_realms[i], "fixture kill");
            spawn_loot(world, group, zox_tst_lk_item, 100, 1);
            zox_set_link(world, kind, LootLink, group);
        }
        const entity e = zox_ins(world, kind);
        zox_link(world, e, RealmLink, zox_tst_lk_realms[i]);
        zox_add(e, DeathDirty);
    }
    return 0;
}

static void zox_tst_loot_kill_check(ecs* world) {
    for (byte i = 0; i < 2; i++) {
        int dropped = 0;
        zox_each_child(world, zox_tst_lk_realms[i], zox_id(Pickup), pickup) {
            dropped += zox_get_link(world, pickup, ItemLink) == zox_tst_lk_item;
        }
        zox_tst_check(dropped == !i, "a kind with [%i] groups dropped [%i] of its item", !i, dropped);
    }
}

static void zox_tsts_loot_kill(ecs* world) {
    (void) world;
    zox_tst_add("loot_kill", zox_tst_loot_kill_ready, zox_tst_loot_kill_check, 10);
    zox_tst_set_setup("loot_kill", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("loot_kill");       // what drops is drawn, a cube
    zox_tst_set_manual("loot_kill");
}
