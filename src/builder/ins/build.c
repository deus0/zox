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

// graph's nodes in order, from origin: values (node_stack_variables of them) is what its variables have after
static void builder_graph_steps(builder_run* run, entity graph, builder_place origin, builder_value* values) {
    ecs* world = run->world;
    const GraphStack* stack = graph_stack(world, graph);
    for (int i = 0; i < stack->count; i++) {
        const StackRun turn = { world, &stack->steps[i], NULL, 0, 0, stack };
        const entity node = turn.step->node;
        if (zox_has(node, BuilderGraphNode)) {     // another file's, its names its own
            builder_value* own = builder_new(node_stack_variables, sizeof(builder_value));
            builder_graph_steps(run, zox_get_link(world, node, NodeGraphLink), origin, own);
            zox_free(own);
            continue;
        }
        const builder_kind* kind = builder_kind_of(world, node);
        const builder_step step = { run, &turn, values, &origin };
        if (kind) {
            kind->step(&step);
        } else {
            builder_refuse(&step, "a build has no such node");
        }
    }
}

// graph run and what it makes spawned under build, which is at a place: how many of its nodes went wrong
//  - solid_tag: what's solid of it has it too, 0 none
int spawn_builder_graph_pieces(ecs* world, entity build, entity graph, float3 position, float4 rotation, entity solid_tag) {
    builder_run run = { .world = world, .name = zox_get(graph, ZoxName)->value, .build = build, .at = { position, rotation, float3_one }, .solid_tag = solid_tag };
    builder_value* values = builder_new(node_stack_variables, sizeof(builder_value));
    builder_graph_steps(&run, graph, builder_place_none, values);
    builder_pieces_spawn(&run);
    zox_logv("[build] [%s] has [%i] pieces, [%i] errors", run.name, run.pieces_count, run.errors);
    zox_free(values);
    builder_run_free(&run);
    return run.errors;
}

// a build of a graph by its name (res/graphs/<name>.graph), under parent where it's put. Its pieces are there once it's read (sys/build.c): BuilderDone then
entity spawn_build(ecs* world, entity parent, const char* name, float3 position, float4 rotation) {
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
entity spawn_build_now(ecs* world, entity parent, const char* name, float3 position, float4 rotation, entity solid_tag) {
    const entity e = spawn_build(world, parent, name, position, rotation);
    spawn_builder_graph_pieces(world, e, builder_graph_find(world, name), position, rotation, solid_tag);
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
