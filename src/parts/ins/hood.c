// a hood, worn over a head in its hat slot: its cloth's own (a robe's, spawn_blueprint_shirt's cowl), round over the head,
//  hanging full behind the neck, down round the throat into the cowl; open at the face
//  - size: its own, its front +z, its bottom hood_under under the head's (in the cowl, round there: it turns in it)
//  - face: its opening, wide and high, from bottom up; its edge in its trim
#define hood_under 4
#define hood_back 4     // how far it hangs out behind the head
entity spawn_blueprint_hood(ecs* world, byte3 size, byte2 face, byte bottom, byte depth, color cloth, color trim) {
    const float back = hood_back, wide = size.x, high = size.y, deep = size.z - back;
    entity nodes[16];
    byte count = 0;
    const entity outer = spawn_shape3_union(world);
    const byte ball = shape3_ellipsoid;
    // over the head; the fall of it behind; round the throat; a soft point at its back
    shape3_union_add(world, outer, spawn_shape3_volume(world, ball, (float3) { 0, high * 0.24f, back - 1 }, (float3) { wide, high * 0.76f, deep + 1 }));
    shape3_union_add(world, outer, spawn_shape3_volume(world, ball, (float3) { 1, 0, 0.5f }, (float3) { wide - 2, high * 0.8f, deep }));
    shape3_union_add(world, outer, spawn_shape3_volume(world, shape3_cylinder, (float3) { 1, 0, back }, (float3) { wide - 2, high * 0.32f, deep - 1 }));
    shape3_union_add(world, outer, spawn_shape3_volume(world, ball, (float3) { wide * 0.25f, high * 0.52f, 0 }, (float3) { wide * 0.5f, high * 0.42f, deep * 0.7f }));
    const entity fill = spawn_node_model_fill_shape(world, outer, 1, depth);
    zox_set_parent_non_fragment(world, outer, fill);
    nodes[count++] = fill;
    const entity inner = spawn_shape3_inset(world, outer, 1);
    const entity hollow = spawn_node_model_hollow_shape(world, outer, inner, depth);
    zox_set_parent_non_fragment(world, inner, hollow);
    nodes[count++] = hollow;
    // its edge painted round the opening, its corners off, then the opening
    const byte x = (size.x - face.x) / 2, z = size.z - (byte) (deep * 0.45f);
    nodes[count++] = spawn_node_model_colors(world, trim, 1);
    nodes[count++] = spawn_blueprint_paint(world, (byte3) { x - 1, bottom + 1, z }, (byte3) { face.x + 2, face.y - 2, size.z - z });
    nodes[count++] = spawn_blueprint_paint(world, (byte3) { x + 1, bottom - 1, z }, (byte3) { face.x - 2, face.y + 2, size.z - z });
    for (byte i = 0; i < 2; i++) {
        nodes[count++] = spawn_blueprint_box(world, (byte3) { x + i * 2, bottom + 2 - i * 2, z },
            (byte3) { face.x - i * 4, face.y - 4 + i * 4, size.z - z }, 0, depth);
    }
    return link_blueprint_nodes(world, cloth, nodes, count);
}
