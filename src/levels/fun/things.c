// what's pushed, seen by or put in, of a level's lines: buttons, the wires from them, fields, turrets and makers
#define level_wire_thick 0.05f
#define level_wire_points 16

// a line's points, in their order: how many
static int level_points(const StackRun* s, entity role, float3* points) {
    StackInput inputs[level_wire_points];
    const int count = stack_inputs(s, role, inputs, level_wire_points);
    for (int i = 0; i < count; i++) {
        points[i] = ((const Float3Value*) stack_input_of(s, &inputs[i], zox_id(Float3Value)))->value;
    }
    return count;
}

// drawn or not, all that's under it: a build's sections are children of its pieces
static void level_show(ecs* world, entity e, byte shown) {
    zox_set_tag(e, Invisible, !shown);
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            level_show(world, it.entities[i], shown);
        }
    }
}

// pushed by hand, its back on a wall at the south of it, turned by its turn
static void level_button(level_build* b, const StackRun* s, float3 at, byte section) {
    ecs* world = b->world;
    const float3 size = level_float3(s, zox_id(PinSize));
    const float3 middle = { at.x, at.y + size.y * 0.5f, at.z };
    const float4 turn = quaternion_from_axis_angle(float3_up, level_float(s, zox_id(PinD)) * degreesToRadians);
    const entity e = zox_new();
    zox_setv(e, Position3D, middle);
    zox_setv(e, Rotation3D, turn);
    zox_setv(e, Bounds3D, float3_scale(size, 0.5f));
    zox_setv(e, LevelRest, middle);
    zox_setv(e, LevelSeconds, level_float(s, zox_id(PinB)));
    zox_setv(e, LevelHeld, 0);
    zox_setv(e, LevelSection, section);
    zox_set_parent(world, e, b->level);
    level_looks(b, s, e, at, size.y, turn);
    level_tells(b, s, e);
    zox_add(e, LevelSwitch);
    zox_add(e, LevelButton);
    level_wire_add(b, (level_wire) { .e = e, .section = section, .signal = level_byte(s, zox_id(PinCount)), .powers = 1, .at = at });
}

// a wire along its points, dark, and a light over it while the switch at its start is on
static void level_wired(level_build* b, const StackRun* s, float3 place, byte section) {
    ecs* world = b->world;
    float3 points[level_wire_points];
    const int count = level_points(s, zox_id(PinPoints), points);
    const entity light = zox_new();
    zox_add(light, LevelLit);
    zox_setv(light, Position3D, float3_add(place, points[0]));
    zox_setv(light, Rotation3D, quaternion_identity);
    zox_set_parent(world, light, b->level);
    for (int i = 0; i + 1 < count; i++) {
        const float3 from = float3_add(place, points[i]), to = float3_add(place, points[i + 1]), way = float3_sub(to, from);
        const float length = float3_length(way);
        if (length < 0.01f) {
            continue;
        }
        const float3 middle = float3_scale(float3_add(from, to), 0.5f);
        const float4 turn = quaternion_from_normal_up(float3_scale(way, 1 / length), fabsf(way.y) > 0.9f * length ? float3_right : float3_up);
        spawn_lit_box(world, b->level, middle, (float3) { level_wire_thick, level_wire_thick, length + level_wire_thick }, turn, (color) { 40, 42, 48, 0 });
        b->lights = zox_realloc(b->lights, (b->lights_count + 1) * sizeof(level_light));
        b->lights[b->lights_count++] = (level_light) { light, middle, turn, length };
    }
    level_wire_add(b, (level_wire) { .e = light, .section = section, .signal = level_byte(s, zox_id(PinCount)), .lit = 1, .at = float3_add(place, points[0]) });
}

// a wire's light to the switch closest to its start, in that one's colour
static void level_wire_light(level_build* b, const level_wire* wire) {
    ecs* world = b->world;
    const level_wire* from = NULL;
    for (int i = 0; i < b->wires_count; i++) {
        const level_wire* other = &b->wires[i];
        if (other->powers && other->section == wire->section && other->signal == wire->signal &&
            (!from || float3_distance(other->at, wire->at) < float3_distance(from->at, wire->at))) {
            from = other;
        }
    }
    if (!from) {
        zox_loge("[level] a wire of signal [%i] has no switch to start at", wire->signal);
        return;
    }
    zox_link(world, from->e, SwitchLinks, wire->e);
    const color_rgb fill = level_press_color(world, b->level, from->by);
    for (int i = 0; i < b->lights_count; i++) {
        const level_light* light = &b->lights[i];
        if (light->wire == wire->e) {
            const float thick = level_wire_thick + 0.02f;
            zox_add(spawn_lit_box(world, wire->e, light->at, (float3) { thick, thick, light->length + thick }, light->turn, (color) { fill.r, fill.g, fill.b, 0 }), Invisible);
        }
    }
}

