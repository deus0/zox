// a bare realm with the stat definitions every character is given, made of the stat prefabs (no game's)
//  - a soul, a health, an energy and a mana, a regen, a speed (a tenth a level), an intelligence and a base
entity zox_tst_realm_stat(ecs* world, entity realm, entity prefab, entity tag) {
    const entity e = zox_prefab_from_parent(world, prefab);
    if (tag) {
        zox_add_id(e, tag);
    }
    zox_set_parent(world, e, realm);
    return e;
}

entity zox_tst_realm_stats(ecs* world) {
    const entity realm = zox_new();
    zox_tst_realm_stat(world, realm, prefab_stat_level, zox_id(StatSoul));
    zox_tst_realm_stat(world, realm, prefab_stat_state, zox_id(StatHealth));
    zox_tst_realm_stat(world, realm, prefab_stat_state, 0);
    zox_tst_realm_stat(world, realm, prefab_stat_state, 0);
    zox_tst_realm_stat(world, realm, prefab_stat_regen, 0);
    const entity speed = zox_tst_realm_stat(world, realm, prefab_stat_base, zox_id(StatSpeed));
    zox_set(speed, StatScaleAmount, { 0.1f });
    zox_tst_realm_stat(world, realm, prefab_stat_base, zox_id(StatIntelligence));
    zox_tst_realm_stat(world, realm, prefab_stat_base, 0);
    return realm;
}
