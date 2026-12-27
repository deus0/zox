// tst: npc_talk_follow, an npc talked to follows who talks to it till it's over (eve/talk.c), on bare entities
//  - a dialogue starts (ProcessStart): its npc follows the player's character
//  - it ends (Exit): it follows no one, idle
//  - one that's no npc (a 2D game's villager) gets no ai's parts from either
//  - run: bash bsh/tst.sh npc_talk_follow
static void zox_tst_npc_talk_follow_check(ecs* world) {
    const entity player = zox_new(), character = zox_new(), npc = zox_new();
    zox_set_link(world, character, PlayerLink, player);
    for (byte is_npc = 0; is_npc < 2; is_npc++) {
        if (is_npc) {
            zox_add(npc, Npc);
        }
        const entity process = zox_new();
        zox_add(process, DialogueProcess);
        zox_link(world, process, SpeakerLinks, character);
        zox_link(world, process, SpeakerLinks, npc);
        zox_add(process, ProcessStart);
        const byte follows = zox_get_link(world, npc, FollowTarget) == character && zox_has(npc, Behaviour) &&
            zox_getv(npc, Behaviour) == zox_behaviour_follow;
        zox_tst_check(follows == is_npc, "talked to, an npc [%i] follows [%i]", is_npc, follows);
        zox_add(process, Exit);
        zox_tst_check(!zox_get_link(world, npc, FollowTarget) &&
            (is_npc ? zox_getv(npc, Behaviour) == zox_behaviour_idle : !zox_has(npc, Behaviour)),
            "the talk over, npc [%i] behaves [%i]", is_npc, zox_has(npc, Behaviour) ? zox_getv(npc, Behaviour) : -1);
        zox_delete(process);
    }
    zox_delete(player);
    zox_delete(character);
    zox_delete(npc);
}
