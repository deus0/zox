// What a build's file can say (nodes/io/lines.c reads it, doc/modules/builder.md): a line a node, the word after its kind the name of what it makes
//  - of= is what it works on, by the name a line before gave it. With no name of its own it changes that, with one it makes another
//  - a name is one kind of thing (com: GeometryValue..): one that doesn't fit is refused, with those that do
static const char* const builder_line_axes[] = { "x", "y", "z", NULL };
static const char* const builder_line_yes[] = { "no", "yes", NULL };
static const char* const builder_line_spaces[] = { "local", "world", NULL };
static const char* const builder_line_ups[] = { "face", "world", NULL };
static const char* const builder_line_eaches[] = { "piece", "face", NULL };

// a node's pins: what each carries is what may be wired to it (nodes/fun/kind.c: node_connects)
#define builder_points_most 32
#define builder_pin_out(type) { "name", &zox_id(PinOut), .value = "", .flags = node_line_output, .carries = &zox_id(type) }
#define builder_pin_out_unnamed(type) { "name", &zox_id(PinOut), .value = "", .flags = node_line_output | node_line_unnamed, .carries = &zox_id(type) }
#define builder_pin_new builder_pin_out(GeometryValue)
#define builder_pin_of(type) { "of", &zox_id(PinIn), .flags = node_line_needed, .carries = &zox_id(type) }
#define builder_pin_changed { "name", &zox_id(PinOut), .value = "", .flags = node_line_output }
// a geometry, and it changed: the same one, or another with a name
#define builder_pin_shape builder_pin_of(GeometryValue), builder_pin_changed
#define builder_pin_drawn { "of", &zox_id(PinIn), .flags = node_line_needed, .carries = &zox_id(GeometryValue), .other = &zox_id(MeshValue) }, builder_pin_changed
#define builder_pin_wire(name, role, wanted, type) { name, &zox_id(role), .flags = wanted, .carries = &zox_id(type) }
#define builder_pin_wires(name, role, type) { name, &zox_id(role), .flags = node_line_needed, .carries = &zox_id(type), .most = 32 }
#define builder_pin_called(needed) { "from", &zox_id(PinCalled), tool_text, NULL, needed }
#define builder_pin_points(name, type) { name, &zox_id(PinPoints), type, NULL, node_line_needed, .most = builder_points_most }
#define builder_pin_float(name, role) { name, &zox_id(role), tool_float }
#define builder_pin_seed(name, role) { name, &zox_id(role), tool_float, NULL, node_line_seeded }
#define builder_pin_float2(name, role) { name, &zox_id(role), tool_float2 }
#define builder_pin_float3(name, role) { name, &zox_id(role), tool_float3 }
#define builder_pin_words(name, role, list) { name, &zox_id(role), tool_byte, NULL, 0, list }
#define builder_pin_color { "color", &zox_id(PinColor), tool_byte3 }
// one that can be what it's for before that: primary:206,210,214
#define builder_pin_color_for { "color", &zox_id(PinColor), tool_byte3, .set = builder_color_read, .text = builder_color_text }, \
    { "role", &zox_id(PinColorRole), tool_text, .text = builder_color_role_text }
#define builder_pin_at builder_pin_float3("at", PinPosition)
#define builder_pin_size builder_pin_float3("size", PinSize)
#define builder_pin_faces builder_pin_words("faces", PinFaces, builder_faces_words), builder_pin_float("above", PinAbove), builder_pin_float("below", PinBelow), \
    builder_pin_float("every", PinEvery), builder_pin_float("chance", PinChance), builder_pin_seed("roll", PinRoll), builder_pin_float3("looking", PinLooking)
#define builder_pin_path { "path", &zox_id(PinPath), tool_float3, NULL, node_line_needed, .most = builder_points_most }
#define builder_pin_round builder_pin_float("round", PinRounded)
#define builder_pin_bend builder_pin_float("bend", PinCornered)
#define builder_pin_loop builder_pin_words("loop", PinD, builder_line_yes)
#define builder_pin_axis builder_pin_words("axis", PinA, builder_line_axes)
#define builder_pin_place builder_pin_at, builder_pin_float3("turn", PinTurn), builder_pin_float3("scale", PinScale), builder_pin_wire("by", PinBy, 0, TransformValue)
#define builder_pin_space builder_pin_words("space", PinD, builder_line_spaces)
#define builder_pin_solid builder_pin_words("solid", PinB, builder_line_yes)
#define builder_pin_look builder_pin_wire("texture", PinTexture, 0, TextureValue), builder_pin_float("brightness", PinLight), builder_pin_float("alpha", PinAmount), builder_pin_float("glow", PinA), \
    builder_pin_float("metal", PinMetal), builder_pin_float("rough", PinDull), builder_pin_called(0)

