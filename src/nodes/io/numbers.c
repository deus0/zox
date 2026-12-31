// The lines of the number nodes (fun/numbers.c): add wide a=arm b=0.2, and an input after it reads it by its name: bevel=wide
#define node_line_makes(type) { "name", &zox_id(PinOut), .value = "", .flags = node_line_output, .carries = &zox_id(type) }
#define node_line_needs(name, role) { name, &zox_id(role), tool_float, NULL, node_line_needed }
#define node_line_or(name, role, value) { name, &zox_id(role), tool_float, value }
// their inputs after their name, in the order a sum gives them: most(a,b), random(seed,low,high)
static const NodeLineInput node_line_named[] = { node_line_makes(FloatValue), node_line_needs("is", PinA) };
static const NodeLineInput node_line_one[] = { node_line_makes(FloatValue), node_line_needs("a", PinA) };
static const NodeLineInput node_line_two[] = { node_line_makes(FloatValue), node_line_needs("a", PinA), node_line_needs("b", PinB) };
static const NodeLineInput node_line_mix[] = { node_line_makes(FloatValue), node_line_needs("a", PinA), node_line_needs("b", PinB), node_line_or("part", PinC, "0.5") };
static const NodeLineInput node_line_pick[] = { node_line_makes(FloatValue), node_line_needs("is", PinA), node_line_needs("then", PinB), node_line_or("otherwise", PinC, "0") };
static const NodeLineInput node_line_random[] = { node_line_makes(FloatValue), node_line_needs("seed", PinA), node_line_or("low", PinB, "0"), node_line_or("high", PinC, "1") };
static const NodeLineInput node_line_vector[] = { node_line_makes(Float3Value), node_line_or("x", PinA, "0"), node_line_or("y", PinB, "0"), node_line_or("z", PinC, "0") };

#define node_number_kind(kind, does, list) \
    zox_set(zox_id(kind), NodeNumber, { does }); \
    zox_set(zox_id(kind), NodeLine, { NULL, list, sizeof(list) / sizeof(*list) })

static void set_node_numbers(ecs* world) {
    node_number_kind(NodeNumberNode, node_number, node_line_named);
    node_number_kind(NodeAddNode, node_add, node_line_two);
    node_number_kind(NodeSubtractNode, node_subtract, node_line_two);
    node_number_kind(NodeMultiplyNode, node_multiply, node_line_two);
    node_number_kind(NodeDivideNode, node_divide, node_line_two);
    node_number_kind(NodeRestNode, node_rest, node_line_two);
    node_number_kind(NodeLeastNode, node_least, node_line_two);
    node_number_kind(NodeMostNode, node_most, node_line_two);
    node_number_kind(NodeLessNode, node_less, node_line_two);
    node_number_kind(NodeFloorNode, node_floor, node_line_one);
    node_number_kind(NodeRoundNode, node_round, node_line_one);
    node_number_kind(NodeRootNode, node_root, node_line_one);
    node_number_kind(NodeSinNode, node_sin, node_line_one);
    node_number_kind(NodeCosNode, node_cos, node_line_one);
    node_number_kind(NodeMixNode, node_mix, node_line_mix);
    node_number_kind(NodePickNode, node_pick, node_line_pick);
    node_number_kind(NodeRandomNode, node_random, node_line_random);
    node_number_kind(NodeVectorNode, NULL, node_line_vector);
}
