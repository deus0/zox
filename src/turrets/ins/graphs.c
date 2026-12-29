// a turret's models, a block each: its metal (their Color) and the dark of it, its eye its graph's input
enum { turret_metal = 1, turret_metal_dark, turret_eye };

// on its surface (-z): a plate bolted at its corners, a post, a collar the head sits in
entity spawn_block_graph_turret_base(ecs* world, entity realm) {
    const entity graph = spawn_model_graph(world, realm, "block turret base", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_tint(world, &last, fracture_dark_multiplier);
    block_graph_box(world, &last, 1, (byte3) { 2, 2, 0 }, (byte3) { 12, 12, 2 }, turret_metal_dark);
    for (byte i = 0; i < 4; i++) {
        block_graph_box(world, &last, 1, (byte3) { i & 1 ? 12 : 2, i & 2 ? 12 : 2, 2 }, (byte3) { 2, 2, 1 }, turret_metal);
    }
    block_graph_box(world, &last, 1, (byte3) { 5, 5, 2 }, (byte3) { 6, 6, 2 }, turret_metal);
    block_graph_surface(world, &last, turret_metal, surface_metal);
    block_graph_surface(world, &last, turret_metal_dark, surface_metal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// about its middle: a body between its hinge's pins, a barrel out of it (+y) and its weight behind, an eye on top (+z)
entity spawn_block_graph_turret_head(ecs* world, entity realm) {
    const entity graph = spawn_model_graph(world, realm, "block turret head", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_tint(world, &last, fracture_dark_multiplier);
    block_graph_swatch(world, graph, &last, "eye", 90);
    block_graph_box(world, &last, 1, (byte3) { 5, 4, 5 }, (byte3) { 6, 7, 6 }, turret_metal);
    block_graph_box(world, &last, 1, (byte3) { 4, 6, 6 }, (byte3) { 8, 4, 4 }, turret_metal_dark);
    block_graph_box(world, &last, 1, (byte3) { 6, 2, 6 }, (byte3) { 4, 2, 4 }, turret_metal_dark);
    block_graph_box(world, &last, 1, (byte3) { 7, 11, 7 }, (byte3) { 2, 5, 2 }, turret_metal_dark);
    block_graph_box(world, &last, 1, (byte3) { 6, 13, 6 }, (byte3) { 4, 1, 4 }, turret_metal);
    block_graph_box(world, &last, 1, (byte3) { 7, 8, 11 }, (byte3) { 2, 2, 1 }, turret_eye);
    block_graph_surface(world, &last, turret_metal, surface_metal);
    block_graph_surface(world, &last, turret_metal_dark, surface_metal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// what it shoots, as wide as its barrel's end: its nose ahead (-z), a band round its back
entity spawn_block_graph_turret_bullet(ecs* world, entity realm) {
    const entity graph = spawn_model_graph(world, realm, "turret bullet", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_tint(world, &last, fracture_dark_multiplier);
    block_graph_box(world, &last, 1, (byte3) { 7, 7, 4 }, (byte3) { 2, 2, 8 }, turret_metal);
    block_graph_box(world, &last, 1, (byte3) { 6, 7, 6 }, (byte3) { 4, 2, 6 }, turret_metal);
    block_graph_box(world, &last, 1, (byte3) { 7, 6, 6 }, (byte3) { 2, 4, 6 }, turret_metal);
    block_graph_box(world, &last, 1, (byte3) { 6, 7, 10 }, (byte3) { 4, 2, 1 }, turret_metal_dark);
    block_graph_box(world, &last, 1, (byte3) { 7, 6, 10 }, (byte3) { 2, 4, 1 }, turret_metal_dark);
    block_graph_surface(world, &last, turret_metal, surface_metal);
    block_graph_surface(world, &last, turret_metal_dark, surface_metal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}
