/*
 * +------------------------------------------------------------------+
 * | Zox Module: Skills 2D                                            |
 * |                                                                  |
 * |  Summoning - Auto Actions                                        |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *      - a skill that summons (summon2_skill) keeps SkillCount bodies out by its user: used, it brings those missing
 *      - one that raises (raise2_skill) has who its user kills up again as its own for a while, SkillCount at most (raise2, told by its game)
 *      - what one is is its game's: spawn_summoned2 makes it, its picture, health, and who drives it (a pal's: pals2)
 *      - a character with AutoActions uses all it has by itself, as soon as each is ready: its skills, and its items that summon
 *      - 2D's other skills are still in with 3D's: melee_find.c, body2.c, projectile2_hit.c
 */
#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_skills2(ecs* world) {
    zox_module(skills2);
    zox_components_skills2(world);
    zox_systems_skills2(world);
#ifdef zox_tests
    zox_tsts_skills2(world);
#endif
}
