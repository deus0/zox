void zox_systems_blocks2(ecs* world) {
    zox_system(tilemap2_uv_system, zoxp_update,
        [in] textures.TilemapSize,
        [out] textures.TilemapUVs,
        [none] textures.Tilemap2,
        [none] textures.GenerateTilemapUVs);
}