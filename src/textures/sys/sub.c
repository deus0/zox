// another graph drawn in this one (nodes' NodeGraphNode): "graph <name>", on pixels of its own, its outline round only it, then laid on these
//  - "scale" times its size, its lower left corner at "offset"
//  - "over" 0 is behind what's drawn so far, a picture's back
//  - "color" is its swatch called color. Its other values are its own, its picks and its rolls by the same realm and seed
static void texture_sub_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    ecs* world = run->world;
    const entity graph = node_sub_graph(run, zox_id(TextureGraph));
    if (!graph) {
        return;
    }
    const GraphStack* stack = graph_stack(world, graph);
    const float units = zox_has(graph, TextureSize) ? zox_getv(graph, TextureSize).x : texture_part_units;
    const float scale = size.x / texture_units(run, e);
    const int2 own = int2_single(int_max(1, roundf(units * texture_input_float(run, zox_id(PinAmount), 1) * scale)));
    const float2 offset = texture_input_float2(run, zox_id(PinOffset), float2_zero);
    const int2 at = { roundf(offset.x * scale), roundf(offset.y * scale) };
    const color* given = stack_input(run, zox_id(PinColor), zox_id(ColorValue));
    const StackValue values[] = { { "seed", { .i = zox_has(e, Seed) ? (int) zox_getv(e, Seed) : 0 } }, { "color", { .c = given ? *given : color_white } } };
    StackSlot slots[node_stack_variables] = { 0 };
    stack_slots_named(world, stack, slots, values, given ? 2 : 1);
    texture_stack_picks(world, e, stack, slots);
    TextureFlowRun flow = { 0, texture_turn(world, e) };
    StackRun in = { world, NULL, slots, stack->variables_count, 0, stack, run };
    TextureData drawn = { 0 };
    resize_TextureData(&drawn, own.x * own.y);
    memset(drawn.value, 0, drawn.length * sizeof(color));
    for (int i = 0; i < stack->count; i++) {
        in.step = &stack->steps[i];
        if (!texture_value_step(&in, slots, &flow)) {
            texture_step(&in, e, &drawn, own);
        }
    }
    const byte over = texture_input_byte(run, zox_id(PinOver), 1);
    for (int p = 0; p < drawn.length; p++) {
        const int2 to = { at.x + p % own.x, at.y + p / own.x };
        if (to.x >= 0 && to.y >= 0 && to.x < size.x && to.y < size.y) {
            color* c = &data->value[to.y * size.x + to.x];
            const color was = *c;
            *c = over ? was : drawn.value[p];
            texture_lay(c, over ? drawn.value[p] : was);
        }
    }
    dispose_TextureData(&drawn);
}
