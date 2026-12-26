// a model graph: a NodeGraph root (nodes/fun/graph.c) started at first, owned by parent (a realm, a holder; 0 for its
//  caller to parent, as spawn_realm_blueprint_item does), so the editor opens it and it can hold variables
//  - its "size" variable (Byte3Value): a process's box from its size node, nodes scale their shapes to it (zero: unscaled)
entity spawn_model_graph(ecs* world, entity parent, const char* name, entity first) {
    const entity graph = spawn_nodegraph(world, parent, name);
    zox_add(graph, ModelGraph);
    const entity size = spawn_node_variable(world, graph, "size");
    zox_setv(size, Byte3Value, byte3_zero);
    if (first) {
        new_link_single_node(world, graph, first);
    }
    return graph;
}

// an empty model graph, no parent (node_graph_spawn_new: an editor's New > Graph), its size variable
entity spawn_model_graph_new(ecs* world, const char* name) {
    return spawn_model_graph(world, 0, name, 0);
}

// a model node's kind (its tag, ModelFillNode) and name (ZoxName) for the editor's graph view, from the tag's:
//  ModelFillShapeNode is "fill shape"
void set_model_node_kind(ecs* world, entity e, entity kind) {
    zox_add_id(e, kind);
    const char* tag = zox_get_name(kind);
    char name[32];
    int length = 0;
    for (int i = 5; tag[i] && length < (int) sizeof(name) - 2; i++) {    // past "Model"
        if (!strcmp(tag + i, "Node")) {
            break;
        }
        if (tag[i] >= 'A' && tag[i] <= 'Z') {
            if (length) {
                name[length++] = ' ';
            }
            name[length++] = tag[i] - 'A' + 'a';
        } else {
            name[length++] = tag[i];
        }
    }
    name[length] = 0;
    set_ZoxName(world, e, name);
}

entity spawn_node_model(
    ecs* world,
    entity prefab,
    entity kind)
{
    zox_instance(prefab);
    zox_name("node_model");
    set_model_node_kind(world, e, kind);
    return e;
}

// node's input role, name its label, holding a value of its own of type (a value component: FloatValue) till it's wired to
//  a variable (wire_node_input): a node's setting, its step reads it with stack_input
void spawn_node_model_input(ecs* world, entity node, entity role, const char* name, entity type, const void* value) {
    const entity input = spawn_node_input_named(world, node, role, name, 0, 0);
    zox_set_id_bytes(input, type, zox_id_size(type), value);
}

// as above, a byte: model_byte_input reads it
void spawn_node_model_input_byte(ecs* world, entity node, entity role, const char* name, byte value) {
    spawn_node_model_input(world, node, role, name, zox_id(ByteValue), &value);
}

// a node of type on its own box: it's a box shape itself (Shape3), its "shape" input referencing it (a pin holding its
//  own value: rewire it to a shape node's output or a graph variable with wire_node_input); itself, not a shape of its
//  own: an entity less a node (a game's graphs have hundreds)
static entity spawn_node_model_in(ecs* world, entity prefab, entity kind, byte3 position, byte3 size) {
    zox_instance(prefab);
    zox_name("node_modelt");
    set_model_node_kind(world, e, kind);
    zox_add(e, Shape3);
    zox_setv(e, Shape3Position, position);
    zox_setv(e, Shape3Size, size);
    spawn_node_input(world, e, zox_id(PinShape), 0, e);
    return e;
}

// one that draws a voxel: its PinA "voxel"
entity spawn_node_model_at(
    ecs* world,
    entity prefab,
    entity kind,
    byte3 position,
    byte3 size,
    byte voxel)
{
    const entity e = spawn_node_model_in(world, prefab, kind, position, size);
    spawn_node_model_input_byte(world, e, zox_id(PinA), "voxel", voxel);
    return e;
}

