typedef struct {
    int strand, bone;           // which it's of, and the piece in ModelLimbs its voxels are of
    float3 from, to, out;       // out is the way its depth is measured
    float2 width, depth;        // at both ends
    byte hole;                  // cut out of what was before it
    byte group;
    byte voxel, shade;          // its colours, 0 the skin's
    float over;                 // how far under another it may be and still be what is seen, voxels
    float blend;
    float2 high;                // a stroke's: how far it raises the skin at both ends, under 0 presses it in
    float firm;                 // 0 it's round, 1 it comes to an edge
} ModelStrand;                  // a piece of a strand, in voxels
zoxc_arrayd(ModelStrands, ModelStrand);
zoxc_arrayd(ModelStrokes, ModelStrand);     // on the skin, not under it
