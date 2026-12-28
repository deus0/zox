// A turret's head drawn as its base is: its light, its fade in and its detail
void turret_look_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in_up(Brightness);
    zox_sys_in_up(BlockBrightness);
    zox_sys_in_up(MeshFade);
    zox_sys_in_up(RenderDepth);
    zox_sys_out(Brightness);
    zox_sys_out(BlockBrightness);
    zox_sys_out(MeshFade);
    zox_sys_in(RenderDepth);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDepth, depth);
        zox_sys_o(Brightness, brightness);
        zox_sys_o(BlockBrightness, glow);
        zox_sys_o(MeshFade, fade);
        brightness->value = up_Brightness->value;
        glow->value = up_BlockBrightness->value;
        fade->value = up_MeshFade->value;
        if (depth->value != up_RenderDepth->value) {
            zox_setv(e, RenderDepth, up_RenderDepth->value);    // its mesh follows (instance_depth_event)
        }
    }
    zox_sys_on_end();
} zoxd_system(turret_look_system);