// a room things float in, carried at its push: all the time, or with a signal while it has power
static void level_field(level_build* b, const StackRun* s, float3 at, byte section) {
    ecs* world = b->world;
    const float3 size = level_float3(s, zox_id(PinSize));
    const byte signal = level_byte(s, zox_id(PinCount));
    const entity e = zox_new();
    zox_setv(e, Position3D, ((float3) { at.x, at.y + size.y * 0.5f, at.z }));
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, float3_scale(size, 0.5f));
    zox_setv(e, LevelPush, level_float3(s, zox_id(PinD)));
    zox_setv(e, LevelSection, section);
    zox_set_parent(world, e, b->level);
    level_looks(b, s, e, at, size.y, quaternion_identity);
    if (signal) {
        zox_add(e, LevelLit);
        zox_add(e, LevelGated);
        level_wire_add(b, (level_wire) { .e = e, .section = section, .signal = signal, .at = at });
    }
}

// solid, and looking north by its turn. A signal of its own shuts it
static void level_turret(level_build* b, const StackRun* s, float3 at, byte section) {
    ecs* world = b->world;
    const float3 size = { 0.44f, 1.1f, 0.44f };
    const byte signal = level_byte(s, zox_id(PinCount));
    const float4 turn = quaternion_from_axis_angle(float3_up, level_float(s, zox_id(PinC)) * degreesToRadians);
    const entity e = spawn_level_mover_solid(world, b->level, (float3) { at.x, at.y + size.y * 0.5f, at.z }, size);
    zox_setv(e, Rotation3D, turn);
    zox_setv(e, LevelReach, level_float(s, zox_id(PinA)));
    zox_setv(e, LevelWide, level_float(s, zox_id(PinB)));
    zox_setv(e, LevelAims, 0);
    zox_setv(e, LevelSection, section);
    zox_add(e, PortalProof);
    zox_add(e, LevelTurret);
    const entity beam = spawn_lit_box(world, b->level, at, (float3) { 0.025f, 0.025f, 1 }, turn, (color) { 255, 40, 40, 0 });
    zox_setv(beam, Scale3, float3_one);
    zox_link(world, e, LevelBeamLink, beam);
    char name[level_look_letters];
    if (level_look_name(s, b->level, b->graph, zox_id(PinCalled), name, sizeof(name))) {
        const entity drawn = spawn_build_now(world, e, name, at, turn, 0, b->theme);
        zox_setv(drawn, LocalPosition3D, ((float3) { 0, -0.5f * size.y, 0 }));
        zox_setv(drawn, LocalRotation3D, quaternion_identity);
    }
    if (signal) {
        level_wire_add(b, (level_wire) { .e = e, .section = section, .signal = signal, .at = at });
    }
}

// solid, as high as its size: what's put on its top is taken
static void level_maker(level_build* b, const StackRun* s, float3 at, byte section) {
    ecs* world = b->world;
    const entity node = s->step->node;
    const float3 size = level_float3(s, zox_id(PinSize));
    const byte signal = level_byte(s, zox_id(PinCount));
    const entity e = spawn_level_mover_solid(world, b->level, (float3) { at.x, at.y + size.y * 0.5f, at.z }, size);
    zox_setv(e, LevelSeconds, level_float(s, zox_id(PinA)));
    zox_setv(e, LevelBurns, level_float(s, zox_id(PinB)));
    zox_setv(e, LevelHeld, 0);
    zox_setv(e, LevelSection, section);
    zox_add(e, PortalProof);
    zox_add(e, LevelMaker);
    char word[32], name[level_look_letters];
    for (const char* takes = node_pin_text(world, node, zox_id(PinTakes)); takes[0]; takes += takes[0] == ',') {
        const int letters = (int) strcspn(takes, ",");
        snprintf(word, sizeof(word), "%.*s", letters, takes);
        takes += letters;
        const entity kind = level_kind(b, word);
        if (kind) {
            zox_link(world, e, TakesLinks, kind);
        }
    }
    const entity gives = level_kind(b, node_pin_text(world, node, zox_id(PinGives)));
    if (gives) {
        zox_link(world, e, GivesLink, gives);
    }
    const entity roles[2] = { zox_id(PinCalled), zox_id(PinC) };
    for (int i = 0; i < 2; i++) {
        if (!level_look_name(s, b->level, b->graph, roles[i], name, sizeof(name))) {
            continue;
        }
        const entity drawn = spawn_build_now(world, e, name, at, quaternion_identity, 0, b->theme);
        zox_setv(drawn, LocalPosition3D, ((float3) { 0, -0.5f * size.y, 0 }));
        zox_setv(drawn, LocalRotation3D, quaternion_identity);
        if (i) {
            zox_add(drawn, LevelLit);       // only as it works
        }
    }
    if (signal) {
        zox_add(e, LevelGated);
        level_wire_add(b, (level_wire) { .e = e, .section = section, .signal = signal, .at = at });
    }
}
