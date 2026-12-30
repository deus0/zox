// the control pipe's sees (control.c): what a 2D player's character senses (doc/modules/senses.md) and the ui it's shown, as lines
//  - sees at x y facing x y health n of n, in tiles, up is y
//  - enemy|ally|thing <name> x y seen|heard|known: tiles from it. One only heard has no name, one known was sensed before
//  - ground n, then n rows from the top, it's in the middle: # is solid, as its map shows
//  - button x y [text]: where to click | text [text]
//  - sees end
#define control_sees_size 16384
#define control_sees_ground 16      // tiles each way of the ground told
#define control_sees_sight 16       // tiles it sees ahead, in a cone of 120 degrees
#define control_sees_cone 0.5f
#define control_sees_hearing 8

// a ui's words, its children's too, a / between them
static void control_ui_words(ecs* world, entity e, char* out, size_t size) {
    if (zox_has(e, TextData)) {
        char* words = get_zext_text(zox_get(e, TextData));
        const size_t length = strlen(out);
        if (words && words[0]) {
            snprintf(out + length, size - length, "%s%s", length ? " / " : "", words);
        }
        free(words);
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            control_ui_words(world, it.entities[i], out, size);
        }
    }
}

static void control_sees_ui(ecs* world, const CanvasViewport* viewport, int height, entity e, char* out, size_t size) {
    if (zox_has(e, Invisible) || zox_has(e, Disabled)) {
        return;
    }
    char words[240] = "", text[300];
    if (zox_has(e, ClickEvent) && zox_getv(e, ClickEvent) && zox_has(e, Position2) && zox_has(e, LayoutSize)) {
        const int4 bounds = get_element_pointer_bounds(world, viewport, e, zox_getv(e, Position2), zox_getv(e, LayoutSize));
        control_ui_words(world, e, words, sizeof(words));
        snprintf(text, sizeof(text), "button %i %i [%s]", (bounds.x + bounds.y) / 2, height - (bounds.z + bounds.w) / 2, words);
        control_line(out, size, text);
        return;
    }
    if (zox_has(e, TextData)) {
        control_ui_words(world, e, words, sizeof(words));
        if (words[0]) {
            snprintf(text, sizeof(text), "text [%s]", words);
            control_line(out, size, text);
        }
        return;
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            control_sees_ui(world, viewport, height, it.entities[i], out, size);
        }
    }
}

static void control_sees_sensed(ecs* world, entity character, float2 at, float tile, char* out, size_t size) {
    char text[200];
    zox_each_linked(world, SenserLink, character, e) {
        const entity of = zox_get_link(world, e, SensedLink);
        if (!zox_valid(of) || zox_has(of, Dead)) {
            continue;
        }
        const float2 place = zox_getv(e, Position2);
        const byte body = zox_has(of, Character2D), ally = body && combat_allies(world, character, of), seen = zox_has(e, Seen), heard = zox_has(e, Heard);
        const entity item = zox_get_link(world, of, ItemLink);
        const entity named = zox_has(of, ZoxName) ? of : zox_valid(item) && zox_has(item, ZoxName) ? item : 0;
        const char* name = named ? zox_get(named, ZoxName)->value : zox_has(of, ExperienceValue) ? "shard" : "unnamed";
        snprintf(text, sizeof(text), "%s %s %.1f %.1f %s", ally ? "ally" : body ? "enemy" : "thing", !ally && !seen && heard ? "something" : name,
            (place.x - at.x) / tile, (place.y - at.y) / tile, seen ? "seen" : heard ? "heard" : "known");
        control_line(out, size, text);
    }
}

static void control_sees_tiles(ecs* world, entity terrain, int2 middle, char* out, size_t size) {
    enum { side = control_sees_ground * 2 + 1 };
    byte solid[side * side];
    read_solid_tiles(world, terrain, (int2) { middle.x - control_sees_ground, middle.y - control_sees_ground }, int2_single(side), solid);
    char row[side + 1];
    snprintf(row, sizeof(row), "ground %i", side);
    control_line(out, size, row);
    for (int y = side - 1; y >= 0; y--) {
        for (int x = 0; x < side; x++) {
            row[x] = solid[x + y * side] ? '#' : '.';
        }
        row[side] = 0;
        control_line(out, size, row);
    }
}

void control_sees(ecs* world, entity player, int height, char* out, size_t size) {
    const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
    const entity terrain = zox_valid(character) ? zox_get_link(world, character, TerrainLink) : 0;
    char text[200];
    if (zox_valid(terrain) && zox_has(character, Character2D)) {
        if (!zox_has(character, SightDistance)) {
            senses_add(world, character, control_sees_sight, control_sees_cone, control_sees_hearing);     // the next one tells what they got
        }
        const float tile = zox_getv(terrain, Scale1), turn = zox_getv(character, Rotation2);
        const float2 at = zox_getv(character, Position2);
        const entity health = zox_get_child_by_id(world, character, zox_id(StatHealth));
        snprintf(text, sizeof(text), "sees at %.1f %.1f facing %.2f %.2f health %.0f of %.0f", at.x / tile, at.y / tile, cosf(turn), -sinf(turn),
            zox_valid(health) ? zox_getv(health, StatValue) : 0, zox_valid(health) ? zox_getv(health, StatValueMax) : 0);
        control_line(out, size, text);
        control_sees_sensed(world, character, at, tile, out, size);
        control_sees_tiles(world, terrain, tile_at_position(at, tile), out, size);
    }
    // its own canvas, a paused game's shared one too
    entity canvases[4];
    const uint count = zox_valid(player) ? zox_get_links(world, player, CanvasLink, canvases, 4) : 0;
    for (uint i = 0; i < count && i < 4; i++) {
        CanvasViewport viewport;
        if (zox_valid(canvases[i]) && get_canvas_viewport(world, canvases[i], &viewport)) {
            control_sees_ui(world, &viewport, height, canvases[i], out, size);
        }
    }
    control_line(out, size, "sees end");
}
