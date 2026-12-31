// What a build's file can say (nodes/io/lines.c reads it, doc/modules/builder.md): a line a node, the word after its kind the name of what it makes
//  - of= is what it works on, by the name a line before gave it. With no name of its own it changes that, with one it makes another
//  - a name is one kind of thing (com: GeometryValue..): one that doesn't fit is refused, with those that do
static const char* const builder_line_axes[] = { "x", "y", "z", NULL };
static const char* const builder_line_yes[] = { "no", "yes", NULL };
static const char* const builder_line_spaces[] = { "local", "world", NULL };

// the output of the line's node onto the name it's given
static byte builder_line_out(ecs* world, const NodeLineAt* at, entity variable) {
    const entity pin = spawn_node_output(world, at->on, zox_id(PinOut));
    zox_link(world, pin, VariableLink, variable);
    return 1;
}

static byte builder_line_makes(ecs* world, const NodeLineAt* at, byte type, char* expected, int size) {
    const entity variable = at->label[0] && !strchr(at->label, ' ') ? node_line_variable(world, at, at->label, builder_type_component(type)) : 0;
    snprintf(expected, size, "a name of one word after its kind, not one of something else: what it makes is %s", builder_type_words[type]);
    return variable && builder_line_out(world, at, variable);
}

// names with commas between, each of type: input pins wired to them. The first of them, 0 if one's wrong
static entity builder_line_wires(ecs* world, const NodeLineAt* at, entity role, byte type, int most, const char* text, char* expected, int size) {
    char names[256];
    entity first = 0;
    int count = 0;
    const int length = snprintf(expected, size, "%s%s a line before made: ", builder_type_words[type], most > 1 ? ", or more with commas between," : "");
    snprintf(names, sizeof(names), "%s", text);
    for (char* name = strtok(names, ","); name; name = strtok(NULL, ",")) {
        const entity variable = find_node_line_variable(at, name, builder_type_component(type), expected + length, size - length);
        if (!variable || ++count > most) {
            return 0;
        }
        spawn_node_input(world, at->on, role, variable, 0);
        first = first ? first : variable;
    }
    return first;
}

// what a line works on, in place if it has no name of its own
static byte builder_line_edits(ecs* world, const NodeLineAt* at, byte type, int most, const char* text, char* expected, int size) {
    const entity variable = builder_line_wires(world, at, zox_id(PinIn), type, most, text, expected, size);
    return variable && (at->label[0] ? builder_line_makes(world, at, type, expected, size) : builder_line_out(world, at, variable));
}

static byte builder_line_new_geometry(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    (void) text;
    return builder_line_makes(world, at, builder_is_geometry, expected, size);
}

static byte builder_line_new_material(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    (void) text;
    return builder_line_makes(world, at, builder_is_material, expected, size);
}

static byte builder_line_new_texture(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    (void) text;
    return builder_line_makes(world, at, builder_is_texture, expected, size);
}

static byte builder_line_new_transform(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    (void) text;
    return builder_line_makes(world, at, builder_is_transform, expected, size);
}

static byte builder_line_geometry(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_edits(world, at, builder_is_geometry, 1, text, expected, size);
}

static byte builder_line_geometries(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_edits(world, at, builder_is_geometry, 32, text, expected, size);
}

static byte builder_line_material_of(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_edits(world, at, builder_is_material, 1, text, expected, size);
}

static byte builder_line_placed(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_edits(world, at, builder_is_placed, 1, text, expected, size);
}

static byte builder_line_drawn(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    const byte is_mesh = find_node_line_variable(at, text, zox_id(MeshValue), NULL, 0) != 0;
    const byte done = builder_line_edits(world, at, is_mesh ? builder_is_mesh : builder_is_geometry, 1, text, expected, size);
    if (!done) {
        const int length = snprintf(expected, size, "a geometry or a mesh a line before made: ");
        find_node_line_variable(at, "", zox_id(GeometryValue), expected + length, size - length);
        const int more = strlen(expected);
        snprintf(expected + more, size - more, "%s", more > length ? ", " : "");
        find_node_line_variable(at, "", zox_id(MeshValue), expected + strlen(expected), size - strlen(expected));
    }
    return done;
}

