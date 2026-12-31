#include "start.c"
#include "end.c"

// the player's state changed (its core Dirty): a game starts or ends for it
static void player_character_state_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        player_state_game_begin(world, e, state->value);
        player_state_game_end(world, e, state->value);
    }
}

// a game starts saving (its core Dirty): its players' characters get their last state written with the rest
static void character_game_saving_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GameState, state);
        if (state->value != zox_game_state_saving) {
            continue;
        }
        iter players = zox_children(world, e);
        while (zox_children_next(players)) {
            for (int j = 0; j < players.count; j++) {
                const entity character = zox_has(players.entities[j], Player) ?
                    zox_get_link(world, players.entities[j], CharacterLink) : 0;
                if (zox_valid(character) && !zox_is_disabled(character)) {
                    character_journal_last_state(world, character);
                }
            }
        }
    }
}

// its realm has a folder from now on: its players' characters begin their journals there
static void character_folder_begun_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity game = zox_get_link(world, it->entities[i], GameLink);
        if (!zox_valid(game)) {
            continue;
        }
        zox_each_child(world, game, zox_id(Player), player) {
            const entity character = zox_get_link(world, player, CharacterLink);
            if (zox_valid(character) && !zox_has(character, SaveJournal)) {
                zox_add(character, CharacterJournalBind);
            }
        }
    }
}

// the player's state changed (its core Dirty): at respawn its dead body saves and goes, the camera moves to its bed (it
//  stays where it died without one) and it starts as any game does: its land streams in, then player_begin_system
//  spawns its new character there
void player3_respawn_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value != zox_player_state_respawn) {
            continue;
        }
        const entity character = zox_get_link(world, e, CharacterLink);
        if (zox_valid(character) && !zox_has(character, Dead)) {
            continue;
        }
        const entity camera = player_streamer(world, e);
        const entity realm = zox_get_link(world, zox_get_parent(world, e), RealmLink);
        const entity terrain = zox_valid(realm) ? zox_get_link(world, realm, TerrainLink) : 0;
        if (!zox_valid(camera) || !zox_valid(terrain)) {
            zox_loge("[player3_respawn_event] [%s] has no camera or terrain", zox_getn(e));
            continue;
        }
        if (camera != e) {
            camera_detach(world, camera);
        }
        if (zox_valid(character)) {
            zox_add(character, CharacterJournalUnload);
            // a failed save keeps the body a while: not the player's now, nor has it a camera to take back
            zox_set_link(world, e, CharacterLink, 0);
            zox_set_link(world, character, CameraLink, 0);
        }
        if (zox_has(e, HomePosition)) {
            game_start_camera_at(world, camera, terrain, zox_getv(e, HomePosition), float3_zero, quaternion_identity);
        }
        zox_add(e, Respawning);
        zox_setv(e, PlayerStateTarget, zox_player_state_starting);  // in its Dirty observer: applied next frame
    }
}

static void character_journal_asked(iter* it) {
    zox_sys_world();
    zox_enable(zox_id(character_journal_system));
}

void zox_events_player_characters(ecs* world) {
    zox_on_add(character_folder_begun_event, [none] realms.Realm, [none] saves.FolderBegun);
    zox_on_add(character_game_saving_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(player_character_state_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
    // one that asks can be disabled (quit before its chunk is in)
    zox_observe_disabled(character_journal_asked, EcsOnAdd, [none] player_characters.CharacterJournalLoad);
    zox_observe_disabled(character_journal_asked, EcsOnAdd, [none] player_characters.CharacterJournalUnload);
    zox_observe_disabled(character_journal_asked, EcsOnAdd, [none] player_characters.CharacterJournalBind);
    zox_on_add(player3_respawn_event, [in] players.PlayerState, [none] players.Player3, [none] core.Dirty);
}
