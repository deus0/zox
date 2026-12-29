// flat patches of colour gathered into one mesh (the painted ground, the ways over it)
typedef struct {
    float3 corners[4];      // round it, seen from above
    color painted;          // its alpha its glow
} SheetPatch;

typedef struct {
    int count, room;
    SheetPatch* patches;
} Sheet;

static void sheet_add(Sheet* sheet, SheetPatch patch) {
    if (sheet->count == sheet->room) {
        sheet->room = int_max(64, sheet->room * 2);
        sheet->patches = realloc(sheet->patches, sheet->room * sizeof(SheetPatch));
    }
    sheet->patches[sheet->count++] = patch;
}

// a mesh's arrays from it, in place of what they had; it's done with
static void sheet_mesh(Sheet* sheet, MeshVertices* vertices, MeshIndicies* indices, MeshColors* colors) {
    dispose_MeshVertices(vertices);
    dispose_MeshIndicies(indices);
    dispose_MeshColors(colors);
    initialize_MeshVertices(vertices, sheet->count * 4);
    initialize_MeshIndicies(indices, sheet->count * 6);
    initialize_MeshColors(colors, sheet->count * 4);
    const int order[] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < sheet->count; i++) {
        for (byte j = 0; j < 4; j++) {
            vertices->value[i * 4 + j] = sheet->patches[i].corners[j];
            colors->value[i * 4 + j] = sheet->patches[i].painted;
        }
        for (byte j = 0; j < 6; j++) {
            indices->value[i * 6 + j] = i * 4 + order[j];
        }
    }
    free(sheet->patches);
    *sheet = (Sheet) { 0 };
}

// a sheet's mesh, spawned: its own colours whatever the light
static entity sheet_spawn(ecs* world, entity parent, float3 position, Sheet* sheet) {
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshColors colors = { 0 };
    sheet_mesh(sheet, &vertices, &indices, &colors);
    const entity e = spawn_lit_mesh(world, parent, position, vertices, indices, colors);
    zox_link(world, e, MaterialLink, material_colored3D);
    return e;
}
