// a body's depth, its chest's (its limbs and hands one less): its realm's block models' (block_model_depth). It follows Block Res
//  as it's changed (sys/refine.c)
static inline byte body_parts_depth() {
    return block_model_depth();
}

// the limbs' depth: a body's voxels are this fine
static inline byte body_limb_depth() {
    return body_parts_depth() - 1;
}

// a part's depth now: its coarser (PartCoarser) than a body's
static inline byte part_depth_now(byte coarser) {
    return body_parts_depth() > coarser ? body_parts_depth() - coarser : 0;
}
