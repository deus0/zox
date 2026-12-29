// clusters that run only while they matter, for a brain with more than it can afford
//  - one that rests holds what it last said, those that hear it go on hearing that
zoxc_int(BrainAttention);       // how many of its clusters that call for it run at once, 0 all that do
zoxc_float(ClusterAttention);   // how much a cluster calls by itself, 0 to 1. One without it always runs, one at 0 waits to be steered
typedef struct {
    float value[2];             // how loud it calls, by the frame as a signal
    float waited;               // louder for each frame it rests though it calls, so each gets its turn
} ClusterCall;
zoxc_custom(ClusterCall);
zox_tag(ClusterRests);

static void zox_components_attention(ecs* world) {
    zoxd_int(BrainAttention);
    zoxd_float(ClusterAttention);
    zoxd(ClusterCall);
    zoxd_tag(ClusterRests);
}
