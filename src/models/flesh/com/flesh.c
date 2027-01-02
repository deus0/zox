typedef struct {
    int bone;                   // its piece in ModelLimbs
    float3 from, along, across, front;      // its bone's start and its ways, across is out to its side
    float length;
    float start, finish;        // of its bone's length
    float width[flesh_rings], depth[flesh_rings], push[flesh_rings], aside[flesh_rings];
    float blend, round, square;
    byte both;                  // aside on both sides: a middle bone's
    float widest;               // no part of it is further from its line than this
    float joint;                // how far from its start its softness into other bones reaches
} ModelFlesh;                   // a mass of flesh on a bone, in voxels
zoxc_arrayd(ModelFleshes, ModelFlesh);      // what a run's flesh nodes add up to for its skin node, gone with the run: as ModelRunShapes,
