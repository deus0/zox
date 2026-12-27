// a button on the screen as it's played by touch, an entity each: a game says which it has (add_touch_button), spawned
//  with the touch controls (ins/touch.c)
typedef struct {
    ClickEvent click;
    float2 corner;          // of the screen: a top one's are half sized and side by side, a bottom one's over each other
    byte place;             // from its corner, 0 in it
    const char* picture;    // a texture's file name
    entity graph;           // or what draws its icon, in the theme's colours (texture_graph_arrow ..)
} TouchButton;
zoxc_custom(TouchButton);

entity add_touch_button(ecs* world, TouchButton data) {
    const entity e = zox_new();
    zox_name("touch_button");
    zox_set_data(e, TouchButton, data);
    return e;
}
