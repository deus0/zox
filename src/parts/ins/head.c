// its eyes, in its voxels: how far from its middle, how high, how big
static inline byte3 head_eyes(byte3 nsize) {
    return (byte3) { byte_max(1, nsize.x / 8), (29 * nsize.y) / 50, byte_max(1, nsize.x / 7) };
}

// its cranium's and jaw's middles and sizes, in its voxels: a tall cranium, a narrower jaw lower and forward
typedef struct {
    byte3 cranium_centre, cranium_size, jaw_centre, jaw_size;
} head_shape;

static inline head_shape head_shape_of(byte3 nsize) {
    return (head_shape) {
        { nsize.x / 2, (31 * nsize.y) / 50, (12 * nsize.z) / 25 }, { (4 * nsize.x) / 5, (18 * nsize.y) / 25, (21 * nsize.z) / 25 },
        { nsize.x / 2, (21 * nsize.y) / 50, (11 * nsize.z) / 20 }, { (3 * nsize.x) / 5, (2 * nsize.y) / 5, (18 * nsize.z) / 25 } };
}

// how far front its face is at a place on it, across and up in its voxels, -1 past its edge: what's worn lies on it
static inline float head_face(byte3 nsize, float x, float y) {
    const head_shape shape = head_shape_of(nsize);
    const byte3 centres[] = { shape.cranium_centre, shape.jaw_centre }, sizes[] = { shape.cranium_size, shape.jaw_size };
    float front = -1;
    for (byte i = 0; i < 2; i++) {
        const float a = (x - centres[i].x) / (sizes[i].x * 0.5f), b = (y - centres[i].y) / (sizes[i].y * 0.5f);
        const float left = 1 - a * a - b * b;
        front = left > 0 ? float_max(front, centres[i].z + sizes[i].z * 0.5f * sqrtf(left)) : front;
    }
    return front;
}

// a head's nodes, no end yet: x its first, y its last; its neck or not (a skull)
entity2 spawn_blueprint_head_nodes(
    ecs* world,
    entity realm,
    byte3 nsize,
    byte depth,
    color skin_color,
    byte is_necked)
{
    entity e = spawn_node_model_colors(world, skin_color, 1);
    // a person's head (y up, the face to +z): a tall cranium, a narrower jaw lower and forward, a neck under them
    //  - the neck: from the bottom up into the jaw, a little back (tst realm_models checks it)
    const head_shape shape = head_shape_of(nsize);
    // the neck: a fill centred on the bottom edge, its lower half cut off, widest at the bottom (into the shoulders)
    //  (a box's corner and size round apart when scaled to the model, it came out lopsided)
    const byte3 neck_centre = { nsize.x / 2, 0, (11 * nsize.z) / 25 };
    const byte3 neck_size = { (9 * nsize.x) / 25, (16 * nsize.y) / 25, (9 * nsize.z) / 25 };
    const entity cranium_shape = realm ? child_named(world, realm, zox_id(Shape3), "cranium") : 0;
    entity e2 = spawn_node_model_fit(world, zox_id(ModelFillNode), cranium_shape, shape.cranium_centre, shape.cranium_size, 1, depth);
    new_link_single_node(world, e, e2);
    const entity jaw_shape = realm ? child_named(world, realm, zox_id(Shape3), "jaw") : 0;
    entity jaw = spawn_node_model_fit(world, zox_id(ModelFillNode), jaw_shape, shape.jaw_centre, shape.jaw_size, 1, depth);
    new_link_single_node(world, e2, jaw);
    e2 = jaw;
    if (is_necked) {
        const entity neck_shape = realm ? child_named(world, realm, zox_id(Shape3), "neck") : 0;
        e2 = spawn_node_model_fit(world, zox_id(ModelFillNode), neck_shape, neck_centre, neck_size, 1, depth);
        new_link_single_node(world, jaw, e2);
    }
    return (entity2) { e, e2 };
}

