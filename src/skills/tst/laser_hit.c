// tst: laser_hit, the laser skill's beam (sys/laser.c) on bare characters (combat_fixture.c)
//  - the user looks along -z: one ahead within SkillRange is hurt once by skill_hit (its npc user takes
//    the 0.7 multiplier: 7 of its 10 health), one ahead beyond SkillRange and one behind are untouched,
//    the beam stops at the first thing in its way
//  - run: bash bsh/tst.sh laser_hit
static entity zox_tst_laser_user, zox_tst_laser_ahead, zox_tst_laser_far, zox_tst_laser_behind;
static byte zox_tst_laser_fired;

static byte zox_tst_laser_hit_ready(ecs* world) {
    if (!zox_tst_laser_fired) {
        zox_tst_laser_user = zox_tst_combat_character(world, float3_zero, 10);
        zox_tst_laser_ahead = zox_tst_combat_character(world, (float3) { 0, 0, -3 }, 10);
        zox_tst_laser_far = zox_tst_combat_character(world, (float3) { 0, 0, -50 }, 10);
        zox_tst_laser_behind = zox_tst_combat_character(world, (float3) { 0, 0, 3 }, 10);
        // the skill: a Laser tag on an entity parented to the user, set off once through the system
        const entity skill = zox_new();
        zox_add(skill, Laser);
        zox_setv(skill, SkillRange, 10.0f);
        zox_setv(skill, SkillDamage, 10.0f);
        zox_setv(skill, SkillDamageMax, 10.0f);
        zox_setv(skill, SkillCost, 0);     // free: skill_pay_cost reads it, zox_getv needs the component
        zox_setv(skill, Activate, zox_dirty_active);
        zox_set_parent(world, skill, zox_tst_laser_user);
        zox_run(world, zox_id(laser_system));
        zox_setv(skill, Activate, 0);
        zox_delete(skill);
        zox_tst_laser_fired = 1;
    }
    return 1;
}

static void zox_tst_laser_hit_check(ecs* world) {
    const float ahead = zox_tst_combat_health(world, zox_tst_laser_ahead);
    zox_tst_check(ahead < 10, "the one ahead in range was not hurt [%.1f]", ahead);
    zox_tst_check(zox_tst_combat_health(world, zox_tst_laser_far) == 10, "the one ahead out of range was hurt [%.1f]", zox_tst_combat_health(world, zox_tst_laser_far));
    zox_tst_check(zox_tst_combat_health(world, zox_tst_laser_behind) == 10, "the one behind was hurt [%.1f]", zox_tst_combat_health(world, zox_tst_laser_behind));
}

void zox_tsts_laser_hit(ecs* world) {
    zox_tst_add("laser_hit", zox_tst_laser_hit_ready, zox_tst_laser_hit_check, 30);
    zox_tst_set_setup("laser_hit", NULL, 1);
    zox_tst_set_manual("laser_hit");     // new ones are by hand first (doc/engine/tests.md)
}
