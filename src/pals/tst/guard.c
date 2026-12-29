// tst: pal_guard, a pal out fights who fights its owner and stops when there is no one left (sys/guard.c)
//  - an owner, its pal out beside it and a foe in a battle with the owner, near: the pal takes the foe as its attacker and goes into battle
//  - a coward pal does not, and the foe gone the pal leaves the fight, as anyone does (its health bar goes with that), and follows again
//  - run: bash bsh/tst.sh pal_guard
static byte zox_tst_pal_guard_ready(ecs* world) {
    (void) world;
    return 1;
}

static entity zox_tst_pal_guard_character(ecs* world, float3 at) {
    const entity e = zox_new();
    zox_add(e, Character3);
    zox_setv(e, Position3D, at);
    zox_setv(e, CombatState, zox_combat_peace);
    zox_setv(e, LastCombatTime, 0);
    return e;
}

// a pal that has its turn this frame (one in eight do, by their id): made till one does
static entity zox_tst_pal_guard_pal(ecs* world, float3 at) {
    entity spare[8];
    int made = 0;
    entity pal = zox_tst_pal_guard_character(world, at);
    while (!zox_sys_turn(pal, 8) && made < 8) {    // the spares kept till then, so an id is not made again
        spare[made++] = pal;
        pal = zox_tst_pal_guard_character(world, at);
    }
    for (int i = 0; i < made; i++) {
        zox_delete(spare[i]);
    }
    return pal;
}

static void zox_tst_pal_guard_turn(ecs* world) {
    zox_defer_begin();    // as a system runs: its changes of what it is on land after
    zox_run(world, zox_id(pal_guard_system));
    zox_defer_end();
}

static void zox_tst_pal_guard_check(ecs* world) {
    const entity owner = zox_tst_pal_guard_character(world, float3_zero);
    const entity pal = zox_tst_pal_guard_pal(world, (float3) { 1, 0, 0 });
    const entity foe = zox_tst_pal_guard_character(world, (float3) { 3, 0, 0 });
    zox_add(pal, PalSummoned);
    zox_setv(pal, Behaviour, zox_behaviour_follow);
    zox_link(world, pal, PalOwner, owner);
    zox_setv(foe, CombatState, zox_combat_battle);
    zox_link(world, foe, AttackerLink, owner);
    // a coward stays out of it
    zox_add(pal, Coward);
    zox_tst_pal_guard_turn(world);
    zox_tst_check(!zox_valid(zox_get_link(world, pal, AttackerLink)), "a coward pal took on a foe");
    zox_remove(pal, Coward);
    zox_tst_pal_guard_turn(world);
    zox_tst_check(zox_get_link(world, pal, AttackerLink) == foe, "the pal did not take on the foe on its owner");
    zox_tst_check(zox_getv(pal, CombatState) != zox_combat_peace, "the pal is still at peace beside its owner's foe");
    // the foe gone: out of the fight, following again
    zox_unlink(world, foe, AttackerLink, owner);
    zox_set_link(world, pal, AttackerLink, 0);
    zox_setv(pal, CombatState, zox_combat_battle);
    zox_setv(pal, Behaviour, zox_behaviour_attack);
    zox_tst_pal_guard_turn(world);
    zox_tst_check(zox_getv(pal, CombatState) == zox_combat_trigger_leaving, "no foe left but the pal is in state [%i]", zox_getv(pal, CombatState));
    zox_delete(owner);
    zox_delete(pal);
    zox_delete(foe);
}
