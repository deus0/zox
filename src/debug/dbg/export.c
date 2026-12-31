// Entities written to a file as they are, for a tool to look at (doc/howto/export.md): the picked ones and every child
//  under them, the parts asked for. In any build, a release one too. Nothing here judges what it writes
//  - --export <file of asks>: a line each, "<seconds> <from> <parts> <file>", written that long after the start; the game
//    quits after the last. While it runs: the control pipe's "export <from> <parts> <file>" (ins/control.c)
//  - from: a component's name (every entity with it: chunks3.ChunkLinks the terrains), an entity's name or number, or
//    target (what's under the mouse)
//  - parts, with commas between: a component's, tag's or link's name (rendering.RenderDepth), or
//      all        every plain component, tag and link an entity has
//      voxels     its voxels, two bytes each, x then y then z, at every depth from 1 voxel to its full detail; those drawn by
//                 entities of their own are air. Each a place in its chunk's list
//      materials  the materials of its chunk's list, a byte each: air's, then each block's (block_material_of)
//      mesh       what its mesh is drawn with, from the gpu if it was meshed there: vertices, indices, uvs, colors, lights
//    and with a colon only those with a component have it: mesh:rendering.ChunkMesh (a world's models are most of its size)
//  - the file: export_magic, then an entity after its parent, each followed by its parts; ints of 4 bytes, ids of 8
//      1  an entity: its id, its parent's, its name (a length, the letters)
//      2  a part of the last: its name (as above), bytes an item, how many items, the items. A tag is 1 item of 0 bytes, a
//         link its targets' ids. A part it doesn't have isn't there; "unread" is there if the gpu's couldn't be read
//      0  the end, so a file cut short is seen
#define export_magic 0x3158455a     // ZEX1
enum { export_end, export_entity, export_part };

typedef struct {
    double at;          // seconds since the start
    char from[64];
    char parts[512];
    char file[256];
} EntityExport;
zoxc_custom(EntityExport);

static void export_int(FILE* file, int value) {
    fwrite(&value, sizeof(value), 1, file);
}

static void export_text(FILE* file, const char* text) {
    text = text ? text : "";
    export_int(file, strlen(text));
    fwrite(text, 1, strlen(text), file);
}

static void export_write_part(FILE* file, const char* name, int size, int count, const void* data) {
    export_int(file, export_part);
    export_text(file, name);
    export_int(file, size);
    export_int(file, count);
    if (size && count) {
        fwrite(data, size, count, file);
    }
}

static void export_gpu_part(FILE* file, const char* name, guint buffer, int size, int count) {
    void* data = malloc((size_t) size * count);
    if (data && zox_gpu_storage_read(buffer, 0, (size_t) size * count, data)) {
        export_write_part(file, name, size, count, data);
    } else {
        export_write_part(file, "unread", 0, 1, NULL);
    }
    free(data);
}

static void export_gpu_mesh(ecs* world, FILE* file, entity e) {
    uint count = 0;
    if (!zox_has(e, MeshCommandGPULink) || !zox_getv(e, MeshCommandGPULink).x || (zox_has(e, MeshRenderCount) && !zox_getv(e, MeshRenderCount)) ||
        (zox_has(e, VaoGPULink) && !zox_getv(e, VaoGPULink)))
    {
        return;     // not drawn yet
    }
    if (!zox_gpu_storage_read(zox_getv(e, MeshCommandGPULink).x, 0, sizeof(count), &count)) {
        export_write_part(file, "unread", 0, 1, NULL);
        return;
    }
    const int faces = int_min(count / 6, zox_getv(e, MeshFaceRoom));
    if (!faces) {
        return;
    }
    const guint2 mesh = zox_getv(e, MeshGPULink);
    export_gpu_part(file, "vertices", mesh.y, sizeof(float4), faces * 4);
    export_gpu_part(file, "indices", mesh.x, sizeof(uint), faces * 6);
    if (zox_has(e, UvsGPULink) && zox_getv(e, UvsGPULink)) {
        export_gpu_part(file, "uvs", zox_getv(e, UvsGPULink), sizeof(float2), faces * 4);
    }
    if (zox_has(e, ColorsGPULink) && zox_getv(e, ColorsGPULink)) {
        // a terrain's are its corners' lights, the sky's then the blocks' (meshing3/fun/gpu_mesh.c)
        const byte lights = zox_has(e, ChunkMesh);
        export_gpu_part(file, lights ? "lights" : "colors", zox_getv(e, ColorsGPULink), lights ? sizeof(uint) * 2 : sizeof(uint), faces * 4);
    }
}

#define export_array(T, name) \
    if (zox_has(e, T) && zox_get(e, T)->length) { \
        export_write_part(file, name, sizeof(*zox_get(e, T)->value), zox_get(e, T)->length, zox_get(e, T)->value); \
    }