// where a face's eyes, nose and ears are on a head, in its blueprint's voxels
//  - an eye's a square, painted from the head's middle to its front: paint only colours solid voxels, so it lands on the
//    face wherever its surface is (a jaw or cranium shape moves it), the inside painted unseen
//  - a nose or an ear stands out of the face from in it. One there's none of is a voxel in the head's middle, unseen
typedef struct {
    byte3 eyes[2], eye, nose, nose_size, ears[2], ear;
} face_boxes;

// a face as its realm's head has: no nose nor ears
static inline Face head_face_plain(byte3 nsize) {
    const byte3 eyes = head_eyes(nsize);
    return (Face) { .eye_size = eyes.z, .eye_gap = eyes.x, .eye_height = eyes.y };
}

static face_boxes head_face_boxes(byte3 nsize, const Face* face) {
    const int size = int_max(1, lroundf(face->eye_size)), gap = lroundf(face->eye_gap), up = lroundf(face->eye_height);
    const int nose = lroundf(face->nose_length), wide = face->nose_width < 4 ? 2 : 6, ears = lroundf(face->ears);
    const byte3 cranium = head_shape_of(nsize).cranium_centre, cranium_size = head_shape_of(nsize).cranium_size;
    const byte middle = nsize.z / 2;
    face_boxes boxes = {
        .eyes = { { int_max(0, int_ceilf(nsize.x / 2.01f) - size + 1 - gap), up, middle }, { int_floorf(nsize.x / 2.01f) + gap, up, middle } },
        .eye = { size, size, nsize.z - middle },
        .nose = cranium, .nose_size = byte3_single(1), .ears = { cranium, cranium }, .ear = byte3_single(1)
    };
    if (nose > 0) {
        // one or three of its model's voxels wide, as its head's an odd number of them across: two would sit to a side
        const byte high = nsize.y / 6, under = int_max(0, up - high - 1);
        const int front = (int) head_face(nsize, nsize.x / 2, under + high / 2);
        boxes.nose = (byte3) { (nsize.x - wide) / 2, under, front - 2 };
        boxes.nose_size = (byte3) { wide, high, nose + 2 };
    }
    if (ears > 0) {
        const byte in = 3, left = cranium.x - cranium_size.x / 2, right = cranium.x + cranium_size.x / 2, under = int_max(0, up - 3);
        boxes.ears[0] = (byte3) { int_max(0, left - ears), under, cranium.z - 2 };
        boxes.ears[1] = (byte3) { right - in, under, cranium.z - 2 };
        boxes.ear = (byte3) { in + int_min(ears, left), nsize.y / 4, 4 };
    }
    return boxes;
}

// its boxes' variables in a head's graph, by which a model's run has its own
#define head_boxes_count 8
static const char* const head_box_names[head_boxes_count] = { "left eye", "right eye", "eye", "nose", "nose size", "left ear", "right ear", "ear" };

static inline void head_boxes_list(const face_boxes* boxes, byte3* list) {
    const byte3 all[head_boxes_count] = { boxes->eyes[0], boxes->eyes[1], boxes->eye, boxes->nose, boxes->nose_size, boxes->ears[0], boxes->ears[1], boxes->ear };
    memcpy(list, all, sizeof(all));
}

// a box on the head by two of its graph's variables, filled or painted
static entity head_box_node(ecs* world, entity last, entity kind, entity at, entity size, byte voxel, byte depth) {
    const entity shape = spawn_node_model(world, prefab_node_model, zox_id(ModelShapeNode));
    spawn_node_input(world, shape, zox_id(PinPosition), at, 0);
    spawn_node_input(world, shape, zox_id(PinSize), size, 0);
    const entity e = spawn_node_model(world, prefab_node_model, kind);
    spawn_node_model_input_byte(world, e, zox_id(PinA), "voxel", voxel);
    zox_setv(e, NodeDepth, depth);
    spawn_node_input(world, e, zox_id(PinShape), spawn_node_output(world, shape, zox_id(PinShape)), 0);
    return node_chain(world, node_chain(world, last, shape), e);
}

