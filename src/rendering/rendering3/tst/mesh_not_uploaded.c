// tst: mesh_not_uploaded, an instance of a mesh just made waits for its upload with no error (bind_colored_mesh)
//  - a mesh of a triangle, no buffers and its upload still to come (MeshDirty): nothing drawn, nothing logged
//  - run: bash bsh/tst.sh mesh_not_uploaded
static void zox_tst_mesh_not_uploaded_check(ecs* world) {
    const entity mesh = zox_new();
    MeshIndicies indices = { 0 };
    initialize_MeshIndicies(&indices, 3);
    zox_set_ptr(mesh, MeshIndicies, indices);
    dispose_MeshIndicies(&indices);
    zox_setv(mesh, MeshGPULink, ((guint2) { 0, 0 }));
    zox_add(mesh, MeshDirty);
    const uint errors = zox_log_errors_count;
    zox_tst_check(!bind_colored_mesh(world, mesh, 0, 0), "a mesh with no buffers is drawn");
    zox_tst_check(zox_log_errors_count == errors, "waiting for its upload logged [%u] errors", zox_log_errors_count - errors);
    zox_delete(mesh);
}
