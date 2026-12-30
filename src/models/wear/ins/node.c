// what a wear node makes: how much of the chest (from its bottom up), of the hips, of the arms and of the legs it covers (from their
//  top down; 0 none, 1 all), how far out it stands (blueprint voxels, 0 its colour on the skin alone), how straight it falls from
//  what sticks out over it (0 follows every curve, 1 straight down), joined 1: round both legs at once, open under (tails)
typedef struct {
    float chest, hips, arms, legs;
    float loose, fall;
    byte joined;
} WearLook;

entity spawn_node_model_wear(ecs* world, byte voxel, WearLook look) {
    const entity e = spawn_node_model(world, prefab_node_model, zox_id(ModelWearNode));
    const entity number = zox_id(FloatValue);
    spawn_node_model_input_byte(world, e, zox_id(PinA), "voxel", voxel);
    spawn_node_model_input(world, e, zox_id(PinWearChest), "chest", number, &look.chest);
    spawn_node_model_input(world, e, zox_id(PinWearHips), "hips", number, &look.hips);
    spawn_node_model_input(world, e, zox_id(PinWearArms), "arms", number, &look.arms);
    spawn_node_model_input(world, e, zox_id(PinWearLegs), "legs", number, &look.legs);
    spawn_node_model_input(world, e, zox_id(PinWearLoose), "loose", number, &look.loose);
    spawn_node_model_input(world, e, zox_id(PinWearFall), "fall", number, &look.fall);
    spawn_node_model_input_byte(world, e, zox_id(PinWearJoined), "joined", look.joined);
    return e;
}

static entity spawn_node_model_wear_default(ecs* world) {
    return spawn_node_model_wear(world, 1, (WearLook) { .chest = 1, .hips = 0.5f, .arms = 0.5f, .loose = 1, .fall = 0.5f });
}

// a box from and to so far across, up and along a part (0 its low side, 1 its high one, past either too), a voxel at least; both of
//  an arm's or leg's together. shape: its output, for a node after it (spawn_node_model_part_mark)
entity spawn_node_model_part(ecs* world, byte part, float3 from, float3 to, entity* shape) {
    const entity e = spawn_node_model(world, prefab_node_model, zox_id(ModelPartNode));
    spawn_node_model_input_byte(world, e, zox_id(PinWearPart), "part", part);
    spawn_node_model_input(world, e, zox_id(PinWearFrom), "from", zox_id(Float3Value), &from);
    spawn_node_model_input(world, e, zox_id(PinWearTo), "to", zox_id(Float3Value), &to);
    const entity output = spawn_node_output(world, e, zox_id(PinShape));
    if (shape) {
        *shape = output;
    }
    return e;
}

static entity spawn_node_model_part_default(ecs* world) {
    return spawn_node_model_part(world, wear_chest, float3_zero, float3_one, NULL);
}

// what's in a part node's box painted voxel, 0 cut out
entity spawn_node_model_part_mark(ecs* world, entity shape, byte voxel) {
    const entity e = spawn_node_model(world, prefab_node_model, voxel ? zox_id(ModelPaintNode) : zox_id(ModelBoxNode));
    spawn_node_model_input_byte(world, e, zox_id(PinA), "voxel", voxel);
    zox_setv(e, NodeDepth, nodegraph_max_depth);
    spawn_node_input(world, e, zox_id(PinShape), shape, 0);
    return e;
}
