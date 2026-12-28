// menu: a game with a main menu, its settings and saves, and a land to walk behind New Game
//  bash bsh/build.sh menu --run
static const color_rgb day_sky = { 110, 165, 225 };

static void spawn_ground_block(ecs* world, entity realm, BlockLinks* blocks, const char* name, entity tag, color fill) {
    const entity e = spawn_block(world, (SpawnBlock) {
        .prefab = prefab_block, .name = name, .seed = zox_getv(realm, Seed), .tag = tag, .color = fill, .textures = 1 });
    zox_add(e, BlockBaked);             // its texture goes in the realm's tilemap
    zox_add(e, SingleTextureBlock);     // the same one on each side
    zox_set_parent(world, e, realm);
    add_to_BlockLinks(blocks, e);
}

// a realm's blocks, the land asks for them by tag, and its biomes, which pick from them
static void make_realm(ecs* world, entity realm) {
    const lint seed = zox_getv(realm, Seed);
    BlockLinks blocks = { 0 };
    spawn_ground_block(world, realm, &blocks, "soil", zox_id(BlockSoil), (color) { 120, 80, 48, 255 });
    spawn_ground_block(world, realm, &blocks, "grass", zox_id(BlockSoilGrass), (color) { 80, 160, 64, 255 });
    spawn_ground_block(world, realm, &blocks, "sand", zox_id(BlockSand), (color) { 200, 190, 130, 255 });
    spawn_ground_block(world, realm, &blocks, "stone", zox_id(BlockStone), (color) { 120, 120, 120, 255 });
    spawn_ground_block(world, realm, &blocks, "obsidian", zox_id(BlockObsidian), (color) { 30, 24, 40, 255 });
    BiomeLinks biomes = { 0 };
    const float2 climates[2] = { { 25, 80 }, { 15, 50 } };     // degrees, and percent wet. Two is the least a realm can have
    for (int i = 0; i < 2; i++) {
        const entity biome = spawn_biome(world, prefab_biome, realm, i ? "hills" : "meadow", seed + i);
        zox_set_parent(world, biome, realm);
        biome_from_climate(world, biome, climates[i], seed + i);     // how hilly and how green it is
        zox_setv(biome, BiomeSkyColor, day_sky);
        zox_setv(biome, TreeChance, 0);     // trees need blocks of their own
        zox_set_ptr(biome, BlockLinks, blocks);
        add_to_BiomeLinks(&biomes, biome);
    }
    zox_set_ptr(realm, BiomeLinks, biomes);
    dispose_BlockLinks(&blocks);
    dispose_BiomeLinks(&biomes);
    zox_add(realm, BlocksDirty);        // numbered, then drawn into the tilemap
    spawn_sun(world, realm, (color_rgb) { 230, 120, 70 });
}

void menu_realm_event(iter* it) {
    zox_sys_world();
    const SkyPalette day = { day_sky, { 190, 215, 235 } };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        make_realm(world, e);
        const entity game = zox_get_link(world, e, GameLink), sky = spawn_skybox(world, game, shader_skybox);
        initialize_game_sky(world, game, sky, day, day);     // its colours in the menus, and in play
    }
}

// a body in place of one made of parts, as the engine puts a character on the land
void menu_body_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_capsule_body(world, e, 1, 30, (color_rgb) { 235, 130, 70 }, 1);  // a metre high, no head drawn: the camera is its eyes
    }
}

// the engine makes the land, finds a place on it and spawns a character there (zox_game_mode_3D)
void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "menu";
    zox_game_type = zox_game_mode_3D;
    zox_game_camera_mode = zox_camera_state_first_person;
    zox_disable_towns = 1;
    zox_disable_post_processing = 0;    // bloom, tonemap and the rest, off till a game asks: in its options too
    world_height_default = 1;
    terrain_lod_far = 2;    // how far the land goes
    prefab_characters3_add_voxels(world);   // its characters live on blocks
    zox_setv(prefab_character3_player, GenerateCharacter, 0);
    zox_on_add(menu_body_event, [none] players.PlayerCharacter);
    add_touch_button(world, (TouchButton) { .click = { &button_event_jump }, .corner = float2_bottom_right, .graph = texture_graph_arrow });
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(menu_realm_event, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_menu_at_boot_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);  // its start menu, then its main one
}

// It shows its name, then a menu with New Game, Options and Exit, over an empty sky. New Game asks a name and starts a land
