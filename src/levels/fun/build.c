// A level built from its graph, a node at a time in the order they're written
//  - boxes are kept till the end, so a doorway can be cut in any before it, another file's too: two rooms side by side share one
//  - a signal's number is its file's own: a switch powers the doors and lifts of its file with its number
#define level_shade_portals 225     // what takes portals is light, the rest dark
#define level_shade_floor 130
#define level_shade_wall 95
#define level_kinds_most 32

typedef struct {
    obb box;
    float4 rotation;
    byte shade;
    byte portals;
    byte skip;
} level_box;

typedef struct {
    entity e;
    byte section, signal, powers;
    byte by;                // a switch's: who presses it
    byte lit;               // a wire's: the closest switch to its start lights it, not all of its signal
    float3 at;
} level_wire;

// a length of a wire, drawn once it's known which switch lights it
typedef struct {
    entity wire;
    float3 at;
    float4 turn;
    float length;
} level_light;

typedef struct {
    ecs* world;
    entity level;
    entity graph;           // the one that's run now
    entity theme;           // its realm's colours, 0 none
    byte alone;
    byte sections;          // files run so far
    level_box* boxes;
    level_wire* wires;
    level_light* lights;
    int boxes_count, boxes_held, wires_count, wires_held, lights_count;
    entity kinds[level_kinds_most];     // what its things are (LevelKind), each by its name
    char kinds_names[level_kinds_most][32];
    int kinds_count;
} level_build;

// where a file's things go
typedef struct {
    float3 place;
    byte section;
} level_file;

static void level_box_add(level_build* b, const level_box box) {
    if (b->boxes_count == b->boxes_held) {
        b->boxes_held = b->boxes_held ? b->boxes_held * 2 : 64;
        b->boxes = zox_realloc(b->boxes, b->boxes_held * sizeof(level_box));
    }
    b->boxes[b->boxes_count++] = box;
}

static void level_wire_add(level_build* b, const level_wire wire) {
    if (b->wires_count == b->wires_held) {
        b->wires_held = b->wires_held ? b->wires_held * 2 : 16;
        b->wires = zox_realloc(b->wires, b->wires_held * sizeof(level_wire));
    }
    b->wires[b->wires_count++] = wire;
}

// what a thing is, by its name: an entity of its level, the same for all of that name. 0 no name
//  - its name is given too, the entity's own can't be read before the next merge
static entity level_kind(level_build* b, const char* name) {
    ecs* world = b->world;
    for (int i = 0; i < b->kinds_count; i++) {
        if (!strcmp(b->kinds_names[i], name)) {
            return b->kinds[i];
        }
    }
    if (!name[0] || b->kinds_count == level_kinds_most) {
        return 0;
    }
    const entity e = zox_new();
    set_ZoxName(world, e, name);
    zox_add(e, LevelKind);
    zox_set_parent(world, e, b->level);
    snprintf(b->kinds_names[b->kinds_count], sizeof(b->kinds_names[0]), "%s", name);
    return b->kinds[b->kinds_count++] = e;
}

static void level_tells(level_build* b, const StackRun* s, entity e) {
    ecs* world = b->world;
    TextValue words = { 0 };
    snprintf(words.value, sizeof(words.value), "%s", node_pin_text(world, s->step->node, zox_id(PinTells)));
    if (words.value[0]) {
        zox_add(e, LevelTells);
        zox_set_ptr(e, TextValue, words);
    }
}

static float level_float(const StackRun* s, entity role) {
    const FloatValue* value = stack_input(s, role, zox_id(FloatValue));
    return value ? value->value : 0;
}

static byte level_byte(const StackRun* s, entity role) {
    const ByteValue* value = stack_input(s, role, zox_id(ByteValue));
    return value ? value->value : 0;
}

static float3 level_float3(const StackRun* s, entity role) {
    const Float3Value* value = stack_input(s, role, zox_id(Float3Value));
    return value ? value->value : float3_zero;
}

