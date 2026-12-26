// a limbs node's settings, its pins' (com/_.c says what each is)
typedef struct {
    float3 count, length, width, from, spread, curve;
    byte3 pieces;
} LimbsLook;

// limbs grown from source, another limbs node's output (0: up from the floor's middle); its own output
entity block_graph_limbs(ecs* world, entity* last, entity source, const LimbsLook* look) {
    const entity e = block_graph_add(world, last, zox_id(ModelLimbsNode));
    const entity type = zox_id(Float3Value);
    spawn_node_input_named(world, e, zox_id(PinSource), "source", source, 0);
    spawn_node_model_input(world, e, zox_id(PinCount), "count", type, &look->count);
    spawn_node_model_input(world, e, zox_id(PinLimbLength), "length", type, &look->length);
    spawn_node_model_input(world, e, zox_id(PinLimbWidth), "width", type, &look->width);
    spawn_node_model_input(world, e, zox_id(PinLimbFrom), "from", type, &look->from);
    spawn_node_model_input(world, e, zox_id(PinLimbSpread), "spread", type, &look->spread);
    spawn_node_model_input(world, e, zox_id(PinLimbCurve), "curve", type, &look->curve);
    spawn_node_model_input(world, e, zox_id(PinLimbPieces), "pieces", zox_id(Byte3Value), &look->pieces);
    return spawn_node_output(world, e, zox_id(PinLimbs));
}

// a clump at each of source's limbs' ends: size its radius (a range) of the cube's side, rough its edge and height
void block_graph_clumps(ecs* world, entity* last, entity source, float3 size, float3 rough) {
    const entity e = block_graph_add(world, last, zox_id(ModelClumpsNode));
    spawn_node_input_named(world, e, zox_id(PinSource), "source", source, 0);
    spawn_node_model_input(world, e, zox_id(PinSize), "size", zox_id(Float3Value), &size);
    spawn_node_model_input(world, e, zox_id(PinRough), "rough", zox_id(Float3Value), &rough);
}

// the graph editor's create menu
static entity spawn_node_model_limbs_default(ecs* world) {
    entity e = 0;
    const LimbsLook look = { .count = { 1, 1 }, .length = { 0.5f, 0.6f }, .width = { 0.05f, 0.4f, 0.4f }, .pieces = { 4, 1 } };
    block_graph_limbs(world, &e, 0, &look);
    return e;
}

static entity spawn_node_model_clumps_default(ecs* world) {
    entity e = 0;
    block_graph_clumps(world, &e, 0, (float3) { 0.06f, 0.08f }, (float3) { 0.4f, 0.8f });
    return e;
}
