// tst: entity_export, an entity and its children written to a file (dbg/export.c): its parent first, a component's bytes,
//  a mesh as it is, and a part kept to entities with a component left out of the others
static const char* zox_tst_export_text(FILE* file, char text[128]) {
    int length = 0;
    memset(text, 0, 128);
    if (fread(&length, sizeof(length), 1, file) != 1 || length < 0 || length >= 128 ||
        fread(text, 1, length, file) != (size_t) length)
    {
        return "cut short";
    }
    return text;
}

static void zox_tst_export_check(ecs* world) {
    const entity top = zox_new(), shown = zox_new(), other = zox_new();
    zox_setv(top, RenderDepth, 3);
    zox_add(shown, ChunkMesh);
    const entity children[2] = { shown, other };
    for (int i = 0; i < 2; i++) {
        zox_set_parent(world, children[i], top);
        zox_add(children[i], MeshVertices);
        MeshVertices* vertices = zox_getm(children[i], MeshVertices);
        resize_MeshVertices(vertices, 2);
        vertices->value[0] = (float3) { 1, 2, 3 };
        vertices->value[1] = (float3) { 4, 5, 6 };
    }
    char number[32], said[256], path[512];
    snprintf(number, sizeof(number), "%lu", (ulong) top);
    snprintf(path, sizeof(path), "%s", zox_tst_path("entity_export.bin"));
    export_entities(world, 0, number, "rendering.RenderDepth,mesh:rendering.ChunkMesh", path, said, sizeof(said));
    FILE* file = fopen(path, "rb");
    zox_tst_check(file != NULL, "nothing written: %s", said);
    if (!file) {
        return;
    }
    int kind = 0, entities = 0, depth = 0, meshes = 0, first_is_top = 0, right = 0, ended = 0;
    char text[128];
    entity ids[2] = { 0, 0 };       // the last's own, its parent's
    fread(&kind, sizeof(kind), 1, file);
    zox_tst_check(kind == export_magic, "it begins with [%x]", kind);
    while (!ended && fread(&kind, sizeof(kind), 1, file) == 1) {
        if (kind == export_entity) {
            fread(ids, sizeof(ids), 1, file);
            zox_tst_export_text(file, text);
            first_is_top |= !entities && ids[0] == top;
            zox_tst_check(!entities || ids[1] == top, "a child's parent is [%lu]", (ulong) ids[1]);
            entities++;
        } else if (kind == export_part) {
            const char* name = zox_tst_export_text(file, text);
            int size[2] = { 0, 0 };
            byte bytes[64] = { 0 };
            fread(size, sizeof(size), 1, file);
            if ((size_t) size[0] * size[1] > sizeof(bytes)) {
                break;
            }
            fread(bytes, size[0], size[1], file);
            depth += !strcmp(name, "rendering.RenderDepth") && ids[0] == top ? bytes[0] : 0;
            if (!strcmp(name, "vertices")) {
                meshes++;
                right = ids[0] == shown && size[0] == sizeof(float3) && size[1] == 2 && ((float*) bytes)[5] == 6;
            }
        } else {
            ended = kind == export_end;
            break;
        }
    }
    fclose(file);
    zox_tst_check(ended, "the file's end is missing");
    zox_tst_check(entities == 3 && first_is_top, "[%i] entities written, of 3, their parent %s", entities, first_is_top ? "first" : "not first");
    zox_tst_check(depth == 3, "the parent's depth is [%i], not 3", depth);
    zox_tst_check(meshes == 1 && right, "[%i] meshes written, of 1, %s", meshes, right ? "right" : "wrong");
    zox_delete(top);
}
