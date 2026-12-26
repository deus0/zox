// a colors node: "count" shades of a colour, its "color" (PinColor, none: a seeded one), the model's first's complement
//  with "complement" on
entity spawn_node_model_colors_seed(ecs* world, byte count) {
    entity e = spawn_node_model(world, prefab_node_model, zox_id(ModelColorsNode));
    zox_name("node_model_colors");
    spawn_node_model_input_byte(world, e, zox_id(PinCount), "count", count);
    spawn_node_model_input_byte(world, e, zox_id(PinA), "complement", 0);
    return e;
}

entity spawn_node_model_colors(ecs* world, color ncolor, byte count) {
    const entity e = spawn_node_model_colors_seed(world, count);
    spawn_node_model_input(world, e, zox_id(PinColor), "color", zox_id(ColorValue), &ncolor);
    return e;
}

static entity spawn_node_model_colors_default(ecs* world) {
    return spawn_node_model_colors(world, color_white, 1);
}