// a face on one there is, or with no of= on a new one
static byte builder_line_face_of(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return text[0] ? builder_line_edits(world, at, builder_is_geometry, 1, text, expected, size) : builder_line_makes(world, at, builder_is_geometry, expected, size);
}

// a mesh of a geometry
static byte builder_line_meshed(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_wires(world, at, zox_id(PinIn), builder_is_geometry, 1, text, expected, size) && builder_line_makes(world, at, builder_is_mesh, expected, size);
}

// something placed of a mesh, named only if another line needs it
static byte builder_line_spawned(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_wires(world, at, zox_id(PinIn), builder_is_mesh, 1, text, expected, size) &&
        (!at->label[0] || builder_line_makes(world, at, builder_is_placed, expected, size));
}

static byte builder_line_instanced(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_wires(world, at, zox_id(PinIn), builder_is_placed, 1, text, expected, size) &&
        (!at->label[0] || builder_line_makes(world, at, builder_is_placed, expected, size));
}

static byte builder_line_material(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_wires(world, at, zox_id(PinMaterial), builder_is_material, 1, text, expected, size) != 0;
}

static byte builder_line_texture(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_wires(world, at, zox_id(PinTexture), builder_is_texture, 1, text, expected, size) != 0;
}

static byte builder_line_by(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_wires(world, at, zox_id(PinBy), builder_is_transform, 1, text, expected, size) != 0;
}

static byte builder_line_owner(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_wires(world, at, zox_id(PinOwner), builder_is_placed, 1, text, expected, size) != 0;
}

static byte builder_line_surface(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_wires(world, at, zox_id(PinSurface), builder_is_geometry, 1, text, expected, size) != 0;
}

static byte builder_line_called(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    const entity pin = spawn_node_input(world, at->on, zox_id(PinCalled), 0, 0);
    set_ZoxName(world, pin, text);
    snprintf(expected, size, "a name");
    return 1;
}

// numbers in groups of each, a pin a group
#define builder_line_points_most 32
static byte builder_line_groups(ecs* world, const NodeLineAt* at, int each, const char* text, char* expected, int size) {
    double numbers[builder_line_points_most * 3];
    int count = 1;
    for (const char* c = text; *c; c++) {
        count += *c == ',';
    }
    snprintf(expected, size, "numbers with commas between, %i a corner, 1 to %i corners", each, builder_line_points_most);
    if (count % each || count > builder_line_points_most * each || !nodegraph_parse_values(text, numbers, count, -FLT_MAX, FLT_MAX, 0)) {
        return 0;
    }
    for (int i = 0; i < count; i += each) {
        const entity pin = spawn_node_input(world, at->on, zox_id(PinPoints), 0, 0);
        if (each == 2) {
            zox_setv(pin, Float2Value, ((float2) { numbers[i], numbers[i + 1] }));
        } else {
            zox_setv(pin, Float3Value, ((float3) { numbers[i], numbers[i + 1], numbers[i + 2] }));
        }
    }
    return 1;
}

static byte builder_line_points2(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_groups(world, at, 2, text, expected, size);
}

static byte builder_line_points3(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    return builder_line_groups(world, at, 3, text, expected, size);
}

