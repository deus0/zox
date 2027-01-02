// a model's voxels with a side open, which its light is worked out for (light.c)
static inline byte picture_voxel(const PictureVoxels* v, int x, int y, int z) {
    return x < 0 || y < 0 || z < 0 || x >= v->side || y >= v->side || z >= v->side ? 0 : v->grid[((size_t) x * v->side + y) * v->side + z];
}

// its voxels with a side open, a slice of it (an x) at a time; room: how many places there's memory for
static void picture_voxels_seen_slice(PictureVoxels* v, int x, int* room) {
    for (int y = 0; y < v->side; y++) for (int z = 0; z < v->side; z++) {
        if (!picture_voxel(v, x, y, z) || (picture_voxel(v, x - 1, y, z) && picture_voxel(v, x + 1, y, z) && picture_voxel(v, x, y - 1, z) &&
            picture_voxel(v, x, y + 1, z) && picture_voxel(v, x, y, z - 1) && picture_voxel(v, x, y, z + 1)))
        {
            continue;
        }
        if (v->count == *room) {
            *room = int_max(4096, *room * 2);
            v->places = realloc(v->places, *room * sizeof(int3));
        }
        v->places[v->count++] = (int3) { x, y, z };
    }
}

void picture_voxels_seen(PictureVoxels* v) {
    int room = 0;
    for (int x = 0; x < v->side; x++) {
        picture_voxels_seen_slice(v, x, &room);
    }
}

PictureVoxels create_picture_voxels(const VoxelNode* voxels, byte depth) {
    PictureVoxels v = { .side = octree_size(depth) };
    v.grid = malloc((size_t) v.side * v.side * v.side);
    octree_fill_grid(*voxels, 0, depth, int3_zero, int3_zero, v.grid, v.side, 0);
    picture_voxels_seen(&v);
    return v;
}

void dispose_picture_voxels(PictureVoxels* v) {
    free(v->grid);
    free(v->places);
}

