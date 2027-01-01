// tst: builder_preview, a build's graph previewed for an editor (ins/preview.c)
//  - what makes or changes a shape has a picture of it, a material one of its colour, a transform none
//  - a wall's fills its picture, clear round it; its doorway cut, less of it's covered; given a blue below, it's bluer
//  - a picture of all of it on the preview, and nothing of it spawned in the world
//  - a copy of it previewed, as an editor does: its name still finds the graph itself
//  - run: bash bsh/tst.sh builder_preview --module builder
static int builder_tst_preview_step;
static entity builder_tst_previewed, builder_tst_preview, builder_tst_copy;

static byte builder_preview_ready(ecs* world) {
    switch (builder_tst_preview_step++) {
        case 0: {
            char text[2048];
            snprintf(text, sizeof(text), "%.*sgenerate mesh posts of=post\n", (int) (strstr(builder_tst_text, "generate mesh post one") - builder_tst_text), builder_tst_text);
            int wrong = 0;
            builder_tst_previewed = builder_tst_load(world, text, &wrong);
            zox_tst_check(builder_tst_previewed, "its file is wrong at line [%i]", wrong);
            return 0;
        }
        case 1:
            builder_tst_preview = node_preview_spawn(world, builder_tst_previewed, 0, 1);
            builder_tst_copy = clone_nodegraph_for_preview(world, builder_tst_previewed, builder_tst_preview);
            return 0;
        case 2:
            node_preview_spawn(world, builder_tst_copy, builder_tst_preview, 1);
            return 0;
    }
    zox_tst_waiting = "its preview's run";
    return !zox_count_types(Generating) && zox_get_link(world, builder_tst_preview, TextureLink);
}

// of a picture: how many pixels are covered, and how blue they are for their red
static int builder_tst_picture(ecs* world, entity of, float* blue) {
    const entity texture = of ? zox_get_link(world, of, TextureLink) : 0;
    const TextureData* pixels = texture ? zox_get(texture, TextureData) : NULL;
    int covered = 0, reds = 1, blues = 1;
    for (uint i = 0; pixels && i < pixels->length; i++) {
        covered += pixels->value[i].a > 127;
        reds += pixels->value[i].a ? pixels->value[i].r : 0;
        blues += pixels->value[i].a ? pixels->value[i].b : 0;
    }
    *blue = blues / (float) reds;
    return covered;
}

static void builder_preview_check(ecs* world) {
    enum { box, cut, slice, blue, applied, normals, mesh, there };
    int covered[16] = { 0 }, count = 0;
    float blues[16] = { 0 };
    for (entity node = zox_get_link(world, builder_tst_previewed, NodeLink); zox_valid(node) && count < 16; node = zox_get_link(world, node, NodeLink)) {
        covered[count] = builder_tst_picture(world, find_node_snapshot(world, builder_tst_preview, node), &blues[count]);
        count++;
    }
    const int all = builder_picture_size * builder_picture_size;
    zox_tst_check(count == 12, "it has [%i] steps", count);
    for (int i = 0; i < count; i++) {
        zox_tst_check(i == there ? !covered[i] : covered[i] > all / 20 && covered[i] < all, "step [%i]'s picture has [%i] pixels covered of [%i]", i, covered[i], all);
    }
    zox_tst_check(covered[cut] < covered[box], "a doorway cut, its wall still covers [%i] pixels of [%i]", covered[cut], covered[box]);
    zox_tst_check(blues[blue] > 3 && blues[applied] > blues[slice] * 1.05f, "blue is [%f] blue, a wall given it [%f] for [%f]", blues[blue], blues[applied], blues[slice]);
    float any;
    zox_tst_check(builder_tst_picture(world, builder_tst_preview, &any) > all / 20, "there's no picture of all of it");
    zox_tst_check(builder_graph_find(world, zox_get(builder_tst_previewed, ZoxName)->value) == builder_tst_previewed, "its name finds the copy an editor previews");
    zox_tst_check(!zox_count_types(BuilderPiece), "a preview put pieces in the world");
    zox_delete(builder_tst_preview);
    zox_delete(builder_tst_previewed);
}
