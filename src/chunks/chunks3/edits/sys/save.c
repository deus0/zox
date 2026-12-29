// a place's new edits to its file, if its realm has a folder. One that couldn't be is tried again with the place's next
void chunk_edits_save_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ChunkEdits);
    zox_sys_out(EditsWritten);
    zox_sys_in(EditsPlace);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ChunkEdits, edits);
        zox_sys_o(EditsWritten, written);
        zox_sys_i(EditsPlace, place);
        const entity terrain = zox_get_parent(world, e);
        chunk_edits_save(world, zox_valid(terrain) ? zox_get_link(world, terrain, BlockManagerLink) : 0, place->value, edits, &written->value);
        zox_remove(e, EditsUnsaved);
    }
    zox_sys_on_end();
} zoxd_system(chunk_edits_save_system);