// a box by the middle of its bottom
static level_box level_box_new(float3 at, float3 size, byte shade, byte portals) {
    at.y += size.y * 0.5f;
    return (level_box) { .box = obb_aligned(at, float3_scale(size, 0.5f)), .rotation = quaternion_identity,
        .shade = portals ? level_shade_portals : shade, .portals = portals };
}

// its size is what's inside its walls, its place the middle of its floor's top
static void level_room(level_build* b, const StackRun* s, float3 at) {
    const float3 size = level_float3(s, zox_id(PinSize));
    const float thick = level_float(s, zox_id(PinA)), half = thick * 0.5f;
    const byte portals = level_byte(s, zox_id(PinB));      // level_wall_words
    const byte whole = portals == 6;
    const float wide = size.x + thick * 2;
    level_box_add(b, level_box_new((float3) { at.x, at.y - thick, at.z }, (float3) { wide, thick, size.z + thick * 2 }, level_shade_floor, whole));
    level_box_add(b, level_box_new((float3) { at.x, at.y + size.y, at.z }, (float3) { wide, thick, size.z + thick * 2 }, level_shade_wall, whole));
    const float3 ways[4] = { { 0, 0, 1 }, { 0, 0, -1 }, { 1, 0, 0 }, { -1, 0, 0 } };
    for (byte i = 0; i < 4; i++) {
        const float3 middle = { at.x + ways[i].x * (size.x * 0.5f + half), at.y, at.z + ways[i].z * (size.z * 0.5f + half) };
        const float3 wall = i < 2 ? (float3) { wide, size.y, thick } : (float3) { thick, size.y, size.z };
        level_box_add(b, level_box_new(middle, wall, level_shade_wall, whole || portals == 1 || portals == i + 2));
    }
}

static void level_doorway(level_build* b, const StackRun* s, float3 at) {
    const level_box hole = level_box_new(at, level_float3(s, zox_id(PinSize)), 0, 0);
    const int count = b->boxes_count;
    for (int i = 0; i < count; i++) {
        const level_box was = b->boxes[i];
        float3 normal;
        float depth;
        if (was.skip || !obb_contact(&was.box, &hole.box, &normal, &depth)) {
            continue;
        }
        obb left[6];
        const int pieces = obb_cut(&was.box, &hole.box, left);
        b->boxes[i].skip = 1;
        for (int j = 0; j < pieces; j++) {
            level_box piece = was;
            piece.box = left[j];
            level_box_add(b, piece);
        }
    }
}

#define level_look_letters 128
// a plate's light by who presses it (level_press_words): a realm's own (levels/_.c), or these where it has no theme
static const struct { const char* role; color light; } level_presses[] = { { "press_any", { 235, 170, 50, 255 } }, { "press_crate", { 200, 80, 60, 255 } }, { "press_all", { 80, 200, 130, 255 } }, { "press_any", { 235, 170, 50, 255 } } };

static color_rgb level_press_color(ecs* world, entity level, byte by) {
    return color_to_color_rgb(color_of_role(world, find_color_theme_over(world, level), find_color_role(world, level_presses[by].role), level_presses[by].light, 0));
}

// the seed of what a node's file builds, by what it's called with its values: of a level with a seed, two lamps of one chamber are alike and another chamber's are
//  others, as are two desks given another mug each. 0 none
static int level_look_seed(ecs* world, entity graph, const char* called) {
    if (!zox_has(graph, Seed) || strstr(called, " seed=")) {
        return 0;
    }
    char key[node_line_size];
    snprintf(key, sizeof(key), "%s %s", zox_get(graph, ZoxName)->value, called);
    return 1 + (uint) seed_of(zox_getv(graph, Seed), key, 0) % 998;
}

