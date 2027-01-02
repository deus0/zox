typedef struct {
    int bone;
    float start, finish, dip;   // of its bone's length
    byte voxel, shade, hem;
} ModelCover;
zoxc_arrayd(ModelCovers, ModelCover);       //  made and read in it, not entities
