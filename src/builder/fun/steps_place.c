// Steps that put what's made in the world: written down in its run, spawned at its end (ins/build.c)
static void builder_generate_mesh_step(const builder_step* s) {
    const builder_value* in = builder_in(s, zox_id(PinIn), builder_is_geometry);
    if (in) {
        builder_mesh mesh = builder_mesh_of(in->geometry);
        mesh.shape = s->run->parts ? builder_geometry_copy(in->geometry) : NULL;
        builder_mesh_out(s, mesh);
    }
}

static void builder_place_step(const builder_step* s) {
    builder_value* out = builder_out(s);
    if (out) {
        *out = (builder_value) { .type = builder_is_transform, .place = builder_place_of(s) };
    }
}

// where a piece is in the build, its parents' places over it
static builder_place builder_piece_place(const builder_run* run, int piece) {
    builder_place place = run->pieces[piece].place;
    for (int parent = run->pieces[piece].parent; parent >= 0; parent = run->pieces[parent].parent) {
        place = builder_place_in(&run->pieces[parent].place, &place);
    }
    return place;
}

// a node's place in outer (a place in the build): space=world has it where it says, wherever the build is
static builder_place builder_place_under(const builder_step* s, const builder_place* outer) {
    const builder_place place = builder_place_of(s);
    if (!builder_byte(s, zox_id(PinD), 0)) {
        return place;
    }
    const builder_place in = builder_place_in(&s->run->at, outer);
    return builder_place_from(&in, &place);
}

static int builder_piece_add(const builder_step* s, const builder_mesh* mesh, builder_place place, int parent, int source, byte solid) {
    ecs* world = s->run->world;
    builder_run* run = s->run;
    run->pieces = builder_room(run->pieces, run->pieces_count, &run->pieces_held, sizeof(builder_piece));
    builder_piece* piece = &run->pieces[run->pieces_count];
    *piece = (builder_piece) { .mesh = mesh, .place = place, .parent = parent, .source = source, .solid = solid };
    snprintf(piece->name, sizeof(piece->name), "%s", zox_get(s->stack->step->node, ZoxName)->value);
    return run->pieces_count++;
}

static void builder_piece_out(const builder_step* s, int piece) {
    builder_value* out = builder_out(s);
    if (out) {
        *out = (builder_value) { .type = builder_is_placed, .placed = piece };
    }
}

// a place its graph's origin is over, as its line says
static builder_place builder_place_in_graph(const builder_step* s) {
    const builder_place place = builder_place_under(s, &builder_place_none);
    return builder_byte(s, zox_id(PinD), 0) ? place : builder_place_in(s->origin, &place);
}

static void builder_spawn_mesh_step(const builder_step* s) {
    builder_value* in = builder_in(s, zox_id(PinIn), builder_is_mesh);
    if (in) {
        in->mesh->used = 1;
        builder_piece_out(s, builder_piece_add(s, in->mesh, builder_place_in_graph(s), -1, -1, builder_byte(s, zox_id(PinB), 1)));
    }
}

static void builder_instance_mesh_step(const builder_step* s) {
    const builder_value* in = builder_in(s, zox_id(PinIn), builder_is_placed);
    if (in) {
        const builder_piece source = s->run->pieces[in->placed];
        builder_piece_out(s, builder_piece_add(s, source.mesh, builder_place_in_graph(s), -1, in->placed, builder_byte(s, zox_id(PinB), source.solid)));
    }
}

#define builder_array_most 1024
static void builder_array_step(const builder_step* s) {
    builder_value* in = builder_in(s, zox_id(PinIn), builder_is_mesh);
    const float3 counts = builder_float3(s, zox_id(PinCount), float3_one), spacing = builder_float3(s, zox_id(PinA), float3_one);
    const int3 count = { int_max(1, counts.x), int_max(1, counts.y), int_max(1, counts.z) };
    if (!in) {
        return;
    }
    if (count.x > builder_array_most || count.y > builder_array_most || count.z > builder_array_most || (double) count.x * count.y * count.z > builder_array_most) {
        builder_refuse(s, "an array is of 1024 at most");
        return;
    }
    in->mesh->used = 1;
    const int all = builder_piece_add(s, NULL, builder_place_in_graph(s), -1, -1, 0);
    const byte solid = builder_byte(s, zox_id(PinB), 1);
    for (int i = 0; i < count.x * count.y * count.z; i++) {
        const float3 at = { spacing.x * (i % count.x), spacing.y * (i / count.x % count.y), spacing.z * (i / (count.x * count.y)) };
        builder_piece_add(s, in->mesh, (builder_place) { at, builder_place_none.rotation, float3_one }, all, i ? all + 1 : -1, solid);
    }
    builder_piece_out(s, all);
}

static void builder_set_transform_step(const builder_step* s) {
    const builder_value* in = builder_in(s, zox_id(PinIn), builder_is_placed);
    if (!in) {
        return;
    }
    builder_piece* piece = &s->run->pieces[in->placed];
    const builder_place outer = piece->parent >= 0 ? builder_piece_place(s->run, piece->parent) : builder_place_none;
    piece->place = builder_place_under(s, &outer);
    builder_piece_out(s, in->placed);
}

// keep: where it was in the world, else where it was in the build is where it is in its parent
static void builder_parent_step(const builder_step* s) {
    const builder_value* in = builder_in(s, zox_id(PinIn), builder_is_placed);
    const builder_value* to = builder_in(s, zox_id(PinOwner), builder_is_placed);
    if (!in || !to) {
        return;
    }
    for (int above = to->placed; above >= 0; above = s->run->pieces[above].parent) {
        if (above == in->placed) {
            builder_refuse(s, "it can't be in itself");
            return;
        }
    }
    if (builder_byte(s, zox_id(PinD), 1)) {
        const builder_place outer = builder_piece_place(s->run, to->placed), was = builder_piece_place(s->run, in->placed);
        s->run->pieces[in->placed].place = builder_place_from(&outer, &was);
    }
    s->run->pieces[in->placed].parent = to->placed;
    builder_piece_out(s, in->placed);
}

// what's after it in its graph is from here
static void builder_origin_step(const builder_step* s) {
    const builder_place place = builder_place_of(s);
    *s->origin = builder_place_in(s->origin, &place);
}
