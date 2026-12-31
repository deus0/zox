// A level built from its graph, a node at a time in the order they're written
//  - boxes are kept till the end, so a doorway can be cut in any before it, another file's too: two rooms side by side share one
//  - a signal's number is its file's own: a switch powers the doors and lifts of its file with its number
#define level_shade_portals 225     // what takes portals is light, the rest dark
#define level_shade_floor 130
#define level_shade_wall 95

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
} level_wire;

typedef struct {
    ecs* world;
    entity level;
    byte alone;
    byte sections;          // files run so far
    level_box* boxes;
    level_wire* wires;
    int boxes_count, boxes_held, wires_count, wires_held;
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

// a door or a lift: a solid box that moves, no portals on it
static entity level_mover(level_build* b, const StackRun* s, float3 at, byte section, color fill) {
    ecs* world = b->world;
    const float3 size = level_float3(s, zox_id(PinSize));
    const float3 middle = { at.x, at.y + size.y * 0.5f, at.z };
    const entity e = spawn_solid_box(world, b->level, middle, size, quaternion_identity, fill);
    zox_add(e, PortalProof);
    zox_setv(e, LevelRest, middle);
    zox_setv(e, LevelRise, level_float(s, zox_id(PinA)));
    zox_setv(e, LevelSeconds, level_float(s, zox_id(PinB)));
    zox_setv(e, LevelPhase, 0);
    zox_setv(e, LevelSection, section);
    level_wire_add(b, (level_wire) { e, section, level_byte(s, zox_id(PinCount)), 0 });
    return e;
}

static void level_switch(level_build* b, const StackRun* s, float3 at, byte section) {
    ecs* world = b->world;
    const float3 size = level_float3(s, zox_id(PinSize));
    const byte by = level_byte(s, zox_id(PinA));       // level_press_words
    const color fills[] = { { 235, 170, 50, 0 }, { 200, 80, 60, 0 }, { 80, 200, 130, 0 } };
    const float3 middle = { at.x, at.y + size.y * 0.5f, at.z };
    const entity e = spawn_lit_box(world, b->level, middle, size, quaternion_identity, fills[by]);
    zox_setv(e, Bounds3D, float3_scale(size, 0.5f));
    zox_setv(e, LevelRest, middle);
    zox_add(e, LevelSwitch);
    if (by == 1) {
        zox_add(e, SwitchCrate);
    } else if (by == 2) {
        zox_add(e, SwitchAll);
    }
    if (level_byte(s, zox_id(PinB))) {
        zox_add(e, SwitchStays);
    }
    zox_setv(e, LevelSection, section);
    level_wire_add(b, (level_wire) { e, section, level_byte(s, zox_id(PinCount)), 1 });
}

static void level_crate(level_build* b, const StackRun* s, float3 at, byte section) {
    ecs* world = b->world;
    if (level_byte(s, zox_id(PinB)) && !b->alone) {
        return;
    }
    const float3 size = level_float3(s, zox_id(PinSize));
    const float3 middle = { at.x, at.y + size.y * 0.5f + 0.02f, at.z };
    const entity e = spawn_lit_box(world, b->level, middle, size, quaternion_identity, (color) { 200, 150, 90, 0 });
    loose_body_add(world, e, middle, float3_scale(size, 0.5f), level_float(s, zox_id(PinA)));
    zox_setv(e, LevelRest, middle);
    zox_setv(e, LevelSection, section);
}

// the name of the build a node asks for
static const char* level_build_name(ecs* world, entity node) {
    const entity pin = find_node_pin(world, node, zox_id(NodeInput), zox_id(PinCalled));
    return pin ? zox_get(pin, ZoxName)->value : "";
}

static void level_building(level_build* b, const StackRun* s, float3 at) {
    ecs* world = b->world;
    const float4 turn = quaternion_from_axis_angle(float3_up, level_float(s, zox_id(PinC)) * degreesToRadians);
    spawn_build_now(world, b->level, level_build_name(world, s->step->node), at, turn, level_byte(s, zox_id(PinB)) ? 0 : zox_id(PortalProof));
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
            level_building(b, &s, at);
        } else if (zox_has(node, LevelDoorwayNode)) {
            level_doorway(b, &s, at);
        } else if (zox_has(node, LevelDoorNode)) {
            level_mover(b, &s, at, section, (color) { 90, 130, 200, 0 });
        } else if (zox_has(node, LevelLiftNode)) {
            const entity lift = level_mover(b, &s, at, section, (color) { 120, 160, 220, 0 });
            zox_add(lift, LevelLift);
        } else if (zox_has(node, LevelSwitchNode)) {
            level_switch(b, &s, at, section);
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
    byte ready = 1;
    if (!zox_has(graph, GraphStack)) {
        zox_add(graph, GraphStack);
        ready = 0;
    }
    for (entity node = zox_get_link(world, graph, NodeLink); zox_valid(node); node = zox_get_link(world, node, NodeLink)) {
        if (zox_has(node, LevelGraphNode)) {
            ready &= level_graph_ready(world, level, zox_get_link(world, node, NodeGraphLink));
        } else if (zox_has(node, LevelBuildNode)) {
            ready &= builder_ready(world, level, level_build_name(world, node));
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
        for (int j = 0; j < b->wires_count && b->wires[i].powers; j++) {
            const level_wire* to = &b->wires[j];
            if (!to->powers && to->section == b->wires[i].section && to->signal == b->wires[i].signal) {
                zox_link(world, b->wires[i].e, SwitchLinks, to->e);
            }
        }
    }
}
