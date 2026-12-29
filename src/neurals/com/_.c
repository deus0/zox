#include "storage.c"
#include "neurons.c"
#include "clusters.c"
#include "learning.c"
#include "steering.c"
#include "attention.c"
#include "growth.c"
#include "pace.c"
#include "script.c"
#include "pendulum.c"

zox_tag(Brain);
zox_tag(Neuron);
zox_tag(Cluster);
zox_tag(BrainLink);     // whose brain it is, from one to its brain

static void zox_components_neurals(ecs* world) {
    zoxd_tag(Brain);
    zoxd_tag(Neuron);
    zoxd_tag(Cluster);
    zoxd_nf_link(BrainLink);
    zox_components_neurons(world);
    zox_components_clusters(world);
    zox_components_learning(world);
    zox_components_steering(world);
    zox_components_attention(world);
    zox_components_growth(world);
    zox_components_pace(world);
    zox_components_brain_script(world);
    zox_components_pendulum(world);
}
