// tst: chest_fill, a chest is filled from its loot group (fun/open.c chest_loot_group, chest_fill)
//  - its own group before its block kind's, its kind's with none of its own, none with neither
//  - bare slots and two items: what the group gives is in its first slots, as many as it gave, the others empty
//  - run: bash bsh/tst.sh chest_fill
static entity zox_tst_cf_own, zox_tst_cf_kinds, zox_tst_cf_chest, zox_tst_cf_plain, zox_tst_cf_kind, zox_tst_cf_bare;
static entity zox_tst_cf_items[2], zox_tst_cf_slots[chest_slots_count];

static byte zox_tst_chest_fill_ready(ecs* world) {
    const entity realm = zox_new();
    zox_tst_cf_own = spawn_loot_group(world, realm, "fixture own");
    zox_tst_cf_kinds = spawn_loot_group(world, realm, "fixture kinds");
    for (byte i = 0; i < 2; i++) {
        zox_tst_cf_items[i] = spawn_realm_item2(world, prefab_item_stackable, "fixture item");
        spawn_loot(world, zox_tst_cf_own, zox_tst_cf_items[i], 100, 1);
    }
    zox_tst_cf_chest = zox_new();
    zox_tst_cf_plain = zox_new();
    zox_tst_cf_kind = zox_new();
    zox_tst_cf_bare = zox_new();
    zox_set_link(world, zox_tst_cf_chest, LootLink, zox_tst_cf_own);
    zox_set_link(world, zox_tst_cf_kind, LootLink, zox_tst_cf_kinds);
    const entity contents = zox_new();
    for (byte i = 0; i < chest_slots_count; i++) {
        zox_tst_cf_slots[i] = zox_new();
        zox_add(zox_tst_cf_slots[i], Slot);
    }
    chest_fill(world, contents, zox_tst_cf_slots, zox_tst_cf_own, 666);
    return 1;
}

static void zox_tst_chest_fill_check(ecs* world) {
    zox_tst_check(chest_loot_group(world, zox_tst_cf_chest, zox_tst_cf_kind) == zox_tst_cf_own, "a chest's own group isn't its loot's");
    zox_tst_check(chest_loot_group(world, zox_tst_cf_plain, zox_tst_cf_kind) == zox_tst_cf_kinds, "one with none of its own isn't its kind's");
    zox_tst_check(!chest_loot_group(world, zox_tst_cf_plain, zox_tst_cf_bare), "one with neither has a group");
    for (byte i = 0; i < chest_slots_count; i++) {
        const entity item = zox_get_link(world, zox_tst_cf_slots[i], DataLink);
        const entity kind = item ? zox_get_prefab(world, item) : 0;
        zox_tst_check(kind == (i < 2 ? zox_tst_cf_items[i] : 0), "slot [%i] has [%s]", i, kind ? zox_getn(kind) : "none");
    }
}