// a person's head's graph: its face by variables, "head" its blueprint's size, "eyes" their colour. As it is it's its realm's plain one
//  - head_run_face: a model's own
entity spawn_blueprint_head_in_realm(ecs* world, entity realm, byte3 nsize, byte depth, color skin_color, color eye_color, color bone) {
    const entity2 nodes = spawn_blueprint_head_nodes(world, realm, nsize, depth, skin_color, 1);
    const entity graph = spawn_model_graph(world, 0, "head", nodes.x);
    const Face plain = head_face_plain(nsize);
    const face_boxes boxes = head_face_boxes(nsize, &plain);
    byte3 list[head_boxes_count];
    head_boxes_list(&boxes, list);
    entity places[head_boxes_count];
    for (byte i = 0; i < head_boxes_count; i++) {
        places[i] = spawn_node_variable(world, graph, head_box_names[i]);
        zox_setv(places[i], Byte3Value, list[i]);
    }
    const entity size = spawn_node_variable(world, graph, "head");
    zox_setv(size, Byte3Value, nsize);
    const entity colour = spawn_node_variable(world, graph, "eyes");
    zox_setv(colour, ColorValue, eye_color);
    entity last = head_box_node(world, nodes.y, zox_id(ModelBoxNode), places[3], places[4], 1, depth);
    last = head_box_node(world, last, zox_id(ModelBoxNode), places[5], places[7], 1, depth);
    last = head_box_node(world, last, zox_id(ModelBoxNode), places[6], places[7], 1, depth);
    const entity eyes = spawn_node_model_colors_seed(world, 1);
    spawn_node_input_named(world, eyes, zox_id(PinColor), "color", colour, 0);
    last = node_chain(world, last, eyes);
    last = head_box_node(world, last, zox_id(ModelPaintNode), places[0], places[2], 2, depth);
    last = head_box_node(world, last, zox_id(ModelPaintNode), places[1], places[2], 2, depth);
    spawn_blueprint_flesh_end(world, last, bone);
    return graph;
}

// a model's run of a person's head's graph with a face of its own (before model_graph_run)
static void head_run_face(ecs* world, entity graph, entity model, const Face* face) {
    const face_boxes boxes = head_face_boxes(zox_getv(find_node_variable(world, graph, "head"), Byte3Value), face);
    byte3 list[head_boxes_count];
    head_boxes_list(&boxes, list);
    for (byte i = 0; i < head_boxes_count; i++) {
        model_run_set(world, model, graph, head_box_names[i], zox_id(Byte3Value), (StackData) { .b3 = list[i] });
    }
    float3 hsv = color_to_hsv(zox_getv(find_node_variable(world, graph, "eyes"), ColorValue));
    hsv.x = fmodf(hsv.x + face->eye_turn + 360, 360);
    model_run_set(world, model, graph, "eyes", zox_id(ColorValue), (StackData) { .c = hsv_to_color(hsv) });
}

// a character's head's model by how closely it's simulated (a SimulationLod)
//  - 0: its own, its realm's head's graph run with its Face, kept with its part and gone with it
//  - further off, or without a Face, or a head that isn't a person's: its realm's, as its part has already
void body_head_model(ecs* world, entity character, entity part, entity realm_head, byte lod) {
    const entity shared = get_model_first(world, zox_get_link(world, realm_head, ModelLink));
    const entity graph = zox_valid(shared) ? zox_get_link(world, shared, NodeGraphLink) : 0;
    if (lod || !zox_has(character, Face) || !find_node_variable(world, graph, "head")) {
        return;
    }
    const entity model = spawn_vox_unmeshed(world, part, "head", zox_getv(shared, NodeDepth));
    zox_setv(model, Seed, zox_getv(shared, Seed));
    zox_setv(model, Color, zox_getv(shared, Color));
    head_run_face(world, graph, model, zox_get(character, Face));
    model_graph_run(world, graph, model);
    zox_set_link(world, part, ModelLink, model);
}

entity spawn_blueprint_head(ecs* world, byte3 nsize, byte depth, color skin_color, color eye_color) {
    return spawn_blueprint_head_in_realm(world, 0, nsize, depth, skin_color, eye_color, (color) { 0 });
}
