#define hair_points 16          // along a lock
typedef struct {
    float3 points[hair_points];
    float3 outs[hair_points];   // out of the head there: it is thin that way
    float under[hair_points];   // how far it is solid under its middle, voxels: to the skin where it lies on it
    float width, thick;         // half of each at its widest
    float length;               // heads
    float own;                  // its own way, -1 to 1
    byte3 tones;                // its light, its colour, its shade
    byte bone;                  // what its voxels are of (BoneNode)
} ModelLock;                    // a lock of hair, in voxels
zoxc_arrayd(ModelLocks, ModelLock);         // laid out by all its hair nodes, drawn by the last
