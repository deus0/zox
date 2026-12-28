// tst: terrain_render, a built terrain chunk mesh is drawn by chunk3_textured_render_system
//  - a block of bricks in an air chunk in the void (bricks_view.c), the menu camera looking at it
//  - drawn is the frame counter of either way a chunk is drawn (chunk3_textured_render_system, or the gpu chunk meshes of lights3)
zox_tst_draws zox_tst_terrain_draws;
static byte zox_tst_terrain_built = 0;

byte zox_tst_terrain_ready(ecs* world) {
    if (!zox_tst_terrain_built) {
        zox_tst_waiting = "the bricks and their chunk";
        zox_tst_terrain_built = zox_tst_bricks_view_make(world) != 0;
        return 0;
    }
    return zox_tst_draws_ready(
        world,
        &zox_tst_terrain_draws,
        zox_drawn_chunks,
        "a visible ChunkMesh with a MeshRenderCount");
}

void zox_tst_terrain_check(ecs* world) {
    zox_tst_draws* draws = &zox_tst_terrain_draws;
    entity e = draws->candidate;
    const uint drawn = zox_drawn_chunks - draws->baseline;
    zox_log("[tst] chunk mesh [%s], drawn [%u] chunks within [%i] frames",
        zox_getn(e), drawn, zox_tst_draws_window);
    zox_tst_check(drawn, "no terrain chunks drawn within [%i] frames", zox_tst_draws_window);
    if (drawn) {
        return;
    }
    // same skips as chunk3_textured_render_system
    const guint2 mesh = zox_getv(e, MeshGPULink);
    zox_tst_check(mesh.x && mesh.y, "[%s] MeshGPULink [%u:%u]", zox_getn(e), mesh.x, mesh.y);
    zox_tst_check(zox_getv(e, UvsGPULink), "[%s] has no UvsGPULink", zox_getn(e));
    zox_tst_check(zox_getv(e, ColorsGPULink), "[%s] has no ColorsGPULink", zox_getn(e));
    zox_tst_check(!zox_has(e, Disabled), "[%s] is Disabled", zox_getn(e));
    entity material = zox_get_link(world, e, MaterialLink);
    zox_tst_check(zox_valid(material), "[%s] has no MaterialLink (tilemap)", zox_getn(e));
    if (zox_valid(material)) {
        zox_tst_check(zox_getv(material, MaterialGPULink), "tilemap [%s] has no MaterialGPULink", zox_getn(material));
        zox_tst_check(zox_getv(material, TextureGPULink), "tilemap [%s] has no TextureGPULink", zox_getn(material));
        zox_tst_check(zox_has(material, MaterialTextured3D), "tilemap [%s] has no MaterialTextured3D", zox_getn(material));
    }
    zox_tst_check_camera_filter(world, e);
}

void tst_terrain_render_probe_system(iter* it) {
    zox_sys_on_begin();
    if (!zox_tst_active || zox_tst_active->check != zox_tst_terrain_check) {
        return;
    }
    zox_sys_world();
    if (zox_valid(zox_tst_terrain_draws.candidate)) {
        return;
    }
    zox_sys_begin();
    zox_sys_in(MeshRenderCount);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MeshRenderCount, count);
        if (!zox_has(e, Invisible) && count->value) {
            zox_tst_terrain_draws.candidate = e;
            return;
        }
    }
    zox_sys_on_end();
} zoxd_system(tst_terrain_render_probe_system);

void zox_tsts_terrain_render(ecs* world) {
    zox_tst_add("terrain_render", zox_tst_terrain_ready, zox_tst_terrain_check, 30);
    zox_tst_set_args("terrain_render", "--window 128x128");
    zox_tst_set_setup("terrain_render", zox_tst_bricks_view_setup, 1);
    zox_tst_set_full("terrain_render");
    // main thread, in zoxp_render with the other main thread systems: no merges of its own (tst pipeline_syncs)
    zox_system_1(
        tst_terrain_render_probe_system,
        zoxp_render,
        [in] rendering.MeshRenderCount,
        [none] rendering.ChunkMesh,
        [none] !core.Disabled
    );
}
