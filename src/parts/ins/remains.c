// what's left of a body, a block's model: a part's own nodes, bones grown in it (its vox's Color), its flesh all rotted
//  off, tossed on the floor count times
#define remains_flesh ((color) { 160, 40, 40, 255 })     // none's left to see: any colour that isn't bone's (gen/decay.c)

static entity spawn_remains_graph(ecs* world, entity realm, const char* name, entity2 part, byte count) {
    entity last = part.y;
    last = node_chain(world, last, spawn_node_model(world, prefab_node_model, zox_id(ModelBonesNode)));
    last = node_chain(world, last, spawn_node_model_byte(world, zox_id(ModelDecayNode), "decay", 100));
    last = node_chain(world, last, spawn_node_model_byte(world, zox_id(ModelTossNode), "count", count));
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, realm, name, part.x);
}

// a head's: its eyes rotted out to their sockets, a nose and a mouth painted on it to go with them
entity spawn_block_graph_skull(ecs* world, entity realm) {
    const byte3 nsize = byte3_single(28);
    entity2 head = spawn_blueprint_head_nodes(world, realm, nsize, nodegraph_max_depth, remains_flesh, 0);
    head.y = node_chain(world, head.y, spawn_node_model_colors(world, remains_flesh, 1));
    const Face plain = head_face_plain(nsize);
    const face_boxes face = head_face_boxes(nsize, &plain);
    const byte3 boxes[] = { face.eyes[0], face.eye, face.eyes[1], face.eye, { 13, 11, 18 }, { 2, 3, 14 }, { 8, 6, 18 }, { 12, 1, 14 } };     // each a corner, a size
    for (byte i = 0; i < 8; i += 2) {
        head.y = node_chain(world, head.y, spawn_node_model_at(world, prefab_node_model, zox_id(ModelPaintNode), boxes[i], boxes[i + 1], 2));
    }
    return spawn_remains_graph(world, realm, "block skull", head, 1);
}

// limbs', a few
entity spawn_block_graph_bones(ecs* world, entity realm) {
    const entity first = spawn_node_model_colors(world, remains_flesh, 1);
    const entity limb = spawn_node_model_fit(world, zox_id(ModelBoxNode), 0, (byte3) { 10, 3, 10 }, (byte3) { 10, 26, 10 }, 1, nodegraph_max_depth);
    return spawn_remains_graph(world, realm, "block bones", (entity2) { first, node_chain(world, first, limb) }, 2);
}
