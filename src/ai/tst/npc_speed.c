// tst: npc_speed, a higher level npc is quicker and smarter, and a smarter one watches less long (stats/fun/speed.c)
//  - a bare realm of stat definitions and two bare characters given their stats at level 1 and 3
byte zox_tst_npc_speed_ready(ecs* world) {
    const entity realm = zox_tst_realm_stats(world);
    const entity low = zox_new(), high = zox_new(), none = zox_new();
    fill_character_base_stats(world, low, realm, 1, 5, 0);
    fill_character_base_stats(world, high, realm, 3, 5, 0);
    const float slow = character_stat_tagged(world, low, zox_id(StatSpeed), -1);
    const float quick = character_stat_tagged(world, high, zox_id(StatSpeed), -1);
    zox_tst_check(slow > 0 && quick > slow, "level 3 speed [%.2f] isn't quicker than level 1 [%.2f]", quick, slow);
    const float dull = character_intelligence(world, low), clever = character_intelligence(world, high);
    zox_tst_check(clever > dull, "level 3 intelligence [%.1f] isn't above level 1 [%.1f]", clever, dull);
    zox_tst_check(npc_observe_time(world, high) < npc_observe_time(world, low),
        "the smarter npc watches [%.2fs], the duller [%.2fs]", npc_observe_time(world, high), npc_observe_time(world, low));
    zox_tst_check(npc_observe_time(world, none) == npc_observe_max, "one with no intelligence watches [%.2fs], not [%.2fs]",
        npc_observe_time(world, none), npc_observe_max);
    const entity speed = zox_get_child_by_id(world, realm, zox_id(StatSpeed));
    zox_tst_check(npc_speed_at(world, speed, 1000) == npc_speed_max, "a very high level isn't capped at [%.2f]", npc_speed_max);
    return 1;
}
