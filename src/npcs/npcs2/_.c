/*
 * +------------------------------------------------------------------+
 * | Zox Module: Npcs 2D                                              |
 * |                                                                  |
 * |  Who It Goes For - The Way There - Keeping Off Each Other        |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  What drives a 2D character that no player does, an npc2: an entity of its own, the character's child
 *
 *      - the body (character2) is what it is: its place, picture, speed (CharacterSpeed). Its npc2 is what it's up to: who it goes for
 *        (Target), how long it's been awake (ClockTime, its terrain's clock), how close it stops (MoveToBuffer)
 *      - they meet at the body's Movement2 alone, the way it's asked to go, no longer than 1: its npc2 writes it, the body goes by it
 *        and faces there (characters2/sys/move.c)
 *      - spawn_npc2 gives a character one. Without it the body stands still
 */
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_npcs2(ecs* world) {
    zox_module(npcs2);
    zox_components_npcs2(world);
    spawn_prefabs_npcs2(world);
    zox_systems_npcs2(world);
#ifdef zox_tests
    zox_tsts_npcs2(world);
#endif
}
