// what a graph's run wrote down, spawned: a piece an entity with its place, its sections and what's solid of it under it
static void builder_pieces_spawn(const builder_run* run) {
    ecs* world = run->world;
    entity* pieces = builder_new(run->pieces_count, sizeof(entity));
    entity* drawn = builder_new(run->pieces_count, sizeof(entity));     // a piece's first section
    for (int i = 0; i < run->pieces_count; i++) {
        pieces[i] = zox_new();
    }
    for (int i = 0; i < run->pieces_count; i++) {
        const builder_piece* piece = &run->pieces[i];
        const entity e = pieces[i];
        const builder_place in = builder_piece_place(run, i), at = builder_place_in(&run->at, &in);
        set_ZoxName(world, e, piece->name);
        zox_add(e, BuilderPiece);
        if (piece->kind) {
            zox_add_id(e, piece->kind);
        }
        zox_setv(e, LocalPosition3D, piece->place.at);
        zox_setv(e, LocalRotation3D, piece->place.rotation);
        zox_setv(e, LocalScale3, piece->place.scale);
        zox_setv(e, Position3D, at.at);
        zox_setv(e, Rotation3D, at.rotation);
        zox_setv(e, Scale3, at.scale);
        zox_set_parent(world, e, piece->parent >= 0 ? pieces[piece->parent] : run->build);
        for (int j = 0; piece->mesh && j < piece->mesh->sections_count; j++) {
            const builder_section* section = &piece->mesh->sections[j];
            const builder_material* material = section->material ? &run->materials[section->material - 1] : &builder_material_none;
            const entity shown = spawn_builder_section(world, run->build, e, section, material, &at);
            drawn[i] = j ? drawn[i] : shown;
            // another of a piece of one plain material follows it when that's changed, as any mesh's clone
            if (piece->source >= 0 && piece->mesh->sections_count == 1 && !material->texture && !section->smooth && drawn[piece->source]) {
                zox_link(world, shown, MeshCloneLink, drawn[piece->source]);
            }
        }
        for (int j = 0; piece->mesh && piece->solid && j < piece->mesh->solids_count; j++) {
            spawn_builder_solid(world, e, &piece->mesh->solids[j], &at, run->solid_tag);
        }
    }
    zox_free(pieces);
    zox_free(drawn);
}

static void builder_run_free(builder_run* run) {
    for (int i = 0; i < run->geometries_count; i++) {
        builder_geometry_free(run->geometries[i]);
        zox_free(run->geometries[i]);
    }
    for (int i = 0; i < run->meshes_count; i++) {
        builder_mesh_free(run->meshes[i]);
        zox_free(run->meshes[i]);
    }
    zox_free(run->geometries);
    zox_free(run->meshes);
    zox_free(run->materials);
    zox_free(run->pieces);
}

// graph run and what it makes spawned under build, which is at a place: how many of its nodes went wrong
//  - solid_tag: what's solid of it has it too, 0 none
//  - theme: what its colours are of, its realm's, 0 as designed. Asked for, as what was spawned this frame has no parent to find it by yet
int spawn_builder_graph_pieces(ecs* world, entity build, entity graph, float3 position, float4 rotation, entity solid_tag, entity theme) {
    builder_run run = { .world = world, .name = zox_get(graph, ZoxName)->value, .build = build, .at = { position, rotation, float3_one }, .solid_tag = solid_tag,
        .theme = theme, .seed = zox_has(graph, Seed) ? zox_getv(graph, Seed) : 0 };
    builder_graph_steps(&run, graph, builder_place_none, NULL);
    builder_pieces_spawn(&run);
    zox_logv("[build] [%s] has [%i] pieces, [%i] errors", run.name, run.pieces_count, run.errors);
    builder_run_free(&run);
    return run.errors;
}

// faces of two materials that lie on each other in what a run made of all, each of least square metres said with where: how many (of the largest builder_overlaps_most)
#define builder_overlaps_most 60
static int builder_overlaps_say(const builder_run* run, const builder_geometry* all, float least) {
    builder_overlap_at found[builder_overlaps_most];
    const int all_of = int_min(builder_overlaps(all, 0, found, builder_overlaps_most), builder_overlaps_most);
    int count = 0;
    for (; count < all_of && found[count].area >= least; count++) {
        const builder_overlap_at* o = &found[count];
        const color a = o->a ? run->materials[o->a - 1].fill : color_white, b = o->b ? run->materials[o->b - 1].fill : color_white;
        zox_logw("[build] [%s] has faces on each other at [%.3f %.3f %.3f], looking [%.2f %.2f %.2f], [%.4f] square metres: colours [%i,%i,%i] and [%i,%i,%i]", run->name,
            o->at.x, o->at.y, o->at.z, o->way.x, o->way.y, o->way.z, o->area, a.r, a.g, a.b, b.r, b.g, b.b);
    }
    return count;
}

// a graph's own. It's there and ready (builder_ready)
int builder_overlaps_said(ecs* world, entity graph) {
    builder_run run = { .world = world, .name = zox_get(graph, ZoxName)->value, .at = builder_place_none };
    builder_geometry all = builder_graph_shape(&run, graph, NULL);
    const int count = builder_overlaps_say(&run, &all, 0);
    builder_geometry_free(&all);
    builder_run_free(&run);
    return count;
}

