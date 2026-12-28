// tst: kind_wears, a character is made wearing its kind's items (WearLinks, sys/character.c equip_worn_items)
//  - no realm: a kind wearing a hat and a cane, one of it with a body of three gear slots (a hat's, with a hat on it, a
//    hand's and a shirt's)
//  - each goes in the slot that takes it, in place of what was there, the shirt's left empty; a kind of none changes nothing
//  - run: bash bsh/tst.sh kind_wears
static entity zox_tst_kw_slots[3], zox_tst_kw_items[2], zox_tst_kw_old;
static int zox_tst_kw_step;

static entity zox_tst_kw_item(ecs* world, byte type) {
    const entity e = zox_new();
    zox_make_prefab(e);
    zox_add(e, Item);
    zox_setv(e, SlotType, type);
    return e;
}

static byte zox_tst_kind_wears_ready(ecs* world) {
    const byte types[3] = { zox_slot_hat, zox_slot_held, zox_slot_shirt };
    if (zox_tst_kw_step++) {
        return zox_tst_kw_step > 2;
    }
    const entity kind = zox_new(), plain = zox_new();
    zox_make_prefab(kind);
    zox_make_prefab(plain);
    for (byte i = 0; i < 2; i++) {
        zox_tst_kw_items[i] = zox_tst_kw_item(world, types[i]);
        zox_link(world, kind, WearLinks, zox_tst_kw_items[i]);
    }
    const entity character = zox_ins(world, kind), chest = zox_new();
    zox_set_parent(world, chest, character);
    zox_add(chest, Slot);
    for (byte i = 0; i < 3; i++) {
        zox_tst_kw_slots[i] = spawn_equip_slot(world, chest, body_anchor_top, types[i]);
    }
    zox_tst_kw_old = spawn_user_item(world, character, zox_tst_kw_item(world, zox_slot_hat));
    zox_set_link(world, zox_tst_kw_slots[0], DataLink, zox_tst_kw_old);
    zox_tst_check(!equip_worn_items(world, zox_ins(world, plain), chest), "a kind that wears nothing changed its slots");
    zox_tst_check(equip_worn_items(world, character, chest), "the kind's items weren't worn");
    return 0;
}

static void zox_tst_kind_wears_check(ecs* world) {
    for (byte i = 0; i < 2; i++) {
        const entity worn = zox_get_link(world, zox_tst_kw_slots[i], DataLink);
        zox_tst_check(zox_valid(worn) && zox_get_prefab(world, worn) == zox_tst_kw_items[i], "slot [%i] doesn't hold its kind's item", i);
    }
    zox_tst_check(!zox_valid(zox_tst_kw_old), "the hat it had is still there");
    zox_tst_check(!zox_valid(zox_get_link(world, zox_tst_kw_slots[2], DataLink)), "a slot its kind has nothing for was filled");
}

void zox_tsts_kind_wears(ecs* world) {
    zox_tst_add("kind_wears", zox_tst_kind_wears_ready, zox_tst_kind_wears_check, 30);
    zox_tst_set_setup("kind_wears", NULL, 1);
}
