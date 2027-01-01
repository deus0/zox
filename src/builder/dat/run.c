// A graph being run: what its variables hold, and what it's to spawn. Nothing spawned can be read back before the next merge, so all of it is
//  written down first and spawned at the end (ins/build.c)
enum { builder_nothing, builder_is_geometry, builder_is_mesh, builder_is_material, builder_is_texture, builder_is_transform, builder_is_placed };

typedef struct {
    byte type;
    union {
        builder_geometry* geometry;
        builder_mesh* mesh;
        builder_material material;
        entity texture;
        builder_place place;
        int placed;                 // its place in its run's pieces
    };
} builder_value;

typedef struct {
    const builder_mesh* mesh;         // NULL: only a place, for others to be in
    builder_place place;              // in its parent's
    int parent;                     // a piece, -1 the build
    int source;                     // the piece it's another of, -1 its own
    byte solid;
    entity kind;                    // its line's, had by what's spawned: one that keeps another file's together (builder_group_step), else 0
    char name[64];
} builder_piece;

typedef struct {
    ecs* world;
    const char* name;               // its graph's
    entity build;                   // what's spawned is its, 0 to only work it out
    builder_place at;                 // the build's, in the world
    entity solid_tag;               // what's solid of it is given, 0 none
    entity preview;                 // each of its steps has a picture under it (fun/preview.c), 0 none
    entity theme;                   // its colours' (ColorTheme), 0 none: they're as they were designed
    lint seed;                      // the build's own, its parts' too: one thing's colours are of one seed
    builder_geometry** geometries;    // all there were, freed at its end
    builder_mesh** meshes;
    builder_material* materials;      // those given to faces
    builder_piece* pieces;
    int geometries_count, geometries_held, meshes_count, meshes_held, materials_count, materials_held, pieces_count, pieces_held;
    int parts;                      // graphs being run as a part of another: their meshes keep their shapes
    int errors;
} builder_run;

// a node's turn
typedef struct {
    builder_run* run;
    const StackRun* stack;
    builder_value* values;            // by its graph's variables' places
    builder_place* origin;            // where its graph is, in the build
} builder_step;