// written back: what a role's pins are wired to, a name or their numbers. 0 if it has none
static byte builder_line_text(ecs* world, entity on, entity role, char* text, int size) {
    entity pins[node_variables_max];
    const uint count = zox_get_children_by_id(world, on, pins, node_variables_max, role);
    int length = 0;
    for (uint i = 0; i < count && length < size; i++) {
        if (!zox_has(pins[i], NodeInput)) {
            continue;
        }
        const entity variable = zox_get_link(world, pins[i], VariableLink);
        const char* comma = length ? "," : "";
        if (zox_has(pins[i], Float2Value)) {
            const float2 v = zox_getv(pins[i], Float2Value);
            length += snprintf(text + length, size - length, "%s%g,%g", comma, v.x, v.y);
        } else if (zox_has(pins[i], Float3Value)) {
            const float3 v = zox_getv(pins[i], Float3Value);
            length += snprintf(text + length, size - length, "%s%g,%g,%g", comma, v.x, v.y, v.z);
        } else {
            length += snprintf(text + length, size - length, "%s%s", comma, zox_get(variable ? variable : pins[i], ZoxName)->value);
        }
    }
    return length > 0 && length < size;
}

static byte builder_line_in_text(ecs* world, entity on, char* text, int size) {
    return builder_line_text(world, on, zox_id(PinIn), text, size);
}

static byte builder_line_material_text(ecs* world, entity on, char* text, int size) {
    return builder_line_text(world, on, zox_id(PinMaterial), text, size);
}

static byte builder_line_texture_text(ecs* world, entity on, char* text, int size) {
    return builder_line_text(world, on, zox_id(PinTexture), text, size);
}

static byte builder_line_by_text(ecs* world, entity on, char* text, int size) {
    return builder_line_text(world, on, zox_id(PinBy), text, size);
}

static byte builder_line_owner_text(ecs* world, entity on, char* text, int size) {
    return builder_line_text(world, on, zox_id(PinOwner), text, size);
}

static byte builder_line_surface_text(ecs* world, entity on, char* text, int size) {
    return builder_line_text(world, on, zox_id(PinSurface), text, size);
}

static byte builder_line_called_text(ecs* world, entity on, char* text, int size) {
    return builder_line_text(world, on, zox_id(PinCalled), text, size);
}

static byte builder_line_points_text(ecs* world, entity on, char* text, int size) {
    return builder_line_text(world, on, zox_id(PinPoints), text, size);
}

static byte builder_line_new_text(ecs* world, entity on, char* text, int size) {
    (void) world, (void) on, (void) text, (void) size;
    return 0;       // it's the line's own name
}

#define builder_pin_new(set) { "name", &zox_id(PinOut), tool_byte, "", 0, NULL, set, builder_line_new_text }
#define builder_pin_of(set) { "of", &zox_id(PinIn), tool_byte, NULL, node_line_needed, NULL, set, builder_line_in_text }
#define builder_pin_wire(name, role, flags, set, text) { name, &zox_id(role), tool_byte, NULL, flags, NULL, set, text }
#define builder_pin_called(needed) { "from", &zox_id(PinCalled), tool_byte, NULL, needed, NULL, builder_line_called, builder_line_called_text }
#define builder_pin_points(name, set) { name, &zox_id(PinPoints), tool_byte, NULL, node_line_needed, NULL, set, builder_line_points_text }
#define builder_pin_float(name, role) { name, &zox_id(role), tool_float }
#define builder_pin_float2(name, role) { name, &zox_id(role), tool_float2 }
#define builder_pin_float3(name, role) { name, &zox_id(role), tool_float3 }
#define builder_pin_words(name, role, list) { name, &zox_id(role), tool_byte, NULL, 0, list }
#define builder_pin_color { "color", &zox_id(PinColor), tool_byte3 }
#define builder_pin_at builder_pin_float3("at", PinPosition)
#define builder_pin_size builder_pin_float3("size", PinSize)
#define builder_pin_faces builder_pin_words("faces", PinFaces, builder_faces_words), builder_pin_float("above", PinAbove), builder_pin_float("below", PinBelow)
#define builder_pin_place builder_pin_at, builder_pin_float3("turn", PinTurn), builder_pin_float3("scale", PinScale), builder_pin_wire("by", PinBy, 0, builder_line_by, builder_line_by_text)
#define builder_pin_space builder_pin_words("space", PinD, builder_line_spaces)
#define builder_pin_solid builder_pin_words("solid", PinB, builder_line_yes)
#define builder_pin_look builder_pin_wire("texture", PinTexture, 0, builder_line_texture, builder_line_texture_text), builder_pin_float("brightness", PinLight), builder_pin_float("alpha", PinAmount), builder_pin_float("glow", PinA), builder_pin_called(0)

