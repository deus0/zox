// a cube a unit wide of one colour, lit by the sun (textured faces: spawn_cube_textured)
entity spawn_lit_cube(ecs* world, entity parent, float3 position, color fill) {
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshColors colors = { 0 };
    initialize_MeshVertices(&vertices, cube2_vertices_length);
    initialize_MeshIndicies(&indices, cube2_indicies_length);
    initialize_MeshColors(&colors, cube2_vertices_length);
    memcpy(vertices.value, cube2_vertices, sizeof(cube2_vertices));
    memcpy(indices.value, cube2_indicies, sizeof(cube2_indicies));
    for (int i = 0; i < colors.length; i++) {
        colors.value[i] = fill;
    }
    return spawn_lit_mesh(world, parent, position, vertices, indices, colors);
}