entity spawn_node_model_fit(ecs* world, entity kind, entity shape, byte3 position, byte3 size, byte voxel, byte depth) {
    const entity e = spawn_node_model_at(world, prefab_node_model, kind, position, size, voxel);
    zox_setv(e, NodeDepth, depth);
    if (shape) {
        zox_link(world, e, Shape3InputLink, shape);
    }
    return e;
}

// a node of type on a shape it doesn't own (a union, a scaled output, a shape node's): its "shape" input
static entity spawn_node_model_on(ecs* world, entity kind, entity shape, byte depth) {
    zox_instance(prefab_node_model);
    zox_name("node_model");
    set_model_node_kind(world, e, kind);
    zox_setv(e, NodeDepth, depth);
    spawn_node_input(world, e, zox_id(PinShape), 0, shape);
    return e;
}

entity spawn_node_model_fill_shape(ecs* world, entity shape, byte voxel, byte depth) {
    const entity e = spawn_node_model_on(world, zox_id(ModelFillShapeNode), shape, depth);
    spawn_node_model_input_byte(world, e, zox_id(PinA), "voxel", voxel);
    return e;
}

// a box hollowed: its inside cut "thickness" (PinA) in, in the model's voxels, after scaling
entity spawn_node_model_hollow(ecs* world, byte3 corner, byte3 size, byte thickness, byte depth) {
    const entity e = spawn_node_model_in(world, prefab_node_model, zox_id(ModelHollowNode), corner, size);
    spawn_node_model_input_byte(world, e, zox_id(PinA), "thickness", thickness);
    zox_setv(e, NodeDepth, depth);
    return e;
}

// fills its outer "shape" into MaskOctree, cuts its "cutout"
entity spawn_node_model_hollow_shape(ecs* world, entity shape, entity cutout, byte depth) {
    const entity e = spawn_node_model_on(world, zox_id(ModelHollowNode), shape, depth);
    spawn_node_input(world, e, zox_id(PinCutout), 0, cutout);
    return e;
}

// a create shape node, a quarter of a blueprint a side: the graph editor's "shape3" (add_node_kind)
entity spawn_node_model_shape_default(ecs* world);

// a create shape node: a box from its "position" and "size" inputs (their own values: wire them to graph variables to
//  set them per graph or per process), out of its "shape" output, for fill nodes' "shape" inputs (wire_node_input)
entity spawn_node_model_shape(ecs* world, byte3 position, byte3 size) {
    zox_instance(prefab_node_model);
    zox_name("node_model_shape");
    set_model_node_kind(world, e, zox_id(ModelShapeNode));
    const entity at = spawn_node_input(world, e, zox_id(PinPosition), 0, 0);    // locals: zox_setv uses its entity more than once
    zox_setv(at, Byte3Value, position);
    const entity extent = spawn_node_input(world, e, zox_id(PinSize), 0, 0);
    zox_setv(extent, Byte3Value, size);
    spawn_node_output(world, e, zox_id(PinShape));
    return e;
}

// a size node: a seeded box between "min" and "max" (ratios of the model's length), "same xz" and "same xy" 1: those 2
//  sides alike, their middle
entity spawn_node_model_size_same(ecs* world, float3 min, float3 max, byte same_xz, byte same_xy) {
    zox_instance(prefab_node_model);
    zox_name("node_model_size");
    set_model_node_kind(world, e, zox_id(ModelSizeNode));
    spawn_node_model_input(world, e, zox_id(PinSize), "min", zox_id(Float3Value), &min);
    spawn_node_model_input(world, e, zox_id(PinA), "max", zox_id(Float3Value), &max);
    spawn_node_model_input_byte(world, e, zox_id(PinB), "same xz", same_xz);
    spawn_node_model_input_byte(world, e, zox_id(PinC), "same xy", same_xy);
    return e;
}

entity spawn_node_model_size(ecs* world, float3 min, float3 max) {
    return spawn_node_model_size_same(world, min, max, 0, 0);
}


