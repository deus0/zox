// tst: pal2_owned, a pal2 is on its owner's side, isn't one that hunts players, and goes for no one while its owner isn't played
//  - run: bash bsh/tst.sh pal2_owned --module pals
static byte zox_tst_pal2_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_pal2_check(ecs* world) {
    const entity owner = zox_ins(world, prefab_character2), body = zox_ins(world, prefab_character2);
    const entity e = spawn_pal2(world, body, owner, 1);
    zox_tst_check(zox_has(e, Pal2) && !zox_has(e, Npc2Hunts), "it's still one that hunts players");
    zox_tst_check(combat_allies(world, body, owner), "it isn't on its owner's side");
    zox_setv(e, Target, owner);
    zox_run(world, zox_id(npc2_target_system));
    zox_tst_check(zox_getv(e, Target) == owner, "the hunters' system told it who to go for");
    zox_run(world, zox_id(pal2_target_system));
    zox_tst_check(!zox_getv(e, Target), "it goes for someone with no one playing");
    zox_delete(body);
    zox_tst_check(!zox_alive(e), "its npc2 is there without it");
    zox_delete(owner);
}

// tst: pal2_levels, a pal item keeps as many as are stacked, what its pals kill is its experience, a new level's are stronger at once
static void zox_tst_pal2_levels_check(ecs* world) {
    const entity owner = zox_ins(world, prefab_character2), item = spawn_user_item(world, owner, prefab_item_active), pal = zox_ins(world, prefab_character2);
    pal2_item(world, item, 4, 10);
    zox_setv(item, Quantity, 3);
    zox_run(world, zox_id(pal2_item_system));
    zox_tst_check(zox_getv(item, SkillCount) == 3, "3 of it keep [%i] out", zox_getv(item, SkillCount));
    zox_add(pal, Summoned2);
    zox_link(world, pal, SummonedBy, item);
    const entity bite = spawn_user_skill(world, pal, prefab_skill);
    zox_setv(bite, SkillDamage, 10);
    zox_setv(bite, SkillDamageMax, 20);
    zox_tst_check(pal2_level(world, item) == 1, "it starts at level [%i]", pal2_level(world, item));
    zox_tst_check(!pal2_learn(world, pal, zox_experience_max_start - 1), "a level came early");
    zox_tst_check(pal2_learn(world, pal, 1) == 2, "it's at level [%i]", pal2_level(world, item));
    zox_tst_check(fabsf(zox_getv(bite, SkillDamage) - 11) < 0.01f && fabsf(zox_getv(bite, SkillDamageMax) - 22) < 0.01f, "it bites for [%f] to [%f]",
        zox_getv(bite, SkillDamage), zox_getv(bite, SkillDamageMax));
    zox_delete(pal);
    zox_tst_check(pal2_level(world, item) == 2, "its level went with its pal");
    zox_delete(owner);
}

static void zox_tsts_pals2(ecs* world) {
    (void) world;
    zox_tst_add("pal2_levels", zox_tst_pal2_ready, zox_tst_pal2_levels_check, 10);
    zox_tst_add("pal2_owned", zox_tst_pal2_ready, zox_tst_pal2_check, 10);
}
