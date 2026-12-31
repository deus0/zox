static entity prefab_chunk2_material;
static entity prefab_tile_mesh2;
static entity prefab_liquid_mesh2;

static entity spawn_prefab_chunk2_material(ecs* world) {
    zox_prefab();
    zox_prefab_name("chunk2_material");
    zox_add(e, ChunkMaterial);
    zox_setv(e, BlockMaterial, zox_block_material_solid);
    return e;
}

static entity spawn_prefab_tile_mesh2(ecs* world) {
    zox_prefab();
    zox_prefab_name("tile_mesh2");
    zox_add(e, TileMesh2);
    zox_add(e, Mesh);
    zox_setv(e, RenderDepth, chunk2_depth);
    zox_add(e, MeshIndicies);
    zox_add(e, MeshVertices2D);
    zox_add(e, MeshUVs);
    zox_setv(e, MeshGPULink, 0);
    zox_setv(e, UvsGPULink, 0);
    zox_setv(e, MeshRenderCount, 0);
    return e;
}

static entity spawn_prefab_liquid_mesh2(ecs* world) {
    zox_prefab_child(prefab_tile_mesh2);
    zox_prefab_name("liquid_mesh2");
    zox_add(e, TransparentMesh);
    return e;
}

static void zox_prefabs_meshing2(ecs* world) {
    prefab_chunk2_material = spawn_prefab_chunk2_material(world);
    prefab_tile_mesh2 = spawn_prefab_tile_mesh2(world);
    prefab_liquid_mesh2 = spawn_prefab_liquid_mesh2(world);
}
