// a tree's mesh standing at a place, its foot's middle there (fun/tree.c, tree_form_new for a kind's usual form)
entity spawn_tree_mesh(ecs* world, entity parent, float3 position, uint seed, tree_form form) {
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshColors colors = { 0 };
    build_tree_mesh(&vertices, &indices, &colors, seed, form);
    return spawn_lit_mesh(world, parent, position, vertices, indices, colors);
}