static byte builder_color_read(ecs* world, const NodeLineAt* at, const char* text, char* expected, int size) {
    const char* numbers = strchr(text, ':');
    double v[3];
    TextValue role = { 0 };
    snprintf(expected, size, "red,green,blue, each 0 to 255, or what it's for before them: primary:206,210,214");
    if (!nodegraph_parse_values(numbers ? numbers + 1 : text, v, 3, 0, UINT8_MAX, 1) || (numbers && (numbers == text || numbers - text >= (int) sizeof(role.value)))) {
        return 0;
    }
    const entity pin = spawn_node_input_named(world, at->on, zox_id(PinColor), "color", 0, 0);
    zox_setv(pin, Byte3Value, ((byte3) { v[0], v[1], v[2] }));
    if (numbers) {
        snprintf(role.value, sizeof(role.value), "%.*s", (int) (numbers - text), text);
        const entity called = spawn_node_input_named(world, at->on, zox_id(PinColorRole), "role", 0, 0);
        zox_set_ptr(called, TextValue, role);
    }
    return 1;
}

static byte builder_color_text(ecs* world, entity on, char* text, int size) {
    const entity pin = find_node_pin(world, on, zox_id(NodeInput), zox_id(PinColor)), role = find_node_pin(world, on, zox_id(NodeInput), zox_id(PinColorRole));
    const byte3 is = pin ? zox_getv(pin, Byte3Value) : (byte3) { 0 };
    snprintf(text, size, "%s%s%i,%i,%i", role ? zox_get(role, TextValue)->value : "", role ? ":" : "", is.x, is.y, is.z);
    return pin != 0;
}

// its colour says it
static byte builder_color_role_text(ecs* world, entity on, char* text, int size) {
    (void) world, (void) on, (void) text, (void) size;
    return 0;
}

static const NodeLineInput builder_line_box_in[] = { builder_pin_new, builder_pin_at, builder_pin_size };
static const NodeLineInput builder_line_bevel_in[] = { builder_pin_new, builder_pin_at, builder_pin_size, builder_pin_float("bevel", PinWidth) };
static const NodeLineInput builder_line_ball_in[] = { builder_pin_new, builder_pin_at, builder_pin_size, builder_pin_float("sides", PinCount) };
static const NodeLineInput builder_line_revolve_in[] = { builder_pin_new, builder_pin_at, builder_pin_points("points", tool_float2), builder_pin_float("sides", PinCount) };
static const NodeLineInput builder_line_tube_in[] = { builder_pin_new, builder_pin_at, builder_pin_points("points", tool_float3), builder_pin_float("thick", PinWidth),
    builder_pin_float("sides", PinCount), builder_pin_float("steps", PinAmount), builder_pin_float("end", PinScale), builder_pin_loop, builder_pin_bend };
static const NodeLineInput builder_line_round_ring_in[] = { builder_pin_new, builder_pin_at, builder_pin_points("points", tool_float2), builder_pin_round, builder_pin_float("sides", PinCount),
    builder_pin_float("from", PinA), builder_pin_float("turn", PinTurn) };
static const NodeLineInput builder_line_coil_in[] = { builder_pin_new, builder_pin_at, builder_pin_size, builder_pin_float("turns", PinTurn), builder_pin_float("thick", PinWidth),
    builder_pin_float("sides", PinCount) };
static const NodeLineInput builder_line_sweep_in[] = { builder_pin_new, builder_pin_at, builder_pin_points("points", tool_float2), builder_pin_path, builder_pin_float("steps", PinAmount),
    builder_pin_float("end", PinScale), builder_pin_float("twist", PinTurn), builder_pin_loop, builder_pin_round, builder_pin_bend,
    { "sizes", &zox_id(PinSize), tool_float2, .most = builder_points_most }, { "to", &zox_id(PinA), tool_float2, .most = builder_points_most } };
