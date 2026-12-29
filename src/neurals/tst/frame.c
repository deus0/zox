// a frame of every brain there is, a sixtieth of a second, on this thread and at once
static void neural_frame(ecs* world) {
    const ordered_children paces = zox_get_ordered_children(world, zox_id(NeuronPace));
    for (int i = paces_held; zox_getv(paces.value[paces.length - 1], ClockDelta) != 1 / 60.0f && i < paces.length; i++) {
        zox_setm(paces.value[i], ClockDelta, 1 / 60.0f);
    }
    const entity systems[] = {
        zox_id(pace_beat_system), zox_id(brain_settle_system), zox_id(neuron_keep_system), zox_id(neuron_listeners_system), zox_id(neuron_steer_system), zox_id(cluster_call_system), zox_id(brain_attend_system),
        zox_id(cluster_rest_system), zox_id(neuron_think_system), zox_id(cluster_think_system), zox_id(neuron_credit_system), zox_id(cluster_credit_system),
        zox_id(neuron_learn_system), zox_id(cluster_learn_system), zox_id(brain_reward_system),
        zox_id(brain_act_system), zox_id(brain_step_system),
    };
    for (int i = 0; i < (int) (sizeof(systems) / sizeof(systems[0])); i++) {
        zox_run(world, systems[i]);
    }
    ecs_run_count++;
}
