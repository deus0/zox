zox_tag(ModelVoronoiNode);      // "regions" seeded regions (0 none), their borders the dark (voronoi3)
zox_tag(ModelNoiseNode);        // a random shade per voxel, not the dark (vnoise3)

static void block_draw_voronoi(ModelDraw* d) {
    voronoi3(d->voxels, d->depth, d->range, d->dark, model_byte_input(d->s, zox_id(PinA)), &d->random);
}

static void block_draw_noise(ModelDraw* d) {
    vnoise3(d->voxels, d->depth, d->range, d->dark, &d->random);
}
