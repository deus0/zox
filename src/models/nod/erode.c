zox_tag(ModelErodeNode);        // air eaten 1 to 5 deep into every side but the bottom (vnoise3_spray_side)

static void block_draw_erode(ModelDraw* d) {
    for (byte side = 0; side < 6; side++) {
        if (side != direction_down) {
            vnoise3_spray_side(d->voxels, d->depth, 0, (byte2) { 1, 5 }, side, &d->random);
        }
    }
}
