// Steps that make a geometry
static const float3 builder_size_none = { 1, 1, 1 };

static void builder_box_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_out(s);
    if (g) {
        builder_box(g, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float3(s, zox_id(PinSize), builder_size_none));
    }
}

static void builder_plane_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_out(s);
    const float2 cells = builder_float2(s, zox_id(PinCount), float2_single(1));
    if (g) {
        builder_plane(g, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float2(s, zox_id(PinSize), float2_single(1)),
            (int2) { int_min(64, cells.x), int_min(64, cells.y) });
    }
}

static void builder_cylinder_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_out(s);
    if (g) {
        builder_cylinder(g, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float3(s, zox_id(PinSize), builder_size_none), builder_float(s, zox_id(PinCount), 12),
            builder_float(s, zox_id(PinAmount), 1));
    }
}

static void builder_stairs_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_out(s);
    if (g) {
        builder_stairs(g, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float3(s, zox_id(PinSize), builder_size_none), builder_float(s, zox_id(PinCount), 4));
    }
}

static void builder_prism_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_out(s);
    if (g) {
        builder_prism(g, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float3(s, zox_id(PinSize), builder_size_none));
    }
}

static void builder_ramp_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_out(s);
    if (g) {
        builder_ramp(g, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float3(s, zox_id(PinSize), builder_size_none));
    }
}

static void builder_ring_step(const builder_step* s, byte arch) {
    builder_geometry* g = builder_geometry_out(s);
    if (g) {
        builder_ring(g, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float3(s, zox_id(PinSize), builder_size_none), builder_float(s, zox_id(PinWidth), 0.2f),
            builder_float(s, zox_id(PinCount), 12), arch);
    }
}

static void builder_arch_step(const builder_step* s) {
    builder_ring_step(s, 1);
}

static void builder_pipe_step(const builder_step* s) {
    builder_ring_step(s, 0);
}

static void builder_polygon_step(const builder_step* s) {
    StackInput inputs[node_variables_max];
    float2 points[node_variables_max];
    const int count = stack_inputs(s->stack, zox_id(PinPoints), inputs, node_variables_max);
    for (int i = 0; i < count; i++) {
        const Float2Value* point = stack_input_of(s->stack, &inputs[i], zox_id(Float2Value));
        points[i] = point ? point->value : float2_zero;
    }
    builder_geometry* g = builder_geometry_out(s);
    if (g && (count < 3 || !builder_polygon(g, builder_float3(s, zox_id(PinPosition), float3_zero), points, count))) {
        builder_refuse(s, "its points have to go round 3 corners or more, not over themselves");
    }
    const float height = builder_float(s, zox_id(PinAmount), 0);
    if (g && height) {
        builder_geometry floor = { 0 };       // its underside, what's extruded leaves none
        builder_geometry_add(&floor, g);
        builder_flip(&floor, &builder_pick_all);
        builder_extrude(g, &builder_pick_all, float3_up, height);
        builder_geometry_add(g, &floor);
        builder_geometry_free(&floor);
        builder_points_weld(g);
    }
}

// one face by its corners, on a geometry or a new one's first: a mesh of one's own
static void builder_face_step(const builder_step* s) {
    StackInput inputs[builder_face_corners];
    float3 points[builder_face_corners];
    const int count = stack_inputs(s->stack, zox_id(PinPoints), inputs, builder_face_corners);
    builder_geometry* g = builder_has_input(s, zox_id(PinIn)) ? builder_geometry_edit(s) : builder_geometry_out(s);
    if (!g || count < 3) {
        builder_refuse(s, "it takes 3 corners or more");
        return;
    }
    for (int i = 0; i < count; i++) {
        const Float3Value* point = stack_input_of(s->stack, &inputs[i], zox_id(Float3Value));
        points[i] = point ? point->value : float3_zero;
    }
    builder_flags_clear(g, builder_last);
    builder_face_of(g, points, count);
    builder_points_weld(g);
}

// a mesh there is already, by its name (BuilderSource)
static void builder_mesh_step(const builder_step* s) {
    ecs* world = s->run->world;
    const char* name = builder_name(s, zox_id(PinCalled));
    entity_array_d* sources = zox_each_collect(world, zox_id(BuilderSource));
    entity found = 0;
    for (size_t i = 0; i < sources->size; i++) {
        found = !strcmp(zox_get(sources->data[i], ZoxName)->value, name) ? sources->data[i] : found;
    }
    dispose_entity_array_d(sources);
    builder_geometry* g = builder_geometry_out(s);
    if (!g || !found) {
        builder_refuse(s, "there's no mesh called that (BuilderSource)");
        return;
    }
    const MeshVertices* vertices = zox_get(found, MeshVertices);
    const MeshIndicies* indices = zox_get(found, MeshIndicies);
    const MeshUVs* uvs = zox_get(found, MeshUVs);
    builder_geometry_of(g, vertices->value, uvs && uvs->length == vertices->length ? uvs->value : NULL, vertices->length, indices->value, indices->length);
}
