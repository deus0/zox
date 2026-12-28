// platformer: a 2D world seen from the side. A and D or a stick walk, space jumps
//  bash bsh/build.sh platformer --run
#define tile_size 0.5f     // metres
#define body_size 0.5f
#define tiles_seen 10       // top to bottom
#define land_chunks 2       // each way from the middle
#define fall_speed_up 30.0f   // metres a second, each second
enum { tile_dirt = 1, tile_grass };

static void spawn_tile_block(ecs* world, entity realm, byte index, const char* name, color fill) {
    const entity e = spawn_block2(world, realm, index, index, name, fill, 0);
    zox_setv(e, BlockCollider, zox_block_solid);
}

// a realm is being made: its colours, and its tiles are part of it
void platformer_blocks_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_color_theme(world, e, zox_getv(e, Seed));    // its character, a circle, is in one of them
        spawn_tile_block(world, e, tile_dirt, "dirt", (color) { 120, 84, 56, 255 });
        spawn_tile_block(world, e, tile_grass, "grass", (color) { 78, 138, 66, 255 });
    }
}

// hills, and ledges over them to jump on: which tile is at a place, 0 none
static int hill_height(int x) {
    return (int) floorf(2 * sinf(x * 0.2f) + 2 * sinf(x * 0.07f));
}

static byte platformer_tile_at(lint seed, int2 tile) {
    const int height = hill_height(tile.x);
    if (tile.y > 2 && tile.y % 3 == 0 && (tile.x + tile.y * 5) % 16 > 10) {
        return tile_grass;
    }
    return tile.y > height ? 0 : tile.y == height ? tile_grass : tile_dirt;
}

// the game's state changed: its realm is made, so its land can be
void platformer_land_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GameState, state);
        if (state->value == zox_game_terrain_spawn) {
            const entity realm = zox_get_link(world, e, RealmLink);
            const entity land = spawn_chunk2_parent(world, realm);
            spawn_chunks2(world, land, int2_single(-land_chunks), int2_single(land_chunks - 1), 0, platformer_tile_at);
            mesh_chunk2_parent(world, land, spawn_tilemap2(world, realm), tile_size);
        }
    }
}

// what's behind the tiles: its camera's own colour
static void set_sky(ecs* world, entity player, color sky) {
    zox_setv(zox_get_link(world, player, CameraLink), Color, sky);
}

// the player's state changed: its character is made, and is put on the land
void platformer_player_event(iter* it) {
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
        const float2 body = float2_single(0.95f * body_size);     // a bit under its picture, which is a metre at a scale of 1
        set_tile_body(world, character, land, (float2) { tile_size / 2, (hill_height(0) + 1) * tile_size + body.y / 2 }, body);
        set_character2_jumper(world, character, fall_speed_up);
        set_player2_view(world, e, land, tiles_seen);
        set_sky(world, e, (color) { 110, 165, 225, 255 });
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    zox_setv(prefab_player_character2, Scale1, body_size);
    zox_setv(prefab_player_character2, FillColor, ((color) { 250, 165, 60, 255 }));    // a circle of these, with no picture of its own
    zox_setv(prefab_player_character2, OutlineColor, ((color) { 95, 50, 20, 255 }));
    game_name = "platformer";
    zox_game_type = zox_game_mode_2D;
    zox_game_camera_mode = zox_camera_state_2D;
    add_touch_button(world, (TouchButton) { .click = { &button_event_jump }, .corner = float2_bottom_right, .graph = texture_graph_arrow });
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(platformer_blocks_event, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_play_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);  // straight into a new realm
    zox_on_add(platformer_land_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(platformer_player_event, [in] players.PlayerState, [none] players.Player2, [none] core.Dirty);
}

// It shows green hills with ledges over them, and a circle on them that walks and jumps
