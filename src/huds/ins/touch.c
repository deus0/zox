// the touch buttons' size: at most a seventh of the screen's short side, on a small screen (or a big ui_scale) the
//  buttons covered most of it, every touch hit one, no joysticks (ints: as bytes 66 * ui_scale wrapped from ui_scale 4)
static inline int touch_button_size(ecs* world, entity canvas) {
    const int2 canvas_size = zox_getv(canvas, LayoutSize);
    const int short_side = int_min(canvas_size.x, canvas_size.y);
    const int size = 66 * ui_scale;
    return short_side > 0 && size > short_side / 7 ? short_side / 7 : size;
}

// the top left row (pause, game menus): half sized, they aren't play; the stat bars go under it
static inline int touch_top_row_height(ecs* world, entity canvas) {
    const int size = touch_button_size(world, canvas) / 2;
    return size + size * 8 / 33;
}

// a stat panel's top at top (pixels down from the canvas top), keeping its size
void touch_place_statbars(ecs* world, entity statbars, int top) {
    if (!zox_valid(statbars)) {
        return;
    }
    int2 position = zox_getv(statbars, LayoutPosition);
    position.y = -top - zox_getv(statbars, LayoutSize).y / 2;
    zox_setv(statbars, LayoutPosition, position);
}

// where a button's middle is from its corner (its anchor), pixels
static int2 touch_button_place(const TouchButton* button, int size) {
    const byte top = button->corner.y != 0;
    const int padding = size * 8 / (top ? 33 : 66);
    const int margin = top ? padding : (int) (size * 0.4f);
    const int step = button->place * (size + padding);
    const int2 at = { margin + size / 2 + (top ? step : 0), margin + size / 2 + (top ? 0 : step) };
    return (int2) { button->corner.x != 0 ? -at.x : at.x, top ? -at.y : at.y };
}

// how far a bottom corner's buttons are lifted, to clear what's along the bottom (TouchAvoid, the actionbar): all of
//  them as far, each lifted on its own two sat in one place on a narrow screen
static int touch_buttons_lift(ecs* world, entity avoid, int2 first, int size) {
    if (!zox_valid(avoid)) {
        return 0;
    }
    const int2 at = zox_getv(avoid, LayoutPosition), avoid_size = zox_getv(avoid, LayoutSize);
    const byte over = first.x + size / 2 > at.x - avoid_size.x / 2 && first.x - size / 2 < at.x + avoid_size.x / 2;
    return over ? int_max(0, at.y + avoid_size.y / 2 - (first.y - size / 2) + size * 8 / 66) : 0;
}

static entity spawn_touch_button(ecs* world, entity menu, entity canvas, const TouchButton* button, byte layer) {
    const color fill = { 15, 15, 15, 80 }, outline = { 40, 40, 40, 130 };
    const byte top = button->corner.y != 0;
    const int size = touch_button_size(world, canvas) / (top ? 2 : 1);     // the top ones aren't play
    int2 position = touch_button_place(button, size);
    if (!top) {
        TouchButton first = *button;
        first.place = 0;
        position.y += touch_buttons_lift(world, zox_get_child_by_id(world, canvas, zox_id(TouchAvoid)),
            touch_button_place(&first, size), size);
    }
    const entity texture = button->picture ? string_hashmap_get(files_hashmap_textures, new_string_data(button->picture)) : 0;
    const entity e = spawn_button_icon(world, prefab_button, texture, canvas, menu, position, int2_single(size),
        button->corner, layer, fill, outline, 0, button->click, size * 8 / 66);
    zox_add(e, ClickOnPress);   // jump, attack.. act as soon as they're touched
    if (button->graph) {
        const int2 icon_size = int2_single(size / 2);
        const entity icon = spawn_uic(world, prefab_element, e, float2_half, int2_zero, icon_size, icon_size,
            style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button)));
        zox_setv(icon, Layer, layer + 2);
        zox_add(icon, NodeGraphLinker);
        zox_link(world, icon, NodeGraphLink, button->graph);
        zox_setv(icon, OutlineThickness, icon_size.y >= 16 ? 2 : 1);
        zox_add(icon, Generate);
    }
    return e;
}

// the buttons the game has (TouchButton). Actions are picked by tapping their icon in the actionbar (actions/ui/fun
//  touch_select_action)
entity spawn_menu_game_touch(ecs *world, entity p, entity player, entity canvas) {
    (void) player;
    const byte layer = max_layers2D - 10;
    entity menu = spawn_layout2_on_canvas(world, p, canvas, int2_zero, zox_getv(canvas, LayoutSize), float2_half);
    zox_set_unique_name(menu, "menu_game_touch");
    zox_each_begin(TouchButton);
        spawn_touch_button(world, menu, canvas, zox_get(e, TouchButton), layer + 1);
    zox_each_end();
    return menu;
}

// called from game state changes
void spawn_in_game_ui_touch(
    ecs *world,
    entity player,
    entity canvas)
{
    if (!zox_valid(canvas)) {
        return;
    }
    entity menu = zox_get_child_by_id(
        world,
        canvas,
        zox_id(MenuPlayTouch));
    if (zox_valid(menu)) {
        zox_log("touch ui already exists");
        return;
    }
    spawn_menu_game_touch(world, prefab_menu_play_touch, player, canvas);
}

void dispose_menu_game_touch(ecs *world, entity player) {
    if (!zox_valid(player)) {
        return;
    }
    entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return;
    }
    entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuPlayTouch));
    if (zox_valid(menu)) {
        zox_delete(menu);
    }
}
