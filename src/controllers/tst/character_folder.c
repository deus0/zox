// tst: character_folder_begun, a character that played unsaved is saved from the time its realm has a folder (a room taken over)
//  - on character_saves' bare fixture, its realm with no folder as it spawns: no journal
//  - the realm gets one: it has a journal, and leaves and comes back where it was with its bed
//  - run: bash bsh/tst.sh character_folder_begun
static void zox_tst_character_folder_check(ecs* world) {
    zox_tst_csave t = zox_tst_csave_begin(world, "character_folder_begun");
    char folder[512];
    snprintf(folder, sizeof(folder), "%s", zox_get(t.realm, FolderPath)->value);
    zox_delete(t.character);
    remove(t.path);
    set_FolderPath(world, t.realm, "");
    zox_link_game(world, t.realm, t.game);
    zox_add(t.player, Player);
    zox_add(t.realm, Realm);
    const entity e = t.character = zox_ins(world, prefab_character3_player);
    zox_link(world, e, PlayerLink, t.player);
    zox_link(world, t.player, CharacterLink, e);
    zox_add(e, CharacterJournalBind);
    zox_tst_csave_step(world);
    zox_tst_check(!zox_has(e, SaveJournal), "a realm without a folder has its character's journal somewhere");
    zox_setv(e, Position3D, ((float3) { 6, 7, 8 }));
    set_FolderPath(world, t.realm, folder);
    zox_add(t.realm, FolderBegun);
    zox_tst_csave_step(world);
    zox_tst_check(zox_has(e, SaveJournal), "its realm has a folder, and it has no journal there");
    zox_tst_csave_leave(world, &t);
    zox_tst_csave_continue(world, &t);
    zox_tst_check(zox_valid(t.character) && float3_distance(zox_getv(t.character, Position3D), (float3) { 6, 7, 8 }) < 0.01f, "it didn't come back where it was");
    zox_tst_csave_end(world, &t);
}
