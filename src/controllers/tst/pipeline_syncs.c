// what pipeline_syncs (src/_/flecs/tst/pipeline_syncs.c) runs on: no entities, every enabled system is put in the pipeline over no tables
//  once what runs when asked is off (each is a merge or two while it runs)
static byte zox_tst_pipeline_syncs_ready(ecs* world) {
    static byte opened;
    if (!zox_is_disabled(zox_id(shader_requests_system))) {
        zox_tst_waiting = "the shaders to be requested";
        return 0;
    }
    if (!opened) {
        opened = 1;
        zox_tst_pipeline_open(world);
        return 0;
    }
    zox_tst_waiting = zox_tst_pipeline_missing(world);
    return !zox_tst_waiting && zox_tst_pipeline_frames_counted(world);
}
