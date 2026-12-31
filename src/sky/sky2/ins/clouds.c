#define clouds2_looks_most 16

// a 2D realm's clouds, as its game has them
typedef struct {
    int count;
    byte looks;                 // pictures drawn, one a seed
    float nearest, furthest;    // units behind the ground
    float low, high;            // units up
    float field;                // its CloudField: past the widest view at the furthest
    float pixel;                // a pixel's units, at the ground
    float view;                 // from the camera to the ground
} Clouds2;

// clouds of graph's pictures far behind a 2D world, by its realm's seed and colours: children of the realm, as 3D's (they go with it)
//  - the further back one is the smaller and slower the view makes it: it's drawn bigger, so its pixels stay as big
void spawn_clouds2(ecs* world, entity realm, entity graph, const Clouds2* clouds) {
    if (!graph || !clouds->looks || clouds->looks > clouds2_looks_most || zox_has(realm, CloudCentre)) {
        return;
    }
    const lint seed = zox_getv(realm, Seed);
    entity pictures[clouds2_looks_most];
    for (int i = 0; i < clouds->looks; i++) {
        pictures[i] = spawn_texture_frame(world, realm, graph, seed_of(seed, "cloud", i), 0, 0);
        zox_set_parent(world, pictures[i], realm);
    }
    const float pixels = zox_has(graph, TextureSize) ? zox_getv(graph, TextureSize).x : 16;
    for (int i = 0; i < clouds->count; i++) {
        const uint roll = (uint) seed_of(seed, "clouds", i);
        const float back = clouds->nearest + (clouds->furthest - clouds->nearest) * i / int_max(clouds->count - 1, 1);
        const float across = 2 * (i * 0.618034f - floorf(i * 0.618034f)) - 1;     // spread out, never in step
        zox_instance(prefab_cloud2);
        zox_setv(e, Position2, ((float2) { across * clouds->field, seed_rangef(roll, clouds->low, clouds->high) }));
        zox_setv(e, Scale1, pixels * clouds->pixel * (clouds->view + back) / clouds->view);
        zox_setv(e, FlipX, (roll >> 8) & 1);
        zox_setv(e, PictureDepth, -back);
        zox_link(world, e, MeshTextureLink, pictures[roll % clouds->looks]);
        zox_set_parent(world, e, realm);
    }
    zox_setv(realm, CloudField, clouds->field);
    zox_setv(realm, CloudCentre, float3_zero);
}
