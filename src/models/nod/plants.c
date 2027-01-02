zox_tag(ModelTuftsNode);        // RubbleCount seeded stalks up to RubbleHeight (grass: build_vox_tufts)
zox_tag(ModelCreepersNode);     // vines on the back, or all it holds (ModelJoins): its "edges" where they cross its sides (gen/creepers.c)

static void block_draw_tufts(ModelDraw* d) {
    ecs* world = d->world;
    const byte height = zox_has(d->vox, RubbleHeight) ? zox_getv(d->vox, RubbleHeight) : 4;
    const uint count = zox_has(d->vox, RubbleCount) ? zox_getv(d->vox, RubbleCount) : 200;
    build_vox_tufts(d->voxels, d->depth, d->range, height, count, (uint) zox_getv(d->vox, Seed));
}

static void block_draw_creepers(ModelDraw* d) {
    ecs* world = d->world;
    const ModelJoins alone = { .side = 4 };
    const int* edges = stack_input(d->s, zox_id(PinA), zox_id(IntValue));
    const ModelJoins* joins = zox_has(d->vox, ModelJoins) ? zox_get(d->vox, ModelJoins) : &alone;
    build_vox_creepers(d->voxels, d->depth, d->range, edges ? *edges : 0, joins, &d->random);
}
