// tst: model_icon, a model's icon made by its graph (pre/model_icon.c): glow, model bake, shade, outline
//  - a model by hand, 16 a side, 12 wide: a wall 2 thick at its front (z 14 on) left of a wall 6 further in, a see through
//    voxel (2) in the front one with a solid one (3) behind it
//  - baked from its front: depths 1 left and 7 right, 0 round it, its colours; the see through voxel's mixed with what's
//    behind; from its right its own depths, wider than tall sides the right way up
//  - its icon waits while its model is Generating, then draws within a few frames; round it an outline, past that clear
//  - an icon with a glow: the same picture, colour behind it; one without is the same as spawn_texture_from_vox's
//  - a small model, the same in the corner of a grid twice as big (a coin, food, a potion), has the same picture, not none
//  - a model past 256 a side has its far voxels where they are
//  - the graph never written
//  - zox_tst_shot=1 saves them: tst/meshing/model_icon/
//  - run: bash bsh/tst.sh model_icon
#define zox_tst_mi_depth 4
static entity zox_tst_mi_model, zox_tst_mi_small;
static entity zox_tst_mi_icons[4];      // plain, by the old name, with a glow, the small model's
static int zox_tst_mi_frames;
static byte zox_tst_mi_early;
static char* zox_tst_mi_before;
static const color zox_tst_mi_glow = { 60, 220, 120, 220 };

static entity zox_tst_mi_spawn(ecs* world, byte depth) {
    const entity e = zox_new();
    VoxelNode tree;
    create_VoxelNode(&tree);
    for (int y = 0; y < 12; y++) for (int x = 0; x < 12; x++) for (int z = 0; z < 2; z++) {
        set_VoxelNode(&tree, depth, (byte3) { x, y, (x < 6 ? 14 : 8) + z }, 1);
    }
    set_VoxelNode(&tree, depth, (byte3) { 3, 6, 15 }, 2);
    set_VoxelNode(&tree, depth, (byte3) { 3, 6, 14 }, 3);
    zox_set_ptr(e, VoxelNode, tree);
    collapse_VoxelNode(&tree);
    color_rgb palette[3] = { { 100, 110, 120 }, { 240, 240, 240 }, { 200, 0, 0 } };
    byte kinds[3] = { zox_block_material_solid, zox_block_material_liquid, zox_block_material_solid };
    const ColorRGBs colors = { .value = palette, .length = 3 };
    const MaterialIDs materials = { .value = kinds, .length = 3 };
    zox_set_ptr(e, ColorRGBs, colors);
    zox_set_ptr(e, MaterialIDs, materials);
    zox_setv(e, NodeDepth, depth);
    zox_setv(e, ChunkSize, ((int3) { 12, 12, 16 }));
    initialize_voxel_lock(world, e);
    zox_add(e, Generating);
    return e;
}

byte zox_tst_model_icon_ready(ecs* world) {
    zox_tst_waiting = "the icons drawn once their model is made";
    const int frame = zox_tst_mi_frames++;
    if (!frame) {
        zox_tst_mi_before = zox_tst_graph_text(world, zox_get_link(world, prefab_model_icon, NodeGraphLink), "graph_before.txt");
        zox_tst_mi_model = zox_tst_mi_spawn(world, zox_tst_mi_depth);
        zox_tst_mi_small = zox_tst_mi_spawn(world, zox_tst_mi_depth + 1);
        const byte2 size = byte2_single(octree_size(zox_tst_mi_depth));
        zox_tst_mi_icons[0] = spawn_model_icon(world, zox_tst_mi_model, size, direction_front, color_clear);
        zox_tst_mi_icons[1] = spawn_texture_from_vox(world, zox_tst_mi_model, size, direction_front);
        zox_tst_mi_icons[2] = spawn_model_icon(world, zox_tst_mi_model, size, direction_front, zox_tst_mi_glow);
        zox_tst_mi_icons[3] = spawn_model_icon(world, zox_tst_mi_small, size, direction_front, color_clear);
        return 0;
    }
    byte drawn = 0;
    for (int i = 0; i < 4; i++) {
        drawn += !texture_generating(world, zox_tst_mi_icons[i]);
    }
    if (frame < 8) {
        zox_tst_mi_early |= drawn;
        return 0;
    }
    if (frame == 8) {
        zox_remove(zox_tst_mi_model, Generating);
        zox_remove(zox_tst_mi_small, Generating);
        return 0;
    }
    return drawn == 4;
}

static void zox_tst_model_icon_bake(ecs* world) {
    const int2 size = int2_single(16);
    color data[16 * 16] = { 0 };
    byte depths[16 * 16] = { 0 };
    byte materials[256];
    vox_material_table(zox_get(zox_tst_mi_model, MaterialIDs), materials);
    VoxSide v = { zox_get(zox_tst_mi_model, VoxelNode), zox_get(zox_tst_mi_model, ColorRGBs)->value, materials, 0.5f,
        zox_tst_mi_depth, direction_right, { 16, 12 } };
    draw_vox_side(data, depths, size, int2_zero, &v);
    // from its right: x is the model's z, its nearer wall's end 5 in (x 11), the other's 11 in (x 5)
    zox_tst_check(depths[9] == 5 && depths[15] == 11 && !depths[2] && !depths[12 * 16 + 9],
        "from its right its depths are [%i] [%i], [%i] beside and [%i] over it", depths[9], depths[15], depths[2], depths[12 * 16 + 9]);
    const int2 across = vox_side_size((int3) { 1, 2, 3 }, direction_left), over = vox_side_size((int3) { 1, 2, 3 }, direction_up);
    zox_tst_check(across.x == 3 && across.y == 2 && over.x == 1 && over.y == 3, "a side's size is wrong");
}

