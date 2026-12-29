// a ware's mesh lit as its display is, its vode two above it (relight_block_voxes lights that), a potion's glass as the mesh it's on
void ware_light_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in_up(Brightness);
    zox_sys_in_up(BlockBrightness);
    zox_sys_out(Brightness);
    zox_sys_out(BlockBrightness);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(Brightness, brightness);
        zox_sys_o(BlockBrightness, glow);
        brightness->value = up_Brightness->value;
        glow->value = up_BlockBrightness->value;
    }
    zox_sys_on_end();
} zoxd_system(ware_light_system);