static const NodeLineInput builder_line_plane_in[] = { builder_pin_new, builder_pin_at, builder_pin_float2("size", PinSize), builder_pin_float2("cells", PinCount) };
static const NodeLineInput builder_line_cylinder_in[] = { builder_pin_new, builder_pin_at, builder_pin_size, builder_pin_float("sides", PinCount), builder_pin_float("top", PinAmount) };
static const NodeLineInput builder_line_stairs_in[] = { builder_pin_new, builder_pin_at, builder_pin_size, builder_pin_float("steps", PinCount) };
static const NodeLineInput builder_line_ring_in[] = { builder_pin_new, builder_pin_at, builder_pin_size, builder_pin_float("thick", PinWidth), builder_pin_float("sides", PinCount) };
static const NodeLineInput builder_line_polygon_in[] = { builder_pin_new, builder_pin_at, builder_pin_points("points", tool_float2), builder_pin_round, builder_pin_float("height", PinAmount) };
static const NodeLineInput builder_line_face_in[] = { builder_pin_wire("of", PinIn, 0, GeometryValue), builder_pin_new, builder_pin_points("points", tool_float3) };
static const NodeLineInput builder_line_mesh_in[] = { builder_pin_new, builder_pin_called(node_line_needed) };
static const NodeLineInput builder_line_extrude_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_float("distance", PinAmount), builder_pin_float3("along", PinA) };
static const NodeLineInput builder_line_inset_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_float("amount", PinAmount) };
static const NodeLineInput builder_line_subdivide_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_float("times", PinCount) };
static const NodeLineInput builder_line_slice_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_at, builder_pin_float3("along", PinA) };
static const NodeLineInput builder_line_cut_in[] = { builder_pin_shape, builder_pin_at, builder_pin_size, builder_pin_float3("turn", PinTurn),
    builder_pin_words("shape", PinB, builder_hole_words) };
static const NodeLineInput builder_line_transform_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_place };
static const NodeLineInput builder_line_align_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_at, builder_pin_float3("to", PinA), builder_pin_wire("onto", PinSurface, 0, GeometryValue) };
static const NodeLineInput builder_line_mirror_in[] = { builder_pin_shape, builder_pin_words("axis", PinA, builder_line_axes), builder_pin_float("at", PinAmount) };
static const NodeLineInput builder_line_repeat_in[] = { builder_pin_shape, builder_pin_float("count", PinCount), builder_pin_place };
static const NodeLineInput builder_line_follow_in[] = { builder_pin_shape, builder_pin_path, builder_pin_float("count", PinCount), builder_pin_float("steps", PinAmount), builder_pin_loop, builder_pin_bend,
    builder_pin_words("upright", PinB, builder_line_yes) };
static const NodeLineInput builder_line_twist_in[] = { builder_pin_shape, builder_pin_float("turn", PinTurn), builder_pin_axis };
static const NodeLineInput builder_line_bend_in[] = { builder_pin_shape, builder_pin_float("turn", PinTurn), builder_pin_axis, builder_pin_words("toward", PinB, builder_line_axes) };
static const NodeLineInput builder_line_taper_in[] = { builder_pin_shape, builder_pin_float("to", PinAmount), builder_pin_axis };
static const NodeLineInput builder_line_bulge_in[] = { builder_pin_shape, builder_pin_float("amount", PinAmount), builder_pin_axis };
static const NodeLineInput builder_line_boolean_in[] = { builder_pin_shape, builder_pin_wires("with", PinSurface, GeometryValue) };
static const NodeLineInput builder_line_edges_in[] = { builder_pin_shape, builder_pin_float("amount", PinAmount) };
static const NodeLineInput builder_line_smooth_in[] = { builder_pin_shape, builder_pin_float("times", PinCount) };
static const NodeLineInput builder_line_scatter_in[] = { builder_pin_shape, builder_pin_wire("onto", PinSurface, node_line_needed, GeometryValue), builder_pin_faces,
    builder_pin_float("count", PinCount), builder_pin_seed("seed", PinSeed), builder_pin_float2("scale", PinScale), builder_pin_float("apart", PinWidth), builder_pin_words("up", PinD, builder_line_ups) };
