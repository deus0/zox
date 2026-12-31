// tst: body_character_res, Character Res changed while a body's there: it's built again at it, as big in the world
//  - a box body (box_body.c), its boxes' models given graphs as a game's have, on a fixture character in the void
//  - raised from 4 to 5 its parts are made again and it has twice the voxels a side; lowered to 3 half of them;
//    back at 4 it's the body it was, voxel size and all
//  - (its pose kept over a rebuild: bone_rebuild)
//  - run: bash bsh/tst.sh body_character_res
#define zox_tst_bbr_steps 4
static const byte zox_tst_bbr_res[zox_tst_bbr_steps] = { 4, 5, 3, 4 };
static entity zox_tst_bbr_setting, zox_tst_bbr_finger;
static byte zox_tst_bbr_before;
typedef struct {
    ushort3 size;           // in voxels
    float scale;            // one's
    byte chest_depth;       // its chest's model's
    byte finger_depth;      // its fingers', no body's own item
} zox_tst_bbr_body;
static zox_tst_bbr_body zox_tst_bbr_bodies[zox_tst_bbr_steps];

static void zox_tst_bbr_set(ecs* world, byte res) {
    zox_setm(zox_tst_bbr_setting, SettingByte, res);
    zox_add(zox_tst_bbr_setting, Dirty);
}

// its boxes as a graph's: the box in a blueprint, made again finer by it
static void zox_tst_bbr_graphs(ecs* world, entity realm) {
    entity_array_d* items = zox_children_collect(world, realm, zox_id(BodyPart));
    for (int i = 0, count = items->size; i < count; i++) {
        const entity finger = zox_get_child_by_id(world, items->data[i], zox_id(ItemVox));
        if (finger) {
            entity_array_d_add(items, finger);
            zox_tst_bbr_finger = zox_get_link(world, finger, ModelLink);
            zox_make_prefab(zox_tst_bbr_finger);    // as one under a realm's item is
        }
    }
    for (int i = 0; i < items->size; i++) {
        const entity item = items->data[i], model = zox_get_link(world, item, ModelLink);
        const entity first = spawn_node_model_colors(world, (color) { 200, 150, 120, 255 }, 1);
        const entity box = spawn_node_model_at(world, prefab_node_model, zox_id(ModelBoxNode), byte3_zero, int3_to_byte3(zox_getv(model, ChunkSize)), 1);
        zox_setv(box, NodeDepth, nodegraph_max_depth);
        const entity graph = spawn_model_graph(world, realm, "tst box", first);
        node_chain(world, node_chain(world, first, box), spawn_node_model_end(world));
        zox_link(world, model, NodeGraphLink, graph);
        zox_setv(item, PartCoarser, 0);
    }
    dispose_entity_array_d(items);
}

static byte zox_tst_body_character_res_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_tst_world_ready(world)) {
            return 0;
        }
        zox_tst_bbr_before = character_res;
        character_res = zox_tst_bbr_res[0];
        zox_tst_box_body_add(world, zox_tst_world_realm);
        zox_tst_box_arms_add(world, zox_tst_world_realm);
        step = 1;
        return 0;
    }
    if (step == 1) {
        zox_tst_bbr_graphs(world, zox_tst_world_realm);
        zox_tst_bbr_setting = spawn_setting_byte_slider(world, zox_tst_world_realm, "Character Res", character_res, character_res_limits);
        zox_add(zox_tst_bbr_setting, SettingCharacterRes);
        step = 2;
        return 0;
    }
    const entity character = zox_tst_body_ready(world, 0, (float3) { 0, 1000, 0 });
    if (!character) {
        return 0;
    }
    zox_setv(character, Position3D, ((float3) { 0, 1000, 0 }));
    if (zox_has(character, Velocity3D)) {
        zox_setv(character, Velocity3D, float3_zero);
    }
    zox_tst_waiting = "the body built at Character Res";
    if (!zox_tst_box_body_built(world, character)) {
        return 0;
    }
    const byte at = step - 2;
    entity_array_d* slots = create_entity_array_d(1);
    fetch_slots_body_parts(world, slots, zox_get_child_by_id(world, character, zox_id(Body)));
    const entity chest = zox_get_link(world, slots->data[0], DataLink);
    dispose_entity_array_d(slots);
    zox_tst_bbr_bodies[at] = (zox_tst_bbr_body) { zox_getv(character, BodySize), zox_getv(character, BlockScale),
        zox_getv(zox_get_link(world, chest, ModelLink), NodeDepth),
        zox_getv(zox_tst_bbr_finger, NodeDepth) };
    if (++step == zox_tst_bbr_steps + 2) {
        return 1;
    }
    zox_tst_bbr_set(world, zox_tst_bbr_res[at + 1]);
    return 0;
}

static void zox_tst_body_character_res_check(ecs* world) {
    (void) world;
    const zox_tst_bbr_body* b = zox_tst_bbr_bodies;
    for (byte i = 0; i < zox_tst_bbr_steps; i++) {
        const float times = (float) octree_size(zox_tst_bbr_res[i]) / octree_size(zox_tst_bbr_res[0]);
        zox_log("[tst] body_character_res: at [%i] it's [%ix%ix%i] of [%f], its chest's model [%i] deep", zox_tst_bbr_res[i],
            b[i].size.x, b[i].size.y, b[i].size.z, b[i].scale, b[i].chest_depth);
        for (byte a = 0; a < 3; a++) {
            const int first = (&b[0].size.x)[a], now = (&b[i].size.x)[a];
            // (a box a few voxels long loses its odd one at a coarser depth, a part each)
            zox_tst_check(fabsf(now - first * times) <= 4, "at [%i] it's [%i] voxels along [%i], at [%i] [%i]", zox_tst_bbr_res[i], now, a,
                zox_tst_bbr_res[0], first);
            zox_tst_check(fabsf(now * b[i].scale - first * b[0].scale) < 0.2f * first * b[0].scale, "at [%i] it's [%f] long along [%i], was [%f]",
                zox_tst_bbr_res[i], now * b[i].scale, a, first * b[0].scale);
        }
    }
    zox_tst_check(b[1].chest_depth == 6 && b[1].finger_depth == 6 && b[2].chest_depth == 4, "raised to 5 its chest's model is [%i] deep, a finger's [%i], lowered to 3 [%i]", b[1].chest_depth,
        b[1].finger_depth, b[2].chest_depth);
    zox_tst_check(int3_equals(ushort3_to_int3(b[3].size), ushort3_to_int3(b[0].size)) && fabsf(b[3].scale - b[0].scale) < 1e-6f, "back at 4 it isn't the body it was");
    character_res = zox_tst_bbr_before;
}
