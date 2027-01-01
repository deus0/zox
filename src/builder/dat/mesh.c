// A mesh to draw, a section for each of its materials
typedef struct {
    float3* vertices;
    float3* normals;
    float2* uvs;
    float2* lost;                   // of the sky's light and the sun's, 0 to 1
    float3* fades;                  // of its colour
    int* indices;
    int vertices_count, indices_count;
    byte material;                  // its run's, one on: 0 none
    byte smooth;                    // has normals of its own
} builder_section;

typedef struct {
    builder_section* sections;
    builder_solid* solids;
    int sections_count, solids_count;
    byte used;                      // something's placed with it: an edit is on a copy
    builder_geometry* shape;        // what it's of, kept for a graph that's a part of another, else NULL
} builder_mesh;

// how a section is drawn, by the materials there are (ins/section.c)
typedef struct {
    color fill;
    entity texture;                 // drawn on it, tinted by its colour; 0 none
    entity like;                    // a material there is already, 0: lit, or see through
    float brightness;
    float alpha;                    // under 1: seen through
    float glow;                     // 0 to 1
    float metal;                    // 0 to 1: what it reflects is of its colour, and it has less of its own
    float rough;                    // 1 dull, 0 a mirror
} builder_material;

typedef struct {
    float3 at;
    float4 rotation;
    float3 scale;
} builder_place;