static const NodeLineInput builder_line_jitter_in[] = { builder_pin_shape, builder_pin_float3("move", PinPosition), builder_pin_float3("turn", PinTurn), builder_pin_float("size", PinScale), builder_pin_seed("seed", PinSeed) };
static const NodeLineInput builder_line_paint_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_color, { "to", &zox_id(PinA), tool_byte3 }, builder_pin_words("axis", PinB, builder_line_axes) };
static const NodeLineInput builder_line_vary_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_float("amount", PinAmount), builder_pin_seed("seed", PinSeed), builder_pin_words("each", PinB, builder_line_eaches) };
static const NodeLineInput builder_line_part_in[] = { builder_pin_new, node_line_file };
static const NodeLineInput builder_line_graph_in[] = { node_line_file, builder_pin_place };
static const NodeLineInput builder_line_faces_in[] = { builder_pin_shape, builder_pin_faces };
static const NodeLineInput builder_line_roughen_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_float("amount", PinAmount), builder_pin_seed("seed", PinSeed) };
static const NodeLineInput builder_line_all_in[] = { builder_pin_wires("of", PinIn, GeometryValue), builder_pin_changed };
static const NodeLineInput builder_line_normals_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_float("angle", PinAmount) };
static const NodeLineInput builder_line_set_normals_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_float3("to", PinA), builder_pin_words("away", PinB, builder_line_yes) };
static const NodeLineInput builder_line_bake_light_in[] = { builder_pin_shape, builder_pin_float("size", PinSize), builder_pin_float("reach", PinWidth),
    builder_pin_float("amount", PinAmount), builder_pin_words("ground", PinB, builder_line_yes) };
static const NodeLineInput builder_line_uv_mapping_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_words("as", PinA, builder_map_words), builder_pin_float("size", PinSize) };
static const NodeLineInput builder_line_set_uv_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_points("uvs", tool_float2) };
static const NodeLineInput builder_line_texture_transform_in[] = { builder_pin_shape, builder_pin_faces, builder_pin_float2("scale", PinScale), builder_pin_float("turn", PinTurn),
    builder_pin_float2("offset", PinOffset) };
static const NodeLineInput builder_line_material_in[] = { builder_pin_out(MaterialValue), builder_pin_color_for, builder_pin_look };
static const NodeLineInput builder_line_properties_in[] = { builder_pin_of(MaterialValue), builder_pin_changed, builder_pin_color_for, builder_pin_look };
static const NodeLineInput builder_line_texture_in[] = { builder_pin_out(TextureValue), builder_pin_called(node_line_needed), builder_pin_float("size", PinSize), builder_pin_float("seed", PinSeed) };      // one more to draw for each: its file says how many
static const NodeLineInput builder_line_apply_material_in[] = { builder_pin_drawn, builder_pin_faces, builder_pin_wire("material", PinMaterial, node_line_needed, MaterialValue), builder_pin_float("section", PinCount) };
static const NodeLineInput builder_line_apply_texture_in[] = { builder_pin_drawn, builder_pin_faces, builder_pin_wire("texture", PinTexture, node_line_needed, TextureValue),
    builder_pin_words("as", PinA, builder_map_words), builder_pin_float("size", PinSize), builder_pin_float("section", PinCount) };
