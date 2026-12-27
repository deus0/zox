#include "ui.c"
#include "animate_end.c"
#include "sound.c"
#include "player.c"
#include "face.c"
#include "exit.c"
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
    zox_system(
        dialogue_exit_system,
        zoxp_update,
        [in] core.TriggerActionE,
    );
    zox_system_1(
        dialogue_end_system,
        zoxp_spawn,
        [none] nodes.NodeRun,
        [none] dialogues.DialogueProcess,
        [none] core.Exit,
    );
    zox_on_add(
        animate_text_end_event,
        [none] dialogues.DialogueLabel,
        [none] texts.AnimateTextEnded
    );
    zox_on_add(
        dialogue_sound_event,
        [in] texts.TargetText,
        [in] texts.TextData,
        [out] dialogues.VoiceIndex,
        [none] dialogues.DialogueLabel,
        [none] texts.GlyphSpawnedDirty
    );
}
