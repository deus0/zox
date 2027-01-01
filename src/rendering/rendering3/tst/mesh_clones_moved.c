// tst: mesh_clones_moved, a mesh swapped for another takes its clones along (a mirror's copy of a body with its hat put on)
//  - two bare meshes and a clone of the first: moved, the clone is the second's and has its vertices
//  - run: bash bsh/tst.sh mesh_clones_moved
static entity zox_tst_mcm_mesh(ecs* world, float x) {
    const entity e = zox_new();
    MeshIndicies indicies = { 0 };
    MeshVertices vertices = { 0 };
    MeshColors colors = { 0 };
    initialize_MeshIndicies(&indicies, 3);
    initialize_MeshVertices(&vertices, 3);
    initialize_MeshColors(&colors, 3);
    for (byte i = 0; i < 3; i++) {
        indicies.value[i] = i;
        vertices.value[i] = (float3) { x, i, 0 };
        colors.value[i] = color_white;
    }
    zox_set_ptr(e, MeshIndicies, indicies);
    zox_set_ptr(e, MeshVertices, vertices);
    zox_set_ptr(e, MeshColors, colors);
    dispose_MeshIndicies(&indicies);
    dispose_MeshVertices(&vertices);
    dispose_MeshColors(&colors);
    zox_setv(e, MeshRenderCount, 3);
    return e;
}

static void zox_tst_mesh_clones_moved_check(ecs* world) {
    const entity from = zox_tst_mcm_mesh(world, 1), to = zox_tst_mcm_mesh(world, 2), clone = zox_tst_mcm_mesh(world, 1);
    zox_link(world, clone, MeshCloneLink, from);
    zox_add(from, MeshCloned);
    mesh_clones_move(world, from, to);
    zox_tst_check(zox_get_link(world, clone, MeshCloneLink) == to, "the clone is still the old mesh's");
    zox_tst_check(zox_has(to, MeshCloned), "the new mesh doesn't know it has a clone");
    const MeshVertices* vertices = zox_get(clone, MeshVertices);
    zox_tst_check(vertices->length == 3 && vertices->value[0].x == 2, "the clone's [%i] vertices aren't the new mesh's", vertices->length);
    zox_delete(clone);
    zox_delete(from);
    zox_delete(to);
}
