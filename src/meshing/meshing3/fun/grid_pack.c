// A realm's grid as the gpu takes it (gpu_mesh_grid): its own list with only the blocks met in its cells, air first, then each
//  cell a place in that, in as few bits as hold every place
//  - up to 16 kinds: 4 bits a cell. Up to 256: 8. More: 16
//  - in whole uints: the header, the list (what each block is, gpu_mesh_block), the cells, its borders' samples (border.c)
//  - the shader reads it in one place too (gpu_mesh.c's voxel_at)

typedef struct {
    uint bytes;         // all of it, the header too
    uint cells;         // how many (gpu_mesh_grid_bytes), so another depth's is told apart
    uint bits;          // a cell's
    uint kinds;         // in the list
    uint planes[6];     // each side's border with a finer chunk (voxel_borders), 0 none
} voxel_grid_header;

// where its cells start, in uints
static inline uint voxel_grid_cells_at(const voxel_grid_header* header) {
    return sizeof(voxel_grid_header) / sizeof(uint) + header->kinds;
}

// does it hold a whole grid of cells
static inline byte voxel_grid_holds(const GridVoxels* packed, uint cells) {
    const voxel_grid_header* header = (const voxel_grid_header*) packed->value;
    return packed->length > (int) sizeof(voxel_grid_header) && header->bytes == (uint) packed->length && header->cells == cells;
}

// a grid of cells packed, blocks what each of the kinds in its list is (gpu_mesh_block), nothing in it without memory
static inline void voxel_grid_pack(GridVoxels* packed, const ushort* grid, const uint* blocks, int kinds, uint cells,
    const voxel_borders* borders)
{
    // which are met, then the place of each here
    ushort to[kinds + 1];
    memset(to, 0, sizeof(to));
    for (uint i = 0; i < cells; i++) {
        to[grid[i]] = 1;
    }
    uint list[kinds + 1], count = 1;
    list[0] = to[0] = 0;
    for (int place = 1; place < kinds; place++) {
        if (to[place]) {
            list[count] = blocks[place];
            to[place] = count++;
        }
    }
    voxel_grid_header header = { .cells = cells, .bits = count > 256 ? 16 : count > 16 ? 8 : 4, .kinds = count };
    memcpy(header.planes, borders->plane, sizeof(header.planes));
    const uint cells_at = voxel_grid_cells_at(&header), samples_at = cells_at + (cells * header.bits + 31) / 32;
    header.bytes = samples_at * sizeof(uint) + borders->length;
    resize_GridVoxels(packed, header.bytes);
    if (packed->length != (int) header.bytes) {
        resize_GridVoxels(packed, 0);
        return;
    }
    uint* at = (uint*) packed->value;
    memcpy(at, &header, sizeof(header));
    memcpy(at + cells_at - count, list, count * sizeof(uint));
    at[samples_at - 1] = 0;     // past the last cell, when they end inside a uint
    byte* bytes = (byte*) (at + cells_at);
    if (header.bits == 16) {
        for (uint i = 0; i < cells; i++) {
            ((ushort*) bytes)[i] = to[grid[i]];
        }
    } else if (header.bits == 8) {
        for (uint i = 0; i < cells; i++) {
            bytes[i] = to[grid[i]];
        }
    } else {
        for (uint i = 0; i < cells / 2; i++) {
            bytes[i] = to[grid[i * 2]] | (to[grid[i * 2 + 1]] << 4);
        }
    }
    if (borders->length) {
        memcpy(at + samples_at, borders->samples, borders->length);
    }
}

#ifdef zox_tests
// what's at a packed grid's cell (gpu_mesh_block), as the shader reads it
static inline uint voxel_grid_block(const byte* packed, uint cell) {
    const voxel_grid_header* header = (const voxel_grid_header*) packed;
    const uint* cells = (const uint*) packed + voxel_grid_cells_at(header);
    const uint bit = cell * header->bits;
    const uint value = (cells[bit >> 5] >> (bit & 31)) & ((1u << header->bits) - 1);
    return cells[(int) value - (int) header->kinds];
}
#endif
