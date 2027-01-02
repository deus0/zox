// what a wear node makes: how much of the chest (from its bottom up), of the hips, of the arms and of the legs it covers (from their
//  top down; 0 none, 1 all), how far out it stands (blueprint voxels, 0 its colour on the skin alone), how wide it still is under
//  what sticks out over it (fall: 0 cut in to every curve, 1 one width all the way down), how little it bends (stiff: 0 linen, 1 felt),
//  how much further out it's cut at its bottom than it would hang (flare: blueprint voxels, a full skirt),
//  how far its folds stand out where it gathers (blueprint voxels: elbows, knees, over a shoe, under the arms; 0 none), the voxel under
//  them (shade: its cloth's colour darker, 0 the same), joined 1: round both legs at once, open under (tails), how it's woven (weave: twill,
//  knit or rib, 0 plain) and the voxel its threads show in
typedef struct {
    float chest, hips, arms, legs;
    float loose, fall, stiff, folds, flare;
    byte shade, joined, weave, thread;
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
    spawn_node_model_input(world, e, zox_id(PinWearStiff), "stiff", number, &look.stiff);
    spawn_node_model_input(world, e, zox_id(PinWearFolds), "folds", number, &look.folds);
    spawn_node_model_input(world, e, zox_id(PinWearFlare), "flare", number, &look.flare);
    spawn_node_model_input_byte(world, e, zox_id(PinWearShade), "shade", look.shade);
    spawn_node_model_input_byte(world, e, zox_id(PinWearJoined), "joined", look.joined);
    spawn_node_model_input_byte(world, e, zox_id(PinWearWeave), "weave", look.weave);
    spawn_node_model_input_byte(world, e, zox_id(PinWearThread), "thread", look.thread);
    return e;
}

static entity spawn_node_model_wear_default(ecs* world) {
    return spawn_node_model_wear(world, 1, (WearLook) { .chest = 1, .hips = 0.5f, .arms = 0.5f, .loose = 1, .fall = 0.5f });
}

// the cloth in a box painted voxel, 0 cut out: from and to so far across, up and along a part of the body (0 its low side, 1 its high
//  one, past either too), both of an arm's or leg's together, a voxel at least
//  - taper: how much narrower it is at its bottom than at its top, 1 a v down to a point; under 0 the other way up
//  - fill 1: cloth where there's none too, the part's (a collar)
entity spawn_node_model_part(ecs* world, byte part, byte voxel, float3 from, float3 to, float taper, byte fill) {
    const entity e = spawn_node_model(world, prefab_node_model, zox_id(ModelPartNode));
    spawn_node_model_input_byte(world, e, zox_id(PinA), "voxel", voxel);
    spawn_node_model_input_byte(world, e, zox_id(PinWearPart), "of", part);
    spawn_node_model_input(world, e, zox_id(PinWearFrom), "from", zox_id(Float3Value), &from);
    spawn_node_model_input(world, e, zox_id(PinWearTo), "to", zox_id(Float3Value), &to);
    spawn_node_model_input(world, e, zox_id(PinWearTaper), "taper", zox_id(FloatValue), &taper);
    spawn_node_model_input_byte(world, e, zox_id(PinWearFill), "fill", fill);
    return e;
}

static entity spawn_node_model_part_default(ecs* world) {
    return spawn_node_model_part(world, wear_chest, 1, (float3) { 0.45f, 0, 0.5f }, (float3) { 0.55f, 1, 2 }, 0, 0);
}

// where the cloth ends on a part painted voxel, 0 cut off, tall blueprint voxels of it: each arm or leg at its own end, the chest and
//  hips at the trunk's. high 0: its low end (a hem, a cuff), 1: its high one (a waistband). hold 1: it's tight on the body there, the
//  wear node before it hung with that end held. stitch: the voxel of a row of stitches beside it, 0 none
entity spawn_node_model_edge(ecs* world, byte part, byte voxel, byte high, float tall, byte hold, byte stitch) {
    const entity e = spawn_node_model(world, prefab_node_model, zox_id(ModelEdgeNode));
    spawn_node_model_input_byte(world, e, zox_id(PinA), "voxel", voxel);
    spawn_node_model_input_byte(world, e, zox_id(PinWearPart), "of", part);
    spawn_node_model_input_byte(world, e, zox_id(PinWearEnd), "end", high);
    spawn_node_model_input(world, e, zox_id(PinWearTall), "tall", zox_id(FloatValue), &tall);
    spawn_node_model_input_byte(world, e, zox_id(PinWearHold), "hold", hold);
    spawn_node_model_input_byte(world, e, zox_id(PinWearStitch), "stitch", stitch);
    return e;
}

static entity spawn_node_model_edge_default(ecs* world) {
    return spawn_node_model_edge(world, wear_arm, 1, 0, 1, 0, 0);
}

// what of the cloth is under the hips hangs loose there in so many pieces side by side round them, each a chain of so many bones: it swings as
//  its wearer goes and the legs push it. 2 a coat's tails, 8 a skirt. After what cuts it
entity spawn_node_model_hang(ecs* world, byte pieces, byte bones) {
    const entity e = spawn_node_model(world, prefab_node_model, zox_id(ModelHangNode));
    spawn_node_model_input_byte(world, e, zox_id(PinWearPieces), "pieces", pieces);
    spawn_node_model_input_byte(world, e, zox_id(PinWearBones), "bones", bones);
    return e;
}

static entity spawn_node_model_hang_default(ecs* world) {
    return spawn_node_model_hang(world, 2, 3);
}
