// a player's character going into a dungeon (InDungeon, in_dungeon_system) sees its name (a toast)
void dungeon_entered_toast(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        place_toast(world, e, zox_get_link(world, e, DungeonLink), "Entering", "a Dungeon");
    }
}

// a chest's vode spawned (chests gives it ChestOpen): its dungeon to find
void dungeon_chest_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        generate_begin(world, e, zox_id(GenerateDungeons));
    }
}

void zox_events_dungeons(ecs* world) {
    zox_on_add(dungeon_chest_event, [none] chests.ChestOpen);
    zox_on_add(dungeon_entered_toast, [none] dungeons.InDungeon, [none] players.PlayerCharacter);
    zox_on_add(region_dungeons_generate_event, [out] core.GenerateCounter, [none] regions.Region, [none] core.Generating);
    zox_on_add(chunk_dungeons_generate_event, [out] core.GenerateCounter, [none] voxel_terrains.TerrainChunk,
        [none] !saves.Loaded, [none] core.Generating);
}
