// a texture's pixels put on a section once they're drawn, in its material's colour. Every section has its own, as every textured mesh does
static byte builder_texture_take(ecs* world, entity texture, color tint, TextureData* data, int2* size) {
    const TextureData* from = zox_valid(texture) && !zox_has(texture, Generate) ? zox_get(texture, TextureData) : NULL;
    if (!from || !from->length) {
        return 0;
    }
    *size = zox_getv(texture, TextureSize);
    resize_TextureData(data, from->length);
    for (int i = 0; i < from->length; i++) {
        const color c = from->value[i];
        data->value[i] = (color) { c.r * tint.r / 255, c.g * tint.g / 255, c.b * tint.b / 255, c.a };
    }
    return 1;
}

void builder_texture_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(FillColor);
    zox_sys_out(TextureData);
    zox_sys_out(TextureSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(FillColor, fill);
        zox_sys_o(TextureData, data);
        zox_sys_o(TextureSize, size);
        if (builder_texture_take(world, zox_get_link(world, e, TextureLink), fill->value, data, &size->value)) {
            zox_remove(e, BuilderTextureWaits);
            zox_remove(e, Invisible);
            zox_add(e, TextureDirty);
        }
    }
    zox_sys_on_end();
} zoxd_system(builder_texture_system);
