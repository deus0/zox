entity prefab_chunk_edits;

void set_prefabs_chunks3edits(ecs* world) {
    zox_setv(prefab_chunk_textured, BlockSwitches, 0);
    zox_setv(prefab_chunk_textured, HeardSwitches, 0);
    zox_prefab();
    zox_prefab_name("chunk_edits");
    zox_setv(e, EditsPlace, int3_zero);
    zox_setv(e, ChunkEdits, 0);
    zox_setv(e, EditsWritten, 0);
    prefab_chunk_edits = e;
}
