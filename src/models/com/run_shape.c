typedef struct {
    entity pin;                 // a create shape node's output
    byte3 position, size;
} ModelRunShape;
zoxc_arrayd(ModelRunShapes, ModelRunShape);    // a model's run's create shape nodes' boxes (made and read in its run:
                                                //  not entities), with its ModelRun
