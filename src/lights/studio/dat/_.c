// what a model's light is worked out of and in (fun/light.c)
typedef struct {
    int side;
    byte* grid;                     // x, y, z
    int3* places;                   // its voxels seen
    int count;
} PictureVoxels;

typedef struct {
    const PictureVoxels* v;
    int cell;                       // voxels a side of a coarse cell
    int side;                       // coarse cells
    byte* solid;
    float3* normals;                // a voxel's, smooth
    float* open;                    // how much of the sky round it it sees
    float3 middle;                  // of its voxels
} VoxelsLight;

// each normal with those round it: a slope of voxels a step at a time looks as one
typedef struct {
    int3 low, size;                 // what its voxels seen fill, a place past each side not needed
    int* at;                        // there, 1 + which voxel
    float3* normals;                // the softened ones
} PictureSoften;

// what's solid round a voxel, as far as reach each way: a cube, its middle the voxel
typedef struct {
    byte* at;
    int reach, wide;
} PictureNear;
