#include "start.c"
#include "spawn.c"
#include "respawn.c"
#include "journal.c"
#include "streamer.c"

void zox_systems_player_characters(ecs* world) {
    zox_system(
        player_start_system,
        zoxp_update,
        [out] players.PlayerState,
        [out] players.PlayerStateDirty,
        [none] players.Player3,
        [none] !player_characters.SpawnPlaceAsked
    );
    zox_system_1(
        player_begin_system,
        zoxp_spawn,
        [out] players.PlayerState,
        [out] players.PlayerStateDirty,
        [none] players.Player3
    );
    zox_system(
        player3_respawn_system,
        zoxp_update,
        [out] players.PlayerStateDirty,
        [out] players.PlayerState,
        [none] players.Player
    );
    zox_system(
        player_streamer_system,
        zoxp_update,
        [out] transforms3.Position3D,
        [none] players.Player,
        [none] streaming.Streamer
    );
    // the player character's journal, writable, at the frame's end after saves' identify: load, unload (frees a
    //  respawn's file), then bind its new character
    zox_system_immediate(
        character_journal_system,
        zoxp_writable,
        0
    );
    zox_disable(zox_id(character_journal_system));
    // one that asks can be disabled (quit before its chunk is in)
    zox_observe_disabled(character_journal_asked, EcsOnAdd, [none] player_characters.CharacterJournalLoad);
    zox_observe_disabled(character_journal_asked, EcsOnAdd, [none] player_characters.CharacterJournalUnload);
    zox_observe_disabled(character_journal_asked, EcsOnAdd, [none] player_characters.CharacterJournalBind);
    zox_on_add(player3_respawn_event, [in] players.PlayerState, [none] players.Player3, [none] core.Dirty);
}
