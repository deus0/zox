// Steps that take a geometry further: along a path, bent, by another, rounded, strewn, each piece its own
static void builder_sweep_step(const builder_step* s) {
    float2 outline[node_variables_max], sizes[node_variables_max], to[node_variables_max];
    float3 path[builder_sides_most];
    const byte loop = builder_byte(s, zox_id(PinD), 0);
    const int count = builder_points2(s, outline), along = builder_line_in(s, zox_id(PinPath), loop, path), sizes_count = builder_points2_in(s, zox_id(PinSize), sizes);
    const int to_count = builder_outline_rounded(to, builder_points2_in(s, zox_id(PinA), to), builder_float(s, zox_id(PinRounded), 0));
    const builder_swept swept = { builder_float3(s, zox_id(PinPosition), float3_zero), outline, path, count, along, builder_float(s, zox_id(PinAmount), 1),
        loop ? 1 : builder_float(s, zox_id(PinScale), 1), builder_float(s, zox_id(PinTurn), 0), 1, loop, sizes_count ? sizes : NULL, to_count ? to : NULL };
    builder_geometry* g = builder_geometry_out(s);
    if ((sizes_count && sizes_count != along) || (to_count && (to_count != count || loop))) {
        builder_refuse(s, "it has a size for each point of its path, with no bend=, and as many corners in to= as in points=, with no loop=");
    } else if (g && !builder_sweep(g, &swept)) {
        builder_refuse(s, "its points have to go round 3 corners or more, and its path along 2 points or more, no two next to each other the same");
    }
}

static void builder_follow_step(const builder_step* s) {
    float3 path[builder_sides_most];
    const int points = builder_line_in(s, zox_id(PinPath), builder_byte(s, zox_id(PinD), 0), path), count = builder_float(s, zox_id(PinCount), 2) + 0.001f;
    builder_geometry* g = builder_geometry_edit(s);
    if (g && (count > builder_repeat_most || !builder_follow(g, path, points, builder_float(s, zox_id(PinAmount), 1), count, builder_byte(s, zox_id(PinD), 0), builder_byte(s, zox_id(PinB), 0)))) {
        builder_refuse(s, "it goes along 2 points or more, no two next to each other the same, 1024 times at most");
    }
}

static void builder_deform_step(const builder_step* s, builder_deforming* deforming, float amount) {
    builder_geometry* g = builder_geometry_edit(s);
    if (g) {
        builder_deform(g, deforming, builder_byte(s, zox_id(PinA), 1), builder_byte(s, zox_id(PinB), 0), amount);
    }
}

static void builder_twist_step(const builder_step* s) {
    builder_deform_step(s, builder_twisted, builder_float(s, zox_id(PinTurn), 90));
}

static void builder_bend_step(const builder_step* s) {
    builder_deform_step(s, builder_bent, builder_float(s, zox_id(PinTurn), 90));
}

static void builder_taper_step(const builder_step* s) {
    builder_deform_step(s, builder_tapered, builder_float(s, zox_id(PinAmount), 0.5f));
}

static void builder_bulge_step(const builder_step* s) {
    builder_deform_step(s, builder_bulged, builder_float(s, zox_id(PinAmount), 0.2f));
}

// by each of what it's with, one after another
static void builder_with_step(const builder_step* s, void (*boolean)(builder_geometry*, const builder_geometry*)) {
    StackInput inputs[node_variables_max];
    const int count = stack_inputs(s->stack, zox_id(PinSurface), inputs, node_variables_max);
    builder_geometry* g = builder_geometry_edit(s);
    for (int i = 0; g && i < count; i++) {
        const builder_value* with = builder_value_of(s, &inputs[i], builder_is_geometry);
        if (with && with->geometry != g) {
            boolean(g, with->geometry);
        } else if (with) {
            builder_refuse(s, "it can't be with itself");
        }
    }
}

static void builder_carve_step(const builder_step* s) {
    builder_with_step(s, builder_carve);
}

static void builder_overlap_step(const builder_step* s) {
    builder_with_step(s, builder_overlap);
}

static void builder_unite_step(const builder_step* s) {
    builder_with_step(s, builder_unite);
}

static void builder_bevel_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    if (g && !builder_bevel(g, builder_float(s, zox_id(PinAmount), 0.05f))) {
        builder_refuse(s, "only a closed shape has all its edges to bevel, every edge between two faces");
    }
}

static void builder_smooth_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    if (g) {
        builder_smooth_off(g, builder_float(s, zox_id(PinCount), 1));
    }
}

static void builder_thicken_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    if (g) {
        builder_thicken(g, builder_float(s, zox_id(PinAmount), 0.05f));
    }
}

static void builder_scatter_step(const builder_step* s) {
    const builder_value* onto = builder_in(s, zox_id(PinSurface), builder_is_geometry);
    const builder_pick pick = builder_pick_of(s);
    const builder_strewn strewn = { int_max(0, int_min(builder_repeat_most, builder_float(s, zox_id(PinCount), 10))), builder_float(s, zox_id(PinSeed), 1),
        builder_float2(s, zox_id(PinScale), float2_single(1)), builder_float(s, zox_id(PinWidth), 0), builder_byte(s, zox_id(PinD), 0) };
    builder_geometry* g = onto ? builder_geometry_edit(s) : NULL;
    if (g == (onto ? onto->geometry : NULL)) {
        builder_refuse(s, "it can't be strewn on itself");
        return;
    }
    builder_geometry one = *g;
    *g = (builder_geometry) { 0 };
    builder_scatter(g, &one, onto->geometry, &pick, &strewn);
    builder_geometry_free(&one);
}

static void builder_jitter_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    if (g) {
        builder_jitter(g, builder_float3(s, zox_id(PinPosition), float3_zero), builder_float3(s, zox_id(PinTurn), float3_zero), builder_float(s, zox_id(PinScale), 0),
            builder_float(s, zox_id(PinSeed), 1));
    }
}

static void builder_vary_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    if (g) {
        builder_vary(g, &pick, builder_float(s, zox_id(PinAmount), 0.2f), builder_float(s, zox_id(PinSeed), 1), builder_byte(s, zox_id(PinB), 0));
    }
}

static float3 builder_shade_of(const builder_step* s, entity role, float3 otherwise) {
    const Byte3Value* shade = stack_input(s->stack, role, zox_id(Byte3Value));
    return shade ? (float3) { shade->value.x / 255.0f, shade->value.y / 255.0f, shade->value.z / 255.0f } : otherwise;
}

static void builder_paint_step(const builder_step* s) {
    builder_geometry* g = builder_geometry_edit(s);
    const builder_pick pick = builder_pick_of(s);
    const float3 from = builder_shade_of(s, zox_id(PinColor), float3_one);
    if (g) {
        builder_paint(g, &pick, from, builder_shade_of(s, zox_id(PinA), from), builder_byte(s, zox_id(PinB), 1));
    }
}
