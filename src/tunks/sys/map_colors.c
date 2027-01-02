// makes the top down colours a tunk was asked for (TunkMapColorsAsked), once its chunks are generated (fun/map_colors.c)
void tunk_map_colors_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Chunk3Stack);
    zox_sys_out(TunkMapColors);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Chunk3Stack, stack);
        zox_sys_o(TunkMapColors, colors);
        if (colors->length || tunk_map_colors_make(world, stack, colors)) {
            zox_remove(e, TunkMapColorsAsked);
        }
    }
    zox_sys_on_end();
} zoxd_system(tunk_map_colors_system);
