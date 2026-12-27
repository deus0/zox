// tst: give_item, the one way to give an item (fun/slot_manager.c), one given a frame
//  - a character of an inventory and an actionbar (GivenFirst) made after it, a slot each: 3 of a stone fill the bar,
//    2 more stack on them, 4 of what doesn't stack are one in the inventory, another has no room
//  - run: bash bsh/tst.sh give_item
static entity zox_tst_gi_bar, zox_tst_gi_inventory, zox_tst_gi_stone, zox_tst_gi_tool;
static byte zox_tst_gi_went[4];

static byte zox_tst_give_item_ready(ecs* world) {
    static int step;
    static entity character;
    if (!step) {
        character = zox_new();
        zox_tst_gi_inventory = spawn_slots(world, character, 1);
        zox_add(zox_tst_gi_inventory, Inventory);
        zox_tst_gi_bar = spawn_slots(world, character, 1);
        zox_add(zox_tst_gi_bar, GivenFirst);
        zox_tst_gi_stone = spawn_realm_item2(world, prefab_item_stackable, "fixture stone");
        zox_tst_gi_tool = spawn_realm_item2(world, prefab_item, "fixture tool");
    } else if (step <= 4) {
        const entity item = step <= 2 ? zox_tst_gi_stone : zox_tst_gi_tool;
        const byte counts[] = { 3, 2, 4, 1 };
        zox_tst_gi_went[step - 1] = give_item(world, character, item, counts[step - 1]);
    }
    return step++ > 4;
}

static void zox_tst_give_item_slot(ecs* world, const char* name, entity manager, entity item, byte count) {
    const entity slot = zox_get_child_by_id(world, manager, zox_id(Slot));
    const entity held = zox_valid(slot) ? zox_get_link(world, slot, DataLink) : 0;
    const entity kind = zox_valid(held) ? zox_get_prefab(world, held) : 0;
    zox_tst_check(kind == item && get_item_quantity(world, held) == count, "the %s has [%i] of [%s], expected [%i] of [%s]", name,
        get_item_quantity(world, held), kind ? zox_getn(kind) : "none", count, zox_getn(item));
}

static void zox_tst_give_item_check(ecs* world) {
    zox_tst_give_item_slot(world, "actionbar", zox_tst_gi_bar, zox_tst_gi_stone, 5);
    zox_tst_give_item_slot(world, "inventory", zox_tst_gi_inventory, zox_tst_gi_tool, 1);
    zox_tst_check(zox_tst_gi_went[0] && zox_tst_gi_went[1] && zox_tst_gi_went[2], "an item with room for it wasn't given");
    zox_tst_check(!zox_tst_gi_went[3], "given with no room for it");
}
