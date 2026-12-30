// tst: npc2_drives, a 2D character goes the way its npc2 has it go and no other
//  - slowly as it wakes, then at its speed, its picture facing there, and stops short of who it goes for
//  - asked once it goes once, and an npc2 goes with its body
static byte zox_tst_npc2_ready(ecs* world) {
    zox_tst_waiting = "the 2D character and npc2 prefabs";
    return zox_valid(prefab_character2) && zox_valid(prefab_npc2);
}

// a body's push after its npc2 thought
static float2 zox_tst_npc2_step(ecs* world, entity body) {
    zox_setv(body, Acceleration2D, float2_zero);
    zox_run(world, zox_id(npc2_chase_system));
    zox_run(world, zox_id(character2_move_system));
    return zox_getv(body, Acceleration2D);
}

static void zox_tst_npc2_check(ecs* world) {
    const entity body = zox_ins(world, prefab_character2), other = zox_ins(world, prefab_character2), prey = zox_ins(world, prefab_character2);
    zox_setv(body, CharacterSpeed, 0.5f);
    zox_setv(other, CharacterSpeed, 0.5f);
    zox_setv(other, Movement2, float2_zero);
    zox_setv(prey, Position2, ((float2) { -10, 0 }));
    const entity npc2 = spawn_npc2(world, body, 1);
    zox_tst_check(zox_get_parent(world, npc2) == body && zox_get_child_by_id(world, body, zox_id(Npc2)) == npc2, "the npc2 isn't its body's child");
    zox_tst_check(!zox_tst_npc2_step(world, body).x, "it went with nobody to go for");
    zox_setv(npc2, Target, prey);
    zox_setv(npc2, ClockTime, npc2_wakes / 2);
    const float waking = zox_tst_npc2_step(world, body).x;
    zox_setv(npc2, ClockTime, npc2_wakes);
    const float2 push = zox_tst_npc2_step(world, body);
    const float full = -0.5f * walk_tiles2 * friction2D;
    zox_tst_check(fabsf(push.x - full) < 0.01f && fabsf(push.y) < 0.01f, "it was pushed [%f %f], not [%f 0]", push.x, push.y, full);
    zox_tst_check(waking < 0 && waking > full * 0.5f, "waking it was pushed [%f] of [%f]", waking, full);
    zox_tst_check(zox_getv(body, Alpha2D) != 0, "its picture doesn't turn to where it goes");
    zox_tst_check(!zox_getv(other, Acceleration2D).x, "another body went by its npc2");
    zox_setv(body, Position2, ((float2) { -9.5f, 0 }));
    zox_tst_check(!zox_tst_npc2_step(world, body).x, "it didn't stop short of who it goes for");
    zox_setv(body, Movement2, ((float2) { 0, 1 }));
    zox_run(world, zox_id(character2_move_system));
    zox_tst_check(zox_getv(body, Acceleration2D).y > 0 && !zox_getv(body, Movement2).y, "it goes on with nobody asking");
    zox_delete(body);
    zox_tst_check(!zox_alive(npc2), "its npc2 is there without it");
    zox_delete(other);
    zox_delete(prey);
}

#include "round.c"

static void zox_tsts_npcs2(ecs* world) {
    (void) world;
    zox_tst_add("npc2_goes_round", zox_tst_npc2_ready, zox_tst_npc2_round_check, 10);
    zox_tst_add("npc2_drives", zox_tst_npc2_ready, zox_tst_npc2_check, 10);
}
