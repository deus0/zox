void builder_mesh_free(builder_mesh* mesh) {
    for (int i = 0; i < mesh->sections_count; i++) {
        zox_free(mesh->sections[i].vertices);
        zox_free(mesh->sections[i].normals);
        zox_free(mesh->sections[i].uvs);
        zox_free(mesh->sections[i].lost);
        zox_free(mesh->sections[i].fades);
        zox_free(mesh->sections[i].indices);
    }
    zox_free(mesh->sections);
    zox_free(mesh->solids);
    if (mesh->shape) {
        builder_geometry_free(mesh->shape);
        zox_free(mesh->shape);
    }
    *mesh = (builder_mesh) { 0 };
}

static void builder_section_size(builder_section* section, int vertices, int indices) {
    section->vertices_count = vertices;
    section->indices_count = indices;
    section->vertices = zox_malloc(vertices * sizeof(float3));
    section->normals = zox_malloc(vertices * sizeof(float3));
    section->uvs = zox_malloc(vertices * sizeof(float2));
    section->lost = zox_malloc(vertices * sizeof(float2));
    section->fades = zox_malloc(vertices * sizeof(float3));
    section->indices = zox_malloc(indices * sizeof(int));
}

// a vertex a corner, as a face has a normal and uvs of its own
static void builder_section_fill(builder_section* section, const builder_geometry* g) {
    int vertex = 0, index = 0;
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        if (f->material != section->material) {
            continue;
        }
        const float3 normal = builder_face_normal(g, f);
        for (int j = 0; j < f->count; j++) {
            const builder_corner* corner = &g->corners[f->first + j];
            section->vertices[vertex + j] = g->points[corner->point];
            section->fades[vertex + j] = corner->fade;
            section->lost[vertex + j] = (float2) { corner->dark, corner->shadow };
            section->normals[vertex + j] = f->flags & builder_smooth ? corner->normal : normal;
            section->uvs[vertex + j] = f->flags & builder_mapped ? corner->uv : builder_uv_box(g->points[corner->point], normal);
        }
        for (int j = 1; j + 1 < f->count; j++) {
            section->indices[index++] = vertex;
            section->indices[index++] = vertex + j;
            section->indices[index++] = vertex + j + 1;
        }
        section->smooth |= (f->flags & builder_smooth) != 0;
        vertex += f->count;
    }
}

// what's drawn of a geometry
builder_mesh builder_mesh_of(const builder_geometry* g) {
    int vertices[256] = { 0 }, indices[256] = { 0 }, count = 0;
    for (int i = 0; i < g->faces_count; i++) {
        const builder_face* f = &g->faces[i];
        count += !vertices[f->material];
        vertices[f->material] += f->count;
        indices[f->material] += (f->count - 2) * 3;
    }
    builder_mesh mesh = { .sections = builder_new(count, sizeof(builder_section)), .solids = zox_malloc((g->solids_count + 1) * sizeof(builder_solid)),
        .solids_count = g->solids_count };
    for (int i = 0; i < g->solids_count; i++) {
        mesh.solids[i] = g->solids[i];
    }
    for (int i = 0; i < 256; i++) {
        if (vertices[i]) {
            builder_section* section = &mesh.sections[mesh.sections_count++];
            section->material = i;
            builder_section_size(section, vertices[i], indices[i]);
            builder_section_fill(section, g);
        }
    }
    return mesh;
}

static builder_geometry* builder_geometry_copy(const builder_geometry* from) {
    builder_geometry* g = builder_new(1, sizeof(builder_geometry));
    builder_geometry_add(g, from);
    return g;
}

builder_mesh builder_mesh_copy(const builder_mesh* from) {
    builder_mesh mesh = { .sections = builder_new(from->sections_count, sizeof(builder_section)), .sections_count = from->sections_count,
        .solids = zox_malloc((from->solids_count + 1) * sizeof(builder_solid)), .solids_count = from->solids_count };
    mesh.shape = from->shape ? builder_geometry_copy(from->shape) : NULL;
    memcpy(mesh.solids, from->solids, from->solids_count * sizeof(builder_solid));
    for (int i = 0; i < from->sections_count; i++) {
        const builder_section* was = &from->sections[i];
        builder_section* section = &mesh.sections[i];
        section->material = was->material;
        section->smooth = was->smooth;
        builder_section_size(section, was->vertices_count, was->indices_count);
        memcpy(section->vertices, was->vertices, was->vertices_count * sizeof(float3));
        memcpy(section->normals, was->normals, was->vertices_count * sizeof(float3));
        memcpy(section->uvs, was->uvs, was->vertices_count * sizeof(float2));
        memcpy(section->lost, was->lost, was->vertices_count * sizeof(float2));
        memcpy(section->fades, was->fades, was->vertices_count * sizeof(float3));
        memcpy(section->indices, was->indices, was->indices_count * sizeof(int));
    }
    return mesh;
}

// a mesh there is already as geometry, a face a triangle
void builder_geometry_of(builder_geometry* g, const float3* vertices, const float2* uvs, int vertices_count, const int* indices, int indices_count) {
    const int first = g->points_count;
    for (int i = 0; i < vertices_count; i++) {
        builder_point_add(g, vertices[i]);
    }
    for (int i = 0; i + 2 < indices_count; i += 3) {
        builder_face_add(g, 0, builder_last | (uvs ? builder_mapped : 0));
        for (int j = 0; j < 3; j++) {
            const int vertex = indices[i + j];
            builder_corner_add(g, (builder_corner) { .point = first + vertex, .uv = uvs ? uvs[vertex] : float2_zero });
        }
    }
    builder_points_weld(g);
}
