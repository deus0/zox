typedef struct {
    entity graph;
    entity shape;               // another model whose voxels it takes first, once made: its graph its colours alone, 0 none
    lint seed;                  // its random state, 0 till a node seeds it from its model's
    byte step;                  // its next step: it goes on from it after a wfc (GenerateWfc) or past a frame's budget
    byte begun;                 // its size and own values found, its first step may be next again after
    uint ran;                   // nodes run before its next, those of graphs in its graph too: what nodes seed by, so a graph in files is as one
    int part;                   // more of its step to do (a limbs node's: limbs/sys/run.c), 0 when it's all done
    byte waiting;               // its step before a wfc, its snapshot (a preview's) taken once it's done
    byte palette;               // its palette nodes set: range, dark (model_run_has_range, model_run_has_dark: fun/block.c)
    byte2 range;
    byte dark;
    byte sized;                 // its size set (a size node's box, its "size" variable's), nodes after scale to it
    byte3 size;
} ModelRun;                 // a model's graph run by its stack (sys/stack.c), on the model till it's done; its own
                            //  values its model's variables (model_run_set)
zoxc_custom(ModelRun);
