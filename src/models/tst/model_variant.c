// tst: model_variant, which of a group's models a number picks (get_model_variant): the same whatever order the group is in
//  - its models change order as they finish generating: here one's moved to another table, then the rest
//  - every one is picked by some
//  - run: bash bsh/tst.sh model_variant
#define zox_tst_variant_models 5
#define zox_tst_variant_picks 100

static byte zox_tst_model_variant_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_model_variant_check(ecs* world) {
    const entity group = zox_new();
    zox_add(group, ModelGroup);
    entity models[zox_tst_variant_models], picks[zox_tst_variant_picks];
    int picked[zox_tst_variant_models] = { 0 };
    for (int i = 0; i < zox_tst_variant_models; i++) {
        models[i] = zox_new();
        zox_add(models[i], Model);
        zox_setv(models[i], Seed, 100 + i);
        zox_set_parent(world, models[i], group);
    }
    for (int i = 0; i < zox_tst_variant_picks; i++) {
        picks[i] = get_model_variant(world, group, position_seed(0, (int3) { i % 10, 3, i / 10 }));
        for (int j = 0; j < zox_tst_variant_models; j++) {
            picked[j] += picks[i] == models[j];
        }
    }
    for (int j = 0; j < zox_tst_variant_models; j++) {
        zox_tst_check(picked[j] > 5, "model [%i] of [%i] is picked [%i] times of [%i]", j, zox_tst_variant_models, picked[j], zox_tst_variant_picks);
    }
    for (int j = 0; j < zox_tst_variant_models; j++) {
        zox_add(models[j], Invisible);      // to another table
        int other = 0;
        for (int i = 0; i < zox_tst_variant_picks; i++) {
            other += picks[i] != get_model_variant(world, group, position_seed(0, (int3) { i % 10, 3, i / 10 }));
        }
        zox_tst_check(!other, "[%i] models moved, [%i] picks of [%i] changed", j + 1, other, zox_tst_variant_picks);
    }
    zox_delete(group);
}
