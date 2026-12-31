// Geometry as it's built: faces of any number of corners (each convex) on shared points. No mesh yet: that's made of it once (fun/mesh.c)
#define builder_face_corners 32       // most a face has
#define builder_picked 1              // what an operation works on (builder_pick)
#define builder_last 2                // what the last one made
#define builder_mapped 4              // its corners' uvs are its own, not worked out from its place
#define builder_smooth 8              // its corners' normals are its own, not its face's
#define builder_removed 16            // let go of by builder_tidy

typedef struct {
    int point;
    float2 uv;
    float3 normal;
    float dark, shadow;             // how much of the sky and the sun it doesn't get (fun/light.c), 0 to 1
    float3 fade;                    // of its material's red, green and blue it hasn't, 0 to 1 (paint, vary)
} builder_corner;

typedef struct {
    int first, count;               // its corners, anticlockwise from outside
    byte material;                  // its run's, one on: 0 none
    byte flags;
} builder_face;

// a box of what's solid in it: what a body meets, a mesh isn't met
typedef struct {
    obb box;
    float4 rotation;
} builder_solid;

typedef struct {
    float3* points;
    builder_corner* corners;
    builder_face* faces;
    builder_solid* solids;
    int points_count, points_held, corners_count, corners_held, faces_count, faces_held, solids_count, solids_held;
} builder_geometry;
