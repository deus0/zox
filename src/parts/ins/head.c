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
    color eye_color,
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
    // spawn eyes
    entity eye_place_type = zox_id(ModelPaintNode); // fill | paint;
    // mid face, the neck's under it
    const byte3 eyes = head_eyes(nsize);
    const byte eye_ridge = eyes.x, eye_pos_y = eyes.y, eye_size = eyes.z;
    // painted from the head's middle to its front: paint only colours solid voxels, so the eyes land on the face
    //  wherever its surface is (a jaw or cranium shape moves it), the inside painted unseen
    byte eye_pos_z = nsize.z / 2;
    const byte eye_depth = nsize.z - eye_pos_z;
    byte3 leye_position = (byte3) {
        int_ceilf(nsize.x / 2.01f) - eye_size + 1 - eye_ridge,
        eye_pos_y,
        eye_pos_z
    };
    byte3 reye_position = (byte3) {
        int_floorf(nsize.x / 2.01f) + eye_ridge,
        eye_pos_y,
        eye_pos_z
    };
    entity e3 = spawn_node_model_colors(world, eye_color, 1);
    new_link_single_node(world, e2, e3);
    const byte3 eye_box = { eye_size, eye_size, eye_depth };
    entity e4 = spawn_node_model_at(world, prefab_node_model, eye_place_type, leye_position, eye_box, 2);
    new_link_single_node(world, e3, e4);
    entity e5 = spawn_node_model_at(world, prefab_node_model, eye_place_type, reye_position, eye_box, 2);
    new_link_single_node(world, e4, e5);
    // zox_log("Eye size[%i] L[%i] R[%i] out of [%i]... Ridge [%i]", eye_size, leye_position.x, reye_position.x, nsize.x, eye_ridge);
    // zox_log("=> eye - ridge [%i] size [%i] at [(L:%ixR:%i)x%ix%i] nsize[%ix%ix%i]", eye_ridge, eye_size, leye_position.x, reye_position.x, eye_pos_y, eye_pos_z, nsize.x, nsize.y, nsize.z);
    return (entity2) { e, e5 };
}

entity spawn_blueprint_head_in_realm(ecs* world, entity realm, byte3 nsize, byte depth, color skin_color, color eye_color, color bone) {
    const entity2 nodes = spawn_blueprint_head_nodes(world, realm, nsize, depth, skin_color, eye_color, 1);
    spawn_blueprint_flesh_end(world, nodes.y, bone);
    return spawn_model_graph(world, 0, "head", nodes.x);
}

entity spawn_blueprint_head(ecs* world, byte3 nsize, byte depth, color skin_color, color eye_color) {
    return spawn_blueprint_head_in_realm(world, 0, nsize, depth, skin_color, eye_color, (color) { 0 });
}
