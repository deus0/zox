// tst: level_build, a level with builds in it (builder): it waits for their graphs, then they're there with it
//  - each where its line says, moved by its file's place and turned; no portals on what's solid of one unless its line says so
//  - run: bash bsh/tst.sh level_build
static entity zox_tst_level_built;
static int zox_tst_level_build_frames;

static byte zox_tst_level_graph(ecs* world, const char* name, const char* text) {
    char file_name[64];
    snprintf(file_name, sizeof(file_name), "%s.graph", name);
    const char* path = zox_tst_path(file_name);
    FILE* file = fopen(path, "w");
    if (!file) {
        return 0;
    }
    fputs(text, file);
    fclose(file);
    return load_nodegraph(world, 0, path) != 0;
}

static byte zox_tst_level_build_ready(ecs* world) {
    const int frame = zox_tst_level_build_frames++;
    if (!frame) {
        zox_tst_check(zox_tst_level_graph(world, "tst_level", "level tst_level\nplace at=10,0,0\nroom at=0,0,0 size=8,4,8\nbuild from=tst_wall at=0,0,2 turn=90\n"
            "build other from=tst_wall at=0,0,-2 portals=yes\n"), "the level's file isn't read");
        zox_tst_level_built = spawn_level(world, 0, "tst_level", 0);
    } else if (frame == 5) {
        zox_tst_check(!zox_has(zox_tst_level_built, LevelBuilt), "it's built with no graph for its builds");
        zox_tst_check(zox_tst_level_graph(world, "tst_wall", "build tst_wall\nbox wall size=2,1,0.2\ngenerate mesh whole of=wall\nspawn mesh of=whole\n"), "the build's file isn't read");
    }
    zox_tst_waiting = "the level to be built";
    return frame > 5 && zox_has(zox_tst_level_built, LevelBuilt);
}

static void zox_tst_level_build_check(ecs* world) {
    entity_array_d* solids = zox_each_collect(world, zox_id(BuilderSolid));
    zox_tst_check(solids->size == 2, "its builds have [%i] solid boxes, not one each", (int) solids->size);
    for (size_t i = 0; i < solids->size; i++) {
        const entity e = solids->data[i];
        const float3 at = zox_getv(e, Position3D);
        const byte first = at.z > 0;
        const float3 along = float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 1, 0, 0 });
        zox_tst_check(float3_distance(at, (float3) { 10, 0.5f, first ? 2 : -2 }) < 0.01f, "a wall is at [%f %f %f]", at.x, at.y, at.z);
        zox_tst_check(fabsf(first ? along.z : along.x) > 0.99f, "a wall isn't turned as its line says");
        zox_tst_check(zox_has(e, PortalProof) == first, "portals go on the wrong wall");
    }
    dispose_entity_array_d(solids);
    zox_delete(zox_tst_level_built);
}
