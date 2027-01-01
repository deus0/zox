// what each line of a level's file takes (nodes/com/lines.c): metres, y up. A place is the middle of a thing's bottom
#define level_line_number(name, role, value) { name, &zox_id(role), tool_float, value }
#define level_line_at { "at", &zox_id(PinPosition), tool_float3, "0,0,0" }
#define level_line_size(value) { "size", &zox_id(PinSize), tool_float3, value }
#define level_line_signal { "signal", &zox_id(PinCount), tool_byte, "1" }
#define level_line_signal_none { "signal", &zox_id(PinCount), tool_byte, "0" }
#define level_line_kind { "kind", &zox_id(PinKind), tool_text }
#define level_line_tells { "tells", &zox_id(PinTells), tool_text }
#define level_line_yes(name, role, value) { name, &zox_id(role), tool_byte, value, 0, level_yes_words }
#define level_line_look { "look", &zox_id(PinCalled), tool_text }
#define level_line_frame { "frame", &zox_id(PinC), tool_text }      // what of it stays where it is
static const char* const level_yes_words[] = { "no", "yes", NULL };
static const char* const level_wall_words[] = { "none", "walls", "north", "south", "east", "west", "all", NULL };    // which take portals: north +z, east +x
static const char* const level_power_words[] = { "all", "any", "stays", "once", NULL };      // once: any one of them, and then it stays
static const char* const level_press_words[] = { "any", "crate", "all", "told", NULL };

static const NodeLineInput level_line_place[] = { level_line_at };
static const NodeLineInput level_line_room[] = { level_line_at, level_line_size("8,4,8"), level_line_number("thick", PinA, "0.5"),
    { "portals", &zox_id(PinB), tool_byte, "none", 0, level_wall_words } };
static const NodeLineInput level_line_box[] = { level_line_at, level_line_size("1,1,1"), level_line_number("tilt", PinA, "0"),
    level_line_yes("portals", PinB, "no"), level_line_number("turn", PinC, "0") };
static const NodeLineInput level_line_build[] = { { "from", &zox_id(PinCalled), tool_text, NULL, node_line_needed },
    level_line_at, level_line_number("turn", PinC, "0"), level_line_yes("portals", PinB, "no"), level_line_signal_none };
static const NodeLineInput level_line_doorway[] = { level_line_at, level_line_size("2,2.5,2") };
static const NodeLineInput level_line_door[] = { level_line_at, level_line_size("2,2.5,0.3"), level_line_signal, level_line_number("rise", PinA, "2.4"),
    level_line_number("seconds", PinB, "0.8"), level_line_number("slide", PinC, "0"), level_line_look,
    { "power", &zox_id(PinD), tool_byte, "all", .words = level_power_words } };
static const NodeLineInput level_line_lift[] = { level_line_at, level_line_size("2,0.2,2"), level_line_signal, level_line_number("rise", PinA, "3"),
    level_line_number("seconds", PinB, "3"), level_line_look, level_line_frame };
static const NodeLineInput level_line_switch[] = { level_line_at, level_line_size("1.2,0.06,1.2"), level_line_signal,
    { "by", &zox_id(PinA), tool_byte, "any", 0, level_press_words }, level_line_yes("stays", PinB, "no"), level_line_look, level_line_frame,
    level_line_kind, level_line_tells };
static const NodeLineInput level_line_crate[] = { level_line_at, level_line_size("0.5,0.5,0.5"), level_line_number("mass", PinA, "6"), level_line_look,
    level_line_yes("alone", PinB, "no"), level_line_kind, level_line_yes("made", PinD, "no") };
static const NodeLineInput level_line_button[] = { level_line_at, level_line_size("0.3,0.3,0.12"), level_line_signal, level_line_number("seconds", PinB, "0"),
    level_line_number("turn", PinD, "0"), level_line_look, level_line_frame, level_line_tells };
static const NodeLineInput level_line_wire[] = { { "path", &zox_id(PinPoints), tool_float3, NULL, node_line_needed, .most = 16 }, level_line_signal };
static const NodeLineInput level_line_field[] = { level_line_at, level_line_size("2,3,2"), { "push", &zox_id(PinD), tool_float3, "0,1.5,0" }, level_line_signal_none, level_line_look };
static const NodeLineInput level_line_turret[] = { level_line_at, level_line_number("turn", PinC, "0"), level_line_number("reach", PinA, "10"), level_line_number("wide", PinB, "20"),
    level_line_signal_none, level_line_look };
static const NodeLineInput level_line_maker[] = { level_line_at, level_line_size("0.9,0.9,0.9"), { "takes", &zox_id(PinTakes), tool_text, NULL, node_line_needed },
    { "gives", &zox_id(PinGives), tool_text, NULL, node_line_needed }, level_line_number("seconds", PinA, "2"), level_line_number("burns", PinB, "0"), level_line_signal_none,
    level_line_look, { "lit", &zox_id(PinC), tool_text } };
static const NodeLineInput level_line_portal[] = { level_line_at, level_line_size("1.2,2,0"), level_line_number("turn", PinC, "0"),
    { "pair", &zox_id(PinA), tool_byte, "1" }, { "signal", &zox_id(PinCount), tool_byte, "0" } };
static const NodeLineInput level_line_spot[] = { level_line_at };

static entity spawn_level_graph(ecs* world, const char* name) {
    const entity graph = spawn_nodegraph(world, 0, name);
    zox_add(graph, LevelGraph);
    return graph;
}

static entity spawn_level_node(ecs* world, entity kind) {
    zox_instance(prefab_node);
    zox_name("node_level");
    zox_add_id(e, kind);
    char name[32];
    node_kind_word(world, kind, name, sizeof(name));
    set_ZoxName(world, e, name);
    return e;
}

#define level_line(kind, list) { &zox_id(kind), { &zox_id(LevelGraph), list, sizeof(list) / sizeof(*list) } }

static void set_level_lines(ecs* world) {
    const struct { entity* kind; NodeLine line; } kinds[] = {
        { &zox_id(LevelGraph), { &zox_id(LevelGraph), .word = "level", .seeds = 1, .begin = spawn_level_graph, .node = spawn_level_node } },
        level_line(LevelPlaceNode, level_line_place), level_line(LevelRoomNode, level_line_room), level_line(LevelBoxNode, level_line_box),
        level_line(LevelBuildNode, level_line_build), level_line(LevelDoorwayNode, level_line_doorway), level_line(LevelDoorNode, level_line_door), level_line(LevelLiftNode, level_line_lift),
        level_line(LevelSwitchNode, level_line_switch), level_line(LevelCrateNode, level_line_crate), level_line(LevelSpawnNode, level_line_spot),
        level_line(LevelButtonNode, level_line_button), level_line(LevelWireNode, level_line_wire), level_line(LevelFieldNode, level_line_field),
        level_line(LevelTurretNode, level_line_turret), level_line(LevelMakerNode, level_line_maker),
        level_line(LevelWayNode, level_line_spot), level_line(LevelPortalNode, level_line_portal),
        { &zox_id(LevelGraphNode), { &zox_id(LevelGraph), node_line_another_in, 1, .another = 1 } },
    };
    for (size_t i = 0; i < sizeof(kinds) / sizeof(*kinds); i++) {
        zox_set_ptr(*kinds[i].kind, NodeLine, kinds[i].line);
    }
}
