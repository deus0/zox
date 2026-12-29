// a brain that grows: when it stops getting better it's given a neuron, when it gets better its neurons let go of links that do nothing
zoxc_int(BrainRoom);            // the most neurons it may have, those in clusters too. With it the brain grows
zoxc_float(GrowthWait);         // seconds from one look at how it does to the next, long enough for some rewards
typedef struct {
    float left;                 // seconds till then
    float before;               // the reward it was used to at the last look
} BrainProgress;
zoxc_custom(BrainProgress);
zox_tag(BrainGrows);            // a neuron to be made
zox_tag(BrainPrunes);           // links to be let go
zox_tag(NeuronPrunes);          // one of its own
zox_tag(NeuronGrown);           // made so, and gone again once none hears it

static void zox_components_growth(ecs* world) {
    zoxd_int(BrainRoom);
    zoxd_float(GrowthWait);
    zoxd(BrainProgress);
    zoxd_tag(BrainGrows);
    zoxd_tag(BrainPrunes);
    zoxd_tag(NeuronPrunes);
    zoxd_tag(NeuronGrown);
}
