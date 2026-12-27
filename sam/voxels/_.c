// voxels: a small voxel world to fly over. Right click to look around (the first may only wake the mouse), then WASD to
//  move, Q and E for down and up
//  bash bsh/build.sh voxels --run
#define voxels_seed 666
static const color_rgb voxels_sky = { 110, 165, 225 };

static void spawn_ground_block(ecs* world, entity realm, BlockLinks* blocks, const char* name, entity tag, color fill) {
    const entity e = spawn_block(world, (SpawnBlock) {
        .prefab = prefab_block, .name = name, .seed = voxels_seed, .tag = tag, .color = fill, .textures = 1 });
    zox_add(e, BlockBaked);             // its texture goes in the realm's tilemap
    zox_add(e, SingleTextureBlock);     // the same one on each side
    zox_set_parent(world, e, realm);
    add_to_BlockLinks(blocks, e);
}

// a realm is a world's rules: its blocks, and its biomes which pick from them
static void spawn_voxels_realm(ecs* world, entity game) {
    const entity realm = spawn_realm(world, game, voxels_seed);
    // the land asks for blocks by tag: what's its soil, what's its stone
    BlockLinks blocks = { 0 };
    spawn_ground_block(world, realm, &blocks, "soil", zox_id(BlockSoil), (color) { 120, 80, 48, 255 });
    spawn_ground_block(world, realm, &blocks, "grass", zox_id(BlockSoilGrass), (color) { 80, 160, 64, 255 });
    spawn_ground_block(world, realm, &blocks, "sand", zox_id(BlockSand), (color) { 200, 190, 130, 255 });
    spawn_ground_block(world, realm, &blocks, "stone", zox_id(BlockStone), (color) { 120, 120, 120, 255 });
    spawn_ground_block(world, realm, &blocks, "obsidian", zox_id(BlockObsidian), (color) { 30, 24, 40, 255 });
    spawn_ground_block(world, realm, &blocks, "bricks", zox_id(BlockBricks), (color) { 150, 70, 60, 255 });   // a town's walls
    BiomeLinks biomes = { 0 };
    const float2 climates[2] = { { 25, 80 }, { 15, 50 } };     // degrees, and percent wet. Two is the least a realm can have
    for (int i = 0; i < 2; i++) {
        const entity biome = spawn_biome(world, prefab_biome, realm, i ? "hills" : "meadow", voxels_seed + i);
        zox_set_parent(world, biome, realm);
        biome_from_climate(world, biome, climates[i], voxels_seed + i);     // how hilly and how green it is
        zox_setv(biome, BiomeSkyColor, voxels_sky);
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

void voxels_start_event(iter* it) {
    zox_sys_world();
    const SkyPalette day = { voxels_sky, { 190, 215, 235 } };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity game = zox_get_child_by_id(world, e, zox_id(Game));
        initialize_game_sky(world, game, spawn_skybox(world, game, shader_skybox), day, day);
        spawn_voxels_realm(world, game);
    }
}

// the land streams in around a camera, which is let loose to fly
static void stream_around(ecs* world, entity camera, entity terrain) {
    zox_setv(camera, Position3D, ((float3) { 8, 14, 8 }));
    zox_set_link(world, camera, StreamLink, terrain);
    zox_setv(camera, StreamerLevel, stream_level_tunk);
    streamer_restream(world, camera);
    set_camera_free(world, camera);
}

// a realm's tilemap is drawn: its blocks can be too, so its land is made
void voxels_tilemap_done_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity realm = zox_get_parent(world, e);
        if (!zox_get_link(world, realm, TerrainLink)) {
            const entity terrain = spawn_terrain(world, realm, voxels_seed);
            stream_around(world, zox_get_link(world, zox_players[0], CameraLink), terrain);
        }
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "voxels";
    zox_game_camera_mode = zox_camera_state_first_person;   // without one it has no field of view, and sees nothing
    zox_vignette = 0;       // the menus' dark corners and grain
    zox_noise_strength = 0;
    world_height_default = 1;
    terrain_lod_far = 2;    // how far the land goes
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);   // each player gets a camera and a canvas
    zox_on_add(voxels_start_event, [none] apps.ScreenReady);
    zox_observer(voxels_tilemap_done_event, EcsOnRemove, [none] textures.Tilemap, [none] core.Generating);
}

// It shows low hills of grass, soil and sand under a blue sky
