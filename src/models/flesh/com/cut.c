typedef struct {
    ushort3 low;                // where its own corner is in the whole
    float3 joint;               // where it starts, in the whole: the joint with the part it goes on
} ModelCut;                     // a cut model, in voxels
zoxc_custom(ModelCut);
