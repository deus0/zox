// a realm that ran without a folder has one (FolderBegun): its edits and the chunks they changed go there
void chunk_edits_folder_begun_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, FolderBegun);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        if (zox_valid(terrain) && zox_has(terrain, EditsLinks)) {
            chunk_edits_begin_folder(world, e, terrain);
        }
    }
}
