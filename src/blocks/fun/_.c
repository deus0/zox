// for now - voxels
int generate_voxel_seed(const lint seed, const byte index) {
    return (int) seed_rand((uint) seed * 2246822519u + index * 3266489917u);
}

color generate_random_voxel_color() {
    const byte color_margin = 32;
    return (color) { color_margin + zox_rand() % (255 - color_margin * 2), color_margin + zox_rand() % (255 - color_margin * 2), color_margin + zox_rand() % (255 - color_margin * 2), 255 };
}

#include "solids.c"
#include "place.c"
// a block's model's cube, its blocks a side: its BlockSize up to a power of two (a lamp three tall in four), 1 for most
static inline byte block_cube_blocks(ecs* world, entity block) {
    const int3 size = zox_valid(block) && zox_has(block, BlockSize) ? zox_getv(block, BlockSize) : (int3) { 1, 1, 1 };
    byte cube = 1;
    while (cube < int_max(size.x, int_max(size.y, size.z))) {
        cube <<= 1;
    }
    return cube;
}

// how many depths past a block's its model is: a bed's 1, two blocks a side
static inline byte block_extra_depth(ecs* world, entity block) {
    byte extra = 0;
    while (1 << extra < block_cube_blocks(world, block)) {
        extra++;
    }
    return extra;
}

// a block's persistent ID, its entity's name under its realm: its name, numbered past the first of it (block_dirt,
//  block_dirt_2..), so it's the same each load whatever its seed or look (saves: chunks3/io/fun/list.c)
#define block_id_max 64
static inline void block_id_of(const char* name, int number, char* id) {
    char key[block_id_max - 16];
    zox_persistent_key(name, key, sizeof(key));
    snprintf(id, block_id_max, number > 1 ? "block_%s_%i" : "block_%s", key, number);
}

// a realm's block by its ID, 0 if it has none of it
entity realm_block_of_id(ecs* world, const BlockLinks* blocks, const char* id, int length) {
    for (int i = 0; blocks && length && i < blocks->length; i++) {
        const char* name = zox_valid(blocks->value[i]) ? zox_get_name(blocks->value[i]) : NULL;
        if (name && strlen(name) == (size_t) length && !memcmp(name, id, length)) {
            return blocks->value[i];
        }
    }
    return 0;
}

// the ID of the block a realm has at a number, "" for none
const char* block_id_at(ecs* world, const BlockLinks* blocks, ushort number) {
    const entity block = blocks && number && number <= blocks->length ? blocks->value[number - 1] : 0;
    const char* id = zox_valid(block) ? zox_get_name(block) : NULL;
    return id && strlen(id) < block_id_max ? id : "";
}
