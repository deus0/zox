zox_tag(SpawnPlaceAsked);    // on a player: asks where its new game starts, answered by its SpawnPosition (towns)
zox_tag(Respawning);         // on a player: its next character is a respawn (sys/respawn.c), until it spawns
// its journal (sys/journal.c), each its immediate system's work
zox_tag(CharacterJournalLoad);      // on a player: load its saved character
zox_tag(CharacterJournalFailed);    // on a player: its journal didn't load, the game ends, the menu says so
zox_tag(CharacterJournalBind);      // on a character: start its journal (a new one)
zox_tag(CharacterJournalUnload);    // on a character: save and remove it (the game ends, a respawn)
// on a player, set as there's something to tell them, by its journal or a block it can't place (shown by huds)
enum {
    character_notice_not_loaded,
    character_notice_lost,
    character_notice_blocks_full
};
zoxc_byte(CharacterNotice);

void zox_components_player_characters(ecs* world) {
    zoxd_tag(SpawnPlaceAsked);
    zoxd_tag(Respawning);
    zoxd_tag(CharacterJournalLoad);
    zoxd_tag(CharacterJournalFailed);
    zoxd_tag(CharacterJournalBind);
    zoxd_tag(CharacterJournalUnload);
    zoxd_byte(CharacterNotice);
}
