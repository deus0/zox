// tst: summon2_keeps, a summoning skill used brings as many as it keeps, no more used again, another for one lost or too far off,
//  and none of another's
//  - run: bash bsh/tst.sh summon2_keeps --module skills
static int summon2_test_made;

static entity summon2_test_spawn(ecs* world, entity skill, entity user, float2 position) {
    (void) skill;
    (void) user;
    const entity e = zox_ins(world, prefab_character2);
    zox_setv(e, Position2, position);
    summon2_test_made++;
    return e;
}

// how many it made, used once
static int summon2_test_use(ecs* world, entity skill) {
    summon2_test_made = 0;
    zox_setv(skill, Activate, zox_dirty_active);
    zox_run(world, zox_id(summon2_system));
    zox_setv(skill, Activate, 0);
    return summon2_test_made;
}

// one that skill keeps
static entity summon2_test_one(ecs* world, entity skill) {
    entity one = 0;
    iter it = zox_each_id(world, zox_id(Summoned2));
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            one = zox_get_link(world, it.entities[i], SummonedBy) == skill ? it.entities[i] : one;
        }
    }
    return one;
}

static byte zox_tst_summon2_ready(ecs* world) {
    (void) world;
    return zox_valid(prefab_character2) && zox_valid(prefab_skill);
}

static void zox_tst_summon2_check(ecs* world) {
    entity (*before)(ecs*, entity, entity, float2) = spawn_summoned2;
    spawn_summoned2 = &summon2_test_spawn;
    const entity user = zox_ins(world, prefab_character2);
    entity skills[2];
    for (int i = 0; i < 2; i++) {
        skills[i] = spawn_user_skill(world, user, prefab_skill);
        summon2_skill(world, skills[i], 2 + i, 5);
    }
    int made = summon2_test_use(world, skills[0]);
    zox_tst_check(made == 2, "it made [%i] of 2", made);
    made = summon2_test_use(world, skills[1]);
    zox_tst_check(made == 3, "another made [%i] of 3", made);
    made = summon2_test_use(world, skills[0]);
    zox_tst_check(!made, "used again it made [%i] more", made);
    zox_delete(summon2_test_one(world, skills[0]));
    made = summon2_test_use(world, skills[0]);
    zox_tst_check(made == 1, "one lost it made [%i]", made);
    const entity stray = summon2_test_one(world, skills[0]);
    zox_setv(stray, Position2, ((float2) { 50, 0 }));
    made = summon2_test_use(world, skills[0]);
    zox_tst_check(made == 1 && !zox_alive(stray), "one far off it made [%i]", made);
    for (int i = 0; i < 2; i++) {
        for (entity e = summon2_test_one(world, skills[i]); e; e = summon2_test_one(world, skills[i])) {
            zox_delete(e);
        }
    }
    zox_delete(user);
    spawn_summoned2 = before;
}

// tst: raise2_keeps, who's killed is up again by a skill that raises, where it was, as many as it can have at once
static void zox_tst_raise2_check(ecs* world) {
    entity (*before)(ecs*, entity, entity, float2) = spawn_summoned2;
    spawn_summoned2 = &summon2_test_spawn;
    const entity user = zox_ins(world, prefab_character2), skill = spawn_user_skill(world, user, prefab_skill);
    zox_tst_check(!raise2(world, user, float2_zero), "one without the skill raised");
    raise2_skill(world, skill, 2, 9);
    entity up[3];
    for (int i = 0; i < 3; i++) {
        up[i] = raise2(world, user, (float2) { i + 3, 0 });
    }
    zox_tst_check(up[0] && up[1], "it raised none");
    zox_tst_check(!up[2], "it raised more than it can have");
    if (up[0] && up[1]) {
        zox_tst_check(zox_getv(up[1], DestroyInTime) == 9, "it's up for [%f] seconds", zox_getv(up[1], DestroyInTime));
        zox_delete(up[0]);
        up[2] = raise2(world, user, float2_zero);
        zox_tst_check(up[2], "one gone it raised no other");
        zox_delete(up[1]);
        zox_delete(up[2]);
    }
    zox_delete(user);
    spawn_summoned2 = before;
}

// tst: auto_actions, a character with it uses what summons by itself and what strikes only with someone to go for, one without nothing
static void zox_tst_auto_actions_check(ecs* world) {
    const entity users[2] = { zox_ins(world, prefab_character2), zox_ins(world, prefab_character2) };
    entity summons[2], strikes[2];
    zox_add(users[0], AutoActions);
    for (int i = 0; i < 2; i++) {
        zox_setv(users[i], Target, 0);
        summons[i] = spawn_user_skill(world, users[i], prefab_skill);
        summon2_skill(world, summons[i], 1, 5);
        strikes[i] = spawn_user_skill(world, users[i], prefab_skill);
        zox_add(strikes[i], SkillStrikes);
    }
    zox_run(world, zox_id(auto_actions_system));
    zox_tst_check(zox_getv(summons[0], ActivateBegin) == zox_dirty_trigger, "it doesn't summon by itself");
    zox_tst_check(!zox_getv(strikes[0], ActivateBegin), "it strikes with no one there");
    zox_setv(users[0], Target, users[1]);
    zox_run(world, zox_id(auto_actions_system));
    zox_tst_check(zox_getv(strikes[0], ActivateBegin) == zox_dirty_trigger, "it doesn't strike who's there");
    zox_tst_check(!zox_getv(summons[1], ActivateBegin) && !zox_getv(strikes[1], ActivateBegin), "one without it does too");
    zox_delete(users[0]);
    zox_delete(users[1]);
}

static void zox_tsts_skills2(ecs* world) {
    (void) world;
    zox_tst_add("auto_actions", zox_tst_summon2_ready, zox_tst_auto_actions_check, 10);
    zox_tst_add("raise2_keeps", zox_tst_summon2_ready, zox_tst_raise2_check, 10);
    zox_tst_add("summon2_keeps", zox_tst_summon2_ready, zox_tst_summon2_check, 10);
}