static const NodeLineInput builder_line_box_in[] = { builder_pin_new(builder_line_new_geometry), builder_pin_at, builder_pin_size };
static const NodeLineInput builder_line_plane_in[] = { builder_pin_new(builder_line_new_geometry), builder_pin_at, builder_pin_float2("size", PinSize), builder_pin_float2("cells", PinCount) };
static const NodeLineInput builder_line_cylinder_in[] = { builder_pin_new(builder_line_new_geometry), builder_pin_at, builder_pin_size, builder_pin_float("sides", PinCount), builder_pin_float("top", PinAmount) };
static const NodeLineInput builder_line_stairs_in[] = { builder_pin_new(builder_line_new_geometry), builder_pin_at, builder_pin_size, builder_pin_float("steps", PinCount) };
static const NodeLineInput builder_line_ring_in[] = { builder_pin_new(builder_line_new_geometry), builder_pin_at, builder_pin_size, builder_pin_float("thick", PinWidth), builder_pin_float("sides", PinCount) };
static const NodeLineInput builder_line_polygon_in[] = { builder_pin_new(builder_line_new_geometry), builder_pin_at, builder_pin_points("points", builder_line_points2), builder_pin_float("height", PinAmount) };
static const NodeLineInput builder_line_face_in[] = { { "of", &zox_id(PinIn), tool_byte, "", 0, NULL, builder_line_face_of, builder_line_in_text }, builder_pin_points("points", builder_line_points3) };
static const NodeLineInput builder_line_mesh_in[] = { builder_pin_new(builder_line_new_geometry), builder_pin_called(node_line_needed) };
static const NodeLineInput builder_line_extrude_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_float("distance", PinAmount), builder_pin_float3("along", PinA) };
static const NodeLineInput builder_line_inset_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_float("amount", PinAmount) };
static const NodeLineInput builder_line_subdivide_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_float("times", PinCount) };
static const NodeLineInput builder_line_slice_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_at, builder_pin_float3("along", PinA) };
static const NodeLineInput builder_line_cut_in[] = { builder_pin_of(builder_line_geometry), builder_pin_at, builder_pin_size, builder_pin_float3("turn", PinTurn),
    builder_pin_words("shape", PinB, builder_hole_words) };
static const NodeLineInput builder_line_transform_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_place };
static const NodeLineInput builder_line_align_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_at, builder_pin_float3("to", PinA), { "onto", &zox_id(PinSurface), tool_byte, NULL, 0, NULL,
    builder_line_surface, builder_line_surface_text } };
static const NodeLineInput builder_line_mirror_in[] = { builder_pin_of(builder_line_geometry), builder_pin_words("axis", PinA, builder_line_axes), builder_pin_float("at", PinAmount) };
static const NodeLineInput builder_line_faces_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces };
static const NodeLineInput builder_line_roughen_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_float("amount", PinAmount), builder_pin_float("seed", PinSeed) };
static const NodeLineInput builder_line_all_in[] = { builder_pin_of(builder_line_geometries) };
static const NodeLineInput builder_line_normals_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_float("angle", PinAmount) };
static const NodeLineInput builder_line_set_normals_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_float3("to", PinA), builder_pin_words("away", PinB, builder_line_yes) };
static const NodeLineInput builder_line_bake_light_in[] = { builder_pin_of(builder_line_geometry), builder_pin_float("size", PinSize), builder_pin_float("reach", PinWidth),
    builder_pin_float("amount", PinAmount), builder_pin_words("ground", PinB, builder_line_yes) };
