// what a kind that draws voxels is given: its vox's, its palette's range and dark (voxels), its run's random state
typedef struct {
    ecs* world;
    const StackRun* s;
    entity vox;
    VoxelNode* voxels;
    ColorRGBs* colors;
    byte depth, dark;
    byte2 range;
    uint random;
} ModelDraw;
typedef void ModelDrawWork(ModelDraw* draw);
// on such a kind: what it draws
typedef struct {
    ModelDrawWork* draw;
} ModelNodeDraw;
zoxc_custom(ModelNodeDraw);