// a model past 256 a side (clothes at Character Res 7): one voxel, 300 along and at its front
static void zox_tst_model_icon_far(void) {
    const byte depth = 9;
    const int2 size = { 301, 3 };
    VoxelNode tree;
    create_VoxelNode(&tree);
    octree_put(&tree, depth, (int3) { 300, 2, 500 }, octree_leaf(1));
    const color_rgb palette = { 100, 110, 120 };
    color* data = calloc(size.x * size.y, sizeof(color));
    byte* depths = calloc(size.x * size.y, 1);
    draw_vox_side(data, depths, size, int2_zero, &(VoxSide) { .voxels = &tree, .colors = &palette, .depth = depth, .side = direction_front, .size = size });
    int drawn = 0;
    for (int i = 0; i < size.x * size.y; i++) {
        drawn += depths[i] != 0;
    }
    zox_tst_check(drawn == 1 && depths[2 * size.x + 300] == 12, "a voxel 300 along is drawn [%i] times, [%i] in", drawn, depths[2 * size.x + 300]);
    free(data);
    free(depths);
    collapse_VoxelNode(&tree);
}

void zox_tst_model_icon_check(ecs* world) {
    zox_tst_check(!zox_tst_mi_early, "[%i] icons drawn while their model was generating", zox_tst_mi_early);
    zox_tst_model_icon_bake(world);
    zox_tst_model_icon_far();
    const TextureData* data[4];
    for (int i = 0; i < 4; i++) {
        data[i] = zox_get(zox_tst_mi_icons[i], TextureData);
        zox_tst_check(data[i]->length == 256, "icon [%i] has [%i] pixels", i, data[i]->length);
        if (data[i]->length != 256) {
            return;
        }
    }
    // 12 x 12 in the middle of 16: from 2 on
    const TextureDepth* depths = zox_get(zox_tst_mi_icons[0], TextureDepth);
    int wrong = 0, clear = 0, outline = 0, same = 0, glowing = 0, lost = 0;
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            const int i = y * 16 + x;
            const byte in = x >= 2 && x < 14 && y >= 2 && y < 14;
            const byte ring = !in && x >= 1 && x < 15 && y >= 1 && y < 15;
            wrong += depths->value[i] != (in ? (x < 8 ? 1 : 7) : 0);
            clear += !in && !ring && data[0]->value[i].a;
            outline += ring && !color_equal(data[0]->value[i], color_black);
            same += (in || ring) && !color_equal(data[0]->value[i], data[2]->value[i]);
            lost += data[0]->value[i].a != data[3]->value[i].a;
            glowing += !in && !ring && data[2]->value[i].a && data[2]->value[i].g == zox_tst_mi_glow.g;
        }
    }
    zox_tst_check(!wrong, "[%i] pixels' depths aren't their voxels'", wrong);
    zox_tst_check(!clear && !outline, "[%i] pixels round it aren't clear, [%i] of its outline aren't black", clear, outline);
    zox_tst_check(!same && glowing > 20, "with a glow [%i] of its own pixels changed, [%i] glow round it", same, glowing);
    zox_tst_check(!memcmp(data[0]->value, data[1]->value, 256 * sizeof(color)), "spawn_texture_from_vox's icon isn't the same");
    zox_tst_check(!lost, "[%i] pixels of a small model's icon aren't its own at full size", lost);
    const color* icon = data[0]->value;
    const color lit = icon[13 * 16 + 2], away = icon[2 * 16 + 13], foot = icon[6 * 16 + 8], past = icon[6 * 16 + 11];
    const color glass = icon[8 * 16 + 5], beside = icon[8 * 16 + 4];
    zox_tst_check(lit.r > away.r + 40, "its top left [%i] isn't lit over its bottom right [%i]", lit.r, away.r);
    zox_tst_check(foot.r < past.r, "its crease [%i] isn't darker than past it [%i]", foot.r, past.r);
    zox_tst_check(glass.r > glass.g + 60 && glass.g > 60 && beside.r < beside.b, "its see through voxel [%i %i %i] doesn't show red behind it",
        glass.r, glass.g, glass.b);
    zox_tst_graph_unchanged(world, zox_get_link(world, prefab_model_icon, NodeGraphLink), zox_tst_mi_before);
    if (getenv("zox_tst_shot")) {
        save_texture_to_bmp(zox_tst_path("icon.bmp"), data[0], int2_single(16));
        save_texture_to_bmp(zox_tst_path("icon_glow.bmp"), data[2], int2_single(16));
    }
    for (int i = 0; i < 4; i++) {
        zox_delete(zox_tst_mi_icons[i]);
    }
    zox_delete(zox_tst_mi_model);
    zox_delete(zox_tst_mi_small);
}

void zox_tsts_model_icon() {
    zox_tst_add("model_icon", zox_tst_model_icon_ready, zox_tst_model_icon_check, 30);
    zox_tst_set_setup("model_icon", NULL, 1);
}
