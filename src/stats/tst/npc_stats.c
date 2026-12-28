// tst: npc_stats, a character is given each of its realm's base stats once, its energy and mana full (stats/sys/character.c)
//  - a bare realm of stat definitions and a bare character, given its stats by hand at a level and a health
byte zox_tst_npc_stats_ready(ecs* world) {
    const entity realm = zox_tst_realm_stats(world);
    const entity e = zox_new();
    fill_character_base_stats(world, e, realm, 2, 7, 0);
    fill_character_base_stats(world, e, realm, 2, 7, 0);    // given again it has them all
    int definitions = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity definition = it.entities[i];
            definitions++;
            int found = 0;
            iter it2 = zox_children(world, e);
            while (zox_children_next(it2)) {
                for (int j = 0; j < it2.count; j++) {
                    const entity stat = it2.entities[j];
                    if (!is_realm_stat_of(world, stat, definition)) {
                        continue;
                    }
                    found++;
                    zox_tst_check(zox_get_parent(world, stat) == e, "a stat isn't its character's child");
                    zox_tst_check(!zox_has(stat, StatState) || zox_has(definition, StatHealth) ||
                        zox_getv(stat, StatValue) == zox_getv(stat, StatValueMax), "energy or mana didn't start full");
                    if (zox_has(definition, StatSoul)) {
                        zox_tst_check(zox_getv(stat, StatValue) == 2, "its level is [%.1f], not 2", zox_getv(stat, StatValue));
                    }
                    if (zox_has(definition, StatHealth)) {
                        zox_tst_check(zox_getv(stat, StatValue) == 7 && zox_getv(stat, StatValueMax) == 7,
                            "its health is [%.1f] of [%.1f], not 7", zox_getv(stat, StatValue), zox_getv(stat, StatValueMax));
                    }
                }
            }
            zox_tst_check(found == 1, "it has [%i] of a realm stat, not 1", found);
        }
    }
    zox_tst_check(definitions == 8, "the realm has [%i] stats", definitions);
    return 1;
}
