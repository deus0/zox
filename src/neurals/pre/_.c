#include "neuron.c"
#include "cluster.c"
#include "pace.c"

void zox_prefabs_neurals(ecs* world) {
    prefab_brain = spawn_prefab_brain(world);
    prefab_neuron = spawn_prefab_neuron(world);
    prefab_cluster = spawn_prefab_cluster(world);
    spawn_neural_paces(world);
}
