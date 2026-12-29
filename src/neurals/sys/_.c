#include "neuron_think.c"
#include "cluster_think.c"
#include "listeners.c"
#include "neuron_credit.c"
#include "cluster_credit.c"
#include "learn.c"
#include "brain.c"

// each reads what other neurons wrote last frame, and writes only its own
//  - a neuron's row is on one worker in all of these, they match the same tables: it finds who hears it, thinks, credits, then learns
void zox_systems_neurals(ecs* world) {
    zox_system(
        neuron_listeners_system,
        zoxp_update,
        [out] neurals.NeuronListeners,
        [none] neurals.FindListeners
    );
    zox_system(
        neuron_think_system,
        zoxp_update,
        [in] neurals.NeuronLinks,
        [in] ?neurals.NeuronSense,
        [in] ?neurals.NeuronBias,
        [in] ?neurals.NeuronKind,
        [in] ?neurals.NeuronHold,
        [in] ?neurals.NeuronThreshold,
        [out] neurals.NeuronSignal,
        [none] neurals.Neuron
    );
    zox_system(
        cluster_think_system,
        zoxp_update,
        [in] neurals.ClusterEnds,
        [in] neurals.ClusterHears,
        [in] neurals.ClusterWeights,
        [in] neurals.ClusterOutside,
        [in] ?neurals.ClusterSettings,
        [out] neurals.ClusterSignals,
        [none] neurals.Cluster
    );
    zox_system(
        neuron_credit_system,
        zoxp_update,
        [in] neurals.NeuronSignal,
        [in] neurals.NeuronLinks,
        [in] neurals.NeuronListeners,
        [in] ?neurals.NeuronKind,
        [in] ?neurals.NeuronThreshold,
        [out] neurals.NeuronTraces,
        [out] neurals.NeuronOwed,
        [none] neurals.Neuron
    );
    zox_system(
        cluster_credit_system,
        zoxp_update,
        [in] neurals.ClusterEnds,
        [in] neurals.ClusterHears,
        [in] neurals.ClusterWeights,
        [in] neurals.ClusterSignals,
        [in] neurals.NeuronListeners,
        [in] ?neurals.ClusterSettings,
        [out] neurals.NeuronTraces,
        [out] neurals.NeuronOwed,
        [none] neurals.Cluster
    );
    zox_system(
        neuron_learn_system,
        zoxp_update,
        [in] ?neurals.NeuronRate,
        [in] neurals.NeuronTraces,
        [out] neurals.NeuronLinks,
        [none] neurals.Neuron
    );
    zox_system(
        cluster_learn_system,
        zoxp_update,
        [in] ?neurals.NeuronRate,
        [in] neurals.NeuronTraces,
        [out] neurals.ClusterWeights,
        [none] neurals.Cluster
    );
    zox_system(
        brain_reward_system,
        zoxp_update,
        [out] neurals.BrainReward,
        [out] neurals.BrainUsual,
        [out] neurals.BrainRewarded,
        [none] neurals.Brain
    );
    zox_system(
        brain_act_system,
        zoxp_update,
        [in] neurals.NeuronLinks,
        [in] core.Rate,
        [in] timing.ClockDelta,
        [in] neurals.BrainCurious,
        [out] core.Seed,
        [out] neurals.BrainLuck,
        [out] neurals.BrainChances,
        [out] neurals.BrainAction,
        [out] neurals.NeuronOwed,
        [none] neurals.Brain
    );
}
