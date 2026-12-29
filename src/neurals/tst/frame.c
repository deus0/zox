// a frame of every brain there is, on this thread and at once
static void neural_frame(ecs* world) {
    const entity systems[] = {
        zox_id(neuron_hold_system), zox_id(neuron_listeners_system), zox_id(neuron_steer_system), zox_id(cluster_call_system), zox_id(brain_attend_system),
        zox_id(cluster_rest_system), zox_id(neuron_think_system), zox_id(cluster_think_system), zox_id(neuron_credit_system), zox_id(cluster_credit_system),
        zox_id(neuron_learn_system), zox_id(cluster_learn_system), zox_id(brain_reward_system),
        zox_id(brain_act_system), zox_id(brain_step_system),
    };
    for (int i = 0; i < (int) (sizeof(systems) / sizeof(systems[0])); i++) {
        zox_run(world, systems[i]);
    }
    ecs_run_count++;
}