static void export_mesh(ecs* world, FILE* file, entity e) {
    if (zox_has(e, GpuMesh)) {
        export_gpu_mesh(world, file, e);
        return;
    }
    export_array(MeshVertices, "vertices");
    export_array(MeshVertices2D, "vertices");
    export_array(MeshIndicies, "indices");
    export_array(MeshUVs, "uvs");
    export_array(MeshColors, "colors");
}

static void export_voxels(ecs* world, FILE* file, entity e) {
    if (!zox_has(e, VoxelNode) || !zox_has(e, NodeDepth)) {
        return;
    }
    const byte full = zox_getv(e, NodeDepth);
    int count = 0;
    for (byte depth = 0; depth <= full; depth++) {
        count += 1 << (depth * 3);
    }
    ushort* voxels = malloc(count * sizeof(ushort));
    if (!voxels) {
        return;
    }
    ushort* at = voxels;
    ChunkBlocks kinds = { 0 };
    spinlock* lock = zox_octree_lock(world, e);
    zox_octree_read_begin(lock);
    for (byte depth = 0; depth <= full; depth++) {
        chunk_voxels_fill(chunk_voxels_of(world, e), depth, depth, int3_zero, at, octree_size(depth), &kinds);
        voxel_grid_hide_drawn(world, e, int3_zero, depth, at, octree_size(depth));
        at += 1 << (depth * 3);
    }
    zox_octree_read_end(lock);
    dispose_ChunkBlocks(&kinds);
    export_write_part(file, "voxels", sizeof(ushort), count, voxels);
    free(voxels);
}

static void export_component(ecs* world, FILE* file, entity e, const char* name, entity id) {
    const int links = zox_get_links_count_internal(world, e, id);
    if (links) {
        entity* targets = malloc(sizeof(entity) * links);
        for (int i = 0; targets && i < links; i++) {
            targets[i] = zox_get_link_index_internal(world, e, id, i);
        }
        export_write_part(file, name, sizeof(entity), targets ? links : 0, targets);
        free(targets);
    } else if (zox_has_id(e, id)) {
        const uint size = zox_component_size(world, id);
        if (!size || component_plain_data(world, id)) {
            export_write_part(file, name, size, 1, size ? zox_get_id(e, id) : NULL);
        }
    }
}

static void export_every_component(ecs* world, FILE* file, entity e) {
    entity last = 0;
    for (int i = 0; i < zox_get_ids_count(world, e); i++) {
        const entity id = zox_get_id_at(world, e, i);
        const entity component = zox_has_id_flag(id, PAIR) ? zox_pair_first(world, id) : zox_id_component(id);
        if (component != last) {        // a link's pairs are together, written once
            export_component(world, file, e, zox_get_name(component), component);
        }
        last = component;
    }
}

static void export_materials(ecs* world, FILE* file, entity e) {
    if (!zox_has(e, VoxelNode)) {
        return;
    }
    ChunkBlocks kinds = { 0 };      // the list its voxels are written by (export_voxels)
    ushort places[chunk_places_max];
    spinlock* lock = zox_octree_lock(world, e);
    zox_octree_read_begin(lock);
    grid_places_of(chunk_voxels_of(world, e), &kinds, places);
    zox_octree_read_end(lock);
    byte materials[kinds.length + 1];
    materials[0] = zox_block_material_none;
    for (int place = 1; place < kinds.length; place++) {
        materials[place] = block_material_of(world, kinds.value[place]);
    }
    export_write_part(file, "materials", 1, kinds.length, materials);
    dispose_ChunkBlocks(&kinds);
}

// the next of the parts, and the component an entity needs to have it (empty any); what's after it, NULL past the last
static const char* export_next_part(const char* at, char* part, char* needs, size_t size) {
    if (!at || !*at) {
        return NULL;
    }
    const int length = strcspn(at, ","), name = int_min(length, strcspn(at, ":"));
    snprintf(part, size, "%.*s", name, at);
    snprintf(needs, size, "%.*s", int_max(0, length - name - 1), at + int_min(length, name + 1));
    return at + length + (at[length] == ',');
}

static byte export_is_made_part(const char* name) {
    return !strcmp(name, "all") || !strcmp(name, "voxels") || !strcmp(name, "materials") || !strcmp(name, "mesh");
}

