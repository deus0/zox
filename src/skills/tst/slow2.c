// tst: slow2, a 2D skill that slows (SkillSlows) has who it hits go slower for a while (characters2's Slowed)
//  - a whole arc hits all round its user
//  - its terrain's clock stood still it doesn't wear off, then it does
//  - run: bash bsh/tst.sh slow2 --module skills
static void zox_tst_slow2_check(ecs* world) {
    const entity realm = zox_new(), terrain = spawn_chunk2_parent(world, realm);
    zox_setv(terrain, Scale1, 0.5f);
    spawn_chunk2(world, terrain, int2_zero, NULL);
    const float2 at = { 4, 4 }, places[] = { { 4, 5 }, { 5, 4 }, { 4, 3 }, { 3, 4 }, { 4, 7 } };
    const entity user = zox_tst_projectile2_body(world, terrain, at);
    entity bodies[5];
    for (int i = 0; i < 5; i++) {
        bodies[i] = zox_tst_projectile2_body(world, terrain, places[i]);
        zox_setv(bodies[i], CharacterSpeed, 2);
    }
    zox_run(world, zox_id(chunk2_link_system));
    const entity skill = zox_ins(world, prefab_skill_melee);
    zox_set_parent(world, skill, user);
    zox_setv(skill, SkillRange, 1.5f);
    zox_setv(skill, SkillArc, 360 * degrees_to_radians);
    zox_setv(skill, SkillDamage, 4);
    zox_setv(skill, SkillDamageMax, 4);
    zox_setv(skill, SkillSlows, ((float2) { 0.5f, 1 }));
    zox_setv(skill, Activate, zox_dirty_active);
    zox_run(world, zox_id(melee_system));
    for (int i = 0; i < 5; i++) {
        const float speed = character2_speed(world, bodies[i]);
        zox_tst_check(speed == (i < 4 ? 1 : 2), "the one at [%.0fx%.0f] goes at [%f]", places[i].x, places[i].y, speed);
    }
    zox_setv(terrain, ClockDelta, 0);
    zox_run(world, zox_id(character2_slow_system));
    zox_tst_check(zox_has(bodies[0], Slowed) && zox_getv(bodies[0], Slowed).y == 1, "it wore off while its clock stood");
    zox_setv(terrain, ClockDelta, 1.1f);
    zox_run(world, zox_id(character2_slow_system));
    zox_tst_check(!zox_has(bodies[0], Slowed) && character2_speed(world, bodies[0]) == 2, "it's slow still");
    for (int i = 0; i < 5; i++) {
        zox_delete(bodies[i]);
    }
    zox_delete(user);
    zox_delete(realm);
}
