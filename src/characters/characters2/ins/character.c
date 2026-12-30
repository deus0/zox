// the graph a 2D character is drawn by, 0 none. A game with more than one look sets its own
static entity find_graph_character2(ecs* world, entity e) {
    (void) e;
    return find_texture_graph(world, "character2");
}
entity (*find_character2_graph)(ecs*, entity) = &find_graph_character2;

// its picture: a group of flows by its graph (find_character2_graph: res/graphs/textures/character2.graph), else the game's own still one
//  (res/textures/characters/character2), with neither a circle in its kind's colours, else its realm's
//  theme's
static void character2_picture(ecs* world, entity e, entity prefab, entity realm) {
    const entity graph = zox_valid(realm) ? find_character2_graph(world, e) : 0;
    if (graph) {
        const lint seed = seed_of(zox_has(realm, Seed) ? zox_getv(realm, Seed) : 0, "character2", 0);
        zox_remove(e, TextureGPULink);      // its frames have theirs
        zox_setv(e, PictureScale, (float) zox_getv(graph, TextureSize).x / character2_pixels);
        zox_setv(e, Character2Doing, 255);
        zox_setv(e, PictureFlip, 0);
        zox_setv(e, Brightness, 1);         // its colours as they were picked
        add_flow_player(world, e, spawn_texture_group(world, realm, graph, seed));
        return;
    }
    const entity picture = string_hashmap_get(files_hashmap_textures, new_string_data("character2"));
    if (picture) {
        clone_texture_data(world, e, picture);
        return;
    }
    zox_add(e, Texture);
    zox_setv(e, TextureData, 0);
    zox_setv(e, TextureSize, character2DTextureSize);
    zox_setv(e, FillColor, zox_has(prefab, FillColor) ? zox_getv(prefab, FillColor) :
        find_color(world, realm, zox_id(ColorBase), zox_id(ColorLight), zox_id(ColorVivid), color_white));
    zox_setv(e, OutlineColor, zox_has(prefab, OutlineColor) ? zox_getv(prefab, OutlineColor) :
        find_color(world, realm, zox_id(ColorBase), zox_id(ColorDark), zox_id(ColorVivid), color_black));
    zox_setv(e, OutlineThickness, 1);
    set_texture_graph(world, e, texture_graph_circle);
}

// how it's drawn: a new one's and a loaded one's (none of it is saved)
void dress_character2(ecs* world, entity e, entity prefab, entity realm) {
    zox_add(e, PreInitialize);
    zox_setv(e, Brightness,
        0.8f + ((zox_rand() % 101) / 100.0f) * 0.6f);
    character2_picture(world, e, prefab, realm);
    // TODO: Just use global material here
    // (headless has no shaders)
    if (zox_valid(shader_textured2D)) {
        link_gpu_material(world, e, shader_textured2D);
    }
}

entity spawn_character2(
    ecs *world,
    entity prefab,
    entity realm,
    float2 position)
{
    zox_instance(prefab);
    zox_setv(e, Position2, position);
    dress_character2(world, e, prefab, realm);
    return e;
}

// a character that falls and jumps, a platformer's: its gravity down, no drag in the air, its walk's push stops it
void set_character2_jumper(ecs* world, entity e, float gravity) {
    zox_remove(e, Frictioned);
    zox_setv(e, Gravity2D, ((float2) { 0, -gravity }));
}
