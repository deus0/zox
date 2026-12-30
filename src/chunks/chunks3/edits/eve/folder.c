// a realm that ran without a folder has one (FolderBegun), its block table written or its chunks there put to it (chunks3/io/sys/block_table.c):
//  its edits and the chunks they changed go there
void chunk_edits_folder_begun_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!zox_has(e, FolderBegun)) {
            continue;
        }
        zox_remove(e, FolderBegun);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        if (zox_valid(terrain) && zox_has(terrain, EditsLinks)) {
            chunk_edits_begin_folder(world, e, terrain);
        }
    }
}

// first its blocks' order there: chunks of another time may have been saved by another
void realm_folder_blocks_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_add(it->entities[i], BlockTableDirty);
    }
}