// the build a node of a graph's pin asks for with what it's given of the node, false for none: how far across it is, a plate's light, a lift's rise and thickness, a crate's size,
//  a door's doorway
static byte level_look_name(const StackRun* s, entity level, entity graph, entity role, char* name, int size) {
    ecs* world = s->world;
    const entity node = s->step->node;
    const char* called = node_pin_text(world, node, role);
    const float3 is = level_float3(s, zox_id(PinSize));
    if (!called[0]) {
        return 0;
    }
    if (zox_has(node, LevelSwitchNode) || zox_has(node, LevelButtonNode)) {
        const color_rgb light = level_press_color(world, level, zox_has(node, LevelButtonNode) ? 0 : level_byte(s, zox_id(PinA)));
        snprintf(name, size, "%s size=%g light=%i,%i,%i", called, is.x, light.r, light.g, light.b);
    } else if (zox_has(node, LevelLiftNode)) {
        snprintf(name, size, "%s size=%g high=%g thick=%g", called, is.x, level_float(s, zox_id(PinA)), is.y);
    } else if (zox_has(node, LevelCrateNode)) {
        snprintf(name, size, "%s size=%g high=%g deep=%g", called, is.x, is.y, is.z);
    } else if (zox_has(node, LevelDoorNode)) {
        snprintf(name, size, "%s wide=%g high=%g", called, is.x, is.y);
    } else {
        snprintf(name, size, "%s", called);
    }
    const int seed = level_look_seed(world, graph, called);
    const size_t length = strlen(name);
    snprintf(name + length, seed ? size - length : 0, " seed=%i", seed);
    return 1;
}

// what a thing that moves is drawn as, carried by it, and what of it stays. at: the middle of its bottom
static void level_looks(level_build* b, const StackRun* s, entity e, float3 at, float high, float4 turn) {
    ecs* world = b->world;
    char name[level_look_letters];
    if (level_look_name(s, b->level, b->graph, zox_id(PinCalled), name, sizeof(name))) {
        const entity drawn = spawn_build_now(world, e, name, at, turn, 0, b->theme);
        zox_setv(drawn, LocalPosition3D, ((float3) { 0, -0.5f * high, 0 }));
        zox_setv(drawn, LocalRotation3D, quaternion_identity);
    }
    if (level_look_name(s, b->level, b->graph, zox_id(PinC), name, sizeof(name))) {
        spawn_build_now(world, b->level, name, at, turn, 0, b->theme);
    }
}

// what a mover's drawn as, in place of its box: a build it carries
static entity spawn_level_mover_solid(ecs* world, entity level, float3 middle, float3 size) {
    const entity e = zox_new();
    zox_setv(e, Position3D, middle);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, float3_scale(size, 0.5f));
    zox_add(e, SolidBox);
    zox_set_parent(world, e, level);
    return e;
}

// a door or a lift: a solid box that moves, no portals on it. drawn: as a box, or by something else
static entity level_mover(level_build* b, const StackRun* s, float3 at, float3 size, float3 rise, byte section, color fill, byte drawn) {
    ecs* world = b->world;
    const float3 middle = { at.x, at.y + size.y * 0.5f, at.z };
    const entity e = drawn ? spawn_solid_box(world, b->level, middle, size, quaternion_identity, fill) : spawn_level_mover_solid(world, b->level, middle, size);
    zox_add(e, PortalProof);
    zox_setv(e, LevelRest, middle);
    zox_setv(e, LevelRise, rise);
    zox_setv(e, LevelSeconds, level_float(s, zox_id(PinB)));
    zox_setv(e, LevelPhase, 0);
    zox_setv(e, LevelSection, section);
    level_wire_add(b, (level_wire) { e, section, level_byte(s, zox_id(PinCount)), 0 });
    return e;
}

