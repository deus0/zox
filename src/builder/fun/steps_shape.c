// Steps that make a geometry
static const float3 builder_size_none = { 1, 1, 1 };

// a pin's points: how many
static int builder_points2_in(const builder_step* s, entity role, float2* points) {
    StackInput inputs[node_variables_max];
    const int count = stack_inputs(s->stack, role, inputs, node_variables_max);
    for (int i = 0; i < count; i++) {
        const Float2Value* point = stack_input_of(s->stack, &inputs[i], zox_id(Float2Value));
        points[i] = point ? point->value : float2_zero;
    }
    return count;
}

// a node's corners on a plan or an outline, round= metres round: how many
static int builder_points2(const builder_step* s, float2* points) {
    return builder_outline_rounded(points, builder_points2_in(s, zox_id(PinPoints), points), builder_float(s, zox_id(PinRounded), 0));
}

// a line through a pin's points, bend= metres round at its corners: how many, builder_sides_most at most
static int builder_line_in(const builder_step* s, entity role, byte loop, float3* line) {
    StackInput inputs[node_variables_max];
    float3 points[node_variables_max];
    const int count = stack_inputs(s->stack, role, inputs, node_variables_max);
    for (int i = 0; i < count; i++) {
        const Float3Value* point = stack_input_of(s->stack, &inputs[i], zox_id(Float3Value));
        points[i] = point ? point->value : float3_zero;
    }
    return builder_line_bent(points, count, loop, builder_float(s, zox_id(PinCornered), 0), line, builder_sides_most);
}

static void builder_box_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_out(s);
    if (g) {
        builder_box_bevelled(g, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float3(s, zox_id(PinSize), builder_size_none), builder_float(s, zox_id(PinWidth), 0));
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

static void builder_ball_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_out(s);
    if (g) {
        builder_ball(g, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float3(s, zox_id(PinSize), builder_size_none), builder_float(s, zox_id(PinCount), 12));
    }
}

static void builder_revolve_step(const builder_step* s) {
    float2 points[node_variables_max];
    const int count = builder_points2(s, points);
    builder_geometry* g = builder_geometry_out(s);
    if (g && !builder_revolve(g, builder_float3(s, zox_id(PinPosition), float3_zero), points, count, builder_float(s, zox_id(PinCount), 16))) {
        builder_refuse(s, "its points have to go up its outline, 2 or more, none left of its middle");
    }
}

static void builder_tube_step(const builder_step* s) {
    float3 points[builder_sides_most];
    const int count = builder_line_in(s, zox_id(PinPoints), builder_byte(s, zox_id(PinD), 0), points);
    builder_geometry* g = builder_geometry_out(s);
    if (g && !builder_tube(g, builder_float3(s, zox_id(PinPosition), float3_zero), points, count, builder_float(s, zox_id(PinWidth), 0.1f),
        builder_float(s, zox_id(PinCount), 8), builder_float(s, zox_id(PinAmount), 1), builder_byte(s, zox_id(PinD), 0) ? 1 : builder_float(s, zox_id(PinScale), 1), builder_byte(s, zox_id(PinD), 0))) {
        builder_refuse(s, "it goes along 2 points or more, no two next to each other the same");
    }
}

static void builder_coil_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_out(s);
    if (g && !builder_coil(g, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float3(s, zox_id(PinSize), builder_size_none), builder_float(s, zox_id(PinTurn), 4),
        builder_float(s, zox_id(PinWidth), 0.1f), builder_float(s, zox_id(PinCount), 6))) {
        builder_refuse(s, "it's turned up to 64 times, thinner than its size");
    }
}

static void builder_ring_round_step(const builder_step* s) {
    float2 points[node_variables_max];
    const int count = builder_points2(s, points);
    builder_geometry* g = builder_geometry_out(s);
    if (g && !builder_round_ring(g, builder_float3(s, zox_id(PinPosition), float3_zero), points, count, builder_float(s, zox_id(PinCount), 24), builder_float(s, zox_id(PinA), 0),
        builder_float(s, zox_id(PinTurn), 360))) {
        builder_refuse(s, "its points have to go round 3 corners or more, all of them out from its middle");
    }
}

static void builder_polygon_step(const builder_step* s) {
    float2 points[node_variables_max];
    const int count = builder_points2(s, points);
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

static entity builder_source_find(ecs* world, const char* name) {
    entity_array_d* sources = zox_each_collect(world, zox_id(BuilderSource));
    entity found = 0;
    for (size_t i = 0; i < sources->size; i++) {
        found = !strcmp(zox_get(sources->data[i], ZoxName)->value, name) ? sources->data[i] : found;
    }
    dispose_entity_array_d(sources);
    return found;
}

// a mesh there is already (BuilderSource)
static void builder_mesh_step(const builder_step* s) {
    ecs* world = s->run->world;
    const entity found = stack_input_link(s->stack, zox_id(PinCalled));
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
