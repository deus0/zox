// tst: quest_tracker_back, a tracker made with no quest has its back panel once one's given: as big as its words, its quad and its texture too
//  - and it's over the game's own picture, a ui at layer 0 (a cover of a colour here): on that layer too, which was drawn last was up to how the two
//    are stored, so its words showed with nothing behind them
//  - run: bash bsh/tst.sh quest_tracker_back
static entity zox_tst_tb_tracker, zox_tst_tb_cover;
static byte zox_tst_tb_pixel[3];
static byte* zox_tst_tb_screen;
static int2 zox_tst_tb_size;

static byte zox_tst_quest_tracker_back_ready(ecs* world) {
    static int step, settle;
    zox_tst_progress(step * 1000 + settle);
    if (!zox_tst_ql_fixture(world)) {
        return 0;
    }
    const entity canvas = zox_get_link(world, zox_tst_ql_player, CanvasLink);
    const entity e = zox_tst_tb_tracker = zox_get_child_by_id(world, canvas, zox_id(QuestTracker));
    zox_tst_waiting = "the tracker laid out";
    if (!zox_valid(e) || zox_has(e, LayoutSizeDirty) || zox_has(e, LayoutSizeUpdate) || zox_has(e, Refresh) || zox_has(e, Update) ||
        zox_has(e, Initialize) || zox_has(e, TextureDirty) || texture_generating(world, e)) {
        settle = 0;
        return 0;
    }
    if (settle++ < 4) {
        return 0;
    }
    const int2 size = zox_getv(e, LayoutSize), texture = zox_getv(e, TextureSize);
    const MeshVertices2D* quad = zox_get(e, MeshVertices2D);
    zox_log("[tst] step [%i]: layout [%ix%i] texture [%ix%i] of [%i] pixels, corner [%f %f] of [%i], gpu [%u], alpha [%f], hidden [%i]", step,
        size.x, size.y, texture.x, texture.y, zox_get(e, TextureData)->length, quad->length ? quad->value[0].x : 0,
        quad->length ? quad->value[0].y : 0, quad->length, zox_getv(e, TextureGPULink), zox_getv(e, Alpha), zox_has(e, Invisible));
    if (step == 2) {
        // two pixels in from the middle of its left edge: its back, no letter there
        CanvasViewport viewport;
        byte* pixels = get_canvas_viewport(world, canvas, &viewport) ? zox_tst_screen(&zox_tst_tb_size) : NULL;
        if (!pixels) {
            return 0;
        }
        const int4 bounds = get_element_pointer_bounds(world, &viewport, e, zox_getv(e, Position2), size);
        const byte* pixel = zox_tst_pixel(pixels, zox_tst_tb_size, bounds.x + 3, zox_tst_tb_size.y - 1 - (bounds.z + bounds.w) / 2);
        memcpy(zox_tst_tb_pixel, pixel, 3);
        zox_log("[tst] bounds [%i %i %i %i], its back's pixel [%i %i %i]", bounds.x, bounds.y, bounds.z, bounds.w, pixel[0], pixel[1], pixel[2]);
        zox_tst_tb_screen = pixels;
        return 1;
    }
    if (step == 1) {
        const int2 whole = zox_getv(canvas, LayoutSize);
        zox_tst_tb_cover = spawn_uic(world, prefab_element_frame, canvas, float2_half, int2_zero, whole, whole, zox_tst_ui_red, zox_tst_ui_red);
        zox_setv(zox_tst_tb_cover, Layer, 0);
        step = 2;
        settle = -20;
        return 0;
    }
    if (!step) {
        const entity quest = zox_new();
        zox_add(quest, Quest);
        zox_add(quest, SlayQuest);
        set_ZoxName(world, quest, "Slimes");
        zox_setv(quest, QuestValue, 0);
        zox_setv(quest, QuestTarget, 3);
        zox_set_parent(world, quest, zox_tst_ql_character);
        track_quest(world, zox_tst_ql_character, quest);
        step = 1;
        settle = 0;
        return 0;
    }
    return 1;
}

static void zox_tst_quest_tracker_back_check(ecs* world) {
    const entity e = zox_tst_tb_tracker;
    const TextData* text = zox_get(e, TextData);
    const int2 size = zox_getv(e, LayoutSize), texture = zox_getv(e, TextureSize);
    const int2 want = calculate_zext_size(text->value, text->length, zox_getv(e, TextFontSize), zox_getv(e, TextPadding), default_line_padding);
    zox_tst_check(text->length > 10, "the tracker has [%i] letters", text->length);
    zox_tst_check(int2_equals(size, want), "its back is [%ix%i], its words take [%ix%i]", size.x, size.y, want.x, want.y);
    zox_tst_check(int2_equals(texture, size) && zox_get(e, TextureData)->length == size.x * size.y, "its texture is [%ix%i], [%i] pixels",
        texture.x, texture.y, zox_get(e, TextureData)->length);
    zox_tst_check(!zox_has(e, Invisible), "it's hidden");
    zox_tst_check(!(zox_tst_tb_pixel[0] > 150 && zox_tst_tb_pixel[1] < 60), "the game's picture is over its back, [%i %i %i] there",
        zox_tst_tb_pixel[0], zox_tst_tb_pixel[1], zox_tst_tb_pixel[2]);
    zox_tst_look("tracker", zox_tst_tb_screen, zox_tst_tb_size);
    free(zox_tst_tb_screen);
}
