// the brain that steers an npc along its way (sys/steer.c): 8 senses, 4 between, 4 to pick from
#define steer_between 4
#define steer_patience 6         // seconds
#define steer_weights ((steer_senses + 1) * steer_between + (steer_senses + steer_between + 1) * 4)

// weights: each of those between, what it hears of the senses and its bias, then each it picks from, of the senses, of those
//  between, and its bias
entity spawn_steer_brain(ecs* world, entity npc, const float* weights) {
    const entity brain = spawn_brain(world, prefab_steer_brain);
    NeuronLinks picks = { 0 };
    entity hears[steer_senses + steer_between];
    for (int i = 0; i < steer_senses + steer_between + 4; i++) {
        const entity e = spawn_neuron(world, prefab_neuron, brain);
        const byte between = i >= steer_senses && i < steer_senses + steer_between;
        if (i < steer_senses) {
            zox_setv(e, NeuronSense, 0);
        } else {
            const int count = between ? steer_senses : steer_senses + steer_between;
            NeuronLinks links = { 0 };
            for (int j = 0; j < count; j++) {
                if (weights[j]) {
                    add_to_NeuronLinks(&links, (neuron_link) { hears[j], 0, weights[j] });
                }
            }
            zox_set_ptr(e, NeuronLinks, links);
            dispose_NeuronLinks(&links);
            zox_setv(e, NeuronBias, weights[count]);
            weights += count + 1;
        }
        if (between) {
            zox_setv(e, NeuronKind, neural_activation_tanh);
            zox_setv(e, NeuronHold, i == steer_senses ? 0.95f : 0);     // which side it went
        }
        if (i < steer_senses + steer_between) {
            hears[i] = e;
        } else {
            add_to_NeuronLinks(&picks, (neuron_link) { e, 0, 1 });
        }
    }
    zox_set_ptr(brain, NeuronLinks, picks);
    dispose_NeuronLinks(&picks);
    zox_set_parent_non_fragment(world, brain, npc);     // it goes with it
    zox_set_link(world, npc, SteerBrain, brain);
    zox_set(npc, WaySteered, { .patience = steer_patience });
    return brain;
}

// set by hand, then bettered over some 50,000 walks of npc_walks (each time a few changed at random, the best kept)
//  - heard: aside, ahead, near, left, front, right, speed, stuck, those between, then a bias
const float steer_by_hand[steer_weights] = {
    0.003f, 0.010f, 0.004f, 0.106f, 0.029f, -0.111f, -0.003f, 0.033f, -0.002f,    // between, held: the side it goes round
    -0.05f, 0.11f, 0.78f, -0.30f, -0.20f, 1.35f, 0.05f, 1.27f, 0.32f,    // between
    -0.88f, -0.09f, 0.23f, -0.55f, -0.32f, -1.03f, -0.19f, 0.13f, -0.70f,    // between
    -1.09f, -0.00f, 0.63f, 0.80f, 2.38f, 4.56f, 0.78f, -0.61f, -4.81f,    // between
    -0.52f, 0.61f, 0.60f, 0.22f, -4.77f, 0.60f, 0.34f, -1.00f, 0.69f, 1.84f, -1.22f, 1.99f, 3.00f,    // goes on
    -5.38f, 0.70f, 0.83f, -1.58f, -0.69f, 0.80f, -0.37f, 1.47f, -5.87f, 0.36f, 0.82f, 0.08f, 1.70f,    // left
    5.08f, -0.50f, -0.37f, 0.10f, 2.46f, -2.24f, 0.15f, 0.33f, 7.00f, 0.37f, 0.11f, -0.56f, 0.51f,    // right
    -0.51f, 0.70f, 0.25f, 1.59f, -2.10f, 1.11f, -1.35f, -7.57f, 0.15f, 0.17f, 0.75f, 5.89f, -4.14f,    // waits
};