static void export_one(ecs* world, FILE* file, entity e, entity parent, const char* parts) {
    export_int(file, export_entity);
    fwrite(&e, sizeof(e), 1, file);
    fwrite(&parent, sizeof(parent), 1, file);
    export_text(file, zox_get_name(e));
    char name[96], needs[96];
    while ((parts = export_next_part(parts, name, needs, sizeof(name)))) {
        if (needs[0] && !zox_has_id(e, zox_lookup(world, needs))) {
            continue;
        }
        if (!strcmp(name, "all")) {
            export_every_component(world, file, e);
        } else if (!strcmp(name, "voxels")) {
            export_voxels(world, file, e);
        } else if (!strcmp(name, "materials")) {
            export_materials(world, file, e);
        } else if (!strcmp(name, "mesh")) {
            export_mesh(world, file, e);
        } else {
            export_component(world, file, e, name, zox_lookup(world, name));
        }
    }
}

// an entity, then all under it; how many
static int export_tree(ecs* world, FILE* file, entity e, entity parent, const char* parts) {
    int count = 1;
    export_one(world, file, e, parent, parts);
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            count += export_tree(world, file, it.entities[i], e, parts);
        }
    }
    return count;
}

// the picked entities, inside each other only once
static entity_array_d* export_roots(ecs* world, entity target, const char* from) {
    entity_array_d* roots = create_entity_array_d(initial_dynamic_array_size);
    const entity number = strtoull(from, NULL, 10);
    const entity named = !strcmp(from, "target") ? target : number ? number : zox_lookup(world, from);
    if (!named || !zox_valid(named)) {
        return roots;
    }
    iter it = zox_each_id(world, named);
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            entity above = zox_get_parent(world, e);
            while (above && !zox_has_id(above, named)) {
                above = zox_get_parent(world, above);
            }
            if (!above && !zox_is_prefab(e)) {
                entity_array_d_add(roots, e);
            }
        }
    }
    if (!roots->size) {
        entity_array_d_add(roots, named);
    }
    return roots;
}

// what was written, or why not, into said
void export_entities(ecs* world, entity target, const char* from, const char* parts, const char* path, char* said, size_t size) {
    char name[96], needs[96];
    for (const char* at = parts; (at = export_next_part(at, name, needs, sizeof(name)));) {
        if ((!export_is_made_part(name) && !zox_lookup(world, name)) || (needs[0] && !zox_lookup(world, needs))) {
            snprintf(said, size, "[export] no component [%s%s%s]", name, needs[0] ? ":" : "", needs);
            return;
        }
    }
    entity_array_d* roots = export_roots(world, target, from);
    FILE* file = roots->size ? fopen(path, "wb") : NULL;
    if (file) {
        int count = 0;
        export_int(file, export_magic);
        for (size_t i = 0; i < roots->size; i++) {
            count += export_tree(world, file, roots->data[i], zox_get_parent(world, roots->data[i]), parts);
        }
        export_int(file, export_end);
        const byte written = !ferror(file);
        snprintf(said, size, written ? "[export] [%i] entities from [%zu] [%s] in [%s]" : "[export] [%i] entities from [%zu] [%s] not all written to [%s]",
            count, roots->size, from, path);
        fclose(file);
    } else {
        snprintf(said, size, roots->size ? "[export] can't write [%s]" : "[export] nothing is [%s]", roots->size ? path : from);
    }
    dispose_entity_array_d(roots);
}

// each ask an entity, gone when it's written; the last ends the game
void entity_export_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(EntityExport);
    int waiting = 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(EntityExport, ask);
        if (zox_current_time < ask->at) {
            waiting++;
            continue;
        }
        char said[512];
        export_entities(world, 0, ask->from, ask->parts, ask->file, said, sizeof(said));
        zox_log("%s", said);
        zox_delete(e);
    }
    if (it->count && !waiting) {
        engine_end();
    }
    zox_sys_on_end();
} zoxd_system(entity_export_system);

static void entity_export_launch(ecs* world, const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) {
        zox_loge("[export] no file of asks [%s]", path);
        return;
    }
    char line[1024];
    while (fgets(line, sizeof(line), file)) {
        EntityExport ask = { 0 };
        if (sscanf(line, "%lf %63s %511s %255[^\r\n]", &ask.at, ask.from, ask.parts, ask.file) == 4) {
            const entity e = zox_new();
            zox_set_ptr(e, EntityExport, ask);
            zox_enable(zox_id(entity_export_system));
        } else if (line[strspn(line, " \r\n")]) {
            zox_loge("[export] expected <seconds> <from> <parts> <file>, not [%s]", line);
        }
    }
    fclose(file);
}

static void register_entity_export(ecs* world) {
    zoxd(EntityExport);
    // off till its launch argument asks for a run, a tool never on in a game (tst pipeline_syncs)
    zox_system_1(
        entity_export_system,
        zoxp_dbg_end,
        [in] debug.EntityExport
    );
    zox_disable(zox_id(entity_export_system));
    spawn_launch_arg(world, zox_lookup(world, "debug"), "--export");
}
