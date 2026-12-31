// the cubey gear's blueprints (doc/body_equips.md): boxes a margin bigger than the part they cover, trim painted on
//  - sizes are in body voxels (the chest's depth): gear is made at the chest's depth so its voxels line up

// links a blueprint's nodes after its cloth colour, then its end node
entity link_blueprint_nodes(ecs* world, color cloth_color, entity* nodes, byte count) {
    nodes[count++] = spawn_node_model_end(world);
    entity e = spawn_node_model_colors(world, cloth_color, 1);
    entity previous = e;
    for (byte i = 0; i < count; i++) {
        new_link_single_node(world, previous, nodes[i]);
        previous = nodes[i];
    }
    return spawn_model_graph(world, 0, "clothes", e);
}

static inline entity spawn_blueprint_box(ecs* world, byte3 corner, byte3 size, byte voxel, byte depth) {
    const entity e = spawn_node_model_at(world, prefab_node_model, zox_id(ModelBoxNode), corner, size, voxel);
    zox_setv(e, NodeDepth, depth);
    return e;
}

// bevels a box's 4 edges along an axis (0 x, 1 y, 2 z): a stepped cut bevel voxels deep, a cube with soft corners
static inline byte spawn_blueprint_bevel(ecs* world, entity* nodes, byte count, byte3 corner, byte3 size, byte axis, byte bevel, byte depth) {
    const byte a = axis == 0 ? 1 : 0, b = axis == 2 ? 1 : 2;   // the two axes across the edge
    const byte* sizes = (const byte*) &size;
    for (byte i = 0; i < 4; i++) {
        // a step a voxel across: bevel 2 cuts 2 voxels in from each face at the corner, 1 beside it
        for (byte step = 0; step < bevel; step++) {
            byte3 cut_corner = corner;
            byte3 cut_size = byte3_single(1);
            byte* c = (byte*) &cut_corner;
            byte* n = (byte*) &cut_size;
            n[a] = bevel - step;
            c[a] += (i & 1) ? sizes[a] - n[a] : 0;
            c[b] += (i & 2) ? sizes[b] - 1 - step : step;
            n[axis] = sizes[axis];
            nodes[count++] = spawn_blueprint_box(world, cut_corner, cut_size, 0, depth);
        }
    }
    return count;
}

// paint is a corner and a size (at least 1 each way), over voxels already there
static inline entity spawn_blueprint_paint_color(ecs* world, byte3 corner, byte3 size, byte voxel) {
    return spawn_node_model_at(world, prefab_node_model, zox_id(ModelPaintNode), corner, size, voxel);
}

// in its trim, the second colour of its graph
static inline entity spawn_blueprint_paint(ecs* world, byte3 corner, byte3 size) {
    return spawn_blueprint_paint_color(world, corner, size, 2);
}

#define cowl_wide 6     // a robe's cowl past its neck each way, and how far over the chest and down it
#define cowl_high 4
#define cowl_out 2      // it stands this far off the chest ahead and behind: a head held up from a stoop bares nothing

// an outer shape filled, then cut to a shell a voxel thick
static inline byte spawn_blueprint_shell(ecs* world, entity* nodes, byte count, entity outer, byte depth) {
    const entity fill = spawn_node_model_fill_shape(world, outer, 1, depth);
    zox_set_parent_non_fragment(world, outer, fill);
    nodes[count++] = fill;
    const entity inner = spawn_shape3_inset(world, outer, 1);
    const entity hollow = spawn_node_model_hollow_shape(world, outer, inner, depth);
    zox_set_parent_non_fragment(world, inner, hollow);
    nodes[count++] = hollow;
    return count;
}

