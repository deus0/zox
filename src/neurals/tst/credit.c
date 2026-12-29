// tst: neural_nudged, a link's trace is how much more likely a little more of its weight makes what the brain does
//  - brains of small neurons and with a cluster, 3 random ones each, their senses held till every signal and trace is still
//  - each weight nudged both ways, the chance of its action before and after against the trace
static double neural_still_chance(ecs* world, const neural_pupil* p, int action) {
    for (int i = 0; i < 12; i++) {
        neural_frame(world);
    }
    return log(zox_get(p->brain, BrainChances)->value[action]);
}

static void neural_nudge(ecs* world, const neural_pupil* p, float* weight, float trace, double* worst, int* zeros) {
    const int action = zox_getv(p->brain, BrainAction);
    const float was = *weight;
    const float step = 0.01f;
    *weight = was + step;
    const double more = neural_still_chance(world, p, action);
    *weight = was - step;
    const double less = neural_still_chance(world, p, action);
    *weight = was;
    const double slope = (more - less) / (2 * step);
    *worst = fmax(*worst, fabs(slope - trace));
    *zeros += fabs(slope) < 0.001;
}

static void neural_nudged_check(ecs* world) {
    for (int i = 0; i < 6; i++) {
        const byte clustered = i % 2;
        neural_pupil p = neural_pupil_spawn(world, i / 2 + 1, clustered, 0);
        zox_setm(p.brain, Rate, 0.0001f);       // one action all along
        zox_setm(p.brain, TraceFade, 0.5f);
        uint seed = i / 2 + 1;
        const ordered_children steered = zox_get_ordered_children(world, p.brain);
        for (int j = 0; i > 1 && j < steered.length; j++) {
            const entity e = steered.value[j];      // the later ones turned up and down too, that's part of what a weight does
            if (zox_has(e, Cluster) || zox_has(e, NeuronKind)) {
                neuron_steer_by(world, e, p.senses[0], 0, neuron_steer_sense, 0.5f);
                neuron_steer_by(world, e, p.senses[1], 0, neuron_steer_activity, zox_getv(p.senses[1], NeuronSense) > 0 ? -0.4f : 0.4f);
            }
        }
        for (int j = 0; j < 4; j++) {
            zox_setm(p.senses[j], NeuronSense, neural_random(&seed, 1));
        }
        for (int j = 0; j < 300; j++) {
            neural_frame(world);
        }
        double worst = 0;
        int zeros = 0;
        int links = 0;
        const ordered_children all = zox_get_ordered_children(world, p.brain);
        for (int j = 0; j < all.length; j++) {
            const entity e = all.value[j];
            const int count = zox_has(e, NeuronTraces) ? zox_get(e, NeuronTraces)->length : 0;
            float* traces = zox_malloc((count + 1) * sizeof(float));
            memcpy(traces, zox_get(e, NeuronTraces)->value, count * sizeof(float));
            for (int k = 0; k < count && !zox_has(e, NeuronHold); k++, links++) {
                if (zox_has(e, Cluster)) {
                    own_ClusterWeights(zox_getm(e, ClusterWeights));
                }
                float* weight = zox_has(e, Cluster) ? &zox_getm(e, ClusterWeights)->value[k] : &zox_getm(e, NeuronLinks)->value[k].weight;
                neural_nudge(world, &p, weight, traces[k] / 2, &worst, &zeros);     // half stays a frame: twice one frame's
            }
            zox_free(traces);
        }
        zox_log("[tst] [metric] neural_nudged %s: [%i] links, traces off by [%.5f] at most, [%i] of no matter", clustered ? "clustered" : "small", links, worst, zeros);
        zox_tst_check(worst < 0.003 && zeros < links / 2, "traces are off by [%f], [%i] of [%i] links don't matter", worst, zeros, links);
        zox_delete(p.brain);
    }
}
