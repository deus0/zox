// a text in a box of its own over someone, any lines of it: its font's size and the box in the same pixels, scale the box's height in metres
entity2 spawn_box3(
    ecs *world,
    const char* text,
    byte font_size,
    int2 canvas_size,
    byte2 padding,
    byte alignment,
    color fill,
    color outline,
    color font_fill,
    color font_outline,
    float scale,
    entity owner,
    byte place,
    entity text_prefab)     // prefab_text3, or prefab_text3_mapped: one mesh from a glyph map
{
    entity2 output = { };
    float3 spawn_position = float3_zero;
    entity e = spawn_canvas3(
        world,
        prefab_canvas3,
        spawn_position,
        scale,
        canvas_size);
    zox_set_unique_name(e, "label3");
    output.x = e;
    {
        entity panel = spawn_uic(
            world,
            prefab_frame3,
            e,
            float2_centre,
            int2_zero,
            canvas_size,
            canvas_size,
            fill,
            outline);
        {
            entity e2 = spawn_text(
                world,
                text_prefab,
                panel,
                int2_zero,
                alignment == zox_alignment_top_left ? (float2) { 0, 1 } : float2_centre,
                font_size,
                alignment,
                padding,
                text,
                font_fill,
                font_outline);
            zox_setv(e2, LayoutSize, canvas_size);
            zox_setv(e2, Layer, 1);
            output.y = e2;
        }
    }
    canvas3_follow(world, e, owner, place);
    return output;
}

// one line of it, the box as long
entity2 spawn_label3(
    ecs *world,
    const char* text,
    byte font_size,
    color fill,
    color outline,
    color font_fill,
    color font_outline,
    float scale,
    entity owner,
    byte place,
    entity text_prefab)     // prefab_text3, or prefab_text3_mapped: one mesh from a glyph map
{
    const byte2 padding = byte2_single(12);
    const int2 size = { strlen(text) * font_size + padding.x * 2, font_size + padding.y * 2 };
    return spawn_box3(world, text, font_size, size, padding, zox_alignment_centre, fill, outline, font_fill, font_outline, scale, owner, place, text_prefab);
}
