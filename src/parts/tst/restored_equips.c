// tst: restored_equips, a restored character wears its saved gear again, its bonus counted once (character_restored_equips_system)
//  - bare: a character from a journal (Loaded) with one hat slot, two hats saved as worn (+3 and +5 strength), its strength
//    saved with both (1 + 3 + 5)
//  - one hat goes on its slot, the other isn't worn any more; strength is 1 and the worn one's; its body is combined again
static entity zox_tst_re_character, zox_tst_re_slot, zox_tst_re_strength, zox_tst_re_hats[2];
static int zox_tst_re_frames;

static byte zox_tst_restored_equips_ready(ecs* world) {
    if (++zox_tst_re_frames == 1) {
        const entity strength = zox_tst_gear_realm_stat(world);
        zox_add(strength, StatAttribute);
        const entity character = zox_tst_re_character = zox_new();
        zox_add(character, Loaded);
        zox_setv(character, BodyDirty, zox_generate_body_end);
        zox_tst_re_strength = spawn_stat_attribute(world, character, strength, 9);
        const entity body = zox_new();
        zox_add(body, Body);
        zox_set_parent(world, body, character);
        zox_tst_re_slot = zox_new();
        zox_add(zox_tst_re_slot, Slot);
        zox_add(zox_tst_re_slot, EquipSlot);
        zox_setv(zox_tst_re_slot, SlotType, zox_slot_hat);
        zox_set_parent(world, zox_tst_re_slot, body);
        for (byte i = 0; i < 2; i++) {
            const entity hat = zox_ins_named(world, prefab_item);
            zox_make_prefab(hat);
            zox_setv(hat, SlotType, zox_slot_hat);
            spawn_stat_attribute(world, hat, strength, i ? 5 : 3);
            zox_tst_re_hats[i] = spawn_user_item(world, character, hat);
            zox_add(zox_tst_re_hats[i], Equipped);
        }
        zox_setv(character, GenerateCharacter, zox_dirty_trigger);
    }
    return zox_tst_re_frames >= 8;
}

static void zox_tst_restored_equips_check(ecs* world) {
    const entity worn = zox_get_link(world, zox_tst_re_slot, DataLink);
    const byte second = worn == zox_tst_re_hats[1];
    zox_tst_check(worn && (second || worn == zox_tst_re_hats[0]), "its slot holds [%s], not a saved hat", zox_getn(worn));
    zox_tst_check(zox_has(zox_tst_re_hats[second], Equipped) && !zox_has(zox_tst_re_hats[!second], Equipped),
        "worn tags are [%i] and [%i]", zox_has(zox_tst_re_hats[0], Equipped), zox_has(zox_tst_re_hats[1], Equipped));
    const float strength = zox_getv(zox_tst_re_strength, StatValue), expected = second ? 6 : 4;
    zox_tst_check(strength == expected, "its strength is [%.1f], not [%.1f]", strength, expected);
    zox_tst_check(zox_getv(zox_tst_re_character, BodyDirty) == zox_generate_body_start, "its body isn't combined again");
    zox_delete(zox_tst_re_character);
}

void zox_tsts_restored_equips(ecs* world) {
    (void) world;
    zox_tst_add("restored_equips", zox_tst_restored_equips_ready, zox_tst_restored_equips_check, 10);
    zox_tst_set_setup("restored_equips", NULL, 1);
}
