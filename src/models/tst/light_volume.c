// tst: light_volume, a model's light box is made only once it's drawn, kept, and made again once its voxels change and it's drawn
//  - two bare models, one asked for as the renderers do. The other never has one, nor work for one
//  - its LightVolumePlace says there is one: tests have no gpu to put it on
//  - run: bash bsh/tst.sh light_volume
static entity tst_light_volume_seen, tst_light_volume_unseen;
static byte tst_light_volume_step, tst_light_volume_early, tst_light_volume_kept, tst_light_volume_was;
static float4 tst_light_volume_places[2];

// a block of voxels from a corner, so wide
static void tst_light_volume_voxels(ecs* world, entity e, int3 size) {
    vox_file_chunk_child chunk = { 0 };
    chunk.size.xyz = size;
    chunk.xyzi.voxels = zox_malloc(size.x * size.y * size.z);
    memset(chunk.xyzi.voxels, 1, size.x * size.y * size.z);
    vox_file vox = { 0 };
    vox.pack.model_nums = 1;
    vox.chunks = &chunk;
    set_vox_file(world, e, &vox, 0, 1);
    zox_free(chunk.xyzi.voxels);
    zox_add(e, VoxelNodeDirty);
}

static byte tst_light_volume_ready(ecs* world) {
    const entity e = tst_light_volume_seen;
    switch (tst_light_volume_step) {
        case 0:
            tst_light_volume_was = zox_studio_light;
            zox_studio_light = 1;
            tst_light_volume_seen = zox_ins(world, prefab_vox_data);
            tst_light_volume_unseen = zox_ins(world, prefab_vox_data);
            tst_light_volume_voxels(world, tst_light_volume_seen, (int3) { 8, 8, 8 });
            tst_light_volume_voxels(world, tst_light_volume_unseen, (int3) { 8, 8, 8 });
            break;
        case 1:
            zox_tst_waiting = "their voxels settled";
            if (zox_has(e, VoxelNodeDirty) || zox_has(e, VoxelNodePostDirty) || zox_has(e, ChunkUpdate)) {
                return 0;
            }
            tst_light_volume_early = zox_has(e, LightVolumeJob) || zox_getv(e, LightVolumePlace).w > 0;
            light_volume_ask(world, e);
            break;
        case 2:
            zox_tst_waiting = "the box of the one drawn";
            light_volume_ask(world, e);
            if (!zox_getv(e, LightVolumePlace).w) {
                return 0;
            }
            tst_light_volume_places[0] = zox_getv(e, LightVolumePlace);
            tst_light_volume_voxels(world, e, (int3) { 12, 8, 8 });
            break;
        case 3:
            zox_tst_waiting = "its box old as its voxels changed";
            if (zox_has(e, LightVolumeAsked)) {
                return 0;
            }
            tst_light_volume_kept = zox_getv(e, LightVolumePlace).w > 0;
            light_volume_ask(world, e);
            break;
        case 4:
            zox_tst_waiting = "its new box";
            tst_light_volume_places[1] = zox_getv(e, LightVolumePlace);
            if (zox_has(e, LightVolumeJob) || !zox_has(e, LightVolumeAsked)) {
                return 0;
            }
            zox_studio_light = 0;
            zox_add(e, VoxelNodeDirty);
            break;
        default:
            zox_tst_waiting = "its box let go of with the light off";
            return !zox_getv(e, LightVolumePlace).w;
    }
    tst_light_volume_step++;
    return 0;
}

static void tst_light_volume_check(ecs* world) {
    const float4 was = tst_light_volume_places[0], is = tst_light_volume_places[1];
    zox_tst_check(!tst_light_volume_early, "a box was made before its model was drawn");
    zox_tst_check(tst_light_volume_kept, "the old box was gone before the new one was made");
    zox_tst_check(was.x != is.x, "the new box stands where the old one did [%f]", is.x);
    zox_tst_check(!zox_has(tst_light_volume_unseen, LightVolumeJob) && !zox_getv(tst_light_volume_unseen, LightVolumePlace).w,
        "a model never drawn has a box");
    zox_studio_light = tst_light_volume_was;
}
