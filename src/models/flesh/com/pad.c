typedef struct {
    int bone;
    float3 middle, along, across;       // of its bone, across out to its side
    float aside;                // how far across from its middle it is
    float2 size;                // half as wide and as long as it is
    float thick;                // under 0 a hollow
    float hang, firm;           // how much it hangs, how much of an edge it has
    byte both;                  // on both sides: a middle bone's
    byte group;
} ModelPad;                     // a soft place, in voxels
zoxc_arrayd(ModelPads, ModelPad);
zoxc_arrayd(ModelSmooths, ModelPad);        // as thick as it settles more
