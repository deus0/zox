zox_tag(ModelOutlineNode);      // the cube's 12 edges black (vox_outlines)

static void block_draw_outline(ModelDraw* d) {
    if (!zox_block_outlines) {
        return;
    }
    if (zox_block_outlines == 2) {
        add_to_ColorRGBs(d->colors, color_rgb_black);
    }
    vox_outlines(d->voxels, d->depth, d->colors, zox_block_outlines);
}