// a sprinkle (dots on the surface) or speckle (spots painted in it) node: count dots of voxel in a box,
//  each a voxel at dot_depth (0: the model's)
//  (position, size: from the corner, blueprint voxels), see voctree_sprinkle
entity spawn_node_model_sprinkle(
    ecs* world,
    entity kind,
    byte voxel,
    byte count,
    byte dot_depth,
    byte3 position,
    byte3 size)
{
    entity e = spawn_node_model_at(world, prefab_node_model, kind, position, size, voxel);
    zox_name("node_model_sprinkle");
    spawn_node_model_input_byte(world, e, zox_id(PinB), "count", count);
    zox_setv(e, NodeDepth, dot_depth);  // a dot is one voxel at this depth
    return e;
}

// a stripes node: count upright stripes of voxel down the front of a box (from the corner, blueprint voxels)
entity spawn_node_model_stripes(ecs* world, byte voxel, byte count, byte3 position, byte3 size) {
    const entity e = spawn_node_model_at(world, prefab_node_model, zox_id(ModelStripesNode), position, size, voxel);
    spawn_node_model_input_byte(world, e, zox_id(PinB), "count", count);
    return e;
}

static entity spawn_node_model_stripes_default(ecs* world) {
    return spawn_node_model_stripes(world, 2, 2, byte3_zero, byte3_single(octree_size(nodegraph_max_depth)));
}

entity spawn_node_model_shape_default(ecs* world) {
    return spawn_node_model_shape(world, byte3_zero, byte3_single(octree_size(nodegraph_max_depth) / 4));
}

static entity spawn_node_model_fill_default(ecs* world) {
    const byte3 size = byte3_single(octree_size(nodegraph_max_depth) / 2);
    return spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), size, size, 1);
}

// a mutate node: the model's colours mutated by its seed, range: hue turn (degrees), saturation added, value change
static entity spawn_node_model_mutate(ecs* world, float3 range) {
    zox_instance(prefab_node_model);
    zox_name("node_model_mutate");
    set_model_node_kind(world, e, zox_id(ModelMutateNode));
    spawn_node_model_input(world, e, zox_id(PinA), "range", zox_id(Float3Value), &range);
    return e;
}

// a scatter node: PinA "voxel" by PinB "chance" (a percent) in each voxel, both its own ByteValues (or wired to
//  variables: wire_node_input)
entity spawn_node_model_scatter(ecs* world, byte voxel, byte chance) {
    zox_instance(prefab_node_model);
    zox_name("node_model_scatter");
    set_model_node_kind(world, e, zox_id(ModelScatterNode));
    spawn_node_model_input_byte(world, e, zox_id(PinA), "voxel", voxel);
    spawn_node_model_input_byte(world, e, zox_id(PinB), "chance", chance);
    return e;
}

entity spawn_node_model_scatter_default(ecs* world) {
    return spawn_node_model_scatter(world, 1, 50);
}

// a node of kind with one input, PinA name, a byte of its own (or wired to a variable: wire_node_input)
entity spawn_node_model_byte(ecs* world, entity kind, const char* name, byte value) {
    const entity e = spawn_node_model(world, prefab_node_model, kind);
    spawn_node_model_input_byte(world, e, zox_id(PinA), name, value);
    return e;
}

// an end node: its model's size its voxels' bounds, or with "cube" 1 its whole cube
entity spawn_node_model_end(ecs* world) {
    return spawn_node_model_byte(world, zox_id(ModelEndNode), "cube", 0);
}

// the graph editor's create menu
entity spawn_node_model_bones_default(ecs* world) {
    const entity e = spawn_node_model(world, prefab_node_model, zox_id(ModelBonesNode));
    const entity input = spawn_node_input(world, e, zox_id(PinColor), 0, 0);
    zox_setv(input, ColorValue, ((color) { 224, 214, 184, 255 }));
    return e;
}

entity spawn_node_model_decay_default(ecs* world) {
    return spawn_node_model_byte(world, zox_id(ModelDecayNode), "decay", 50);
}

entity spawn_node_model_toss_default(ecs* world) {
    return spawn_node_model_byte(world, zox_id(ModelTossNode), "count", 1);
}
