// A dungeon's chest gives its dungeon's loot: the vode's LootLink its dungeon's, found once from where it stands
//  - every chest's vode has it to do as it spawns (GenerateDungeons and core Generating, eve/_.c), and can't be
//    opened till it's done (vodes/chests/fun/open.c)
//  - waits while its region generates: its dungeons and their chests are in once it's done
//  - one of no dungeon, or with no region, is done as it is: its loot is its block kind's
void dungeon_chest_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelLocalPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(VoxelLocalPosition, local);
        const entity chunk = zox_get_link(world, e, ChunkLink);
        const entity tunk = zox_valid(chunk) ? zox_get_link(world, chunk, TunkLink) : 0;
        const entity region = zox_valid(tunk) ? zox_get_link(world, tunk, RegionLink) : 0;
        if (zox_valid(region)) {
            if (zox_has(region, Generating)) {
                continue;
            }
            const entity dungeon = dungeon_of_chest(world, region, chunk_block_position(world, chunk, local->value));
            const entity group = dungeon ? zox_get_link(world, dungeon, LootLink) : 0;
            if (group) {
                zox_set_link(world, e, LootLink, group);
            }
        }
        generate_end(world, e, zox_id(GenerateDungeons));
    }
    zox_sys_on_end();
} zoxd_system(dungeon_chest_system);