// a door: up in one, or with slide= in two halves, each that far to its side
//  - look: its build, of a door with its middle at 0, told how wide= and high= its doorway is. Of two halves it's the one to the west, the other is it turned over: so they fit
static void level_door(level_build* b, const StackRun* s, float3 at, byte section) {
    ecs* world = b->world;
    const color fill = { 90, 130, 200, 0 };
    const float3 size = level_float3(s, zox_id(PinSize));
    const float slide = level_float(s, zox_id(PinC));
    char look[level_look_letters] = "";
    level_look_name(s, b->level, b->graph, zox_id(PinCalled), look, sizeof(look));
    const int halves = slide > 0 ? 2 : 1;
    for (int i = 0; i < halves; i++) {
        const float side = halves == 1 ? 0 : i ? 1 : -1, off = side * size.x * 0.25f;
        const float3 rise = halves == 1 ? (float3) { 0, level_float(s, zox_id(PinA)), 0 } : (float3) { side * slide, 0, 0 };
        const float3 middle = { at.x + off, at.y, at.z };
        const entity e = level_mover(b, s, middle, (float3) { size.x / halves, size.y, size.z }, rise, section, fill, !look[0]);
        const byte power = level_byte(s, zox_id(PinD));        // level_power_words
        if (power & 1) {
            zox_add(e, PowerAny);
        }
        if (power & 2) {
            zox_add(e, PowerStays);
        }
        if (look[0]) {
            const float4 turn = i ? quaternion_from_axis_angle((float3) { 0, 0, 1 }, (float) M_PI) : quaternion_identity;
            const entity drawn = spawn_build_now(world, e, look, (float3) { at.x, at.y + (i ? size.y : 0), at.z }, turn, 0, b->theme);
            zox_setv(drawn, LocalPosition3D, ((float3) { -off, (i ? 0.5f : -0.5f) * size.y, 0 }));
            zox_setv(drawn, LocalRotation3D, turn);
        }
    }
}

// a thing that isn't solid by itself: drawn by its look, a plain box with none. at: the middle of its bottom
static entity level_thing(level_build* b, const StackRun* s, float3 at, float3 middle, float3 size, color fill) {
    ecs* world = b->world;
    if (!node_pin_text(world, s->step->node, zox_id(PinCalled))[0]) {
        return spawn_lit_box(world, b->level, middle, size, quaternion_identity, fill);
    }
    const entity e = zox_new();
    zox_setv(e, Position3D, middle);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_set_parent(world, e, b->level);
    level_looks(b, s, e, at, size.y, quaternion_identity);
    return e;
}

static void level_switch(level_build* b, const StackRun* s, float3 at, byte section) {
    ecs* world = b->world;
    const float3 size = level_float3(s, zox_id(PinSize));
    const byte by = level_byte(s, zox_id(PinA));       // level_press_words
    const entity kind = level_kind(b, node_pin_text(world, s->step->node, zox_id(PinKind)));
    const color_rgb fill = level_press_color(world, b->level, by);
    const float3 middle = { at.x, at.y + size.y * 0.5f, at.z };
    const entity e = level_thing(b, s, at, middle, size, (color) { fill.r, fill.g, fill.b, 0 });
    zox_setv(e, Bounds3D, float3_scale(size, 0.5f));
    zox_setv(e, LevelRest, middle);
    zox_add(e, LevelSwitch);
    if (by == 1) {
        zox_add(e, SwitchCrate);
    } else if (by == 2) {
        zox_add(e, SwitchAll);
    } else if (by == 3) {
        zox_add(e, SwitchTold);
    }
    if (kind) {
        zox_link(world, e, LevelKindLink, kind);
    }
    level_tells(b, s, e);
    if (level_byte(s, zox_id(PinB))) {
        zox_add(e, SwitchStays);
    }
    zox_setv(e, LevelSection, section);
    level_wire_add(b, (level_wire) { .e = e, .section = section, .signal = level_byte(s, zox_id(PinCount)), .powers = 1, .by = by, .at = at });
}

static void level_crate(level_build* b, const StackRun* s, float3 at, byte section) {
    ecs* world = b->world;
    if (level_byte(s, zox_id(PinB)) && !b->alone) {
        return;
    }
    const float3 size = level_float3(s, zox_id(PinSize));
    const float3 middle = { at.x, at.y + size.y * 0.5f + 0.02f, at.z };
    const entity kind = level_kind(b, node_pin_text(world, s->step->node, zox_id(PinKind)));
    if (kind && level_byte(s, zox_id(PinD))) {
        level_made made = { .size = size, .mass = level_float(s, zox_id(PinA)), .section = section };
        level_look_name(s, b->level, b->graph, zox_id(PinCalled), made.look, sizeof(made.look));
        zox_setv(kind, LevelMade, made);        // none yet, a maker makes it
        return;
    }
    const entity e = level_thing(b, s, (float3) { at.x, middle.y - size.y * 0.5f, at.z }, middle, size, (color) { 200, 150, 90, 0 });
    loose_body_add(world, e, middle, float3_scale(size, 0.5f), level_float(s, zox_id(PinA)));
    if (kind) {
        zox_link(world, e, LevelKindLink, kind);
    }
    zox_setv(e, LevelRest, middle);
    zox_setv(e, LevelSection, section);
}