static const NodeLineInput builder_line_generate_mesh_in[] = { builder_pin_of(GeometryValue), builder_pin_out(MeshValue) };
static const NodeLineInput builder_line_place_in[] = { builder_pin_out(TransformValue), builder_pin_place };
static const NodeLineInput builder_line_spawn_mesh_in[] = { builder_pin_of(MeshValue), builder_pin_out_unnamed(PlacedValue), builder_pin_place, builder_pin_space, builder_pin_solid };
static const NodeLineInput builder_line_instance_mesh_in[] = { builder_pin_of(PlacedValue), builder_pin_out_unnamed(PlacedValue), builder_pin_place, builder_pin_space, builder_pin_solid };
static const NodeLineInput builder_line_array_in[] = { builder_pin_of(MeshValue), builder_pin_out_unnamed(PlacedValue), builder_pin_place, builder_pin_space, builder_pin_solid, builder_pin_float3("count", PinCount), builder_pin_float3("spacing", PinA) };
static const NodeLineInput builder_line_set_transform_in[] = { builder_pin_of(PlacedValue), builder_pin_changed, builder_pin_place, builder_pin_space };
static const NodeLineInput builder_line_parent_in[] = { builder_pin_of(PlacedValue), builder_pin_changed, builder_pin_wire("to", PinOwner, node_line_needed, PlacedValue),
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

// what a wire of code's carries: a graph's variable of a type (GeometryValue)
entity spawn_builder_variable(ecs* world, entity graph, const char* name, entity type) {
    const entity e = spawn_node_variable(world, graph, name);
    const byte nothing = 0;
    zox_set_id_bytes(e, type, 1, &nothing);
    return e;
}

// a kind of node: its step and its pins. All there is of it to say but its tag
#define builder_node(kind, does, list) \
    builder_node_named(kind, does, list, NULL)
// one whose from= is the name of something
#define builder_node_named(kind, does, list, finds) \
    zox_set(zox_id(kind), BuilderKind, { does, finds }); \
    zox_set(zox_id(kind), NodeLine, { &zox_id(BuilderGraph), list, sizeof(list) / sizeof(*list) })

// a geometry from nothing
static void set_builder_shapes(ecs* world) {
    builder_node(BuilderBoxNode, builder_box_step, builder_line_bevel_in);
    builder_node(BuilderPlaneNode, builder_plane_step, builder_line_plane_in);
    builder_node(BuilderCylinderNode, builder_cylinder_step, builder_line_cylinder_in);
    builder_node(BuilderStairsNode, builder_stairs_step, builder_line_stairs_in);
    builder_node(BuilderPrismNode, builder_prism_step, builder_line_box_in);
    builder_node(BuilderRampNode, builder_ramp_step, builder_line_box_in);
    builder_node(BuilderArchNode, builder_arch_step, builder_line_ring_in);
    builder_node(BuilderPipeNode, builder_pipe_step, builder_line_ring_in);
    builder_node(BuilderPolygonNode, builder_polygon_step, builder_line_polygon_in);
    builder_node_named(BuilderMeshNode, builder_mesh_step, builder_line_mesh_in, builder_source_find);
    builder_node(BuilderRevolveNode, builder_revolve_step, builder_line_revolve_in);
    builder_node(BuilderBallNode, builder_ball_step, builder_line_ball_in);
    builder_node(BuilderTubeNode, builder_tube_step, builder_line_tube_in);
    builder_node(BuilderRingNode, builder_ring_round_step, builder_line_round_ring_in);
    builder_node(BuilderCoilNode, builder_coil_step, builder_line_coil_in);
    builder_node(BuilderSweepNode, builder_sweep_step, builder_line_sweep_in);
    builder_node(BuilderPartNode, builder_part_step, builder_line_part_in);
    zox_getm(zox_id(BuilderPartNode), NodeLine)->another = 1;
}

// one changed
static void set_builder_edits(ecs* world) {
    builder_node(BuilderFaceNode, builder_face_step, builder_line_face_in);
    builder_node(BuilderExtrudeNode, builder_extrude_step, builder_line_extrude_in);
    builder_node(BuilderInsetNode, builder_inset_step, builder_line_inset_in);
    builder_node(BuilderSubdivideNode, builder_subdivide_step, builder_line_subdivide_in);
    builder_node(BuilderSliceNode, builder_slice_step, builder_line_slice_in);
    builder_node(BuilderCutNode, builder_cut_step, builder_line_cut_in);
    builder_node(BuilderMirrorNode, builder_mirror_step, builder_line_mirror_in);
    builder_node(BuilderFlipNode, builder_flip_step, builder_line_faces_in);
    builder_node(BuilderDeleteNode, builder_delete_step, builder_line_faces_in);
    builder_node(BuilderRoughenNode, builder_roughen_step, builder_line_roughen_in);
    builder_node(BuilderCombineNode, builder_combine_step, builder_line_all_in);
    builder_node(BuilderJoinNode, builder_join_step, builder_line_all_in);
    builder_node(BuilderFollowNode, builder_follow_step, builder_line_follow_in);
    builder_node(BuilderTwistNode, builder_twist_step, builder_line_twist_in);
    builder_node(BuilderTaperNode, builder_taper_step, builder_line_taper_in);
    builder_node(BuilderBendNode, builder_bend_step, builder_line_bend_in);
    builder_node(BuilderBulgeNode, builder_bulge_step, builder_line_bulge_in);
    builder_node(BuilderBevelNode, builder_bevel_step, builder_line_edges_in);
    builder_node(BuilderSmoothNode, builder_smooth_step, builder_line_smooth_in);
    builder_node(BuilderThickenNode, builder_thicken_step, builder_line_edges_in);
    builder_node(BuilderJitterNode, builder_jitter_step, builder_line_jitter_in);
    builder_node(BuilderPaintNode, builder_paint_step, builder_line_paint_in);
    builder_node(BuilderVaryNode, builder_vary_step, builder_line_vary_in);
    builder_node(BuilderRecalculateNormalsNode, builder_recalculate_normals_step, builder_line_normals_in);
    builder_node(BuilderSetNormalsNode, builder_set_normals_step, builder_line_set_normals_in);
    builder_node(BuilderBakeLightNode, builder_bake_light_step, builder_line_bake_light_in);
    builder_node(BuilderUvMappingNode, builder_uv_mapping_step, builder_line_uv_mapping_in);
    builder_node(BuilderSetUvNode, builder_set_uv_step, builder_line_set_uv_in);
    builder_node(BuilderTextureTransformNode, builder_texture_transform_step, builder_line_texture_transform_in);
    builder_node(BuilderRepeatNode, builder_repeat_step, builder_line_repeat_in);
    builder_node(BuilderCarveNode, builder_carve_step, builder_line_boolean_in);
    builder_node(BuilderOverlapNode, builder_overlap_step, builder_line_boolean_in);
    builder_node(BuilderUniteNode, builder_unite_step, builder_line_boolean_in);
    builder_node(BuilderScatterNode, builder_scatter_step, builder_line_scatter_in);
    builder_node(BuilderTransformNode, builder_transform_step, builder_line_transform_in);
    builder_node(BuilderAlignNode, builder_align_step, builder_line_align_in);
}

static void set_builder_looks(ecs* world) {
    builder_node_named(BuilderMaterialNode, builder_material_step, builder_line_material_in, builder_material_find);
    builder_node_named(BuilderMaterialPropertiesNode, builder_material_properties_step, builder_line_properties_in, builder_material_find);
    builder_node_named(BuilderTextureNode, builder_texture_step, builder_line_texture_in, builder_texture_find);
    builder_node(BuilderApplyMaterialNode, builder_apply_material_step, builder_line_apply_material_in);
    builder_node(BuilderApplyTextureNode, builder_apply_texture_step, builder_line_apply_texture_in);
}

// what's in the world
static void set_builder_places(ecs* world) {
    builder_node(BuilderGenerateMeshNode, builder_generate_mesh_step, builder_line_generate_mesh_in);
    builder_node(BuilderPlaceNode, builder_place_step, builder_line_place_in);
    builder_node(BuilderSpawnMeshNode, builder_spawn_mesh_step, builder_line_spawn_mesh_in);
    builder_node(BuilderInstanceMeshNode, builder_instance_mesh_step, builder_line_instance_mesh_in);
    builder_node(BuilderArrayNode, builder_array_step, builder_line_array_in);
    builder_node(BuilderSetTransformNode, builder_set_transform_step, builder_line_set_transform_in);
    builder_node(BuilderParentNode, builder_parent_step, builder_line_parent_in);
    builder_node(BuilderGraphNode, builder_graph_step, builder_line_graph_in);
    zox_getm(zox_id(BuilderGraphNode), NodeLine)->another = 1;
    builder_node(BuilderOriginNode, builder_origin_step, builder_line_origin_in);
}

// another module's kind of line: what a file places kept together, had by kind there (builder_group_step)
void set_builder_group(ecs* world, entity kind) {
    zox_set(kind, BuilderKind, { builder_group_step });
    zox_set(kind, NodeLine, { &zox_id(BuilderGraph), builder_line_graph_in, sizeof(builder_line_graph_in) / sizeof(*builder_line_graph_in), .another = 1 });
}

static void set_builder_nodes(ecs* world) {
    zox_set(zox_id(BuilderGraph), NodeLine, { &zox_id(BuilderGraph), .word = "build", .begin = spawn_builder_graph, .node = spawn_builder_node, .numbers = 1, .seeds = 1 });
    set_builder_shapes(world);
    set_builder_edits(world);
    set_builder_looks(world);
    set_builder_places(world);
}
