static const char* character_notice_texts[] = {
    [character_notice_not_loaded] = "Your character didn't load, its journal is kept",
    [character_notice_lost] = "Your character couldn't save, its last save is kept",
    [character_notice_blocks_full] = "Too many kinds of block here, it does not fit",
};

// something to tell a player (player_characters): a toast says it
static void character_notice_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(CharacterNotice);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(CharacterNotice, notice);
        spawn_toast(world, zox_get_link(world, e, CanvasLink), character_notice_texts[notice->value]);
    }
}
