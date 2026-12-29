#define brain_card ((int2) { 144, 50 })
#define brain_picture ((int2) { 132, 66 })      // the most room a cluster's has
#define brain_panel_width 260
#define brain_row_step 26
#define brain_font 13

// a brain's neurons in columns as a graph's nodes, closer, each column by their numbers and in the middle of its height
NodegraphViewLayout brain_view_measure(ecs* world, NodegraphViewNode_array_d* nodes) {
    NodegraphViewLayout layout = { .columns = 1, .rows = 1, .panel = brain_card, .pin = nodegraph_view_pin,
        .variables = { brain_panel_width, brain_card.y }, .result = { brain_panel_width, brain_card.y } };
    int tall = 0;
    for (size_t i = 0; i < nodes->size; i++) {
        NodegraphViewNode* node = &nodes->data[i];
        layout.columns = int_max(layout.columns, node->column + 1);
        layout.rows = int_max(layout.rows, node->row + 1);
        node->width = brain_card.x;
        tall = zox_has(node->node, Cluster) ? brain_picture.y + 8 : tall;
    }
    layout.bands = (layout.columns + nodegraph_view_wrap - 1) / nodegraph_view_wrap;
    layout.below = brain_card.y / 2 + tall;
    layout.stride = (int2) { brain_card.x + 110, brain_card.y + tall + 16 };
    for (size_t i = 0; i < nodes->size; i++) {
        int count = 0;
        nodes->data[i].row = 0;
        for (size_t j = 0; j < nodes->size; j++) {
            const byte beside = nodes->data[j].column == nodes->data[i].column;
            count += beside;
            nodes->data[i].row += beside && brain_view_number(world, nodes->data[j].node) < brain_view_number(world, nodes->data[i].node);
        }
        nodes->data[i].lift = (layout.rows - count) * layout.stride.y / 2;
    }
    const int edge = (int_min(layout.columns, nodegraph_view_wrap) - 1) * layout.stride.x / 2;
    layout.right = edge + brain_card.x / 2 + 50 + brain_panel_width / 2;
    layout.left = -layout.right;
    return layout;
}
