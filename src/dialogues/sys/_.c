#include "ui.c"
#include "animate_end.c"
#include "sound.c"
#include "player.c"
#include "face.c"
#include "end.c"

void zox_systems_dialogues(ecs* world) {
    zox_system(
        dialogue_speech_system,
        zoxp_update,
        [none] nodes.NodeRun,
        [none] dialogues.DialogueProcess,
        [none] core.Begin,
    );
    zox_system_1(
        player_dialogue_system,
        zoxp_spawn, // zoxp_update,
        [out] players.PlayerState
    );
    zox_system(
        dialogue_face_system,
        zoxp_update,
        [in] players.PlayerState,
        [none] players.Player
    );
    zox_system_1(
        dialogue_end_system,
        zoxp_spawn,
        [none] nodes.NodeRun,
        [none] dialogues.DialogueProcess,
        [none] core.Exit,
    );
}