static void level_building(level_build* b, const StackRun* s, float3 at, byte section) {
    ecs* world = b->world;
    const float4 turn = quaternion_from_axis_angle(float3_up, level_float(s, zox_id(PinC)) * degreesToRadians);
    char name[level_look_letters];
    if (!level_look_name(s, b->level, b->graph, zox_id(PinCalled), name, sizeof(name))) {
        return;
    }
    const entity e = spawn_build_now(world, b->level, name, at, turn, level_byte(s, zox_id(PinB)) ? 0 : zox_id(PortalProof), b->theme);
    const byte signal = level_byte(s, zox_id(PinCount));
    if (signal) {
        zox_add(e, LevelLit);
        level_wire_add(b, (level_wire) { .e = e, .section = section, .signal = signal, .at = at });
    }
}

// one there from the start, facing north by its turn: it leads to the other of its pair (fun/portal.c)
static void level_portal(level_build* b, const StackRun* s, float3 at, byte section) {
    ecs* world = b->world;
    const float3 size = level_float3(s, zox_id(PinSize));
    const byte signal = level_byte(s, zox_id(PinCount));
    const float4 turn = quaternion_from_axis_angle(float3_up, level_float(s, zox_id(PinC)) * degreesToRadians);
    const entity e = spawn_portal(world, prefab_portal, 0, (float3) { at.x, at.y + size.y * 0.5f, at.z }, turn, (float2) { size.x, size.y },
        (color) { 255, 190, 90, 255 }, 0);
    zox_set_parent(world, e, b->level);
    zox_setv(e, LevelSection, section);
    zox_setv(e, LevelPair, level_byte(s, zox_id(PinA)));
    if (signal) {
        zox_add(e, LevelGated);
        level_wire_add(b, (level_wire) { e, section, signal, 0 });
    }
}

#include "things.c"

static void level_spot(level_build* b, float3 at, byte section, entity kind) {
    ecs* world = b->world;
    const entity e = zox_new();
    zox_setv(e, Position3D, at);
    zox_add_id(e, kind);
    zox_setv(e, LevelSection, section);
    zox_set_parent(world, e, b->level);
}

