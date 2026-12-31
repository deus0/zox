// Steps that change a geometry
static void builder_extrude_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g && !builder_extrude(g, &pick, builder_float3(s, zox_id(PinA), float3_zero), builder_float(s, zox_id(PinAmount), 1))) {
        builder_refuse(s, "it has no such faces");
    }
}

static void builder_inset_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g && !builder_inset(g, &pick, builder_float(s, zox_id(PinAmount), 0.1f))) {
        builder_refuse(s, "it has no such faces");
    }
}

static void builder_subdivide_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g) {
        builder_subdivide(g, &pick, builder_float(s, zox_id(PinCount), 1));
    }
}

static void builder_slice_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g) {
        builder_slice(g, &pick, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float3(s, zox_id(PinA), float3_up));
    }
}

static void builder_cut_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const float3 size = builder_float3(s, zox_id(PinSize), builder_size_none);
    const float3 at = builder_float3(s, zox_id(PinPosition), float3_zero);
    const builder_hole hole = builder_hole_of(at, size, builder_rotation(builder_float3(s, zox_id(PinTurn), float3_zero)), builder_byte(s, zox_id(PinB), builder_hole_box));
    if (g && !builder_cut(g, &hole)) {
        zox_logw("[build] a cut at [%f %f %f] is in nothing", at.x, at.y, at.z);
    }
}

static void builder_transform_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    const builder_place place = builder_place_of(s);
    if (g) {
        builder_transform(g, &pick, &place);
    }
}

// its up turned to a way, or to that of a face it's put on: a sign to its wall
static void builder_align_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    float3 to = builder_float3(s, zox_id(PinA), float3_up), at = float3_zero;
    if (g && builder_has_input(s, zox_id(PinSurface))) {
        const builder_value* onto = builder_in(s, zox_id(PinSurface), builder_is_geometry);
        const builder_pick pick = builder_pick_of(s);
        if (!onto || !builder_faces_pick(onto->geometry, &pick)) {
            builder_refuse(s, "it has no such faces");
            return;
        }
        // the middle of the largest of them
        float most = -1;
        for (int i = 0; i < onto->geometry->faces_count; i++) {
            const builder_face* f = &onto->geometry->faces[i];
            const float area = float3_length(builder_face_area(onto->geometry, f));
            if (f->flags & builder_picked && area > most) {
                most = area;
                to = builder_face_normal(onto->geometry, f);
                at = builder_face_centre(onto->geometry, f);
            }
        }
    }
    const float4 turn = quaternion_from_to(float3_up, to);
    const builder_place place = { float3_add(at, float4_rotate_float3(turn, builder_float3(s, zox_id(PinPosition), float3_zero))), turn, float3_one };
    if (g) {
        builder_transform(g, &builder_pick_all, &place);
    }
}

static void builder_mirror_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    if (g) {
        builder_mirror(g, builder_byte(s, zox_id(PinA), 0), builder_float(s, zox_id(PinAmount), 0));
        builder_join(g);
    }
}

static void builder_repeat_step(const builder_step* s) {
    const float count = builder_float(s, zox_id(PinCount), 2);
    const builder_place place = builder_place_of(s);
    if (count > builder_repeat_most) {
        builder_refuse(s, "it repeats 1024 times at most");
        return;
    }
    builder_geometry* g = builder_geometry_edit(s);
    if (g) {
        builder_repeat(g, (int) (count + 0.001f), &place);      // a count is worked out, 7.9999 is 8
    }
}

static void builder_flip_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g) {
        builder_flip(g, &pick);
    }
}

static void builder_delete_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g) {
        builder_delete(g, &pick);
    }
}

static void builder_roughen_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g) {
        builder_roughen(g, &pick, builder_float(s, zox_id(PinAmount), 0.02f), builder_float(s, zox_id(PinSeed), 1));
    }
}

// all its inputs in one, each as it was
static builder_geometry* builder_combined(const builder_step* s) {
    StackInput inputs[node_variables_max];
    builder_geometry all = { 0 };
    const int count = stack_inputs(s->stack, zox_id(PinIn), inputs, node_variables_max);
    for (int i = 0; i < count; i++) {
        const builder_value* in = builder_value_of(s, &inputs[i], builder_is_geometry);
        if (in) {
            builder_geometry_add(&all, in->geometry);
        }
    }
    builder_geometry* g = builder_geometry_out(s);
    if (g) {
        *g = all;
    } else {
        builder_geometry_free(&all);
    }
    return g;
}

static void builder_combine_step(const builder_step* s) {
    builder_combined(s);
}

static void builder_join_step(const builder_step* s) {
    builder_geometry* g = builder_combined(s);
    if (g) {
        builder_join(g);
    }
}
