#define cluster_call_least 0.05f    // quieter than this it rests, whoever else does
#define cluster_call_wait 0.01f     // louder each frame it waits
#define cluster_call_awake 0.1f     // louder while it runs, so two alike don't take turns each frame

// each cluster's call: its own attention and what steers it, and how long it has waited
void cluster_call_system(iter* it) {
    zox_sys_on_begin();
    const byte now = neural_now();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_in(ClusterAttention);
    zox_sys_in(NeuronSteered);
    zox_sys_out(ClusterCall);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!ClusterCall_) {
            zox_set(e, ClusterCall, { { 0 } });
            continue;
        }
        zox_sys_o(ClusterCall, call);
        const NeuronSteered* by = NeuronSteered_ ? &NeuronSteered_[i] : NULL;
        const float loud = clampf(ClusterAttention_[i].value + neuron_steered(by, neuron_steer_attention) +
            neuron_steered(by, neuron_steer_activity), 0, 1);
        const byte rests = zox_has(e, ClusterRests);
        call->waited = rests && loud >= cluster_call_least ? call->waited + cluster_call_wait * frames : 0;
        call->value[now] = loud < cluster_call_least ? 0 : loud + call->waited + (rests ? 0 : cluster_call_awake);
    }
    zox_sys_on_end();
} zoxd_system(cluster_call_system);

// the loudest run, as many as the brain can attend to, the others rest
void brain_attend_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_in(BrainAttention);
    for (int i = 0; i < it->count; i++) {
        const int most = BrainAttention_[i].value ? BrainAttention_[i].value : INT_MAX;
        const ordered_children all = zox_get_ordered_children(world, it->entities[i]);
        for (int j = 0; j < all.length; j++) {
            const float loud = cluster_called(world, all.value[j]);
            if (loud < 0) {
                continue;
            }
            int louder = 0;
            for (int k = 0; k < all.length && louder < most; k++) {
                const float other = cluster_called(world, all.value[k]);
                louder += other > loud || (other == loud && k < j);
            }
            const byte rests = !loud || louder >= most;
            if (rests && !zox_has(all.value[j], ClusterRests)) {
                zox_add(all.value[j], ClusterRests);
            } else if (!rests && zox_has(all.value[j], ClusterRests)) {
                zox_remove(all.value[j], ClusterRests);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(brain_attend_system);

// one that rests says what it last said, owes nothing, and forgets as the others do
void cluster_rest_system(iter* it) {
    zox_sys_on_begin();
    const byte now = neural_now();
    const byte last = neural_last();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_out(ClusterSignals);
    zox_sys_out(NeuronTraces);
    zox_sys_out(NeuronOwed);
    neural_teacher teacher = { 0 };
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(ClusterSignals, signals);
        const int side = signals->length / 2;
        memcpy(signals->value + now * side, signals->value + last * side, side * sizeof(float));
        neural_find_teacher(world, it->entities[i], &teacher);
        if (!teacher.learns || !NeuronTraces_ || !NeuronOwed_) {
            continue;
        }
        zox_sys_o(NeuronTraces, traces);
        zox_sys_o(NeuronOwed, owed);
        const float left = neural_left(teacher.fade, frames);
        const int heard = owed->length / 2;
        memset(owed->value + now * heard, 0, heard * sizeof(float));
        for (int j = 0; j < traces->length; j++) {
            traces->value[j] *= left;
        }
    }
    zox_sys_on_end();
} zoxd_system(cluster_rest_system);
