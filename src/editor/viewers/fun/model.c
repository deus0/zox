#define model_view_margin 1.2f

// stands a model on the grid, the camera far enough to see all of it from any side: once it's meshed
static void model_view_fit(ecs* world, entity e) {
    const entity mesh = zox_get_link(world, e, InstanceLink), camera = zox_get_link(world, e, CameraRenderer);
    if (!zox_valid(mesh) || !zox_valid(camera) || !zox_get(mesh, MeshVertices)->length) {
        return;
    }
    float3 lower, upper, centre;
    float radius;
    mesh_box(world, mesh, &lower, &upper);
    box_sphere(lower, upper, &centre, &radius);
    zox_setm(e, Position3D, ((float3) { -centre.x, -lower.y, -centre.z }));
    const float distance = model_view_margin * radius / sinf(zox_getv(camera, FieldOfView) * 0.5f * degreesToRadians);
    zox_setm(camera, ViewOrbit, ((view_orbit) { { 0, centre.y - lower.y, 0 }, distance, distance }));
    zox_remove(e, ModelView);
}
