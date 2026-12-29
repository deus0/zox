// tst: texture_parts, a graph of parts is drawn where it's written, whatever the texture's size
//  - a box at 8 8 of 16 16 (32nds) fills the middle quarter of a texture of 16 and of 32, a limb turned forward reaches right
//    of where it hangs, a part not shown isn't there
static void texture_parts_float2(ecs* world, entity node, entity role, float2 value) {
    const entity e = spawn_node_input(world, node, role, 0, 0);
    zox_setv(e, Float2Value, value);
}

static void zox_tst_texture_parts_check(ecs* world) {
    const color red = { 200, 0, 0, 255 }, blue = { 0, 0, 200, 255 }, green = { 0, 200, 0, 255 };
    const entity graph = texture_graph(world, "texture_parts_tst");
    entity last = 0;
    texture_node_color(world, texture_graph_node(world, graph, &last, zox_id(FillNode)), zox_id(PinColor), color_clear);
    const entity box = texture_graph_node(world, graph, &last, zox_id(TextureBoxNode));
    texture_node_color(world, box, zox_id(PinColor), red);
    texture_parts_float2(world, box, zox_id(PinPosition), (float2) { 8, 8 });
    texture_parts_float2(world, box, zox_id(PinSize), (float2) { 16, 16 });
    const entity limb = texture_graph_node(world, graph, &last, zox_id(TextureLimbNode));
    texture_node_color(world, limb, zox_id(PinColor), blue);
    texture_parts_float2(world, limb, zox_id(PinPosition), (float2) { 16, 28 });
    texture_parts_float2(world, limb, zox_id(PinSize), (float2) { 4, 12 });
    texture_node_float(world, limb, zox_id(PinTurn), 90);
    const entity hidden = texture_graph_node(world, graph, &last, zox_id(TextureBoxNode));
    texture_node_color(world, hidden, zox_id(PinColor), green);
    texture_parts_float2(world, hidden, zox_id(PinSize), (float2) { 32, 32 });
    const entity shown = spawn_node_input(world, hidden, zox_id(PinShown), 0, 0);
    zox_setv(shown, ByteValue, 0);
    texture_graph_node(world, graph, &last, zox_id(TextureOutputNode));
    for (int length = 16; length <= 32; length *= 2) {
        const int2 size = int2_single(length);
        const entity e = spawn_texture(world, prefab_texture, size);
        TextureData data = { 0 };
        texture_stack_run(world, e, graph, &data, size);
        int reds = 0, right = 0, left = 0, greens = 0;
        for (int i = 0; i < data.length; i++) {
            const color c = data.value[i];
            const int2 at = { i % length, i / length };
            const byte middle = at.x >= length / 4 && at.x < length * 3 / 4 && at.y >= length / 4 && at.y < length * 3 / 4;
            reds += color_equal(c, red) ? (middle ? 1 : -length * length) : 0;
            right += color_equal(c, blue) && at.x >= length * 5 / 8;
            left += color_equal(c, blue) && at.x < length * 3 / 8;
            greens += color_equal(c, green);
        }
        zox_tst_check(reds == length * length / 4, "at [%i] the box covers [%i] pixels", length, reds);
        zox_tst_check(right && !left, "at [%i] the limb has [%i] pixels right and [%i] left", length, right, left);
        zox_tst_check(!greens, "at [%i] a part not shown is drawn", length);
        dispose_TextureData(&data);
        zox_delete(e);
    }
    zox_delete(graph);
}