// a robe's top, over a chest: over one shoulder, the other and its arm bare, cut down across the chest to under it, belted
//  - a tube round each of the chest's blobs (get_chest_blobs) at a build, over a hump a ball
//  - chest_nsize: the chest's blueprint size, its blobs are worked out from it like the chest's own
//  - its sleeve: a cap over the shoulder out to its tip, reach past the chest, and a tube hanging from it round the top of the
//    upper arm
//  - shoulder_size and shoulder_y: the shoulders' bounds and bottom (in the chest), drop: how far the tube hangs below it
//  - its voxels start at 0: a body centres a part by its size, and copies its voxels from 0 (build_body_parts)
entity spawn_blueprint_robe(ecs* world, byte3 chest_nsize, byte3 shoulder_size, byte shoulder_y, byte depth, color cloth_color, color trim_color,
    byte margin, byte reach, byte drop, const float3* build)
{
    int3 corners[chest_blobs_count];
    byte3 sizes[chest_blobs_count];
    chest_fit_boxes(chest_nsize, build, 1, corners, sizes);
    byte3 extent = byte3_zero;      // the chest's voxels' bounds, the robe's (less its sleeve)
    for (byte i = 0; i < chest_blobs_count; i++) {
        // the margin round each, the robe's own corner at 0 (offset by the sleeve on x)
        corners[i] = (int3) { corners[i].x + reach - margin, corners[i].y, corners[i].z + cowl_out };
        sizes[i] = (byte3) { sizes[i].x + 2 * margin, sizes[i].y, sizes[i].z + 2 * margin };
        extent.y = byte_max(extent.y, corners[i].y + sizes[i].y);
        extent.z = byte_max(extent.z, corners[i].z + sizes[i].z);
    }
    extent.z += cowl_out;
    const byte bottom = corners[0].y;     // its hem (a round belly's ball is cut off there)
    extent.x = byte_max(byte_max(sizes[0].x, sizes[1].x), byte_max(sizes[2].x, sizes[3].x));
    const byte width = extent.x + 2 * reach;
    // the cap runs in from the shoulder's tip to the ribs, half as far in again (it's round), no shoulder shows between them
    const byte3 cap_size = { ((corners[1].x + 1) * 3) / 2, shoulder_size.y + 2 * margin, shoulder_size.z + 2 * margin };
    const byte cap_y = shoulder_y > margin ? shoulder_y - margin : 0;
    const byte3 cap = { width - cap_size.x, cap_y, (extent.z - cap_size.z) / 2 };
    const byte tube_y = cap_y > drop ? cap_y - drop : 0;
    const byte neck = sizes[2].x / 3;
    const byte3 neck_corner = { width / 2 - neck / 2, extent.y - 2, extent.z / 2 - neck / 2 };
    entity nodes[32];
    byte count = 0;
    // one outer shape fills and guides it; its scaled output cuts the inside once
    const entity outer = spawn_shape3_union(world);
    for (byte i = 0; i < chest_blobs_count; i++) {
        shape3_union_add(world, outer, spawn_shape3_volume(world, i == 4 ? shape3_ellipsoid : shape3_cylinder, int3_to_float3(corners[i]),
            byte3_to_float3(sizes[i])));
    }
    if (reach) {
        shape3_union_add(world, outer, spawn_shape3_primitive(world, shape3_ellipsoid, cap, cap_size));
        shape3_union_add(world, outer, spawn_shape3_primitive(world, shape3_cylinder, (byte3) { cap.x, tube_y, cap.z },
            (byte3) { cap_size.x, cap_y + cap_size.y / 2 - tube_y, cap_size.z }));
    }
    count = spawn_blueprint_shell(world, nodes, count, outer, depth);
    nodes[count++] = spawn_blueprint_box(world, neck_corner, (byte3) { neck, 2, neck }, 0, depth);
    // its belt, all round, and its neck
    nodes[count++] = spawn_node_model_colors(world, trim_color, 1);
    nodes[count++] = spawn_blueprint_paint(world, (byte3) { 0, bottom, 0 }, (byte3) { width - 1, 2, extent.z - 1 });
    nodes[count++] = spawn_blueprint_paint(world, (byte3) { neck_corner.x - 1, extent.y - 1, neck_corner.z - 1 },
        (byte3) { neck + 1, 0, neck + 1 });
    // down in steps from its shoulder to under the bare arm
    const byte steps = 6;
    const byte across = corners[2].x + (sizes[2].x * 3) / 4, down = extent.y / 2;
    for (byte i = 0; i < steps; i++) {
        const byte x = (i * across) / steps, wide = ((i + 1) * across) / steps - x;
        const byte y = extent.y - 1 - ((steps - 1 - i) * down) / (steps - 1);
        nodes[count++] = spawn_blueprint_box(world, (byte3) { x, y, 0 }, (byte3) { wide, extent.y - y, extent.z }, 0, depth);
    }
    // its cowl, round the neck over both shoulders: its hood (hood.c) comes down into it
    const byte round = neck + 2 * cowl_wide;
    const entity cowl = spawn_shape3_volume(world, shape3_ellipsoid, (float3) { (width - round) * 0.5f, extent.y - cowl_high - 2, 0 },
        (float3) { round, 2 * cowl_high + 2, extent.z });
    nodes[count++] = spawn_node_model_colors(world, cloth_color, 1);
    nodes[count++] = spawn_node_model_fill_shape(world, cowl, 1, depth);
    zox_set_parent_non_fragment(world, cowl, nodes[count - 1]);
    nodes[count++] = spawn_blueprint_box(world, (byte3) { neck_corner.x, extent.y - 3, neck_corner.z }, (byte3) { neck, cowl_high + 3, neck }, 0, depth);
    return link_blueprint_nodes(world, cloth_color, nodes, count);
}