static void level_graph_run(level_build* b, entity graph, float3 place) {
    ecs* world = b->world;
    const GraphStack* stack = graph_stack(world, graph);
    const byte section = b->sections++;
    for (int i = 0; i < stack->count; i++) {
        const StackRun s = { world, &stack->steps[i], NULL, 0, 0, stack };
        const entity node = s.step->node;
        b->graph = graph;
        if (zox_has(node, LevelGraphNode)) {
            level_graph_run(b, zox_get_link(world, node, NodeGraphLink), place);
            continue;
        }
        const float3 at = float3_add(place, level_float3(&s, zox_id(PinPosition)));
        if (zox_has(node, LevelPlaceNode)) {
            place = at;
        } else if (zox_has(node, LevelRoomNode)) {
            level_room(b, &s, at);
        } else if (zox_has(node, LevelBoxNode)) {
            level_box box = level_box_new(at, level_float3(&s, zox_id(PinSize)), level_shade_floor, level_byte(&s, zox_id(PinB)));
            const float4 turn = quaternion_from_axis_angle((float3) { 0, 1, 0 }, level_float(&s, zox_id(PinC)) * degreesToRadians);
            const float4 tilt = quaternion_from_axis_angle((float3) { 0, 0, 1 }, level_float(&s, zox_id(PinA)) * degreesToRadians);
            box.rotation = quaternion_rotate(turn, tilt);
            box.box = obb_new(box.box.centre, box.rotation, box.box.half);
            level_box_add(b, box);
        } else if (zox_has(node, LevelBuildNode)) {
            level_building(b, &s, at, section);
        } else if (zox_has(node, LevelDoorwayNode)) {
            level_doorway(b, &s, at);
        } else if (zox_has(node, LevelDoorNode)) {
            level_door(b, &s, at, section);
        } else if (zox_has(node, LevelLiftNode)) {
            const float3 size = level_float3(&s, zox_id(PinSize));
            const entity lift = level_mover(b, &s, at, size, (float3) { 0, level_float(&s, zox_id(PinA)), 0 }, section, (color) { 120, 160, 220, 0 },
                !node_pin_text(world, node, zox_id(PinCalled))[0]);
            level_looks(b, &s, lift, at, size.y, quaternion_identity);
            zox_add(lift, LevelLift);
        } else if (zox_has(node, LevelSwitchNode)) {
            level_switch(b, &s, at, section);
        } else if (zox_has(node, LevelButtonNode)) {
            level_button(b, &s, at, section);
        } else if (zox_has(node, LevelWireNode)) {
            level_wired(b, &s, place, section);
        } else if (zox_has(node, LevelFieldNode)) {
            level_field(b, &s, at, section);
        } else if (zox_has(node, LevelTurretNode)) {
            level_turret(b, &s, at, section);
        } else if (zox_has(node, LevelMakerNode)) {
            level_maker(b, &s, at, section);
        } else if (zox_has(node, LevelCrateNode)) {
            level_crate(b, &s, at, section);
        } else if (zox_has(node, LevelPortalNode)) {
            level_portal(b, &s, at, section);
        } else if (zox_has(node, LevelSpawnNode)) {
            level_spot(b, at, section, zox_id(LevelSpawn));
        } else if (zox_has(node, LevelWayNode)) {
            level_spot(b, at, section, zox_id(LevelWay));
        }
    }
}

// whether graph and all those in it have a stack to run, one that hasn't given it for the next frame, and what level builds is there
static byte level_graph_ready(ecs* world, entity level, entity graph) {
    if (!zox_has(graph, GraphStack)) {
        zox_add(graph, GraphStack);
        return 0;
    }
    byte ready = 1;
    const GraphStack* stack = graph_stack(world, graph);
    for (int i = 0; i < stack->count; i++) {
        const StackRun s = { world, &stack->steps[i], NULL, 0, 0, stack };
        const entity node = s.step->node, roles[] = { zox_id(PinCalled), zox_id(PinC) };
        if (zox_has(node, LevelGraphNode)) {
            ready &= level_graph_ready(world, level, zox_get_link(world, node, NodeGraphLink));
            continue;
        }
        const byte frames = zox_has(node, LevelSwitchNode) || zox_has(node, LevelLiftNode) || zox_has(node, LevelButtonNode) || zox_has(node, LevelMakerNode);     // another's is a turn
        for (int j = 0; j < 1 + frames; j++) {
            char name[level_look_letters];
            ready &= !level_look_name(&s, level, graph, roles[j], name, sizeof(name)) || builder_ready(world, level, name);
        }
    }
    return ready;
}

static void level_build_spawn(level_build* b) {
    ecs* world = b->world;
    for (int i = 0; i < b->boxes_count; i++) {
        const level_box* box = &b->boxes[i];
        if (box->skip) {
            continue;
        }
        const entity e = spawn_solid_box(world, b->level, box->box.centre, float3_scale(box->box.half, 2), box->rotation,
            (color) { box->shade, box->shade, box->shade, 0 });
        if (!box->portals) {
            zox_add(e, PortalProof);
        }
    }
    for (int i = 0; i < b->wires_count; i++) {
        if (b->wires[i].lit) {
            level_wire_light(b, &b->wires[i]);
            continue;
        }
        for (int j = 0; j < b->wires_count && b->wires[i].powers; j++) {
            const level_wire* to = &b->wires[j];
            if (!to->powers && !to->lit && to->section == b->wires[i].section && to->signal == b->wires[i].signal) {
                zox_link(world, b->wires[i].e, SwitchLinks, to->e);
            }
        }
    }
}
