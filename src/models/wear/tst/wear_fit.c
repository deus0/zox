// tst: wear_fit, a cloth made round bodies of any shape (models/wear) hides their skin and joins no two parts that aren't
//  - bodies of boxes, no realm: thin with its arms out, wide with an arm against its side, long in the leg, wide over small hips,
//    then the third with longer legs and with its shoulders further out, the rest of it the same;
//    a cloth whose graph covers the chest, the hips, half the arms and the legs, asked for as a body asks (wear_fit), made by its
//    systems and combined onto each
//  - an edge node finds the end of each arm's own cloth, whatever its length, and marks no other part
//  - a cloth's room is as wide on both sides, its body stays in the middle
//  - no voxel of skin out in the air where it covers a part, none of its cloth by a part its own isn't joined to, and one body like
//    another wears the same one
//  - run: bash bsh/tst.sh wear_fit
#define zox_tst_wf_bodies 6
#define zox_tst_wf_parts 8
#define zox_tst_wf_middle 30    // the column they're the same on both sides of
#define zox_tst_wf_depth 5
#define zox_tst_wf_skin ((color_rgb) { 200, 150, 120 })

// half a chest's width, how tall it is, half the hips', an arm's width and gap from the chest, a leg's length and width
typedef struct { byte chest, tall, hips, arm, gap, leg, thigh; } zox_tst_wf_shape;
static const zox_tst_wf_shape zox_tst_wf_shapes[zox_tst_wf_bodies] = {
    { 3, 8, 3, 2, 2, 6, 2 }, { 8, 9, 7, 4, 0, 6, 5 }, { 5, 9, 5, 3, 1, 10, 3 }, { 9, 9, 4, 3, 1, 6, 3 },
    { 5, 9, 5, 3, 1, 15, 3 }, { 5, 9, 5, 3, 5, 10, 3 } };

static entity zox_tst_wf_box(ecs* world, int3 size) {
    const entity e = spawn_vox_unmeshed(world, 0, "tst part", zox_tst_wf_depth);
    for (int x = 0; x < size.x; x++)
    for (int y = 0; y < size.y; y++)
    for (int z = 0; z < size.z; z++) {
        set_VoxelNode(zox_getm(e, VoxelNode), zox_tst_wf_depth, (byte3) { x, y, z }, 1);
    }
    zox_setm(e, ChunkSize, size);
    resize_ColorRGBs(zox_getm(e, ColorRGBs), 1);
    zox_getm(e, ColorRGBs)->value[0] = zox_tst_wf_skin;
    return e;
}

static void zox_tst_wf_add(ecs* world, wear_body* b, byte slot, byte parent, int3 at, int3 size) {
    const int i = b->count++;
    b->voxes[i] = zox_tst_wf_box(world, size);
    b->at[i] = at;
    b->depths[i] = zox_tst_wf_depth;
    b->heights[i] = size.y;
    b->slots[i] = slot;
    b->parents[i] = parent;
}

static entity zox_tst_wf_body(ecs* world, const zox_tst_wf_shape* s) {
    wear_body b = { 0 };
    const int x = zox_tst_wf_middle, z = 16, hips = s->leg + 4, chest = hips + 4, arm = s->tall + 2;
    zox_tst_wf_add(world, &b, zox_slot_core, 0, (int3) { x - s->chest, chest, z - 3 }, (int3) { 2 * s->chest + 1, s->tall, 6 });
    zox_tst_wf_add(world, &b, zox_slot_hips, 1, (int3) { x - s->hips, hips, z - 2 }, (int3) { 2 * s->hips + 1, 4, 5 });
    for (byte i = 0; i < 2; i++) {      // (the first's arm by its side, touching it where there's no gap)
        const int out = s->chest + s->gap, at = i ? x + out + 1 : x - out - s->arm;
        zox_tst_wf_add(world, &b, i ? zox_slot_rshoulder : zox_slot_lshoulder, 1, (int3) { i ? x + s->chest + 1 : x - s->chest - s->gap - s->arm, chest + s->tall - 3, z - 2 },
            (int3) { s->gap + s->arm, 3, 4 });
        zox_tst_wf_add(world, &b, i ? zox_slot_rbicep : zox_slot_lbicep, b.count, (int3) { at, chest + s->tall - 3 - arm, z - 2 }, (int3) { s->arm, arm, 4 });
    }
    for (byte i = 0; i < 2; i++) {
        zox_tst_wf_add(world, &b, i ? zox_slot_rthigh : zox_slot_lthigh, 2, (int3) { i ? x + 1 : x - s->thigh, 4, z - 2 }, (int3) { s->thigh, s->leg, 4 });
    }
    const entity e = spawn_vox_unmeshed(world, 0, "tst body", 6);
    zox_setv(e, BoneNode, 0);
    zox_add(e, CombineBones);
    wear_body_write(world, e, &b);
    zox_add(e, CombineOver);
    resize_CombineOver(zox_getm(e, CombineOver), b.count);
    memset(zox_getm(e, CombineOver)->value, 0, b.count);
    return e;
}

