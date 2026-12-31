void zox_events_gravity(ecs* world) {
    zox_on_add(on_gravity_voxels, [none] chunks3.VoxelNodeDirty, [none] gravities.GravityOctree);
    zox_on_add(on_gravity_dirty, [none] gravities.GravityDirty);
}