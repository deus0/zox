// what a neuron learns by, its brain's: rows of one brain follow each other, so it's looked up once for them
//  - not by a term up its parents: those come a brain at a time, each split over the workers, and split unlike neuron_think_system's rows
//    (tst neuron_workers)
typedef struct {
    entity brain;
    byte learns;
    float rate, fade, reward;
} neural_teacher;

static inline void neural_find_teacher(ecs* world, entity e, neural_teacher* teacher) {
    const entity brain = zox_get_parent(world, e);
    if (brain == teacher->brain) {
        return;
    }
    const NeuronRate* rate = zox_valid(brain) ? zox_get(brain, NeuronRate) : NULL;
    const TraceFade* fade = rate ? zox_get(brain, TraceFade) : NULL;
    const BrainRewarded* rewarded = fade ? zox_get(brain, BrainRewarded) : NULL;
    *teacher = (neural_teacher) { .brain = brain, .learns = rewarded != NULL };
    if (rewarded) {
        teacher->rate = rate->value;
        teacher->fade = fade->value;
        teacher->reward = rewarded->value[neural_last()];
    }
}
