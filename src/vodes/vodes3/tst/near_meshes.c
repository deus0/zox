// tst: gpu_meshes_near_first, of the chunk meshes waiting for the gpu the near ones go first, whatever else tells them
//  apart: a load screen waits on the near chunks alone, far ones took the frame's budget before them
//  - bare: ten solid chunks far, then four near, the far ones' meshes Invisible so flecs has them apart and first, all
//    built again at once; no far one is sent while a near one waits (test_gpu_chunk_dispatched)
//  - run: bash bsh/tst.sh gpu_meshes_near_first
#define zox_tst_nmf_far 10
#define zox_tst_nmf_near 4
#define zox_tst_nmf_count (zox_tst_nmf_far + zox_tst_nmf_near)
static entity zox_tst_nmf_chunks[zox_tst_nmf_count], zox_tst_nmf_meshes[zox_tst_nmf_count];
static uint zox_tst_nmf_sent[zox_tst_nmf_count];
static int zox_tst_nmf_stage, zox_tst_nmf_early;

static void zox_tst_nmf_dispatched(ecs* world, entity chunk, entity mesh, byte depth, const ushort* grid) {
    if (zox_tst_nmf_stage != 2) {
        return;
    }
    for (int i = 0; i < zox_tst_nmf_count; i++) {
        if (zox_tst_nmf_meshes[i] == mesh) {
            zox_tst_nmf_sent[i]++;
            for (int j = zox_tst_nmf_far; i < zox_tst_nmf_far && j < zox_tst_nmf_count; j++) {
                zox_tst_nmf_early += zox_has(zox_tst_nmf_meshes[j], MeshDirty) && !zox_tst_nmf_sent[j];
            }
        }
    }
}

static byte zox_tst_gpu_meshes_near_first_ready(ecs* world) {
    if (!zox_tst_bb_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_nmf_stage);
    if (!zox_tst_nmf_stage) {
        for (int i = 0; i < zox_tst_nmf_count; i++) {   // apart, none against another
            zox_tst_nmf_chunks[i] = zox_tst_bb_spawn_solid(world, 4 + i * 2);
            zox_setv(zox_tst_nmf_chunks[i], RenderDistance, i < zox_tst_nmf_far ? 9 : 1);
        }
        zox_tst_nmf_stage = 1;
        return 0;
    }
    if (zox_tst_nmf_stage == 1) {
        zox_tst_waiting = "the chunks' first meshes";
        for (int i = 0; i < zox_tst_nmf_count; i++) {
            entity meshes[zox_chunk_meshes_max];
            if (!get_chunk_meshes(world, zox_tst_nmf_chunks[i], meshes) || !zox_has(meshes[0], MeshBuilt) ||
                !zox_has(meshes[0], GpuMesh))
            {
                return 0;
            }
            zox_tst_nmf_meshes[i] = meshes[0];
        }
        for (int i = 0; i < zox_tst_nmf_count; i++) {
            zox_set_tag(zox_tst_nmf_meshes[i], Invisible, i < zox_tst_nmf_far);
            zox_add(zox_tst_nmf_meshes[i], BuildMesh);
        }
        zox_tst_nmf_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the chunks meshed again";
    for (int i = 0; i < zox_tst_nmf_count; i++) {
        if (!zox_tst_nmf_sent[i]) {
            return 0;
        }
    }
    return 1;
}

static void zox_tst_gpu_meshes_near_first_check(ecs* world) {
    (void) world;
    zox_tst_check(!zox_tst_nmf_early, "far meshes were sent [%i] times past a near one waiting", zox_tst_nmf_early);
}

static void zox_tst_gpu_meshes_near_first_setup() {
    zox_tst_world_setup();
    zox_chunks3_gpu_meshing = 1;
    test_gpu_chunk_dispatched = zox_tst_nmf_dispatched;
}
