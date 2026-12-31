// a mesh of a chunk's material at a depth: one so far, all of its tiles
static entity spawn_tile_mesh2(ecs* world, entity chunk_material, entity material, byte block_material) {
    zox_instance(block_material == zox_block_material_liquid ? prefab_liquid_mesh2 : prefab_tile_mesh2);
    zox_link(world, e, MaterialLink, material);
    zox_set_parent(world, e, chunk_material);
    zox_add(e, PreInitialize);
    generate_begin(world, e, zox_id(GenerateTileMesh2));
    return e;
}

// a chunk's tiles of one of its terrain's materials, as 3D's: chunk > ChunkMaterial > its meshes, ActiveMesh the one shown
static void spawn_chunk2_material(ecs* world, entity chunk, entity material) {
    const byte block_material = zox_getv(material, BlockMaterial);
    zox_instance(prefab_chunk2_material);
    zox_setv(e, BlockMaterial, block_material);
    zox_link(world, e, MaterialLink, material);
    zox_set_parent(world, e, chunk);
    const entity mesh = spawn_tile_mesh2(world, e, material, block_material);
    zox_link(world, e, ActiveMesh, mesh);
}

// a terrain's material: how its tiles of a block material are drawn, texture and shader its own. 0 without a gpu
static entity spawn_mesh2_material(ecs* world, entity terrain, byte block_material, entity texture, const char* name, const char* vertex, const char* fragment) {
    const entity shader = spawn_shader_request(world, name, vertex, fragment);
    if (!shader) {
        return 0;
    }
    zox_instance(prefab_material);
    zox_setv(e, BlockMaterial, block_material);
    zox_setv(e, PictureDepth, 0);
    zox_setv(e, Haze, ((color) { 0, 0, 0, 0 }));
    zox_link(world, e, MeshTextureLink, texture);
    zox_link(world, e, ShaderLink, shader);
    zox_set_parent(world, e, terrain);
    zox_set_parent(world, shader, e);
    zox_add(e, MaterialRequest);
    return e;
}

// a terrain's liquid (spawn_block2_liquid) drawn, over who's in it: before mesh_chunk2_parent
void mesh_chunk2_liquid(ecs* world, entity terrain, entity liquid) {
    const entity texture = zox_valid(liquid) ? zox_get_child_by_id(world, liquid, zox_id(Texture)) : 0;
    const entity material = !texture ? 0 :
        spawn_mesh2_material(world, terrain, zox_block_material_liquid, texture, "shader_liquid_mesh2", "liquid_mesh2.vert", "liquid_mesh2.frag");
    if (material) {
        zox_link(world, material, BlockLink, liquid);
    }
}

static entity mesh_chunk2_tiles(ecs* world, entity terrain, entity atlas, float tile_scale) {
    if (!atlas || !(tile_scale > 0) || !isfinite(tile_scale) || zox_has(terrain, MeshChunk2Parent)) {
        return 0;
    }
    const entity material = spawn_mesh2_material(world, terrain, zox_block_material_solid, atlas, "shader_tile_mesh2", "tile_mesh2.vert", "tile_mesh2.frag");
    if (material) {
        zox_setv(terrain, Scale1, tile_scale);
        zox_add(terrain, MeshChunk2Parent);
    }
    return material;
}

// Enable meshing on an existing or newly spawned chunk parent.
void mesh_chunk2_parent(ecs* world, entity parent, entity atlas, float tile_scale) {
    mesh_chunk2_tiles(world, parent, atlas, tile_scale);
}

// a terrain drawn far off (spawn_backdrop2): depth units behind the ground, so the view makes it smaller and slower, haze over it
void mesh_backdrop2(ecs* world, entity backdrop, entity atlas, float tile_scale, float depth, color haze) {
    const entity material = mesh_chunk2_tiles(world, backdrop, atlas, tile_scale);
    if (material) {
        zox_setv(material, PictureDepth, -depth);
        zox_setv(material, Haze, haze);
    }
}

// a chunk's shown mesh of a block material, 0 if it has none
entity get_chunk2_mesh(ecs* world, entity chunk, byte block_material) {
    entity mesh = 0;
    zox_each_child(world, chunk, zox_id(ChunkMaterial), chunk_material) {
        if (zox_getv(chunk_material, BlockMaterial) == block_material) {
            mesh = zox_get_link(world, chunk_material, ActiveMesh);
        }
    }
    return mesh;
}
