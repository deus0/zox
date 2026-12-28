// a cane, held in a hand's HeldSlot, leaned on (bones/ik/sys/stick.c): upright, its front +z, its crook over its top and back
//  from it, the hand on the crook (its ItemOffset the game's)
//  - length: the whole of it; its shaft 2 across, its foot and its crook's end in its trim
#define cane_wide 2
#define cane_crook 8   // how far back its crook goes, its shaft counted
entity spawn_blueprint_cane(ecs* world, byte length, byte depth, color wood, color trim) {
    const byte turn = 3, shaft = cane_crook - cane_wide;    // how far its end hangs down
    entity nodes[16];
    byte count = 0;
    nodes[count++] = spawn_blueprint_box(world, (byte3) { 0, 0, shaft }, (byte3) { cane_wide, length - 1, cane_wide }, 1, depth);
    nodes[count++] = spawn_blueprint_box(world, (byte3) { 0, length - cane_wide, 1 }, (byte3) { cane_wide, cane_wide, cane_crook - 2 }, 1, depth);
    nodes[count++] = spawn_blueprint_box(world, (byte3) { 0, length - cane_wide - turn, 0 }, (byte3) { cane_wide, cane_wide + turn - 1, cane_wide - 1 }, 1, depth);
    nodes[count++] = spawn_node_model_colors(world, trim, 1);
    nodes[count++] = spawn_blueprint_paint(world, (byte3) { 0, 0, shaft }, (byte3) { cane_wide - 1, 2, cane_wide - 1 });
    nodes[count++] = spawn_blueprint_paint(world, (byte3) { 0, length - cane_wide - turn, 0 }, (byte3) { cane_wide - 1, 1, cane_wide - 1 });
    return link_blueprint_nodes(world, wood, nodes, count);
}
