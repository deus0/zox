// The nodegraph window: a graph's nodes as panels and its links as lines, in a pan view (ui fun/pan.c: right drag
//  pans, the wheel zooms), its variables in a panel of their own over it (ins/variables.c), a picture's in a list left of them
//  - opened from the inspector's "open graph" row on a nodegraph or a node in one (get_nodegraph_root)
//  - laid out from the graph's starts: a column a step along, each node once, in the column it's first reached,
//    wrapping into bands past 8 columns
//  - a panel's click inspects its node; a link to a NodeTrue node is green, to a NodeFalse red
//  - pins on its panels' edges (inputs left, outputs right) and wires to them: click an output or a variable, then an
//    input, to wire it (a created node goes in just before the node it feeds)
//  - a pin that reads or writes a variable names it in a tag on the pin, no wire drawn to the list; the tag clicked
//    shows the variable and lights up each place it's used
//  - its wires go round the cards and beside each other (fun/nodegraph_route.c)
//  - nodes, variables and pins dragged: moved, placed, wired (eve/nodegraph_drag.c); by lines: /graph (eve/graph_command.c)
//  - a right click (released without dragging) opens a create menu: a variable, or a kind of node a module registered
//    (add_graph_node_kind); new and moved nodes retain their authored NodegraphPlace
//  - a model graph's preview (node_preview_spawn): run on a model of its own, each node's step an icon beneath it, the
//    clicked node's bigger; its menu has its next seed and folds the icons away
//  - a sound graph's: each node's wave, clicked it plays the sound as far as that node (wave.c)
//  - a right click on a node or variable: delete it; a variable clicked: its name and value to type in under it (Enter sets them)
//  - its menu saves the graph to res/graphs/<name>.graph (nodes/fun/save.c) and opens the saved one
//  - its parts: collect (the graph's nodes in columns), value (pins and values as text), layout (places and sizes),
//    edit (links and wires changed), elements (buttons, sockets and fields), wave (sounds), fill (it all drawn), window (opened,
//    fitted and redrawn), preview (its run), click (what a click does), menu
#define nodegraph_view_max 128
#define nodegraph_view_wrap 8           // columns a band
#define nodegraph_view_panel ((int2) { 120, 28 })
#define nodegraph_view_pin ((int2) { 76, 22 })
#define nodegraph_view_font 16
#define nodegraph_view_icon 80
#define nodegraph_result_icon 160
#define nodegraph_wave_size ((int2) { 200, 96 })
#define nodegraph_title_offset 24
#define nodegraph_pin_font 13
#define nodegraph_read_zoom 0.8f     // under it a pin's name is too small to read
#define nodegraph_pin_step 28
#define nodegraph_variable_step 34      // a variable's row in a picture's list
#define nodegraph_variables_width 240   // the variables' panel (ins/variables.c)
#define nodegraph_variables_margin 8
static const color nodegraph_socket_color = { 210, 221, 239, 255 };     // an execution socket, the start's wires
static const color nodegraph_chosen_color = { 255, 211, 108, 255 };     // the socket it's wiring from
static const color nodegraph_execution_color = { 155, 174, 206, 255 };  // a node to its next
static const color nodegraph_variable_color = { 170, 150, 60, 255 };

// what a menu's item does past the kinds of node (NodegraphMenuKind)
#define nodegraph_menu_place 241        // its Target, a variable, placed on the view
#define nodegraph_menu_float3 242       // to color: a variable of a type (nodegraph_variable_types)
#define nodegraph_menu_range 243
#define nodegraph_menu_byte 244
#define nodegraph_menu_int 245
#define nodegraph_menu_float 246
#define nodegraph_menu_color 247
#define nodegraph_menu_disconnect 248
#define nodegraph_menu_move 249
#define nodegraph_menu_delete 250       // its Target, a node, a variable or a placed one
#define nodegraph_menu_seed 251         // the preview's next seed
#define nodegraph_menu_steps 252        // the steps' icons folded away, or back
#define nodegraph_menu_save 253         // the graph saved to its file (nodegraph_file)
#define nodegraph_menu_open 254         // its file loaded, the window showing it

// a variable's types, as the menus, the variables' panel and /graph name them
typedef struct {
    const char* name;
    byte kind;                          // NodegraphMenuKind
    color tint;                         // as its pins (nodegraph_pin_info)
} NodegraphVariableType;
static const NodegraphVariableType nodegraph_variable_types[] = {
    { "vector", 0, { 174, 149, 248, 255 } },
    { "byte", nodegraph_menu_byte, { 112, 188, 247, 255 } },
    { "integer", nodegraph_menu_int, { 112, 188, 247, 255 } },
    { "float", nodegraph_menu_float, { 109, 220, 175, 255 } },
    { "color", nodegraph_menu_color, { 235, 145, 200, 255 } },
    { "float vector", nodegraph_menu_float3, { 174, 149, 248, 255 } },
    { "range", nodegraph_menu_range, { 174, 149, 248, 255 } },     // least and most
};
#define nodegraph_variable_types_count (sizeof(nodegraph_variable_types) / sizeof(*nodegraph_variable_types))

entity nodegraph_variables_list(ecs* world, entity view);
void nodegraph_window_refresh(ecs* world, entity window);
void nodegraph_window_preview(ecs* world, entity window, entity graph, lint seed);
entity spawn_nodegraph_window(ecs* world, entity canvas, entity graph);
void button_event_nodegraph_node(ecs* world, ClickEventData event);
void button_event_nodegraph_pin(ecs* world, ClickEventData event);
void button_event_nodegraph_variable(ecs* world, ClickEventData event);
static void button_event_nodegraph_reference(ecs* world, ClickEventData event);
static void button_event_nodegraph_start(ecs* world, ClickEventData event);
static void button_event_nodegraph_execution(ecs* world, ClickEventData event);
static void button_event_nodegraph_enum(ecs* world, ClickEventData event);
static void button_event_nodegraph_property_toggle(ecs* world, ClickEventData event);
static void button_event_nodegraph_properties(ecs* world, ClickEventData event);
// what it asks of a brain opened in it (brains/)
byte brain_view_part(ecs* world, entity e);
void brain_view_starts(ecs* world, entity brain, entity_array_d* starts);
void brain_view_next(ecs* world, entity brain, entity e, entity_array_d* next);
void brain_view_loose(ecs* world, entity brain, entity_array_d* loose);
void brain_view_label(ecs* world, entity e, char* label, uint size);
void brain_view_opened(ecs* world, entity window, entity brain);
void brain_view_menu(ecs* world, entity list, entity brain, entity under, int2 at, byte up);
void brain_field_submit(ecs* world, entity window, entity field, const char* text);
#include "nodegraph_collect.c"
#include "nodegraph_value.c"
#include "nodegraph_layout.c"
#include "nodegraph_edit.c"
#include "nodegraph_elements.c"
#include "nodegraph_wave.c"
#include "nodegraph_fill.c"
#include "nodegraph_preview.c"
#include "nodegraph_window.c"
#include "nodegraph_click.c"
#include "nodegraph_menu.c"
