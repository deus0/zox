// a wear node's step begun: a worker's (sys/worker.c), its run waits. With no body listed it's made round the average one
static byte model_wear_start(ecs* world, entity model) {
    if (!zox_has(model, CombineList)) {
        zox_add(model, WearAverage);
    }
    if (!zox_has(model, BoneNode)) {
        zox_setv(model, BoneNode, 0);
    }
    zox_add(model, GenerateWear);
    return 1;
}

// a part node: its box, in its model's own voxels, out of its "shape" output
static void model_part_step(ecs* world, const StackRun* s, entity model) {
    const entity output = find_node_pin(world, s->step->node, zox_id(NodeOutput), zox_id(PinShape));
    wear_body body;
    if (!output || !zox_has(model, ModelRunShapes) || !wear_body_read(world, model, &body)) {
        return;
    }
    const byte part = model_byte_input(s, zox_id(PinWearPart));
    const float3* from = stack_input(s, zox_id(PinWearFrom), zox_id(Float3Value));
    const float3* to = stack_input(s, zox_id(PinWearTo), zox_id(Float3Value));
    int3 low = int3_single(wear_no_end), high = int3_zero;
    for (int i = 0; i < body.count; i++) {
        if (wear_part(body.slots[i]) == part && zox_valid(body.voxes[i])) {
            const int3 size = combine_entry_size(world, body.voxes[i], body.depths[i], body.heights[i]);
            low = int3_min_each(low, body.at[i]);
            high = int3_max_each(high, int3_add(body.at[i], size));
        }
    }
    ModelRunShape shape = { .pin = output, .own = 1 };     // (nothing with no such part)
    const int length = octree_size(zox_getv(model, NodeDepth));
    for (byte a = 0; a < 3 && from && to && low.x < high.x; a++) {
        const int start = (&low.x)[a], size = (&high.x)[a] - start;
        const int first = int_clamp(start + (int) lroundf((&from->x)[a] * size), 0, length - 1);
        const int end = int_clamp(start + (int) lroundf((&to->x)[a] * size), first + 1, length);
        (&shape.position.x)[a] = first;
        (&shape.size.x)[a] = end - first;
    }
    add_to_ModelRunShapes(zox_getm(model, ModelRunShapes), shape);
}

// a cloth in the shape of another: the parts it was made round too, and each voxel's
static void wear_shape_copy(ecs* world, entity model, entity shape) {
    wear_body body;
    if (zox_has(shape, BoneNode) && wear_body_read(world, shape, &body)) {
        zox_set_ptr(model, BoneNode, *zox_get(shape, BoneNode));
        wear_body_write(world, model, &body);
    }
}
