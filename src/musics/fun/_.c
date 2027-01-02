#include "music.c"
#include "playlist.c"
#include "compose.c"
#include "theme.c"
#include "styles.c"

void process_arguments_musics(ecs *world, char* args[], int count) {
    (void) world;
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "--nomusic") == 0) {
            nomusic = 1;
            zox_log("+ setting enabled [nomusic]");
        }
    }
}
