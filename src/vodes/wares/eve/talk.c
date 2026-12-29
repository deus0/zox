// a talk at one of a ware's nodes (NodeRun, Begin), on by itself as a quest's nodes are

// the line that offers a ware, its name and price in it, line's choices its own; the talk's child, gone with it
static entity ware_offer(ecs* world, entity process, entity ware, entity line) {
    char said[96], text[512];
    ware_price_text(world, ware, said, sizeof(said));
    snprintf(text, sizeof(text), zox_getv(line, DialogueText), said);
    const entity e = spawn_node_speech(world, text);
    zox_set_parent(world, e, process);
    zox_each_link(world, line, NodeLink, option) {
        zox_link(world, e, NodeLink, option);
    }
    return e;
}

static entity node_branch(ecs* world, entity node, entity branch) {
    entity found = 0;
    zox_each_link(world, node, NodeLink, next) {
        found = zox_has_id(next, branch) ? next : found;
    }
    return found;
}

void ware_talk_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity node = zox_get_link(world, e, CurrentNodeLink), character = get_speaker_a(world, e);
        if (!node || !character) {
            continue;
        }
        const entity ware = zox_get_link(world, character, CarryLink);
        entity next = 0;
        if (zox_has(node, NodeCarries)) {
            next = node_branch(world, node, ware ? zox_id(NodeTrue) : zox_id(NodeFalse));
            next = ware ? ware_offer(world, e, ware, next) : next;
        } else if (zox_has(node, NodePay)) {
            next = node_branch(world, node, ware_pay(world, character) ? zox_id(NodeTrue) : zox_id(NodeFalse));
        } else if (zox_has(node, NodePutBack)) {
            zox_set_link(world, character, CarryLink, 0);
        } else {
            continue;
        }
        if (next) {
            zox_link(world, e, NextNodeLink, next);
        }
        delay_event(world, &delayed_node_end, e, 0.05);
    }
}
