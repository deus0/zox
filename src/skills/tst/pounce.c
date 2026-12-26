// tst: skill_pounce, a pounce (sys/pounce.c, a melee SkillUsing) on a combat fixture character, the system run by hand
//  - squashing down (its Scale3 under 0.8 high, wider) in its crouch, no leap yet
//  - past its crouch it leaps: released, kicked up and ahead, stretched up
//  - a slower one (a low speed stat) squashes for longer: the same time into it, it hasn't leapt
//  - run: bash bsh/tst.sh skill_pounce
static byte zox_tst_pounce_ready(ecs* world) {
    (void) world;
    return 1;
}

// a character using a melee skill since seconds ago, one system run
static entity zox_tst_pounce_using(ecs* world, float speed, double since) {
    const entity character = zox_tst_combat_character(world, float3_zero, 10);
    const entity skill = zox_new();
    zox_add(skill, Melee);
    zox_set(character, SkillUsing, { skill });
    zox_set(character, SkillUsedAt, { zox_current_time - since });
    zox_set(character, Grounded, { 1 });
    zox_set(character, Acceleration3D, { float3_zero });
    zox_set(character, Scale3, { float3_one });
    zox_set(character, CharacterSpeed, { speed });
    zox_run(world, zox_id(pounce_system));
    return character;
}

static void zox_tst_pounce_check(ecs* world) {
    const entity crouching = zox_tst_pounce_using(world, 1, pounce_crouch * 0.9);
    const float3 squashed = zox_getv(crouching, Scale3);
    zox_tst_check(squashed.y < 0.8f && squashed.x > 1.2f, "crouching it's [%.2f] high and [%.2f] wide, not squashed", squashed.y, squashed.x);
    zox_tst_check(!zox_has(crouching, SkillReleased) && zox_getv(crouching, Acceleration3D).y == 0, "it leapt before its crouch was over");
    const entity leaping = zox_tst_pounce_using(world, 1, pounce_crouch + 0.1);
    zox_tst_check(zox_has(leaping, SkillReleased), "it didn't leap after its crouch");
    zox_tst_check(zox_getv(leaping, Acceleration3D).y > 0, "it leapt with an upwards push of [%.2f]", zox_getv(leaping, Acceleration3D).y);
    const entity slow = zox_tst_pounce_using(world, 0.5f, pounce_crouch + 0.1);
    zox_tst_check(!zox_has(slow, SkillReleased), "a slow slime leapt as soon as a quick one");
    zox_tst_check(zox_getv(slow, Scale3).y < 0.8f, "a slow slime wasn't still squashing [%.2f]", zox_getv(slow, Scale3).y);
}

void zox_tsts_skill_pounce(ecs* world) {
    (void) world;
    zox_tst_add("skill_pounce", zox_tst_pounce_ready, zox_tst_pounce_check, 10);
    zox_tst_set_setup("skill_pounce", NULL, 1);
}
