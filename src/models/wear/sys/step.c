// the steps that are a worker's (sys/worker.c): cloth on a body, and the marks on it
static inline byte wear_node(ecs* world, entity node) {
    return zox_has(node, ModelWearNode) || zox_has(node, ModelPartNode) || zox_has(node, ModelEdgeNode) || zox_has(node, ModelHangNode);
}

// one begun: its run waits. With no body listed it's made round the average one
static byte model_wear_start(ecs* world, entity model) {
    if (!zox_has(model, CombineList)) {
        zox_add(model, WearAverage);
    }
    if (!zox_has(model, BoneNode)) {
        zox_setv(model, BoneNode, 0);
    }
    if (!zox_has(model, WearHangs)) {
        zox_add(model, WearHangs);
    }
    zox_add(model, GenerateWear);
    return 1;
}

// a cloth in the shape of another: the parts it was made round too, and each voxel's
static void wear_shape_copy(ecs* world, entity model, entity shape) {
    wear_body body;
    if (zox_has(shape, BoneNode) && zox_has(shape, WearHangs) && wear_body_read(world, shape, &body)) {
        zox_set_ptr(model, BoneNode, *zox_get(shape, BoneNode));
        wear_body_write(world, model, &body);
        zox_set_ptr(model, WearHangs, *zox_get(shape, WearHangs));
    }
}
