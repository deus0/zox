// tst: stat_text, the tooltip text truncates to the room given, never writes past it
byte zox_tst_stat_text_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_stat_text_check(ecs* world) {
    (void) world;
    // a name of 300 letters
    char long_name[301];
    memset(long_name, 'a', 300);
    long_name[300] = '\0';
    // a room of 64 bytes with a guard byte after it
    char box[65];
    box[64] = '!';
    char* room = box;
    // the biggest numbers on a level stat: value and experience far past the room
    const entity stat = zox_new();
    zox_add(stat, StatLevel);
    zox_setv(stat, StatValue, 2000000000);
    zox_setv(stat, ExperienceValue, 2000000000);
    zox_setv(stat, ExperienceMax, 2000000000);
    stat_tooltip_text(world, room, 64, long_name, stat);
    zox_tst_check(room[63] == '\0', "level text did not end inside the room, last byte [%i]", room[63]);
    zox_tst_check(strlen(room) == 63, "level text was [%i] bytes long, expected 63", (int) strlen(room));
    zox_tst_check(box[64] == '!', "level text wrote past the room, guard byte is [%c]", box[64]);
    zox_tst_check(strncmp(room, "[aaa", 4) == 0, "level text did not start with the name, got [%.4s]", room);
    // a plain stat (no tags): just "[name]", still cut to the room
    memset(room, 0, 64);
    stat_tooltip_text(world, room, 64, long_name, zox_new());
    zox_tst_check(room[63] == '\0' && box[64] == '!', "plain text overflowed the room, last byte [%i] guard [%c]", room[63], box[64]);
}