static const NodeLineInput builder_line_uv_mapping_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_words("as", PinA, builder_map_words), builder_pin_float("size", PinSize) };
static const NodeLineInput builder_line_set_uv_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_points("uvs", builder_line_points2) };
static const NodeLineInput builder_line_texture_transform_in[] = { builder_pin_of(builder_line_geometry), builder_pin_faces, builder_pin_float2("scale", PinScale), builder_pin_float("turn", PinTurn),
    builder_pin_float2("offset", PinOffset) };
static const NodeLineInput builder_line_material_in[] = { builder_pin_new(builder_line_new_material), builder_pin_color, builder_pin_look };
static const NodeLineInput builder_line_properties_in[] = { builder_pin_of(builder_line_material_of), builder_pin_color, builder_pin_look };
static const NodeLineInput builder_line_texture_in[] = { builder_pin_new(builder_line_new_texture), builder_pin_called(node_line_needed), builder_pin_float("size", PinSize), builder_pin_float("seed", PinSeed) };
static const NodeLineInput builder_line_apply_material_in[] = { builder_pin_of(builder_line_drawn), builder_pin_faces, builder_pin_wire("material", PinMaterial, node_line_needed, builder_line_material, builder_line_material_text), builder_pin_float("section", PinCount) };
static const NodeLineInput builder_line_apply_texture_in[] = { builder_pin_of(builder_line_drawn), builder_pin_faces, builder_pin_wire("texture", PinTexture, node_line_needed, builder_line_texture, builder_line_texture_text),
    builder_pin_words("as", PinA, builder_map_words), builder_pin_float("size", PinSize), builder_pin_float("section", PinCount) };
static const NodeLineInput builder_line_generate_mesh_in[] = { builder_pin_of(builder_line_meshed) };
static const NodeLineInput builder_line_place_in[] = { builder_pin_new(builder_line_new_transform), builder_pin_place };
static const NodeLineInput builder_line_spawn_mesh_in[] = { builder_pin_of(builder_line_spawned), builder_pin_place, builder_pin_space, builder_pin_solid };
static const NodeLineInput builder_line_instance_mesh_in[] = { builder_pin_of(builder_line_instanced), builder_pin_place, builder_pin_space, builder_pin_solid };
static const NodeLineInput builder_line_array_in[] = { builder_pin_of(builder_line_spawned), builder_pin_place, builder_pin_space, builder_pin_solid, builder_pin_float3("count", PinCount), builder_pin_float3("spacing", PinA) };
static const NodeLineInput builder_line_set_transform_in[] = { builder_pin_of(builder_line_placed), builder_pin_place, builder_pin_space };
static const NodeLineInput builder_line_parent_in[] = { builder_pin_of(builder_line_placed), { "to", &zox_id(PinOwner), tool_byte, NULL, node_line_needed, NULL, builder_line_owner, builder_line_owner_text },
    builder_pin_words("keep", PinD, builder_line_yes) };
static const NodeLineInput builder_line_origin_in[] = { builder_pin_place };

entity spawn_builder_graph(ecs* world, const char* name) {
    const entity graph = spawn_nodegraph(world, 0, name);
    zox_add(graph, BuilderGraph);
    return graph;
}

// a node of a kind, in no graph yet (new_link_single_node)
entity spawn_builder_node(ecs* world, entity kind) {
    zox_instance(prefab_node);
    zox_name("node_builder");
    zox_add_id(e, kind);
    char name[32];
    node_kind_word(world, kind, name, sizeof(name));
    set_ZoxName(world, e, name);
    return e;
}

// what a wire of code's carries: a graph's variable of a type (builder_is_*)
entity spawn_builder_variable(ecs* world, entity graph, const char* name, byte type) {
    const entity e = spawn_node_variable(world, graph, name);
    const byte nothing = 0;
    zox_set_id_bytes(e, builder_type_component(type), 1, &nothing);
    return e;
}

