// tst: debuff_stat, a debuff a kind has from birth multiplies its characters' speed while it's on (StatMultiplier, BornDebuffLinks)
//  - bare: a realm's speed stat, a kind of character with a debuff that halves it, one character of it with that stat
//  - on it's half, a level more is half of the more, off it's the whole stat; the stat itself never changes
//  - run: bash bsh/tst.sh debuff_stat
static float zox_tst_ds_speed(ecs* world, entity e) {
    zox_run(world, zox_id(character_speed_system));
    return zox_getv(e, CharacterSpeed);
}

static byte zox_tst_debuff_stat_ready(ecs* world) {
    const entity realm = zox_new();
    const entity speed = zox_new(), other = zox_new();
    zox_make_prefab(speed);
    zox_make_prefab(other);
    zox_add(speed, Stat);
    zox_add(speed, StatSpeed);
    zox_setv(speed, StatValue, 0.8f);
    zox_add(other, Stat);
    const entity kind = zox_new();
    zox_make_prefab(kind);
    zox_link(world, kind, BornDebuffLinks, spawn_realm_debuff_stat(world, realm, "tst_slow", speed, 0.5f, 0, color_white));
    zox_link(world, kind, BornDebuffLinks, spawn_realm_debuff_stat(world, realm, "tst_other", other, 0.1f, 0, color_white));

    const entity e = zox_ins(world, kind);
    zox_add(e, Character);
    zox_setv(e, CharacterSpeed, 1);
    const entity stat = zox_ins(world, speed);
    zox_set_parent(world, stat, e);
    zox_tst_check(zox_tst_ds_speed(world, e) == 0.8f, "with no debuff its speed is [%.2f], not 0.8", zox_getv(e, CharacterSpeed));
    zox_add(e, Initialize);
    zox_run(world, zox_id(born_debuffs_system));
    zox_tst_check(zox_tst_ds_speed(world, e) == 0.4f, "born with it its speed is [%.2f], not 0.4", zox_getv(e, CharacterSpeed));
    zox_setv(stat, StatValue, 1);
    zox_tst_check(zox_tst_ds_speed(world, e) == 0.5f, "a level on its speed is [%.2f], not 0.5", zox_getv(e, CharacterSpeed));
    zox_tst_check(zox_getv(stat, StatValue) == 1, "its stat was changed to [%.2f]", zox_getv(stat, StatValue));
    entity_array_d* debuffs = zox_children_collect(world, e, zox_id(StatMultiplier));
    zox_tst_check(debuffs->size == 2, "it has [%zu] debuffs, not its kind's 2", debuffs->size);
    for (size_t i = 0; i < debuffs->size; i++) {
        zox_delete(debuffs->data[i]);
    }
    dispose_entity_array_d(debuffs);
    zox_tst_check(zox_tst_ds_speed(world, e) == 1, "with it off its speed is [%.2f], not 1", zox_getv(e, CharacterSpeed));
    zox_delete(e);
    zox_delete(realm);
    return 1;
}

static void zox_tsts_debuff_stat(void) {
    zox_tst_add("debuff_stat", zox_tst_debuff_stat_ready, NULL, 10);
    zox_tst_set_setup("debuff_stat", NULL, 1);
    zox_tst_set_manual("debuff_stat");
}
