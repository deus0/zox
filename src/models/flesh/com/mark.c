typedef struct {
    int bone;
    float at, aside, width, height, curve, tilt;    // of its bone's length, its width and height half of them
    byte voxel, both;
} ModelMark;
zoxc_arrayd(ModelMarks, ModelMark);
