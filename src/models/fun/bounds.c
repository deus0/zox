// a mesh's box, the corners of its vertices'
void mesh_box(ecs* world, entity mesh, float3* lower, float3* upper) {
    const MeshVertices* vertices = zox_get(mesh, MeshVertices);
    *lower = *upper = vertices->value[0];
    for (int i = 1; i < vertices->length; i++) {
        const float3 v = vertices->value[i];
        *lower = (float3) { fminf(lower->x, v.x), fminf(lower->y, v.y), fminf(lower->z, v.z) };
        *upper = (float3) { fmaxf(upper->x, v.x), fmaxf(upper->y, v.y), fmaxf(upper->z, v.z) };
    }
}

// a sphere round a box
static inline void box_sphere(float3 lower, float3 upper, float3* centre, float* radius) {
    *centre = float3_scale(float3_add(lower, upper), 0.5f);
    *radius = fmaxf(0.01f, float3_length(float3_sub(upper, lower)) * 0.5f);
}

// the middle and size of a mesh, from its vertices: how far a camera stands for it to fit
void mesh_bounds(ecs* world, entity mesh, float3* centre, float* radius) {
    float3 lower, upper;
    mesh_box(world, mesh, &lower, &upper);
    box_sphere(lower, upper, centre, radius);
}
