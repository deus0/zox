// what's worn on the face, in a head's FaceSlot (in front of it): a rim round each lens, open, the eye seen through it
//  - head: the head it's made for, its blueprint size; its own voxels are half those (a head's a depth less)
//  - lenses: 1 a monocle, a chain hanging from its rim's outer edge, each link on the face where it is (head_face);
//    2 glasses, a bridge between them and arms back along the head
//  - chain, arms: how far down and back they go
//  - its rims lie on the face, round the eyes: eyewear_offset, from in front of the head's middle to there

// an eye, in its voxels: how far from the face's middle, its height, its size
static inline byte3 eyewear_eye(byte3 head) {
    const byte3 eyes = head_eyes(head);
    return (byte3) { eyes.x / 2, eyes.y / 2, eyes.z / 2 };
}

static inline byte eyewear_rim(byte3 eye) {
    return eye.z + 2;
}

// how far behind the head's front a place on its face is, in its voxels
static inline int eyewear_behind(byte3 head, float x, float y) {
    const head_shape shape = head_shape_of(head);
    const float front = float_max(shape.cranium_centre.z + shape.cranium_size.z / 2, shape.jaw_centre.z + shape.jaw_size.z / 2);
    const float face = head_face(head, x, y);
    return face < 0 ? 0 : (int) lroundf((front - face) / 2);
}

// a rim's: the least behind of what it's round, so none of the face is in front of it
static inline int eyewear_rim_behind(byte3 head) {
    const byte3 eye = eyewear_eye(head);
    int behind = 255;
    for (int x = -1; x <= eye.z; x++) {
        for (int y = -1; y <= eye.z; y++) {
            const int at = eyewear_behind(head, head.x / 2 + 2 * (eye.x + x), 2 * (eye.y + y));
            behind = int_min(behind, at);
        }
    }
    return behind;
}

// a chain's link n down from the rim: how far in from the rim's outer edge, where there's face under it, and back from the rim
static inline byte2 eyewear_link(byte3 head, byte n) {
    const byte3 eye = eyewear_eye(head);
    const int rim = eyewear_rim_behind(head);
    const float y = 2 * (eye.y - 2 - n), x = head.x / 2 + 2 * (eye.x + eye.z);
    byte in = 0;
    while (in < eye.z + 1 && head_face(head, x - 2 * in, y) < 0) {
        in++;
    }
    return (byte2) { in, (byte) int_clamp(eyewear_behind(head, x - 2 * in, y) - rim, 0, 6) };
}

static inline byte eyewear_deep(byte3 head, byte chain) {
    byte deep = 0;
    for (byte i = 0; i < chain; i++) {
        deep = byte_max(deep, eyewear_link(head, i).y);
    }
    return deep;
}

static inline int3 eyewear_offset(byte3 head, byte lenses, byte chain, byte arms) {
    const byte3 eye = eyewear_eye(head);
    const byte rim = eyewear_rim(eye), down = lenses == 1 ? chain : 0;
    const int behind = eyewear_rim_behind(head);
    // (its size is centred on the face, its back on the head's front)
    return (int3) { lenses == 1 ? eye.x + (eye.z + 1) / 2 : 0, eye.y - down - ((head.y + 2) / 2 - rim - down) / 2,
        -behind - (lenses == 1 ? eyewear_deep(head, chain) + 1 : arms) };
}

entity spawn_blueprint_eyewear(ecs* world, byte3 head, byte lenses, byte chain, byte arms, byte depth, color metal, color trim) {
    const byte3 eye = eyewear_eye(head);
    const byte rim = eyewear_rim(eye), back = lenses > 1 ? arms : eyewear_deep(head, chain), bottom = lenses > 1 ? 0 : chain;
    const byte across = 2 * (eye.x + eye.z + 1);    // a pair's, rim to rim
    entity nodes[48];
    byte count = 0;
    for (byte i = 0; i < lenses; i++) {
        const byte3 at = { i ? across - rim : 0, bottom, back };
        nodes[count++] = spawn_blueprint_box(world, at, (byte3) { rim, rim, 1 }, 1, depth);
        nodes[count++] = spawn_blueprint_box(world, (byte3) { at.x + 1, at.y + 1, at.z }, (byte3) { eye.z, eye.z, 1 }, 0, depth);
        if (lenses > 1 && back) {
            nodes[count++] = spawn_blueprint_box(world, (byte3) { i ? across - 1 : 0, rim - 1, 0 }, (byte3) { 1, 1, back }, 1, depth);
        }
    }
    if (lenses > 1 && across > 2 * rim) {
        nodes[count++] = spawn_blueprint_box(world, (byte3) { rim, rim - 2, back }, (byte3) { across - 2 * rim, 1, 1 }, 1, depth);
    }
    if (bottom) {   // every other link in its trim
        for (byte trims = 0; trims < 2; trims++) {
            if (trims) {
                nodes[count++] = spawn_node_model_colors(world, trim, 1);
            }
            for (byte i = 0; i < bottom; i++) {
                const byte2 link = eyewear_link(head, i);
                const byte3 at = { rim - 1 - link.x, bottom - 1 - i, back - link.y };
                if (!trims) {
                    nodes[count++] = spawn_blueprint_box(world, at, byte3_single(1), 1, depth);
                } else if (i & 1) {
                    nodes[count++] = spawn_blueprint_paint(world, at, byte3_zero);
                }
            }
        }
    }
    return link_blueprint_nodes(world, metal, nodes, count);
}
