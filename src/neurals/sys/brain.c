#define brain_usual_step 0.05f     // how quickly it gets used to a reward

// what the game gave since it last thought, all of it as one reward, for its neurons to learn by the next time
void brain_reward_system(iter* it) {
    zox_sys_on_begin();
    const byte now = neural_now();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_out(BrainReward);
    zox_sys_out(BrainUsual);
    zox_sys_out(BrainRewarded);
    for (int i = 0; i < it->count; i++) {
        const float reward = BrainReward_[i].value;
        const float better = reward == 0 ? 0 : reward - BrainUsual_[i].value;
        BrainUsual_[i].value += better * brain_usual_step;
        BrainRewarded_[i].value[now] = better;
        BrainReward_[i].value = 0;
    }
    zox_sys_on_end();
} zoxd_system(brain_reward_system);

// it picks an output by what they said last frame, the louder the likelier. One output alone is a yes or no
//  - every frame by the same luck, a new draw [Rate] times a second: it keeps to an action, and drops it at once when the chances turn
//  - each output's owed by how far its chance is from what was picked
void brain_act_system(iter* it) {
    zox_sys_on_begin();
    const byte now = neural_now();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_turn(frames);
    zox_sys_in(NeuronLinks);
    zox_sys_in(Rate);
    zox_sys_in(ClockDelta);
    zox_sys_in(BrainCurious);
    zox_sys_out(Seed);
    zox_sys_out(BrainLuck);
    zox_sys_out(BrainChances);
    zox_sys_out(BrainAction);
    zox_sys_out(NeuronOwed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(NeuronLinks, links);
        zox_sys_o(BrainLuck, luck);
        zox_sys_o(BrainChances, chances);
        zox_sys_o(BrainAction, action);
        const int count = links->length;
        if (!count) {
            continue;
        }
        resize_BrainChances(chances, count == 1 ? 2 : count);
        chances->value[0] = 0;
        for (int j = 0; j < count; j++) {
            chances->value[chances->length - count + j] = neuron_signal(world, links->value[j].source, links->value[j].index);
        }
        neural_softmax(chances->value, chances->length);
        luck->left -= ClockDelta_[i].value * frames;
        if (luck->left <= 0) {
            uint seed = Seed_[i].value;
            luck->value = seed_next(&seed) / 4294967296.0f;
            luck->left = 1 / Rate_[i].value;
            Seed_[i].value = seed;
        }
        const float curious = BrainCurious_[i].value;
        float under = 0;
        int picked = 0;
        while (picked < chances->length - 1 && luck->value >= (under += chances->value[picked] * (1 - curious) + curious / chances->length)) {
            picked++;
        }
        action->value = picked;
        NeuronOwed* owed = NeuronOwed_ ? &NeuronOwed_[i] : NULL;
        for (int j = 0; owed && owed->length == count * 2 && j < count; j++) {
            const int output = chances->length - count + j;
            owed->value[now * count + j] = (picked == output) - chances->value[output];
        }
    }
    zox_sys_on_end();
} zoxd_system(brain_act_system);
