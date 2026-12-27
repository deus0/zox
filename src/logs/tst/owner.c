// tst: game_log_owner, who has a player's log as their characters come and go (eve/_.c): bare entities
//  - a character given its camera has one, an npc none; its player respawning it waits on the player, the next has it
//  - its game over, the log goes with the character
//  - run: bash bsh/tst.sh game_log_owner
static entity zox_tst_glo_character(ecs* world, entity player, entity camera) {
    const entity e = zox_new();
    zox_add(e, PlayerCharacter);
    zox_set_link(world, e, PlayerLink, player);
    zox_set_link(world, e, CameraLink, camera);
    return e;
}

static void zox_tst_game_log_owner_check(ecs* world) {
    const entity player = zox_new(), camera = zox_new(), npc = zox_new();
    zox_setv(player, PlayerState, zox_player_state_playing);
    zox_set_link(world, npc, CameraLink, camera);
    zox_tst_check(!zox_get_child_by_id(world, npc, zox_id(GameLog)), "an npc has a log");
    const entity first = zox_tst_glo_character(world, player, camera);
    const entity log = zox_get_child_by_id(world, first, zox_id(GameLog));
    zox_tst_check(zox_valid(log), "a player's character has no log");
    zox_setv(player, PlayerState, zox_player_state_respawn);
    zox_add(first, CharacterJournalUnload);
    zox_tst_check(log && zox_get_child_by_id(world, player, zox_id(GameLog)) == log, "respawning, its log isn't kept on the player");
    zox_delete(first);
    const entity next = zox_tst_glo_character(world, player, camera);
    zox_tst_check(log && zox_get_child_by_id(world, next, zox_id(GameLog)) == log, "the next character hasn't the last one's log");
    zox_setv(player, PlayerState, zox_player_state_the_end);
    zox_add(next, CharacterJournalUnload);
    zox_tst_check(!zox_get_child_by_id(world, player, zox_id(GameLog)), "its game over, the log's kept");
    zox_delete(next);
    zox_delete(player);
    zox_delete(camera);
    zox_delete(npc);
}
