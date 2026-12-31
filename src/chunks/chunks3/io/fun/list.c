// A chunk's file begins with a mark, then the blocks its list holds (ChunkBlocks): how many past air, each its ID's length
//  and letters (block_id_of). Its tree comes after, each node a place in that list
//  - a file from before the list has no mark: refused, its chunk is made again from the seed
//  - a block its realm no longer has is air
static const char chunk_file_mark[4] = { 'z', 'c', 'h', 1 };

byte save_chunk_list(ecs* world, FILE* out, const ChunkBlocks* list, const BlockLinks* blocks) {
    const byte kinds = list && list->length ? list->length - 1 : 0;
    byte ok = fwrite(chunk_file_mark, sizeof(chunk_file_mark), 1, out) == 1 && fwrite(&kinds, 1, 1, out) == 1;
    for (int place = 1; ok && place <= kinds; place++) {
        const char* id = block_id_at(world, blocks, list->value[place]);
        const byte length = strlen(id);
        ok = fwrite(&length, 1, 1, out) == 1 && fwrite(id, 1, length, out) == length;
    }
    return ok;
}

// to: the place in the chunk's list of each of the file's. 0 if it can't be read
byte load_chunk_list(ecs* world, FILE* in, chunk_voxels voxels, const BlockLinks* blocks, byte* to) {
    char mark[sizeof(chunk_file_mark)];
    byte kinds;
    if (fread(mark, sizeof(mark), 1, in) != 1 || memcmp(mark, chunk_file_mark, sizeof(mark)) || fread(&kinds, 1, 1, in) != 1) {
        return 0;
    }
    for (int place = 1; place <= kinds; place++) {
        char id[block_id_max];
        byte length;
        if (fread(&length, 1, 1, in) != 1 || length >= block_id_max || fread(id, 1, length, in) != length) {
            return 0;
        }
        const entity block = realm_block_of_id(world, blocks, id, length);
        const int now = block ? chunk_block_place(voxels, zox_getv(block, BlockIndex)) : 0;
        to[place] = now < 0 ? 0 : now;
    }
    return 1;
}
