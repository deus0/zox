// tst: pounce_touch, a pounce hurts the first character it touches in the air (sys/pounce.c, fun/pounce.c), frames run by hand
//  - one ahead: hurt once however long they touch, the skill's burn on it (OnHitLinks) as a projectile's
//  - an ally ahead: touched, not hurt
//  - two side by side, both touched at once: one is hurt
//  - cut short in the air (a ball caught it): it listens for touches no more
//  - run: bash bsh/tst.sh pounce_touch
#define zox_tst_pounce_touch_fps 60

static entity zox_tst_pounce_touch_one(ecs* world, float x, float z) {
    const entity e = zox_tst_combat_character(world, float3_zero, 10);
    zox_tst_loose_stand(world, e, (float3) { x, 0.5f, z }, (float3) { 0.25f, 0.5f, 0.25f }, 40);
    zox_setv(e, ClockDelta, 1.0 / zox_tst_pounce_touch_fps);
    return e;
}

// leaps at x 1 from where it is, as a slime's melee does
static entity zox_tst_pounce_touch_leaper(ecs* world) {
    const entity e = zox_tst_pounce_touch_one(world, 0, 0);
    const entity skill = spawn_user_skill(world, e, prefab_skill_melee);
    zox_setv(skill, SkillDamage, 2);
    zox_setv(skill, SkillDamageMax, 2);
    zox_link(world, skill, OnHitLinks, spawn_realm_debuff(world, zox_new(), prefab_burn, "tst_burn", 0.5f, 1, 5, color_white));
    zox_setv(e, CharacterSpeed, 1);
    zox_setv(e, RaycastAim, ((float3) { 1, 0.5f, 0 }));
    pounce_begin(world, e, skill);
    return e;
}

static void zox_tst_pounce_touch_leap(ecs* world, entity e) {
    const double delta = zox_delta_time;
    const double dt = 1.0 / zox_tst_pounce_touch_fps;
    for (int f = 0; f * dt < pounce_air; f++) {
        zox_delta_time = dt;
        if (zox_has(e, SkillUsing)) {
            zox_setv(e, SkillUsedAt, zox_current_time - pounce_crouch - f * dt);
        }
        zox_run(world, zox_id(pounce_system));
        zox_run(world, zox_id(loose3_system));
        zox_run(world, zox_id(friction3_system));
        zox_setv(e, Grounded, ground_state_air);
    }
    zox_delta_time = delta;
}

static byte zox_tst_pounce_touch_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_pounce_touch_check(ecs* world) {
    const entity e = zox_tst_pounce_touch_leaper(world);
    const entity foe = zox_tst_pounce_touch_one(world, 1, 0);
    zox_tst_pounce_touch_leap(world, e);
    const float lost = 10 - zox_tst_combat_health(world, foe);
    const float once = 2 * skill_damage_npc_multiplier;
    zox_log("[tst] [metric] pounce_touch: who it touched lost [%.2f], a hit is [%.2f]", lost, once);
    zox_tst_check(fabsf(lost - once) < 0.01f, "touched, it lost [%.2f], not one hit's [%.2f]", lost, once);
    zox_tst_check(zox_valid(zox_get_child_by_id(world, foe, zox_id(Burn))), "the hit didn't put the skill's burn on it");
    zox_delete(e);
    zox_delete(foe);

    const entity e2 = zox_tst_pounce_touch_leaper(world);
    const entity ally = zox_tst_pounce_touch_one(world, 1, 0);
    zox_link(world, ally, AllyLink, e2);
    zox_tst_pounce_touch_leap(world, e2);
    zox_tst_check(zox_getv(ally, Position3D).x > 1.01f, "it never reached its ally");
    zox_tst_check(zox_tst_combat_health(world, ally) == 10, "its ally was hurt, [%.2f] left", zox_tst_combat_health(world, ally));
    zox_delete(e2);
    zox_delete(ally);

    const entity e3 = zox_tst_pounce_touch_leaper(world);
    const entity two[2] = { zox_tst_pounce_touch_one(world, 1, -0.26f), zox_tst_pounce_touch_one(world, 1, 0.26f) };
    zox_tst_pounce_touch_leap(world, e3);
    const float both = 20 - zox_tst_combat_health(world, two[0]) - zox_tst_combat_health(world, two[1]);
    zox_tst_check(fabsf(both - once) < 0.01f, "between two they lost [%.2f], not one hit's [%.2f]", both, once);
    zox_delete(e3);
    zox_delete(two[0]);
    zox_delete(two[1]);

    const entity e4 = zox_tst_pounce_touch_leaper(world);
    zox_setv(e4, SkillUsedAt, zox_current_time - pounce_crouch);
    zox_run(world, zox_id(pounce_system));
    zox_tst_check(zox_has(e4, OverlapEvent), "leaping it doesn't listen for who it touches");
    skill_using_end(world, e4);
    zox_tst_check(!zox_has(e4, OverlapEvent), "cut short it still listens for who it touches");
    zox_delete(e4);
}

static void zox_tsts_pounce_touch(void) {
    zox_tst_add("pounce_touch", zox_tst_pounce_touch_ready, zox_tst_pounce_touch_check, 10);
    zox_tst_set_setup("pounce_touch", NULL, 1);
}
