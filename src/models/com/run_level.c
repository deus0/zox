typedef struct {
    entity graph;
    byte step;                  // its next, once the graph in it is done
} ModelRunLevel;
zoxc_arrayd(ModelRunLevels, ModelRunLevel);    // the graphs a model's run is inside of, its own first: with its ModelRun, whose graph and step
                                                //  are the innermost's
