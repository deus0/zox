// tst: player_respawn_bare, a playing player whose character dies begins its respawn (player_characters/sys/respawn.c)
//  - a bare player and character: alive it plays on, dead its state is the respawn's and marked as changed
//  - run: bash bsh/tst.sh player_respawn_bare
static void zox_tst_player_respawn_bare_check(ecs* world) {
    const entity player = zox_new(), character = zox_new();
    zox_add(player, Player);
    zox_setv(player, PlayerState, zox_player_state_playing);
    zox_setv(player, PlayerStateDirty, 0);
    zox_set_link(world, player, CharacterLink, character);
    zox_run(world, zox_id(player3_respawn_system));
    zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_playing, "its character alive, the player's state is [%i]", zox_getv(player, PlayerState));
    zox_add(character, Dead);
    zox_run(world, zox_id(player3_respawn_system));
    zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_respawn_begin, "its character dead, the player's state is [%i]", zox_getv(player, PlayerState));
    zox_tst_check(zox_getv(player, PlayerStateDirty) == zox_dirty_trigger, "its state changed with no word of it: dirty [%i]", zox_getv(player, PlayerStateDirty));
    zox_delete(player);
    zox_delete(character);
}
