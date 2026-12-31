// A realm's grid as the gpu takes it (gpu_mesh_grid): the blocks met in it listed once, air first, then each cell a place in
//  that list, in as few bits as hold every place
//  - up to 16 kinds: 4 bits a cell. Up to 256: 8. More: 16 and no list, each cell the block's number itself
//  - in whole uints: the header, the list (a block's number in its realm each), the cells, its borders' samples (border.c)
//  - the shader reads it in one place too (gpu_mesh.c's voxel_at)

typedef struct {
    uint bytes;         // all of it, the header too
    uint cells;         // how many (gpu_mesh_grid_bytes), so another depth's is told apart
    uint bits;          // a cell's
    uint kinds;         // in the list, 0 with 16 bits
    uint planes[6];     // each side's border with a finer chunk (voxel_borders), 0 none
} voxel_grid_header;

#define voxel_grid_kinds_most 256

// where its cells start, in uints
static inline uint voxel_grid_cells_at(const voxel_grid_header* header) {
    return sizeof(voxel_grid_header) / sizeof(uint) + header->kinds;
}

// does it hold a whole grid of cells
static inline byte voxel_grid_holds(const GridVoxels* packed, uint cells) {
    const voxel_grid_header* header = (const voxel_grid_header*) packed->value;
    return packed->length > (int) sizeof(voxel_grid_header) && header->bytes == (uint) packed->length && header->cells == cells;
}

// a grid of cells packed, nothing in it without memory
static inline void voxel_grid_pack(GridVoxels* packed, const ushort* grid, uint cells, const voxel_borders* borders) {
    uint list[voxel_grid_kinds_most] = { 0 };
    byte places[cells];
    uint kinds = 1, place = 0;
    for (uint i = 0; i < cells; i++) {
        if (grid[i] != list[place]) {   // mostly the cell before's
            for (place = 0; place < kinds && list[place] != grid[i]; place++);
            if (place == voxel_grid_kinds_most) {
                kinds = 0;
                break;
            }
            if (place == kinds) {
                list[kinds++] = grid[i];
            }
        }
        places[i] = place;
    }
    voxel_grid_header header = { .cells = cells, .bits = !kinds ? 16 : kinds > 16 ? 8 : 4, .kinds = kinds };
    memcpy(header.planes, borders->plane, sizeof(header.planes));
    const uint cells_at = voxel_grid_cells_at(&header), samples_at = cells_at + (cells * header.bits + 31) / 32;
    header.bytes = samples_at * sizeof(uint) + borders->length;
    resize_GridVoxels(packed, header.bytes);
    if (packed->length != (int) header.bytes) {
        resize_GridVoxels(packed, 0);
        return;
    }
    uint* to = (uint*) packed->value;
    memcpy(to, &header, sizeof(header));
    memcpy(to + cells_at - kinds, list, kinds * sizeof(uint));
    to[samples_at - 1] = 0;     // past the last cell, when they end inside a uint
    byte* bytes = (byte*) (to + cells_at);
    if (header.bits == 16) {
        memcpy(bytes, grid, cells * sizeof(ushort));
    } else if (header.bits == 8) {
        memcpy(bytes, places, cells);
    } else {
        for (uint i = 0; i < cells / 2; i++) {
            bytes[i] = places[i * 2] | (places[i * 2 + 1] << 4);
        }
    }
    if (borders->length) {
        memcpy(to + samples_at, borders->samples, borders->length);
    }
}

#ifdef zox_tests
// a packed grid's block at a cell, as the shader reads it
static inline ushort voxel_grid_block(const byte* packed, uint cell) {
    const voxel_grid_header* header = (const voxel_grid_header*) packed;
    const uint* cells = (const uint*) packed + voxel_grid_cells_at(header);
    const uint bit = cell * header->bits;
    const uint value = (cells[bit >> 5] >> (bit & 31)) & ((1u << header->bits) - 1);
    return header->kinds ? cells[(int) value - (int) header->kinds] : value;
}
#endif
