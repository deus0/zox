// what's switched on in a chunk (ActiveOctree, com/_.c): a door open, a gravity cube on; 0 off, later a wire's power
//  - nothing on: its root, one node at 0 (a chunk with nothing on is one check)
//  - saved after the block datas as a section (active_octree_section), only when something's on: an id byte, then the
//    tree as the voxels are saved (a node's value, a byte if it has children, its 8 children after)
//  - its block replaced or removed: off (voxel_update_queue_system, old_active)

// a file's tree deeper than this is refused, so a broken one can't make the loader recurse forever (chunks go to 5)
#define max_active_depth 8

// is anything on in it
static inline byte active_octree_any(const ActiveOctree* actives) {
    return actives && (octree_value(*actives) || octree_is_open(*actives));
}

static byte save_active_node(FILE* out, ActiveOctree node) {
    const byte saved[2] = { octree_value(node), octree_is_open(node) };
    if (fwrite(saved, 1, 2, out) != 2) {
        return 0;
    }
    for (byte i = 0; octree_is_open(node) && i < octree_length; i++) {
        if (!save_active_node(out, octree_child(node, i))) {
            return 0;
        }
    }
    return 1;
}

byte save_active_octree(FILE* out, const ActiveOctree* actives) {
    if (!active_octree_any(actives)) {
        return 1;
    }
    const byte section = active_octree_section;
    return fwrite(&section, 1, 1, out) == 1 && save_active_node(out, *actives);
}

// *read 0 if it ends too soon or goes deeper than depth
static ActiveOctree read_active_node(FILE* in, byte depth, byte* read) {
    byte saved[2] = { 0, 0 };
    if (fread(saved, 1, 2, in) != 2 || (saved[1] && !depth)) {
        *read = 0;
        return octree_leaf(0);
    }
    if (!saved[1]) {
        return octree_leaf(saved[0]);
    }
    ActiveOctree kids[octree_length];
    for (byte i = 0; i < octree_length; i++) {
        kids[i] = *read ? read_active_node(in, depth - 1, read) : octree_leaf(0);
    }
    return octree_join(kids, saved[0]);
}

// left as it was if it can't be read
byte load_active_octree(FILE* in, ActiveOctree* actives) {
    byte read = 1;
    ActiveOctree node = read_active_node(in, max_active_depth, &read);
    if (!read) {
        collapse_ActiveOctree(&node);
        return 0;
    }
    collapse_ActiveOctree(actives);
    *actives = node;
    return 1;
}

// the sections after a chunk's octree, its block datas and then what's on
byte save_chunk_sections(FILE* out, const BlockDatas* datas, const ActiveOctree* actives) {
    return save_block_datas(out, datas) && save_active_octree(out, actives);
}

// its block datas alone (what's on skipped)
byte load_block_datas(FILE* in, BlockDatas* datas) {
    return load_chunk_sections(in, datas, NULL);
}
