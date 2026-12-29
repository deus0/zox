#include "neuron_think.c"
#include "cluster_think.c"
#include "listeners.c"
#include "steer.c"
#include "attention.c"
#include "neuron_credit.c"
#include "cluster_credit.c"
#include "learn.c"
#include "brain.c"
#include "growth.c"
#include "pace.c"

// each reads what other neurons wrote last frame, and writes only its own
//  - a neuron's row is on one worker in all of these, they match the same tables: it finds who hears it, thinks, credits, then learns
void zox_systems_neurals(ecs* world) {
    zox_system(
        pace_beat_system,
        zoxp_update,
        [in] core.Rate,
        [in] timing.ClockDelta,
        [out] neurals.PaceBeat
    );
    zox_system(
        neuron_keep_system,
        zoxp_update,
        [in] neurals.PaceBeat(up neurals.NeuronPace),
        [out] ?neurals.NeuronSignal,
        [out] ?neurals.ClusterSignals,
        [out] ?neurals.NeuronOwed,
        [out] ?neurals.ClusterCall,
        [out] ?neurals.BrainRewarded
    );
    zox_system(
        brain_settle_system,
        zoxp_update,
        [out] neurals.PaceSettles,
        [none] neurals.Brain
    );
    zox_system(
        brain_step_system,
        zoxp_update,
        [out] neurals.BrainSteps,
        [none] !neurals.PaceSettles
    );
    zox_system(
        neuron_listeners_system,
        zoxp_update,
        [in] ?neurals.NeuronLinks,
        [in] ?neurals.ClusterEnds,
        [in] ?neurals.ClusterHears,
        [in] ?neurals.ClusterOutside,
        [in] ?neurals.NeuronTraces,
        [in] ?neurals.NeuronOwed,
        [out] ?neurals.NeuronListeners,
        [none] neurals.FindListeners
    );
    zox_system(
        neuron_steer_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] neurals.NeuronSteers,
        [out] neurals.NeuronSteered
    );
    zox_system(
        cluster_call_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] neurals.ClusterAttention,
        [in] ?neurals.NeuronSteered,
        [out] ?neurals.ClusterCall,
        [none] neurals.Cluster
    );
    zox_system(
        brain_attend_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] neurals.BrainAttention,
        [none] neurals.Brain
    );
    zox_system(
        cluster_rest_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [out] neurals.ClusterSignals,
        [out] ?neurals.NeuronTraces,
        [out] ?neurals.NeuronOwed,
        [none] neurals.ClusterRests
    );
    zox_system(
        neuron_think_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] neurals.NeuronLinks,
        [in] ?neurals.NeuronSense,
        [in] ?neurals.NeuronBias,
        [in] ?neurals.NeuronKind,
        [in] ?neurals.NeuronHold,
        [in] ?neurals.NeuronThreshold,
        [in] ?neurals.NeuronSteered,
        [out] neurals.NeuronSignal,
        [none] neurals.Neuron
    );
    zox_system(
        cluster_think_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] neurals.ClusterEnds,
        [in] neurals.ClusterHears,
        [in] neurals.ClusterWeights,
        [in] neurals.ClusterOutside,
        [in] ?neurals.ClusterSettings,
        [in] ?neurals.NeuronSteered,
        [out] neurals.ClusterSignals,
        [none] neurals.Cluster,
        [none] !neurals.ClusterRests
    );
    zox_system(
        neuron_credit_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] neurals.NeuronSignal,
        [in] neurals.NeuronLinks,
        [in] neurals.NeuronListeners,
        [in] ?neurals.NeuronKind,
        [in] ?neurals.NeuronThreshold,
        [in] ?neurals.NeuronSteered,
        [out] neurals.NeuronTraces,
        [out] neurals.NeuronOwed,
        [none] neurals.Neuron
    );
    zox_system(
        cluster_credit_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] neurals.ClusterEnds,
        [in] neurals.ClusterHears,
        [in] neurals.ClusterWeights,
        [in] neurals.ClusterSignals,
        [in] neurals.NeuronListeners,
        [in] ?neurals.ClusterSettings,
        [in] ?neurals.NeuronSteered,
        [out] neurals.NeuronTraces,
        [out] neurals.NeuronOwed,
        [none] neurals.Cluster,
        [none] !neurals.ClusterRests
    );
    zox_system(
        neuron_learn_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] ?neurals.NeuronRate,
        [in] neurals.NeuronTraces,
        [in] ?neurals.NeuronSteered,
        [out] neurals.NeuronLinks,
        [none] neurals.Neuron
    );
    zox_system(
        cluster_learn_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] ?neurals.ThinkRate,
        [in] ?neurals.NeuronRate,
        [in] neurals.NeuronTraces,
        [in] ?neurals.NeuronSteered,
        [out] neurals.ClusterWeights,
        [none] neurals.Cluster
    );
    zox_system(
        brain_reward_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [out] neurals.BrainReward,
        [out] neurals.BrainUsual,
        [out] neurals.BrainRewarded,
        [none] neurals.Brain
    );
    zox_system(
        brain_act_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] neurals.NeuronLinks,
        [in] core.Rate,
        [in] timing.ClockDelta,
        [in] neurals.BrainCurious,
        [out] core.Seed,
        [out] neurals.BrainLuck,
        [out] neurals.BrainChances,
        [out] neurals.BrainAction,
        [out] ?neurals.NeuronOwed,
        [none] neurals.Brain
    );
    // of tags that follow each other the second's system comes first (doc/engine/states.md#timing)
    // those with a rate of their own keep all their links
    zox_system(
        neuron_prune_system,
        zoxp_update,
        [in] neurals.NeuronTraces,
        [in] neurals.NeuronListeners,
        [in] neurals.NeuronLinks,
        [none] neurals.NeuronPrunes,
        [none] !neurals.NeuronRate
    );
    zox_system(
        cluster_prune_system,
        zoxp_update,
        [in] neurals.NeuronTraces,
        [in] neurals.ClusterEnds,
        [in] neurals.ClusterHears,
        [in] neurals.ClusterWeights,
        [in] neurals.ClusterOutside,
        [none] neurals.NeuronPrunes,
        [none] !neurals.NeuronRate
    );
    zox_system(
        brain_prune_system,
        zoxp_update,
        [none] neurals.BrainPrunes
    );
    zox_system(
        brain_progress_system,
        zoxp_update,
        [in] ?neurals.PaceBeat(up neurals.NeuronPace),
        [in] neurals.GrowthWait,
        [in] timing.ClockDelta,
        [in] neurals.BrainUsual,
        [out] neurals.BrainProgress,
        [none] neurals.BrainRoom
    );
    zox_system_1(
        brain_grow_system,
        zoxp_spawn,
        [in] neurals.BrainRoom,
        [in] neurals.NeuronLinks,
        [out] core.Seed,
        [none] neurals.BrainGrows
    );
}
