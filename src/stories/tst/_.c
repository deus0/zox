#include "speech.c"

static byte zox_tst_stories_ready(ecs* world) {
    return 1;
}

void zox_tsts_stories(ecs* world) {
    zox_tst_add("story_speech", zox_tst_stories_ready, zox_tst_story_speech_check, 10);
    zox_tst_set_setup("story_speech", NULL, 1);
}