// a robe's skirt, over the hips: one box round both legs, leg voxels down from them, belted, its hem higher where it opens
//  - no wider than the hips: cloth by a hanging arm is left out (chunks3's combine), and where one dents it its cloth shows, not the hip
entity spawn_blueprint_skirt(ecs* world, byte3 hips_size, byte depth, color cloth_color, color trim_color, byte margin, byte leg) {
    const byte3 waist = { hips_size.x, hips_size.y, hips_size.z + 2 * margin }, skirt = { waist.x, leg, waist.z };
    const byte thick = 2;
    entity nodes[32];
    byte count = 0;
    nodes[count++] = spawn_blueprint_box(world, (byte3) { 0, leg, 0 }, waist, 1, depth);
    nodes[count++] = spawn_blueprint_box(world, byte3_zero, skirt, 1, depth);
    count = spawn_blueprint_bevel(world, nodes, count, byte3_zero, skirt, 1, 1, depth);
    nodes[count++] = spawn_node_model_hollow(world, (byte3) { 0, leg, 0 }, waist, thick, depth);
    nodes[count++] = spawn_node_model_hollow(world, byte3_zero, skirt, thick, depth);
    nodes[count++] = spawn_node_model_colors(world, trim_color, 1);
    nodes[count++] = spawn_blueprint_paint(world, (byte3) { 0, leg + waist.y - 1, 0 }, (byte3) { waist.x - 1, 0, waist.z - 1 });
    nodes[count++] = spawn_blueprint_paint(world, byte3_zero, (byte3) { waist.x - 1, 0, waist.z - 1 });
    // its folds down its front and back, its hem higher at one side
    for (byte x = waist.x / 5; x < waist.x - 1; x += waist.x / 4) {
        nodes[count++] = spawn_blueprint_paint(world, (byte3) { x, 0, 0 }, (byte3) { 0, leg + waist.y / 2, waist.z });
    }
    for (byte i = 0; i < 3; i++) {
        nodes[count++] = spawn_blueprint_box(world, (byte3) { waist.x / 2 + i * 3, 0, 0 },
            (byte3) { waist.x / 2 + 1 - i * 3, i + 1, waist.z }, 0, depth);
    }
    return link_blueprint_nodes(world, cloth_color, nodes, count);
}

