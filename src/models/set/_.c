byte grass_variants = 8;
byte max_model_lods = 5;
byte nodegraph_max_depth = 5;
byte default_unique_colors = 6;
float default_color_range = 0.14f;
// small things (coins, food, potions): a model half the graph's grid a side, so half as big in the hand, its voxels
//  the same size; an icon a depth less, so it still fills it
#define small_model_ratio 0.5f

static inline byte small_model_icon_depth(byte depth) {
    return depth ? depth - 1 : 0;
}

// how big the icon of a model so deep is, a pixel a voxel. A finer one's is read coarser to fit (meshing3's fun/model_bake.c), as it's seen
//  at 16 pixels times ui_scale
#define model_icon_size_max 128

static inline byte2 model_icon_size(byte depth) {
    return byte2_single(int_min(octree_size(depth), model_icon_size_max));
}
