zox_tag(TileMesh2);             // a chunk's tiles of one material (TransparentMesh: a liquid's), its ChunkMaterial's child, one a RenderDepth
zox_tag(MeshChunk2Parent);      // a terrain whose chunks are drawn, by its materials (ins/_.c)
zox_tag(Chunk2Meshed);          // a chunk with its materials and meshes spawned
zox_tag(GenerateTileMesh2);
zoxc_color(Haze);               // on a material: what lies over all it draws, its alpha how much

static void zox_components_meshing2(ecs* world) {
    zoxd_tag(TileMesh2);
    zoxd_tag(MeshChunk2Parent);
    zoxd_tag(Chunk2Meshed);
    zoxd_tag(GenerateTileMesh2);
    zoxd_color(Haze);
}
