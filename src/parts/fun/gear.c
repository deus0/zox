// Places on a body (PartOffset, ItemOffset) and gear's sizes are in blueprint voxels, a limb's 16 long, whatever Block Res is: a body
//  is combined by them at the depth it has then. At Block Res 4 one's a body's voxel, at a finer one two
static inline int body_blueprint_length() {
    return octree_size(nodegraph_max_depth - 1);
}

static inline int gear_blueprint_to_body(int blueprint_voxels) {
    const int shift = (int) body_limb_depth() + 1 - (int) nodegraph_max_depth;
    return shift >= 0 ? blueprint_voxels * (1 << shift) : blueprint_voxels / (1 << -shift);     // (either side of 0 alike)
}

static inline int3 gear_offset_to_body(int3 blueprint) {
    return (int3) { gear_blueprint_to_body(blueprint.x), gear_blueprint_to_body(blueprint.y), gear_blueprint_to_body(blueprint.z) };
}
