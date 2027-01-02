// on a model node's kind: what its step does on a run's vox (nod/_.c)
typedef void ModelStepWork(ecs* world, ModelRun* run, const StackRun* s, entity vox);
typedef struct {
    ModelStepWork* step;
} ModelNodeStep;
zoxc_custom(ModelNodeStep);