static entity zox_tst_wf_cloth(ecs* world, entity group) {
    const entity model = spawn_vox_unmeshed(world, group, "tst cloth", 6);
    const entity first = spawn_node_model_colors(world, (color) { 40, 60, 200, 255 }, 1);
    const entity wear = spawn_node_model_wear(world, 1, (WearLook) { .chest = 1, .hips = 1, .arms = 0.5f, .legs = 1, .loose = 1, .fall = 0.7f });
    const entity trim = spawn_node_model_colors(world, (color) { 200, 40, 60, 255 }, 1);
    const entity edge = spawn_node_model_edge(world, wear_arm, 2, 0, 1, 0, 0);
    const entity graph = spawn_model_graph(world, group, "tst cloth", first);
    node_chain(world, node_chain(world, node_chain(world, node_chain(world, first, trim), wear), edge), spawn_node_model_end(world));
    const wear_body none = { 0 };       // (its own is round no body: there's no realm with an average one)
    wear_body_write(world, model, &none);
    model_graph_run(world, graph, model);
    return model;
}

static void zox_tst_wf_look(ecs* world, byte shape, entity body, entity fit, int3 corner) {
    const int parts = zox_get(body, CombineList)->length;
    add_to_CombineList(zox_getm(body, CombineList), fit);
    add_to_CombinePositions(zox_getm(body, CombinePositions), int3_to_ushort3(corner));
    add_to_CombineDepths(zox_getm(body, CombineDepths), zox_getv(fit, NodeDepth));
    add_to_CombineHeights(zox_getm(body, CombineHeights), zox_getv(fit, ChunkSize).y);
    add_to_CombineParents(zox_getm(body, CombineParents), 1);
    add_to_CombineOver(zox_getm(body, CombineOver), combine_over | combine_fitted | combine_worn | combine_fit);
    zox_add(body, CombineVox);
    zox_run(world, zox_id(combine_vox_system));
    const ColorRGBs* colors = zox_get(body, ColorRGBs);
    const CombineParents* parents = zox_get(body, CombineParents);
    const byte arms = zox_get(body, CombinePositions)->value[3].y;     // the upper arms' low end: covered half way up
    const byte arms_high = arms + zox_get(body, CombineHeights)->value[3];
    int skin = 0, joined = 0, cloth = 0;
    int3 p;
    for (p.x = 1; p.x < 63; p.x++)
    for (p.y = 1; p.y < 63; p.y++)
    for (p.z = 1; p.z < 63; p.z++) {
        const byte value = getv_VoxelNode(zox_get(body, VoxelNode), 6, int3_to_byte3(p)), part = getv_BoneNode(zox_get(body, BoneNode), 6, int3_to_byte3(p));
        const byte is_skin = value && color_rgb_equals(colors->value[value - 1], zox_tst_wf_skin);
        const byte arm = part == 4 || part == 6;
        byte out = 0;
        for (byte d = 0; d < 6 && value; d++) {
            const byte3 q = int3_to_byte3(int3_add(p, get_direction_int3(d)));
            const byte other = getv_VoxelNode(zox_get(body, VoxelNode), 6, q), its = getv_BoneNode(zox_get(body, BoneNode), 6, q);
            out |= !other && d != direction_down;
            joined += !is_skin && other && its != part && its && part && its <= parts && part <= parts && parents->value[its - 1] != part && parents->value[part - 1] != its;
        }
        cloth += value && !is_skin;
        skin += is_skin && out && (!arm || p.y > (arms + arms_high) / 2 + 2);
    }
    zox_log("[tst] wear_fit: body [%i]: [%i] voxels of cloth, [%i] of skin, [%i] joined", shape, cloth, skin, joined);
    zox_tst_check(cloth > 200, "body [%i] has [%i] voxels of cloth", shape, cloth);
    zox_tst_check(!skin, "body [%i] shows [%i] voxels of skin under it", shape, skin);
    zox_tst_check(!joined, "body [%i]'s cloth joins parts that aren't in [%i] places", shape, joined);
}

