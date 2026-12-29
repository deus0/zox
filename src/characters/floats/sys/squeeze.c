// a floating one's bell, narrower and taller as it closes: what hangs from it is taken along (muscles/sys/bodies.c)
void float_squeeze_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in_up(FloatPulse);
    zox_sys_out(LocalScale3);
    const float closed = float_closed(up_FloatPulse->value);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(LocalScale3, scale);
        scale->value = (float3) { 1 - float_squeeze.x * closed, 1 + float_squeeze.y * closed, 1 - float_squeeze.x * closed };
    }
    zox_sys_on_end();
} zoxd_system(float_squeeze_system);
