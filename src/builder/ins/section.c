// A section spawned as what's drawn already: a lit mesh (spawn_lit_mesh), or a textured one with a texture (spawn_cube_textured_with_shader)

// the sun's light on a surface, as the lit shaders work it out for a flat face: soft normals have it in their corners, and so has what's seen through
static float builder_lit(float3 normal, float2 lost) {
    const float sun = float_max(0, float3_dot(normal, float3_normalize(render_sun_direction)));
    return float_min(1, render_ambient_light.x * (1 - lost.x) + render_sun_light.x * sun * (1 - lost.y));
}

// whether its faces are lit as they're drawn, wherever they're turned: flat ones, not seen through
static inline byte builder_section_lit(const builder_section* section, const builder_material* material) {
    return !section->smooth && material->alpha >= 1;
}

static byte builder_shade(float value) {
    return (byte) float_max(0, float_min(255, value));
}

// turn: its own in the world, as the sun's is
static color builder_vertex_color(const builder_section* section, const builder_material* material, int vertex, float4 turn) {
    const float3 normal = float4_rotate_float3(turn, section->normals[vertex]);
    // what glows is as light wherever it is
    const float glows = material->glow, lit = builder_lit(normal, section->lost[vertex]), bare = builder_lit(normal, float2_zero);
    const float light = lit + (1 - lit) * glows, open = bare + (1 - bare) * glows;
    const byte glow = builder_shade(material->glow * 255);
    const float3 fade = section->fades[vertex];
    if (material->texture && builder_section_lit(section, material)) {     // its pixels are lit as they're drawn: half of what's left of them, so a bright one fits
        const float by = 127.5f * light / float_max(0.01f, open) * material->brightness;
        return (color) { builder_shade(by * (1 - fade.x)), builder_shade(by * (1 - fade.y)), builder_shade(by * (1 - fade.z)), glow };
    }
    if (material->texture) {        // its light: the sky's (textured3D.vert), its colour is its pixels': painted, it's only as dark
        const float keeps = 1 - (fade.x + fade.y + fade.z) / 3;
        return (color) { builder_shade(255 * light * material->brightness * keeps), 0, 0, glow };
    }
    // a flat one is lit as it's drawn: only what it lost of that
    const float by = (section->smooth ? light : light / float_max(0.01f, open)) * material->brightness;
    return (color) { builder_shade(material->fill.r * by * (1 - fade.x)), builder_shade(material->fill.g * by * (1 - fade.y)), builder_shade(material->fill.b * by * (1 - fade.z)), glow };
}

static MeshColors builder_colors(const builder_section* section, const builder_material* material, float4 turn) {
    MeshColors colors = { 0 };
    initialize_MeshColors(&colors, section->vertices_count);
    for (int i = 0; i < section->vertices_count; i++) {
        colors.value[i] = builder_vertex_color(section, material, i, turn);
    }
    return colors;
}

static entity spawn_builder_section_textured(ecs* world, const builder_section* section, const builder_material* material, float4 turn) {
    const byte see_through = material->alpha < 1;
    const entity e = spawn_cube_textured_with_shader(world, prefab_cube_textured, 0, float3_zero, 1, see_through ? shader_textured3_overlay :
        builder_section_lit(section, material) && shader_textured3D ? zox_get_link(world, shader_textured3D, ShaderLitLink) : shader_textured3D);
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshUVs uvs = { 0 };
    MeshColors colors = builder_colors(section, material, turn);
    initialize_MeshVertices(&vertices, section->vertices_count);
    initialize_MeshIndicies(&indices, section->indices_count);
    initialize_MeshUVs(&uvs, section->vertices_count);
    memcpy(vertices.value, section->vertices, section->vertices_count * sizeof(float3));
    memcpy(indices.value, section->indices, section->indices_count * sizeof(int));
    memcpy(uvs.value, section->uvs, section->vertices_count * sizeof(float2));
    zox_set_ptr(e, MeshVertices, vertices);
    zox_set_ptr(e, MeshIndicies, indices);
    zox_set_ptr(e, MeshUVs, uvs);
    zox_set_ptr(e, MeshColors, colors);
    dispose_MeshVertices(&vertices);
    dispose_MeshIndicies(&indices);
    dispose_MeshUVs(&uvs);
    dispose_MeshColors(&colors);
    zox_setv(e, FillColor, material->fill);
    zox_link(world, e, TextureLink, material->texture);
    zox_add(e, BuilderTextureWaits);
    zox_add(e, Invisible);          // black till it has pixels
    zox_add(e, MeshDirty);
    if (see_through) {
        zox_add(e, TransparentMesh);
        zox_setv(e, Alpha, material->alpha);
    }
    return e;
}

static entity spawn_builder_section_colored(ecs* world, entity build, const builder_section* section, const builder_material* material, float4 turn) {
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshColors colors = builder_colors(section, material, turn);
    initialize_MeshVertices(&vertices, section->vertices_count);
    initialize_MeshIndicies(&indices, section->indices_count);
    memcpy(vertices.value, section->vertices, section->vertices_count * sizeof(float3));
    memcpy(indices.value, section->indices, section->indices_count * sizeof(int));
    const entity e = spawn_lit_mesh(world, 0, float3_zero, vertices, indices, colors);     // it frees the arrays
    if (material->alpha < 1) {
        const entity see_through = zox_new();
        zox_add(see_through, TransparentMaterial);
        zox_setv(see_through, Alpha, material->alpha);
        zox_set_parent(world, see_through, build);
        zox_add(e, TransparentMesh);
        zox_link(world, e, MaterialLink, see_through);
    } else if (material->like) {
        zox_link(world, e, MaterialLink, material->like);
    } else if (section->smooth) {
        zox_set_link(world, e, MaterialLink, 0);       // its light's in its colours: the lit one works a flat face's out
    }
    return e;
}

// what's drawn of a section, a child of piece where that is
static entity spawn_builder_section(ecs* world, entity build, entity piece, const builder_section* section, const builder_material* material, const builder_place* at) {
    const entity e = material->texture ? spawn_builder_section_textured(world, section, material, at->rotation) :
        spawn_builder_section_colored(world, build, section, material, at->rotation);
    zox_add(e, BuilderSection);
    zox_setv(e, LocalPosition3D, float3_zero);
    zox_setv(e, LocalRotation3D, quaternion_identity);
    zox_setv(e, Position3D, at->at);
    zox_setv(e, Rotation3D, at->rotation);
    zox_setv(e, Scale3, at->scale);
    zox_set_parent(world, e, piece);
    const entity eyes = zox_get_link(world, build, CameraUnseen);
    if (eyes) {
        zox_link(world, e, CameraUnseen, eyes);
    }
    return e;
}

// what's solid of a piece: its half is in the world's metres, where it is goes by its piece's scale
static entity spawn_builder_solid(ecs* world, entity piece, const builder_solid* solid, const builder_place* at, entity tag) {
    const builder_solid placed = builder_solid_place(at, solid);
    const entity e = zox_new();
    zox_setv(e, LocalPosition3D, solid->box.centre);
    zox_setv(e, LocalRotation3D, solid->rotation);
    zox_setv(e, Position3D, placed.box.centre);
    zox_setv(e, Rotation3D, placed.rotation);
    zox_setv(e, Bounds3D, placed.box.half);
    zox_add(e, SolidBox);
    zox_add(e, BuilderSolid);
    if (tag) {
        zox_add_id(e, tag);
    }
    zox_set_parent(world, e, piece);
    return e;
}
