static entity spawn_node_ware(ecs* world, entity kind, const char* name) {
    zox_instance(prefab_node);
    zox_name("node_ware");
    zox_add_id(e, kind);
    set_ZoxName(world, e, name);
    return e;
}

// node's next, down its branch (NodeTrue, NodeFalse) if it has them, returned
static entity link_branch(ecs* world, entity node, entity branch, entity next) {
    if (branch) {
        zox_add_id(next, branch);
    }
    new_link_single_node(world, node, next);
    return next;
}

// what a realm's merchants say (WareDialogue), a graph under realm: to who carries a ware it's offered, pay or say no, anyone else is greeted
//  - lines: greeting, offer (its %s the ware and its price), paid, short of coins, said no to
entity spawn_ware_dialogue(ecs* world, entity realm, const char* const* lines) {
    const entity graph = spawn_nodegraph(world, 0, "merchant"), carries = spawn_node_ware(world, zox_id(NodeCarries), "carries a ware");
    zox_add(graph, Dialogue);
    zox_add(graph, WareDialogue);
    zox_set_parent(world, graph, realm);
    new_link_single_node(world, graph, carries);
    link_branch(world, carries, zox_id(NodeFalse), spawn_node_speech(world, lines[0]));
    const entity offer = link_branch(world, carries, zox_id(NodeTrue), spawn_node_speech(world, lines[1]));
    const entity yes = link_branch(world, offer, 0, spawn_node_option(world, "Pay"));
    const entity pay = link_branch(world, yes, 0, spawn_node_ware(world, zox_id(NodePay), "pay"));
    link_branch(world, pay, zox_id(NodeTrue), spawn_node_speech(world, lines[2]));
    const entity poor = link_branch(world, pay, zox_id(NodeFalse), spawn_node_ware(world, zox_id(NodePutBack), "put back"));
    link_branch(world, poor, 0, spawn_node_speech(world, lines[3]));
    const entity no = link_branch(world, offer, 0, spawn_node_option(world, "No"));
    const entity back = link_branch(world, no, 0, spawn_node_ware(world, zox_id(NodePutBack), "put back"));
    link_branch(world, back, 0, spawn_node_speech(world, lines[4]));
    return graph;
}