// a shoe, worn over a foot (one a foot), shaped like one: low at the toe, up round the ankle at the back
//  - a margin wider and longer than the foot, its heel height tall, its toe a voxel lower (the foot under it)
//  - rounded: its sides' upright edges, its toe's edges, its heel's back edges, the step between
//  - trim: a sole, a collar round the heel's top, laces down the toe's top (+z its front)
entity spawn_blueprint_shoe(
    ecs* world,
    entity realm,
    byte3 foot_size,
    byte depth,
    color cloth_color,
    color trim_color,
    byte margin,
    byte height)
{
    const byte3 size = { foot_size.x + margin, height, foot_size.z + margin };
    const byte3 toe = { size.x, height > 2 ? height - 1 : height, size.z };
    const byte3 heel = { size.x, height, size.z / 2 };
    entity nodes[40];
    byte count = 0;
    const entity shell = child_named(world, realm, zox_id(Shape3), "shoe shell");
    nodes[count++] = spawn_node_model_fit(world, zox_id(ModelBoxNode), shell, byte3_zero, toe, 1, depth);
    // A deeper cut leaves the middle of the hollow toe's front wall detached.
    count = spawn_blueprint_bevel(world, nodes, count, byte3_zero, toe, 0, 1, depth);
    nodes[count++] = spawn_node_model_fit(world, zox_id(ModelBoxNode), shell, byte3_zero, heel, 1, depth);
    count = spawn_blueprint_bevel(world, nodes, count, byte3_zero, heel, 0, 1, depth);
    nodes[count++] = spawn_node_model_hollow(world, byte3_zero, toe, 1, depth);
    nodes[count++] = spawn_node_model_hollow(world, byte3_zero, heel, 1, depth);
    // a flat sole under it, the toe and heel bevels cut its bottom edges
    const entity sole = child_named(world, realm, zox_id(Shape3), "sole");
    nodes[count++] = spawn_node_model_fit(world, zox_id(ModelBoxNode), sole, byte3_zero, (byte3) { size.x, 1, size.z }, 1, depth);
    count = spawn_blueprint_bevel(world, nodes, count, byte3_zero, size, 1, 1, depth);
    nodes[count++] = spawn_node_model_colors(world, trim_color, 1);
    nodes[count++] = spawn_blueprint_paint(world, byte3_zero, (byte3) { size.x - 1, 0, size.z - 1 });
    nodes[count++] = spawn_blueprint_paint(world, (byte3) { 0, height - 1, 0 }, (byte3) { size.x - 1, 0, heel.z - 1 });
    nodes[count++] = spawn_blueprint_paint(world, (byte3) { size.x / 2 - 1, toe.y - 1, heel.z }, (byte3) { 1, 0, (size.z - heel.z) / 2 });
    return link_blueprint_nodes(world, cloth_color, nodes, count);
}

// a sandal, worn over a foot: a sole under it, a strap over its toes and one round its ankle, the foot seen between
entity spawn_blueprint_sandal(ecs* world, byte3 foot_size, byte depth, color leather, color sole, byte margin, byte height) {
    const byte3 size = { foot_size.x + margin, height, foot_size.z + margin };
    const byte wide = 2;
    const byte2 straps[] = { { (size.z * 5) / 8, (height * 2) / 3 }, { size.z / 8, height } };     // along it, how high
    entity nodes[16];
    byte count = 0;
    for (byte i = 0; i < 2; i++) {
        nodes[count++] = spawn_blueprint_box(world, (byte3) { 0, 0, straps[i].x }, (byte3) { size.x, straps[i].y, wide }, 1, depth);
        nodes[count++] = spawn_blueprint_box(world, (byte3) { 1, 0, straps[i].x }, (byte3) { size.x - 2, straps[i].y - 1, wide }, 0, depth);
    }
    nodes[count++] = spawn_blueprint_box(world, byte3_zero, (byte3) { size.x, 1, size.z }, 1, depth);
    count = spawn_blueprint_bevel(world, nodes, count, byte3_zero, size, 1, 1, depth);
    nodes[count++] = spawn_node_model_colors(world, sole, 1);
    nodes[count++] = spawn_blueprint_paint(world, byte3_zero, (byte3) { size.x - 1, 0, size.z - 1 });
    return link_blueprint_nodes(world, leather, nodes, count);
}
