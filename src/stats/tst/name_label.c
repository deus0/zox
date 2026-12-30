// tst: name_label_level, an npc's name label waits till its levels are raised (LevelsRaise): its text is written once
//  - as an npc come near a player at once is (a room's copies): labelled first it said its kind's level for good
//  - run: bash bsh/tst.sh name_label_level
static byte zox_tst_name_label_ready(ecs* world) {
    const entity game = zox_new(), camera = zox_new(), player = zox_new(), e = zox_new(), soul = zox_new();
    zox_setv(game, GameState, zox_game_state_playing);
    zox_setv(camera, Position3D, float3_zero);
    zox_add(player, Player);
    zox_link(world, player, GameLink, game);
    zox_link(world, player, CameraLink, camera);
    zox_add(e, Character);
    zox_add(e, SpawnNameLabel);
    zox_setv(e, Position3D, ((float3) { 0, 0, 1 }));
    set_ZoxName(world, e, "elder");
    zox_add(soul, Stat);
    zox_add(soul, StatSoul);
    zox_add(soul, StatLevel);
    zox_setv(soul, StatValue, 8);
    zox_set_parent(world, soul, e);
    zox_setv(e, LevelsRaise, 3);
    zox_run(world, zox_id(character_name_labels_system));
    zox_tst_check(!zox_get_link(world, e, NameLabelLink), "it's labelled before its levels are raised");
    zox_run(world, zox_id(levels_raise_system));
    zox_run(world, zox_id(character_name_labels_system));
    zox_tst_check(zox_getv(soul, StatValue) == 11, "its level is [%.1f]", zox_getv(soul, StatValue));
    zox_tst_check(zox_valid(zox_get_link(world, e, NameLabelLink)), "it has no label once they are");
    zox_delete(e);
    zox_delete(player);
    zox_delete(camera);
    zox_delete(game);
    return 1;
}
