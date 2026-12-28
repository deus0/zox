// topdown: a 2D world seen from above, with a villager on it. WASD or a stick walks
//  bash bsh/build.sh topdown --run
#define tile_size 0.5f      // metres
#define tiles_seen 12       // top to bottom
#define land_chunks 2       // each way from the middle
enum { tile_water = 1, tile_sand, tile_grass };

static void spawn_tile_block(ecs* world, entity realm, byte index, const char* name, color fill, byte collider) {
    const entity e = spawn_block2(world, realm, index, index, name, fill, 0);
    zox_setv(e, BlockCollider, collider);
}

// a realm is being made: its colours, and its tiles are part of it
void topdown_blocks_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_color_theme(world, e, zox_getv(e, Seed));    // its character, a circle, is in one of them
        spawn_tile_block(world, e, tile_water, "water", (color) { 52, 98, 168, 255 }, zox_block_solid);     // in the way
        spawn_tile_block(world, e, tile_sand, "sand", (color) { 206, 182, 120, 255 }, zox_block_air);
        spawn_tile_block(world, e, tile_grass, "grass", (color) { 78, 138, 66, 255 }, zox_block_air);
    }
}

// an island: which tile is at a place
static byte island_tile_at(lint seed, int2 tile) {
    const float shore = 12 + 3 * sinf(tile.x * 0.3f) * cosf(tile.y * 0.25f);
    const float away = sqrtf(tile.x * tile.x + tile.y * tile.y);
    return away > shore ? tile_water : away > shore - 3 ? tile_sand : tile_grass;
}

// one who stands on the land, a circle too, with lines to say; gone with its realm
static void spawn_villager(ecs* world, entity realm, float2 position) {
    char* lines[] = { "Hello there!", "Not many wash up on this shore.", "Mind the water, it's deep." };
    const entity e = spawn_character2(world, prefab_character2, realm, position);
    zox_set_parent(world, e, realm);
    set_ZoxName(world, e, "Villager");      // its window's title, and its voice
    zox_setv(e, FillColor, ((color) { 240, 240, 235, 255 }));
    zox_link(world, e, Dialogue, spawn_dialogue_tree_texts(world, e, lines, 3).x);
}

// the game's state changed: its realm is made, so its land can be
void topdown_land_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GameState, state);
        if (state->value == zox_game_terrain_spawn) {
            const entity realm = zox_get_link(world, e, RealmLink);
            const entity land = spawn_chunk2_parent(world, realm);
            spawn_chunks2(world, land, int2_single(-land_chunks), int2_single(land_chunks - 1), 0, island_tile_at);
            mesh_chunk2_parent(world, land, spawn_tilemap2(world, realm), tile_size);
            spawn_villager(world, realm, (float2) { 1.5f, 0.5f });
        }
    }
}

// the player's state changed: its character is made, and is put on the land
void topdown_player_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        const entity character = zox_get_link(world, e, CharacterLink);
        if (state->value != zox_player_state_play_trigger || !zox_valid(character) || zox_has(character, LastPosition2)) {
            continue;
        }
        const entity realm = zox_get_link(world, zox_get_parent(world, e), RealmLink);
        const entity land = zox_get_child_by_id(world, realm, zox_id(Chunk2Parent));
        set_tile_body(world, character, land, float2_zero, float2_single(0.95f));    // its picture is a metre wide
        set_player2_view(world, e, land, tiles_seen);
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    zox_setv(prefab_player_character2, FillColor, ((color) { 250, 165, 60, 255 }));    // a circle of these, with no picture of its own
    zox_setv(prefab_player_character2, OutlineColor, ((color) { 95, 50, 20, 255 }));
    game_name = "topdown";
    zox_game_type = zox_game_mode_2D;
    zox_game_camera_mode = zox_camera_state_2D;
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(topdown_blocks_event, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_play_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);  // straight into a new realm
    zox_on_add(topdown_land_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(topdown_player_event, [in] players.PlayerState, [none] players.Player2, [none] core.Dirty);
}

// It shows a green island with a sandy shore, a circle on it that walks, and a white one that stands there: a villager
