// tst: bones_rebuilt, a skeleton whose voxels changed draws its old mesh until the new one takes its place
//  - a bare skeleton on an owner with a small vox, its first mesh made the drawn one (ActiveMesh)
//  - its voxels changed (ChunkUpdate): the drawn one stays linked and on, marked stale, as another is prepared
//  - swapped, the new one is the drawn one
//  - run: bash bsh/tst.sh bones_rebuilt
static byte zox_tst_bones_rebuilt_ready(ecs* world) {
    (void) world;
    return 1;
}

static entity zox_tst_brb_prepared(ecs* world, entity skeleton) {
    zox_run(world, zox_id(skeleton_meshes_system));
    return zox_get_link(world, skeleton, PreparingMesh);
}

static void zox_tst_bones_rebuilt_check(ecs* world) {
    const entity owner = zox_new();
    const entity vox = zox_new();
    const entity skeleton = spawn_skeleton(world, owner);
    zox_setv(vox, NodeDepth, 4);
    ColorRGBs colors = { 0 };
    resize_ColorRGBs(&colors, 1);
    colors.value[0] = color_rgb_white;
    zox_set_ptr(vox, ColorRGBs, colors);  // copied in
    dispose_ColorRGBs(&colors);
    zox_set_link(world, owner, VoxLink, vox);
    zox_setv(owner, RenderDepth, 3);
    const entity drawn = zox_tst_brb_prepared(world, skeleton);
    swap_skeleton_mesh(world, skeleton, 0, drawn);
    zox_tst_check(zox_valid(drawn) && zox_get_link(world, skeleton, ActiveMesh) == drawn, "its first mesh isn't the drawn one");
    zox_add(vox, ChunkUpdate);      // its voxels changed
    const entity next = zox_tst_brb_prepared(world, skeleton);
    zox_tst_check(zox_valid(drawn) && zox_has(drawn, SkeletonMeshStale), "the drawn mesh isn't marked stale");
    zox_tst_check(zox_valid(next) && next != drawn, "no other mesh is prepared");
    zox_tst_check(zox_valid(drawn) && zox_get_link(world, skeleton, ActiveMesh) == drawn && !zox_has(drawn, Disabled),
        "the old mesh isn't drawn as the new one is prepared");
    swap_skeleton_mesh(world, skeleton, drawn, next);
    zox_tst_check(zox_get_link(world, skeleton, ActiveMesh) == next, "the new mesh isn't the drawn one once swapped");
    zox_delete(owner);
    zox_delete(vox);
}

void zox_tsts_bones_rebuilt(ecs* world) {
    zox_tst_add("bones_rebuilt", zox_tst_bones_rebuilt_ready, zox_tst_bones_rebuilt_check, 30);
    zox_tst_set_setup("bones_rebuilt", NULL, 1);
    zox_tst_set_manual("bones_rebuilt");
}
