/*
 * +------------------------------------------------------------------+
 * | Zox Module: Pals 2D                                              |
 * |                                                                  |
 * |  Who It Goes For - Staying By Its Owner - Items - Levels          |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *      - a 2D character with an owner (AllyLink: they're on one side), driven by an npc2 told who to go for here: the enemy nearest
 *        it of those round its owner, else its owner while it's off
 *      - spawn_pal2 makes a character one. Its melee skills are used by themselves, on who it goes for once that's in reach
 *      - what's summoned is a pal (skills2). A pal item (pal2_item) summons as a skill does, as many as are stacked: used from an action
 *        bar, or by itself (AutoActions)
 *      - its level is its summoner's, the skill or the item, so one that's lost comes back as strong: what its pals kill is that one's
 *        experience (pal2_learn), a level costs what a character's does
 */
#include "com/_.c"
#include "fun/level.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_pals2(ecs* world) {
    zox_module(pals2);
    zox_components_pals2(world);
    zox_systems_pals2(world);
#ifdef zox_tests
    zox_tsts_pals2(world);
#endif
}
