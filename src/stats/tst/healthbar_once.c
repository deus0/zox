// tst: healthbar_once, a character has one health bar however often it goes into battle, and none once it left (healthbar_spawner_system)
//  - into battle three times with no leaving between, as one taken out of a fight and hit again is: one bar, the first
//  - run: bash bsh/tst.sh healthbar_once
static byte zox_tst_healthbar_once_ready(ecs* world) {
    (void) world;
    return 1;
}

static int zox_tst_healthbar_once_count(ecs* world, entity e) {
    entity_array_d* bars = zox_children_collect(world, e, zox_id(Healthbar));
    const int count = bars->size;
    dispose_entity_array_d(bars);
    return count;
}

static void zox_tst_healthbar_once_check(ecs* world) {
    const entity e = zox_new();
    zox_add(e, Character);
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Bounds3D, float3_single(0.5f));
    const entity health = zox_new();
    zox_add(health, StatHealth);
    zox_setv(health, StatValue, 5);
    zox_setv(health, StatValueMax, 10);
    zox_set_parent(world, health, e);
    entity first = 0;
    for (byte i = 0; i < 3; i++) {
        zox_setv(e, CombatState, zox_combat_enter_battle);
        zox_run(world, zox_id(healthbar_spawner_system));
        const entity bar = zox_get_link(world, e, HealthbarLink);
        first = first ? first : bar;
        const int count = zox_tst_healthbar_once_count(world, e);
        zox_tst_check(count == 1, "into battle [%i] times it has [%i] bars", i + 1, count);
        zox_tst_check(zox_valid(bar) && bar == first, "into battle [%i] times its bar was made again", i + 1);
        zox_setv(e, CombatState, zox_combat_peace);
    }
    zox_setv(e, CombatState, zox_combat_leaving);
    zox_run(world, zox_id(healthbar_spawner_system));
    const int left = zox_tst_healthbar_once_count(world, e);
    zox_tst_check(!left, "out of battle it has [%i] bars", left);
    zox_delete(e);
}
