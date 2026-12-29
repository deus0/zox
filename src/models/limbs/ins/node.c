// a limbs node's settings, a pin each (com/_.c says what each is): a range is picked in once a model, its vary up to that
//  much more or less a limb
typedef struct {
    float2 count, length, from, spread;
    float count_vary, length_vary, spread_vary;
    float radius, tip, flare, shorter, rise, wander, bark;
    float ring;
    byte pieces, bones;
} LimbsLook;

// limbs grown from source, another limbs node's output (0: up from the floor's middle); its own output
entity block_graph_limbs(ecs* world, entity* last, entity source, const LimbsLook* look) {
    const entity e = block_graph_add(world, last, zox_id(ModelLimbsNode));
    const entity range = zox_id(Float2Value), number = zox_id(FloatValue);
    spawn_node_input_named(world, e, zox_id(PinSource), "source", source, 0);
    spawn_node_model_input(world, e, zox_id(PinCount), "count", range, &look->count);
    spawn_node_model_input(world, e, zox_id(PinCountVary), "count vary", number, &look->count_vary);
    spawn_node_model_input(world, e, zox_id(PinLength), "length", range, &look->length);
    spawn_node_model_input(world, e, zox_id(PinLengthVary), "length vary", number, &look->length_vary);
    spawn_node_model_input(world, e, zox_id(PinShorter), "shorter", number, &look->shorter);
    spawn_node_model_input(world, e, zox_id(PinLimbRadius), "radius", number, &look->radius);
    spawn_node_model_input(world, e, zox_id(PinLimbTip), "tip", number, &look->tip);
    spawn_node_model_input(world, e, zox_id(PinLimbFlare), "flare", number, &look->flare);
    spawn_node_model_input(world, e, zox_id(PinLimbFrom), "from", range, &look->from);
    spawn_node_model_input(world, e, zox_id(PinSpread), "spread", range, &look->spread);
    spawn_node_model_input(world, e, zox_id(PinSpreadVary), "spread vary", number, &look->spread_vary);
    spawn_node_model_input(world, e, zox_id(PinLimbRise), "rise", number, &look->rise);
    spawn_node_model_input(world, e, zox_id(PinLimbWander), "wander", number, &look->wander);
    spawn_node_model_input(world, e, zox_id(PinLimbBark), "bark", number, &look->bark);
    spawn_node_model_input(world, e, zox_id(PinLimbRing), "ring", number, &look->ring);
    spawn_node_model_input_byte(world, e, zox_id(PinLimbPieces), "pieces", look->pieces);
    spawn_node_model_input_byte(world, e, zox_id(PinLimbBones), "bones", look->bones);
    return spawn_node_output(world, e, zox_id(PinLimbs));
}

// a clump at each of source's limbs' ends: size its radius (a range) of the cube's side, rough its edge, height of its width
void block_graph_clumps(ecs* world, entity* last, entity source, float2 size, float rough, float height) {
    const entity e = block_graph_add(world, last, zox_id(ModelClumpsNode));
    spawn_node_input_named(world, e, zox_id(PinSource), "source", source, 0);
    spawn_node_model_input(world, e, zox_id(PinSize), "size", zox_id(Float2Value), &size);
    spawn_node_model_input(world, e, zox_id(PinRough), "rough", zox_id(FloatValue), &rough);
    spawn_node_model_input(world, e, zox_id(PinClumpHeight), "height", zox_id(FloatValue), &height);
}

// a bell in the middle of the cube: its radius (a range) of the cube's side, its height and skirt of that, its rim's
//  radius of it (0: closed, a ball), how many lobes (a range), how deep (rough), how thick its wall is; its output, as a limbs node's: from its middle up to its top
typedef struct {
    float2 size, lobes;
    float height, skirt, rim, rough, wall;
} BellLook;

entity block_graph_bell(ecs* world, entity* last, const BellLook* look) {
    const entity e = block_graph_add(world, last, zox_id(ModelBellNode));
    const entity range = zox_id(Float2Value), number = zox_id(FloatValue);
    spawn_node_model_input(world, e, zox_id(PinSize), "size", range, &look->size);
    spawn_node_model_input(world, e, zox_id(PinCount), "lobes", range, &look->lobes);
    spawn_node_model_input(world, e, zox_id(PinClumpHeight), "height", number, &look->height);
    spawn_node_model_input(world, e, zox_id(PinBellSkirt), "skirt", number, &look->skirt);
    spawn_node_model_input(world, e, zox_id(PinLimbTip), "rim", number, &look->rim);
    spawn_node_model_input(world, e, zox_id(PinRough), "rough", number, &look->rough);
    spawn_node_model_input(world, e, zox_id(PinBellWall), "wall", number, &look->wall);
    return spawn_node_output(world, e, zox_id(PinLimbs));
}

// the graph editor's create menu
static entity spawn_node_model_limbs_default(ecs* world) {
    entity e = 0;
    const LimbsLook look = { .count = { 1, 1 }, .length = { 0.5f, 0.6f }, .radius = 0.05f, .tip = 0.4f, .flare = 0.4f,
        .pieces = 4, .bones = 4 };
    block_graph_limbs(world, &e, 0, &look);
    return e;
}

static entity spawn_node_model_clumps_default(ecs* world) {
    entity e = 0;
    block_graph_clumps(world, &e, 0, (float2) { 0.06f, 0.08f }, 0.4f, 0.8f);
    return e;
}

static entity spawn_node_model_bell_default(ecs* world) {
    entity e = 0;
    const BellLook look = { .size = { 0.25f, 0.3f }, .lobes = { 6, 9 }, .height = 0.8f, .skirt = 0.5f, .rim = 0.8f, .rough = 0.12f, .wall = 1.5f };
    block_graph_bell(world, &e, &look);
    return e;
}
