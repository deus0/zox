// tst: character2_circle, a 2D character of a game without a character2 picture shows a circle in its realm's colour
//  - a realm with a theme and no picture loaded: the middle is the theme's colour, the corners are clear
//  - run: bash bsh/tst.sh character2_circle --module characters
static entity zox_tst_c2_realm;
static entity zox_tst_c2_character;

static byte zox_tst_character2_circle_ready(ecs* world) {
    if (!zox_tst_c2_realm) {
        zox_tst_c2_realm = zox_new();
        spawn_color_theme(world, zox_tst_c2_realm, 666);
        return 0;
    }
    if (!zox_tst_c2_character) {
        zox_tst_c2_character = spawn_character2(world, prefab_character2, zox_tst_c2_realm, float2_zero);
        return 0;
    }
    zox_tst_waiting = "its picture to be drawn";
    return zox_has(zox_tst_c2_character, TextureData) && zox_get(zox_tst_c2_character, TextureData)->length;
}

static void zox_tst_character2_circle_check(ecs* world) {
    const TextureData* data = zox_get(zox_tst_c2_character, TextureData);
    const int2 size = zox_getv(zox_tst_c2_character, TextureSize);
    const color fill = find_color(world, zox_tst_c2_realm, zox_id(ColorBase), zox_id(ColorLight), zox_id(ColorVivid), color_white);
    zox_tst_check(data->length == size.x * size.y, "[%i] pixels of [%ix%i]", data->length, size.x, size.y);
    if (data->length != size.x * size.y) {
        return;
    }
    const color middle = data->value[size.y / 2 * size.x + size.x / 2];
    zox_tst_check(!color_equal(fill, color_white) && color_equal(middle, fill), "its middle is [%i %i %i %i], not the theme's [%i %i %i]",
        middle.r, middle.g, middle.b, middle.a, fill.r, fill.g, fill.b);
    zox_tst_check(!data->value[0].a && !data->value[data->length - 1].a, "its corners aren't clear");
    int filled = 0;
    for (int i = 0; i < data->length; i++) {
        filled += data->value[i].a != 0;
    }
    zox_tst_check(filled > data->length * 0.7f && filled < data->length * 0.85f, "[%i] of [%i] pixels are filled, a circle's are about 3 in 4",
        filled, data->length);
}
