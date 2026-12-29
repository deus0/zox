#include "frame.c"
#include "neurons.c"
#include "clusters.c"
#include "workers.c"
#include "tasks.c"
#include "credit.c"
#include "rewards.c"
#include "steering.c"
#include "growth.c"
#include "text.c"
#include "hold.c"
#include "paces.c"
#include "frames.c"
#include "pendulum.c"

static byte neural_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tsts_neurals(void) {
    zox_tst_add("neuron_flow", neural_ready, neuron_flow_check, 10);
    zox_tst_add("neuron_edits", neural_ready, neuron_edits_check, 10);
    zox_tst_add("neuron_maths", neural_ready, neuron_maths_check, 10);
    zox_tst_set_manual("neuron_maths");
    zox_tst_add("cluster_batch", neural_ready, cluster_batch_check, 10);
    zox_tst_set_manual("cluster_batch");
    zox_tst_add("cluster_edits", neural_ready, cluster_edits_check, 10);
    zox_tst_set_manual("cluster_edits");
    zox_tst_add("cluster_kinds", neural_ready, cluster_kinds_check, 10);
    zox_tst_set_manual("cluster_kinds");
    zox_tst_add("neural_nudged", neural_ready, neural_nudged_check, 30);
    zox_tst_set_manual("neural_nudged");
    zox_tst_add("neuron_steered", neural_ready, neuron_steered_check, 10);
    zox_tst_set_manual("neuron_steered");
    zox_tst_add("cluster_attention", neural_ready, cluster_attention_check, 10);
    zox_tst_set_manual("cluster_attention");
    zox_tst_add("brain_grows", neural_ready, brain_grows_check, 120);
    zox_tst_set_manual("brain_grows");
    zox_tst_add("brain_prunes", neural_ready, brain_prunes_check, 10);
    zox_tst_set_manual("brain_prunes");
    zox_tst_add("brain_genome", neural_ready, brain_genome_check, 10);
    zox_tst_set_manual("brain_genome");
    zox_tst_add("brain_text", neural_ready, brain_text_check, 10);
    zox_tst_add("brain_held", neural_ready, brain_held_check, 10);
    zox_tst_set_manual("brain_held");
    zox_tst_add("brain_paces", neural_ready, brain_paces_check, 10);
    zox_tst_set_manual("brain_paces");
    zox_tst_add("neural_reflex", neural_ready, neural_reflex_check, 10);
    zox_tst_set_manual("neural_reflex");
    zox_tst_add("neural_late_reward", neural_ready, neural_late_reward_check, 10);
    zox_tst_set_manual("neural_late_reward");
    zox_tst_add("neural_turns", neural_ready, neural_turns_check, 10);
    zox_tst_set_manual("neural_turns");
    zox_tst_add("neural_learns_choice", neural_ready, neural_learns_choice_check, 60);
    zox_tst_set_manual("neural_learns_choice");
    zox_tst_add("neural_learns_memory", neural_ready, neural_learns_memory_check, 60);
    zox_tst_set_manual("neural_learns_memory");
    zox_tst_add("neural_learns_xor", neural_ready, neural_learns_xor_check, 300);
    zox_tst_set_manual("neural_learns_xor");
    zox_tst_add("neural_pendulum", neural_ready, neural_pendulum_check, 600);
    zox_tst_set_manual("neural_pendulum");
    zox_tst_add("neural_learns_rates", neural_ready, neural_learns_rates_check, 300);
    zox_tst_set_manual("neural_learns_rates");
    zox_tst_add("neuron_workers", neuron_workers_ready, neuron_workers_check, 10);
    zox_tst_set_fixture("neuron_workers", neuron_workers_fixture);
    zox_tst_add("neural_edit_costs", neural_ready, neural_edit_costs_check, 60);
    zox_tst_set_manual("neural_edit_costs");
    zox_tst_set_perf("neural_edit_costs");
    zox_tst_add("neural_frames", neural_frames_ready, neural_frames_check, 120);
    zox_tst_set_fixture("neural_frames", neural_frames_fixture);
    zox_tst_set_perf("neural_frames");
    zox_tst_set_manual("neural_frames");
}
