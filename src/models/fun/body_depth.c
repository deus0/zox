// Character Res: how fine bodies are, whatever Block Res blocks are at. Their own, as a person is looked at closer than a wall and there are fewer of them. They follow it as
//  it's changed (parts' sys/refine.c)
byte character_res = 4;
#define character_res_limits (byte2) { 1, 7 }

// a body's depth, its chest's (its limbs and hands one less)
static inline byte body_parts_depth() {
    return character_res + 1;
}

// the limbs' depth: a body's voxels are this fine
static inline byte body_limb_depth() {
    return body_parts_depth() - 1;
}

// all of a body's, put together of its parts or grown whole
static inline byte body_whole_depth() {
    return body_parts_depth() + 1;
}

// a part's depth now: its coarser (PartCoarser) than a body's
static inline byte part_depth_now(byte coarser) {
    return body_parts_depth() > coarser ? body_parts_depth() - coarser : 0;
}