#define builder_line(kind, list) { &zox_id(kind), { &zox_id(BuilderGraph), list, sizeof(list) / sizeof(*list) } }

static void set_builder_lines(ecs* world) {
    const struct { entity* kind; NodeLine line; } kinds[] = {
        { &zox_id(BuilderGraph), { &zox_id(BuilderGraph), .word = "build", .begin = spawn_builder_graph, .node = spawn_builder_node } },
        { &zox_id(BuilderGraphNode), { &zox_id(BuilderGraph), .another = 1 } },
        builder_line(BuilderBoxNode, builder_line_box_in), builder_line(BuilderPlaneNode, builder_line_plane_in),
        builder_line(BuilderCylinderNode, builder_line_cylinder_in), builder_line(BuilderStairsNode, builder_line_stairs_in),
        builder_line(BuilderPrismNode, builder_line_box_in), builder_line(BuilderRampNode, builder_line_box_in),
        builder_line(BuilderArchNode, builder_line_ring_in), builder_line(BuilderPipeNode, builder_line_ring_in),
        builder_line(BuilderPolygonNode, builder_line_polygon_in), builder_line(BuilderFaceNode, builder_line_face_in),
        builder_line(BuilderMeshNode, builder_line_mesh_in), builder_line(BuilderExtrudeNode, builder_line_extrude_in),
        builder_line(BuilderInsetNode, builder_line_inset_in), builder_line(BuilderSubdivideNode, builder_line_subdivide_in),
        builder_line(BuilderSliceNode, builder_line_slice_in), builder_line(BuilderCutNode, builder_line_cut_in),
        builder_line(BuilderTransformNode, builder_line_transform_in), builder_line(BuilderAlignNode, builder_line_align_in),
        builder_line(BuilderMirrorNode, builder_line_mirror_in), builder_line(BuilderFlipNode, builder_line_faces_in),
        builder_line(BuilderDeleteNode, builder_line_faces_in), builder_line(BuilderRoughenNode, builder_line_roughen_in),
        builder_line(BuilderCombineNode, builder_line_all_in), builder_line(BuilderJoinNode, builder_line_all_in),
        builder_line(BuilderRecalculateNormalsNode, builder_line_normals_in), builder_line(BuilderSetNormalsNode, builder_line_set_normals_in),
        builder_line(BuilderBakeLightNode, builder_line_bake_light_in),
        builder_line(BuilderUvMappingNode, builder_line_uv_mapping_in), builder_line(BuilderSetUvNode, builder_line_set_uv_in),
        builder_line(BuilderTextureTransformNode, builder_line_texture_transform_in), builder_line(BuilderMaterialNode, builder_line_material_in),
        builder_line(BuilderMaterialPropertiesNode, builder_line_properties_in), builder_line(BuilderTextureNode, builder_line_texture_in),
        builder_line(BuilderApplyMaterialNode, builder_line_apply_material_in), builder_line(BuilderApplyTextureNode, builder_line_apply_texture_in),
        builder_line(BuilderGenerateMeshNode, builder_line_generate_mesh_in), builder_line(BuilderPlaceNode, builder_line_place_in),
        builder_line(BuilderSpawnMeshNode, builder_line_spawn_mesh_in), builder_line(BuilderInstanceMeshNode, builder_line_instance_mesh_in),
        builder_line(BuilderArrayNode, builder_line_array_in), builder_line(BuilderSetTransformNode, builder_line_set_transform_in),
        builder_line(BuilderParentNode, builder_line_parent_in), builder_line(BuilderOriginNode, builder_line_origin_in),
    };
    for (size_t i = 0; i < sizeof(kinds) / sizeof(*kinds); i++) {
        zox_set_ptr(*kinds[i].kind, NodeLine, kinds[i].line);
    }
}
