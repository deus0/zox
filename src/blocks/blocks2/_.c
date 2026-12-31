// Realm-owned tile definitions with byte indices and procedural textures.
zox_tag(Block2);

entity prefab_block2;

#include "looks.c"

entity find_block2(ecs* world, entity realm, byte index) {
    if (!index || !zox_valid(realm)) {
        return 0;
    }
    iter children = zox_children(world, realm);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity block = children.entities[i];
            if (zox_has(block, Block2) && zox_getv(block, TilemapIndex) == index) {
                zox_children_end(children);
                return block;
            }
        }
    }
    return 0;
}

static entity spawn_block2_kind(ecs* world, entity realm, byte index, lint seed, const char* name, color fill, entity kind) {
    if (!index || !zox_valid(realm) || find_block2(world, realm, index)) {
        return 0;
    }
    zox_instance(prefab_block2);
    zox_set_unique_name(e, name);
    set_ZoxName(world, e, name);
    zox_setv(e, TilemapIndex, index);
    zox_setv(e, Seed, seed);
    zox_setv(e, Color, fill);
    if (kind) {
        zox_add_id(e, kind);
    }
    zox_set_parent(world, e, realm);
    return e;
}

static void set_block2_texture(ecs* world, entity block, entity texture, int2 size, byte look) {
    zox_setv(texture, TextureSize, int2_multiply1(size, block2_span));
    zox_setv(texture, TextureSpan, block2_span);
    zox_link(world, texture, BlockLink, block);
    zox_setv(texture, ChildIndex, look);
    zox_set_parent(world, texture, block);
}

entity spawn_block2(ecs* world, entity realm, byte index, lint seed, const char* name, color fill, entity kind) {
    const entity e = spawn_block2_kind(world, realm, index, seed, name, fill, kind);
    if (e) {
        set_block2_texture(world, e, spawn_texture_dirt(world, prefab_texture_noise, seed, fill), zox_getv(prefab_texture_noise, TextureSize), block2_look_plain);
    }
    return e;
}

// one with a look for its open sides (looks.c), all of them graph's; odd and odd_level: how many in a hundred are its odd ones
//  - a graph with a spill node lies over its neighbours of other kinds, the lower TilemapIndex over the higher
entity spawn_block2_graph(ecs* world, entity realm, byte index, lint seed, const char* name, color fill, entity kind, entity graph,
    byte odd, byte odd_level)
{
    const entity e = spawn_block2_kind(world, realm, index, seed, name, fill, kind);
    if (!e) {
        return 0;
    }
    set_block2_looks(world, e, odd, odd_level);
    const byte drawn = graph && texture_mode == zox_texture_mode_default, spills = drawn && graph_has_step(world, graph, zox_id(TextureSpillNode));
    const int2 size = zox_getv(drawn && zox_has(graph, TextureSize) ? graph : prefab_texture_noise, TextureSize);
    for (byte look = 0; look < block2_looks; look++) {
        const byte spill = block2_look_spill(look);
        if ((look == block2_look_odd && !odd) || (look == block2_look_odd_level && !odd_level) || (spill && !spills)) {
            continue;
        }
        const entity texture = spawn_texture_dirt(world, prefab_texture_noise, seed, fill);
        zox_link(world, texture, TextureColorsLink, realm);
        if (drawn) {
            set_texture_graph(world, texture, graph);
        }
        zox_setv(texture, TextureOpen, block2_look_open(look));
        zox_setv(texture, TextureSpill, spill);
        if (look == block2_look_odd || look == block2_look_odd_level) {
            zox_add(texture, TextureOdd);
        }
        set_block2_texture(world, e, texture, size, look);
    }
    return e;
}

// one that's gone into and seen through, water: not on the tilemap, a mesh of its own draws it with its animated texture
//  (meshing2's mesh_chunk2_liquid)
entity spawn_block2_liquid(ecs* world, entity realm, byte index, lint seed, const char* name, entity kind) {
    const entity e = spawn_block2_kind(world, realm, index, seed, name, color_white, kind);
    if (!e) {
        return 0;
    }
    zox_setv(e, BlockMaterial, zox_block_material_liquid);
    zox_setv(e, BlockCollider, zox_block_air);
    const entity texture = zox_ins(world, prefab_texture_water);
    zox_setv(texture, Seed, seed);
    set_block2_texture(world, e, texture, int2_single(16), block2_look_plain);
    return e;
}

static entity spawn_prefab_block2(ecs* world) {
    zox_prefab();
    zox_prefab_name("block2");
    zox_add(e, Block2);
    zox_setv(e, ZoxName, 0);
    zox_setv(e, TilemapIndex, 0);
    zox_setv(e, Seed, 0);
    zox_setv(e, Color, color_white);
    zox_setv(e, BlockCollider, zox_block_solid);
    zox_setv(e, BlockMaterial, zox_block_material_solid);
    zox_setv(e, BlockFriction, 1);
    return e;
}

#include "tilemap.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_blocks2(ecs* world) {
    zox_module(blocks2);
    zoxd_tag(Block2);
    zox_system(tilemap2_uv_system, zoxp_update,
        [in] textures.TilemapSize,
        [out] textures.TilemapUVs,
        [none] textures.Tilemap2,
        [none] textures.GenerateTilemapUVs);
    prefab_block2 = spawn_prefab_block2(world);
#ifdef zox_tests
    zox_tsts_blocks2();
#endif
}
