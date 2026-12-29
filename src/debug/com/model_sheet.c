#define model_sheet_columns 5
#define model_sheet_rows 3
#define model_sheet_seeds 4          // its own, then others
#define model_sheet_views (model_sheet_columns * model_sheet_rows)
#define model_sheet_clones 24
#define model_sheet_labels 8

// what --model-sheet draws and how far it is (dbg/model_sheet.c)
typedef struct {
    char names[2048];               // blocks or items by name and graph files, a line each
    char out[512];                  // its pictures' folder
    byte write;                     // --model-sheet-write: each one's graph written in the short form, not pictured
    byte items;                     // --model-sheet items
    byte graphs;                    // --model-sheet-graphs: the same in the full form with its colours
    int seed;                       // its realm's
    byte stage;
    int index;                      // in names
    int frames;                     // in its stage
    entity realm;
    entity thing;                   // the block or item
    entity graph;
    entity floor;
    entity models[model_sheet_seeds];
    entity cameras[model_sheet_views];
    entity clones[model_sheet_clones];
    entity labels[model_sheet_labels];
    byte clones_count, labels_count;
} model_sheet;

zox_tag(DrawModelSheet);                 // drawing them, until the last
zoxc(ModelSheet, model_sheet);
