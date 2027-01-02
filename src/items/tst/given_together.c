// tst: items_given_together, items given to one in the same frame all go in (fun/slot_manager.c)
//  - an inventory of three slots: 2 and 3 of a stone, and two tools, given in one frame: a stack of 5 and a slot each. A third tool has no room
//  - the frame after, 1 and 1 more of the stone: 7
//  - deferred, as in the system a pickup arrives by: nothing given is there till the merge
//  - run: bash bsh/tst.sh items_given_together
static entity zox_tst_gt_inventory, zox_tst_gt_items[4];
static byte zox_tst_gt_went[7];

static byte zox_tst_gt_ready(ecs* world) {
    static int step;
    static entity character;
    const entity* items = zox_tst_gt_items;     // the stone, then the tools
    if (!step) {
        character = zox_new();
        zox_tst_gt_inventory = spawn_slots(world, character, 3);
        zox_add(zox_tst_gt_inventory, Inventory);
        zox_tst_gt_items[0] = spawn_realm_item2(world, prefab_item_stackable, "fixture stone");
        zox_tst_gt_items[1] = spawn_realm_item2(world, prefab_item, "fixture tool");
        zox_tst_gt_items[2] = spawn_realm_item2(world, prefab_item, "fixture other tool");
        zox_tst_gt_items[3] = spawn_realm_item2(world, prefab_item, "fixture third tool");
    } else if (step == 1) {
        const byte given[][2] = { { 0, 2 }, { 1, 1 }, { 0, 3 }, { 2, 1 }, { 3, 1 } };
        zox_defer_begin();
        for (byte i = 0; i < 5; i++) {
            zox_tst_gt_went[i] = give_item(world, character, items[given[i][0]], given[i][1]);
        }
        zox_defer_end();
    } else if (step == 2) {
        zox_defer_begin();
        zox_tst_gt_went[5] = give_item(world, character, items[0], 1);
        zox_tst_gt_went[6] = give_item(world, character, items[0], 1);
        zox_defer_end();
    }
    return step++ > 2;
}

static void zox_tst_gt_check(ecs* world) {
    const byte expected[] = { 7, 1, 1 };
    entity slots[3] = { 0 };
    zox_get_children_by_id(world, zox_tst_gt_inventory, slots, 3, zox_id(Slot));
    for (byte i = 0; i < 3; i++) {
        byte held = 0;
        for (byte j = 0; j < 3; j++) {
            const entity item = zox_valid(slots[j]) ? zox_get_link(world, slots[j], DataLink) : 0;
            if (zox_valid(item) && zox_get_prefab(world, item) == zox_tst_gt_items[i]) {
                held += get_item_quantity(world, item);
            }
        }
        zox_tst_check(held == expected[i], "[%i] of [%s] held, expected [%i]", held, zox_getn(zox_tst_gt_items[i]), expected[i]);
    }
    zox_tst_check(!zox_tst_gt_went[4], "given with no room for it");
    for (byte i = 0; i < 7; i++) {
        zox_tst_check(i == 4 || zox_tst_gt_went[i], "one with room for it wasn't given [%i]", i);
    }
}

void zox_tsts_items_given_together(ecs* world) {
    (void) world;
    zox_tst_add("items_given_together", zox_tst_gt_ready, zox_tst_gt_check, 10);
}