// those of all the builds that are there and the solid boxes drawn (of no material: white), each where it is: a level's, one's walls on another's too
//  - least: square metres. A level's thin coverings end in cracks beside its walls, nobody sees those lie on each other
int builder_overlaps_there(ecs* world, const char* name, float least) {
    builder_run run = { .world = world, .name = name, .at = builder_place_none };
    builder_geometry all = { 0 };
    zox_each_begin(BuilderDone);
        builder_geometry shape = builder_graph_shape(&run, builder_graph_find(world, zox_get(e, ZoxName)->value), NULL);
        const builder_place at = { zox_getv(e, Position3D), zox_getv(e, Rotation3D), float3_one };
        builder_geometry_add_at(&all, &shape, &at);
        builder_geometry_free(&shape);
    zox_each_end();
    zox_each_begin(SolidBox);
        if (zox_has(e, MeshVertices)) {
            builder_geometry shape = { 0 };
            const float3 size = float3_scale(zox_getv(e, Bounds3D), 2);
            builder_box(&shape, (float3) { 0, -0.5f * size.y, 0 }, size);
            const builder_place at = { zox_getv(e, Position3D), zox_getv(e, Rotation3D), float3_one };
            builder_geometry_add_at(&all, &shape, &at);
            builder_geometry_free(&shape);
        }
    zox_each_end();
    const int count = builder_overlaps_say(&run, &all, least);
    builder_geometry_free(&all);
    builder_run_free(&run);
    return count;
}

// the corners of all that's drawn under e, a build or a piece of one at a place
static byte builder_bounds_add(ecs* world, entity e, const builder_place* at, float3* low, float3* high) {
    byte any = 0;
    zox_each_child(world, e, zox_id(BuilderSection), section) {
        const MeshVertices* vertices = zox_get(section, MeshVertices);
        for (int i = 0; i < vertices->length; i++) {
            const float3 point = builder_place_point(at, vertices->value[i]);
            *low = float3_min(*low, point);
            *high = float3_max(*high, point);
            any = 1;
        }
    }
    zox_each_child(world, e, zox_id(BuilderPiece), piece) {
        const builder_place in = { zox_getv(piece, LocalPosition3D), zox_getv(piece, LocalRotation3D), zox_getv(piece, LocalScale3) }, place = builder_place_in(at, &in);
        any |= builder_bounds_add(world, piece, &place, low, high);
    }
    return any;
}

// the room what's drawn of a build, or of a piece, takes from where that is: 0 while there's nothing
byte builder_drawn_bounds(ecs* world, entity e, float3* low, float3* high) {
    *low = float3_single(FLT_MAX);
    *high = float3_single(-FLT_MAX);
    return builder_bounds_add(world, e, &builder_place_none, low, high);
}

// a build of a graph by its name (res/graphs/<name>.graph), under parent where it's put. Its pieces are there once it's read (sys/build.c): BuilderDone then
entity spawn_build(ecs* world, entity parent, const char* name, float3 position, float4 rotation) {
    if (strlen(name) >= ZoxName_length) {
        zox_loge("[build] [%s] is too long a name, [%i] letters are kept: its last values are lost", name, (int) ZoxName_length - 1);
    }
    const entity e = zox_new();
    set_ZoxName(world, e, name);
    zox_add(e, Build);
    zox_setv(e, Position3D, position);
    zox_setv(e, Rotation3D, rotation);
    if (parent) {
        zox_set_parent(world, e, parent);
    }
    return e;
}

// one whose graph is there already (builder_ready), all of it spawned now
entity spawn_build_now(ecs* world, entity parent, const char* name, float3 position, float4 rotation, entity solid_tag, entity theme) {
    const entity e = spawn_build(world, parent, name, position, rotation);
    spawn_builder_graph_pieces(world, e, builder_graph_find(world, name), position, rotation, solid_tag, theme);
    if (solid_tag) {
        zox_link(world, e, BuilderSolidLink, solid_tag);
    }
    zox_add(e, BuilderDone);
    return e;
}

// a mesh graphs can start from by name (mesh from=), a unit cube the first
static entity spawn_builder_source(ecs* world, const char* name, const float3* points, int points_count, const float2* corners, const int* list, int list_count) {
    const entity e = zox_new();
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshUVs uvs = { 0 };
    initialize_MeshVertices(&vertices, points_count);
    initialize_MeshIndicies(&indices, list_count);
    initialize_MeshUVs(&uvs, points_count);
    memcpy(vertices.value, points, points_count * sizeof(float3));
    memcpy(indices.value, list, list_count * sizeof(int));
    memcpy(uvs.value, corners, points_count * sizeof(float2));
    set_ZoxName(world, e, name);
    zox_set_ptr(e, MeshVertices, vertices);
    zox_set_ptr(e, MeshIndicies, indices);
    zox_set_ptr(e, MeshUVs, uvs);
    dispose_MeshVertices(&vertices);
    dispose_MeshIndicies(&indices);
    dispose_MeshUVs(&uvs);
    zox_add(e, BuilderSource);
    return e;
}
