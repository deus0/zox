// a box of one colour drawn lit, at its middle, its size and turn: nothing meets it
entity spawn_lit_box(ecs* world, entity parent, float3 middle, float3 size, float4 rotation, color fill) {
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshColors colors = { 0 };
    initialize_MeshVertices(&vertices, cube2_vertices_length);
    initialize_MeshIndicies(&indices, cube2_indicies_length);
    initialize_MeshColors(&colors, cube2_vertices_length);
    memcpy(indices.value, cube2_indicies, sizeof(cube2_indicies));
    for (int i = 0; i < vertices.length; i++) {
        vertices.value[i] = float3_multiply(cube2_vertices[i], size);
        colors.value[i] = fill;
    }
    const entity e = spawn_lit_mesh(world, parent, middle, vertices, indices, colors);     // it frees the arrays
    zox_setv(e, Rotation3D, rotation);
    return e;
}

// one that's solid, what a capsule meets is its Bounds3D (half its size). One that moves is met where it is each frame
entity spawn_solid_box(ecs* world, entity parent, float3 middle, float3 size, float4 rotation, color fill) {
    const entity e = spawn_lit_box(world, parent, middle, size, rotation, fill);
    zox_setv(e, Bounds3D, float3_scale(size, 0.5f));
    zox_add(e, SolidBox);
    return e;
}