// cells of an arm's lowest row of cloth that aren't the edge's colour, and those of it on another part
static int zox_tst_wf_cuffs(ecs* world, entity fit) {
    const CombineSlots* slots = zox_get(fit, CombineSlots);
    const byte depth = zox_getv(fit, NodeDepth), size = octree_size(depth);
    int ends[2] = { size, size }, wrong = 0;
    for (byte find = 1; find < 2; find--) {
        byte3 p;
        for (p.x = 0; p.x < size; p.x++)
        for (p.y = 0; p.y < size; p.y++)
        for (p.z = 0; p.z < size; p.z++) {
            const byte value = getv_VoxelNode(zox_get(fit, VoxelNode), depth, p), part = getv_BoneNode(zox_get(fit, BoneNode), depth, p);
            const byte arm = value && part && wear_part(slots->value[part - 1]) == wear_arm;
            const byte right = arm && slots->value[part - 1] >= zox_slot_rshoulder;
            if (find) {
                ends[right] = arm ? int_min(ends[right], p.y) : ends[right];
            } else {
                wrong += arm ? p.y == ends[right] && value != 2 : value == 2;
            }
        }
    }
    return ends[0] == size || ends[1] == size ? -1 : wrong;
}

static entity zox_tst_wf_group, zox_tst_wf_item, zox_tst_wf_worn[zox_tst_wf_bodies], zox_tst_wf_fits[zox_tst_wf_bodies];
static int3 zox_tst_wf_corners[zox_tst_wf_bodies];

// each body asks till its cloth's made, as body_combine_system does
static byte zox_tst_wear_fit_ready(ecs* world) {
    if (!zox_tst_wf_group) {
        zox_tst_wf_group = zox_new();
        zox_tst_wf_item = zox_tst_wf_cloth(world, zox_tst_wf_group);
        for (byte i = 0; i < zox_tst_wf_bodies; i++) {
            zox_tst_wf_worn[i] = zox_tst_wf_body(world, &zox_tst_wf_shapes[i]);
        }
    }
    byte made = 0;
    for (byte i = 0; i < zox_tst_wf_bodies; i++) {
        zox_tst_wf_fits[i] = wear_fit(world, zox_tst_wf_item, zox_tst_wf_worn[i], &zox_tst_wf_corners[i]);
        made += zox_tst_wf_fits[i] && !zox_has(zox_tst_wf_fits[i], Generating);
    }
    zox_tst_progress(made);
    return made == zox_tst_wf_bodies;
}

static void zox_tst_wear_fit_check(ecs* world) {
    int models = 0;
    zox_each_child(world, zox_tst_wf_group, zox_id(Model), model) {
        models += model != zox_tst_wf_item;
    }
    zox_tst_check(models == zox_tst_wf_bodies, "[%i] cloths made for [%i] bodies", models, zox_tst_wf_bodies);
    const entity alike = zox_tst_wf_body(world, &zox_tst_wf_shapes[0]);
    // (its parts are other models: the same ones, as two people of a realm have)
    zox_set_ptr(alike, CombineList, *zox_get(zox_tst_wf_worn[0], CombineList));
    int3 corner;
    zox_tst_check(wear_fit(world, zox_tst_wf_item, alike, &corner) == zox_tst_wf_fits[0], "one like body [0] wears another");
    zox_delete(alike);
    for (byte i = 0; i < zox_tst_wf_bodies; i++) {
        const int cuffs = zox_tst_wf_cuffs(world, zox_tst_wf_fits[i]);
        zox_tst_check(!cuffs, "body [%i]'s edge isn't at its sleeves' ends in [%i] voxels", i, cuffs);
        const int off = 2 * zox_tst_wf_corners[i].x + combine_fit_size(world, zox_tst_wf_fits[i]).x - (2 * zox_tst_wf_middle + 1);
        zox_tst_check(!off, "body [%i]'s cloth takes [%i] more room on one side", i, off);
        zox_tst_wf_look(world, i, zox_tst_wf_worn[i], zox_tst_wf_fits[i], zox_tst_wf_corners[i]);
        zox_delete(zox_tst_wf_worn[i]);
    }
    zox_delete(zox_tst_wf_group);
    zox_tst_wf_group = 0;
}
