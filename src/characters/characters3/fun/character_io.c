
void load_character_player(ecs *world, entity realm, entity e, float3* position, float3* euler, float4* rotation) {
    const FolderPath* path = zox_get(realm, FolderPath);
    SaveDataCharacter save;
    char name[32];
    if (load_file_struct_prefix(path->value, get_player_save_file(e, name, sizeof(name)), &save, sizeof(SaveDataCharacter),
        sizeof(SaveDataCharacterLegacy))) {
        *position = save.position;
        *euler = save.euler;
        if (save.has_home) {
            zox_setv(e, HomePosition, save.home);
        } else {
            zox_remove(e, HomePosition);
        }
        float map_bounds_y = realm_world_height(world, realm) * octree_size(terrain_depth);
        if (position->y < -map_bounds_y || position->y > map_bounds_y) {
            zox_loge("Character was saved out of map bounds Y [%f]", position->y);
            position->y = 42;
        }
    } else {
        zox_logw("Character Save File Corrupted [%s]", path);
        zox_remove(e, HomePosition);
        // TODO: Handle more gracefully
        *position = (float3) { 1, 42, 1 };
        *euler = float3_zero;
    }
    *rotation = quaternion_from_euler(*euler);
}
