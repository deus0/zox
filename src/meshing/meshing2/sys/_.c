#include "mesh_spawn.c"
#include "build.c"
#include "render.c"

static void zox_systems_meshing2(ecs* world) {
    zox_system_1(chunk2_mesh_spawn_system, zoxp_spawn,
        [none] chunks2.Chunk2,
        [none] meshing2.MeshChunk2Parent(up ChildOf),
        [none] !meshing2.Chunk2Meshed);
    zox_system(tile_mesh2_build_system, zoxp_update,
        [out] rendering.MeshVertices2D,
        [out] rendering.MeshUVs,
        [out] rendering.MeshIndicies,
        [in] chunks2.TileNode(up ChildOf),
        [in] chunks2.Chunk2Position(up ChildOf),
        [none] meshing2.GenerateTileMesh2,
        [none] !rendering.TransparentMesh);
    zox_system(liquid_mesh2_build_system, zoxp_update,
        [out] rendering.MeshVertices2D,
        [out] rendering.MeshUVs,
        [out] rendering.MeshIndicies,
        [in] chunks2.TileNode(up ChildOf),
        [in] chunks2.Chunk2Position(up ChildOf),
        [none] meshing2.GenerateTileMesh2,
        [none] rendering.TransparentMesh);
    zox_render3_system(0, tile_mesh2_render_system,
        [in] chunks2.Chunk2Position(up ChildOf),
        [in] transforms.Scale1(up ChildOf),         // its terrain's
        [in] rendering.MeshGPULink,
        [in] rendering.UvsGPULink,
        [in] rendering.MeshRenderCount,
        [none] !core.Initialize,
        [none] !core.Invisible,
        [none] !rendering.TransparentMesh,
        [none] meshing2.TileMesh2);
    zox_render3_system(3, liquid_mesh2_render_system,       // over the particles too
        [in] chunks2.Chunk2Position(up ChildOf),
        [in] transforms.Scale1(up ChildOf),
        [in] rendering.MeshGPULink,
        [in] rendering.UvsGPULink,
        [in] rendering.MeshRenderCount,
        [none] !core.Initialize,
        [none] !core.Invisible,
        [none] rendering.TransparentMesh,
        [none] meshing2.TileMesh2);
}
