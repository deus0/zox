// The editor windows' header icons, drawn here as pixels (white on clear, like the fold arrows)
enum { editor_icon_hierarchy, editor_icon_inspector, editor_icon_files, editor_icon_nodegraph, editor_icon_scene, editor_icon_texture, editor_icon_model, editor_icon_sound, editor_icons_count };
static entity editor_icons[editor_icons_count];

// is pixel x, y (from the bottom left, of a 15 square) lit in the icon
static byte editor_icon_pixel(int icon, int x, int y) {
    const int top = 14 - y;     // drawn from the top
    if (icon == editor_icon_hierarchy) {
        // a root, a line down from it, two children off the line
        const byte root = x >= 1 && x <= 5 && top >= 1 && top <= 4;
        const byte line = x == 3 && top >= 5 && top <= 11;
        const byte branches = (top == 7 || top == 11) && x >= 3 && x <= 7;
        const byte children = x >= 8 && x <= 13 && ((top >= 6 && top <= 8) || (top >= 10 && top <= 12));
        return root || line || branches || children;
    }
    if (icon == editor_icon_inspector) {
        // a list of properties: a dot and a line each
        const int row = top - 2;
        if (row < 0 || row > 10 || row % 4 == 3) {
            return 0;
        }
        return (x >= 1 && x <= 2) || (x >= 5 && x <= 13 - (row / 4) * 3);
    }
    if (icon == editor_icon_nodegraph) {
        // two boxes, a line from the first to the second
        const byte first = x >= 1 && x <= 5 && top >= 2 && top <= 6;
        const byte second = x >= 9 && x <= 13 && top >= 8 && top <= 12;
        const byte line = (top == 4 && x >= 6 && x <= 7) || (x == 7 && top >= 4 && top <= 10) || (top == 10 && x == 8);
        return first || second || line;
    }
    if (icon == editor_icon_scene) {
        // a camera: its body, the lens right of it, two reels over it
        const byte camera = x >= 1 && x <= 9 && top >= 6 && top <= 12;
        const byte lens = x >= 10 && x <= 13 && abs(top - 9) <= x - 10;
        const byte reels = top >= 2 && top <= 4 && ((x >= 1 && x <= 4) || (x >= 6 && x <= 9));
        return camera || lens || reels;
    }
    if (icon == editor_icon_texture) {
        return x >= 1 && x <= 12 && top >= 1 && top <= 12 && ((x - 1) / 3 + (top - 1) / 3) % 2 == 0;     // big pixels
    }
    if (icon == editor_icon_model) {
        // a cube: its front's edges, the back's off it up and right
        const byte front = x >= 1 && x <= 9 && top >= 5 && top <= 13 && (x == 1 || x == 9 || top == 5 || top == 13);
        const byte back = (top == 1 && x >= 5 && x <= 13) || (x == 13 && top >= 1 && top <= 9);
        const byte edges = x + top == 6 || (x + top == 14 && x >= 9) || (x + top == 22 && x >= 9 && x <= 13);
        return front || back || (edges && x <= 13);
    }
    if (icon == editor_icon_sound) {
        // a speaker: its box, its cone, two waves off it
        const byte speaker = (x >= 1 && x <= 3 && abs(top - 7) <= 2) || (x >= 4 && x <= 7 && abs(top - 7) <= x - 1);
        return speaker || (x == 9 && abs(top - 7) <= 2) || (x == 11 && abs(top - 7) <= 4) || (x == 13 && abs(top - 7) <= 6);
    }
    // a folder: its tab, then its body
    const byte tab = top >= 2 && top <= 3 && x >= 1 && x <= 6;
    const byte body = top >= 4 && top <= 12 && x >= 1 && x <= 13;
    const byte hollow = top >= 6 && top <= 10 && x >= 3 && x <= 11;
    return tab || (body && !hollow);
}

static void spawn_editor_icons(ecs* world) {
    const int side = 15;
    for (int icon = 0; icon < editor_icons_count; icon++) {
        const entity texture = spawn_texture(world, prefab_texture, int2_single(side));
        TextureData pixels = { 0 };
        initialize_TextureData(&pixels, side * side);
        for (int y = 0; y < side; y++) {
            for (int x = 0; x < side; x++) {
                pixels.value[y * side + x] = editor_icon_pixel(icon, x, y) ? editor_color_font : empty_color;
            }
        }
        zox_set_ptr(texture, TextureData, pixels);
        dispose_TextureData(&pixels);
        zox_setv(texture, TextureGPULink, 0);
        zox_add(texture, Initialize);
        zox_add(texture, TextureDirty);
        editor_icons[icon] = texture;
    }
}
