// tst: octrees, pure logic tests for src/collections/octrees (no terrain, no gpu; only octree_components uses the world)
//  - checked against a dense byte array reference, so any walk/set/reduce bug shows as a mismatch
//  - run: bash bsh/tst.sh octree_set_get (or any name below), bash bsh/tst.sh all
//  - registered by import_octrees
//  - every test is ready on the first frame, they never wait for the game

// a tree of voxels, as VoxelNode
typedef octree_node TstNode;

// another, whose air can win
typedef octree_node TstBasicNode;

zox_octree_functions(TstNode, 0);
create_octree_optimizer(TstNode, 1);
zox_octree_functions(TstBasicNode, 0);
create_octree_optimizer(TstBasicNode, 0);

#define zox_tst_octree_depth 5
#define zox_tst_octree_size (1 << zox_tst_octree_depth)
#define zox_tst_octree_volume (zox_tst_octree_size * zox_tst_octree_size * zox_tst_octree_size)

// deterministic, so a failure reproduces
uint zox_tst_octree_seed = 0;

static inline uint zox_tst_octree_rand() {
    uint x = zox_tst_octree_seed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    zox_tst_octree_seed = x;
    return x;
}

static inline int zox_tst_octree_index(byte3 p) {
    return p.x + p.y * zox_tst_octree_size + p.z * zox_tst_octree_size * zox_tst_octree_size;
}

static inline byte3 zox_tst_octree_position(int i) {
    return (byte3) {
        i % zox_tst_octree_size,
        (i / zox_tst_octree_size) % zox_tst_octree_size,
        i / (zox_tst_octree_size * zox_tst_octree_size)
    };
}

static inline byte3 zox_tst_octree_random_position() {
    return zox_tst_octree_position(zox_tst_octree_rand() % zox_tst_octree_volume);
}

static inline void zox_tst_octree_init(TstNode* node, byte value) {
    *node = octree_leaf(value);
}

static inline void zox_tst_octree_free(TstNode* node) {
    collapse_TstNode(node);
}

// fills a tree and the reference with the same random voxels, values in [0, values)
static inline void zox_tst_octree_fill_random(
    TstNode* root,
    byte* reference,
    int count,
    byte values)
{
    zox_tst_octree_init(root, 0);
    memset(reference, 0, zox_tst_octree_volume);
    for (int i = 0; i < count; i++) {
        byte3 p = zox_tst_octree_random_position();
        byte value = zox_tst_octree_rand() % values;
        set_TstNode(root, zox_tst_octree_depth, p, value);
        reference[zox_tst_octree_index(p)] = value;
    }
}

// one check per call (not per voxel) so a broken tree doesn't spam the log
static inline void zox_tst_octree_compare(
    const TstNode* root,
    const byte* reference,
    const char* label)
{
    int mismatches = 0;
    int first = -1;
    for (int i = 0; i < zox_tst_octree_volume; i++) {
        byte3 p = zox_tst_octree_position(i);
        if (getv_TstNode(root, zox_tst_octree_depth, p) != reference[i]) {
            if (first == -1) {
                first = i;
            }
            mismatches++;
        }
    }
    const uint errors = validate_TstNode(root, zox_tst_octree_depth);
    zox_tst_check(!errors, "[%s] tree broke [%u] invariants (octree_validate)", label, errors);
    byte3 p = zox_tst_octree_position(first == -1 ? 0 : first);
    zox_tst_check(!mismatches,
        "[%s] [%i] voxels differ from reference, first at [%ix%ix%i] tree [%i] reference [%i]",
        label,
        mismatches,
        p.x, p.y, p.z,
        getv_TstNode(root, zox_tst_octree_depth, p),
        reference[zox_tst_octree_index(p)]);
}

// open nodes must have all 8 children uniform-free after a reduce
static inline int zox_tst_octree_count_reducible(octree_node node) {
    if (!octree_is_open(node)) {
        return 0;
    }
    int count = 0;
    byte uniform = 1;
    for (byte i = 0; i < octree_length; i++) {
        const octree_node child = octree_child(node, i);
        count += zox_tst_octree_count_reducible(child);
        if (octree_is_open(child) || octree_value(child) != octree_value(octree_child(node, 0))) {
            uniform = 0;
        }
    }
    return count + uniform;
}

// a node of 8 leaves
static inline octree_node zox_tst_octree_eight(const byte* values) {
    octree_node kids[octree_length];
    for (byte i = 0; i < octree_length; i++) {
        kids[i] = octree_leaf(values[i]);
    }
    return octree_join(kids, 0);
}

byte zox_tst_octrees_ready(ecs* world) {
    (void) world;
    return 1;
}

// --- octree_basics: index maths, sizes, sides, create, depth 0, out of bounds ---
void zox_tst_octree_basics_check(ecs* world) {
    (void) world;
    for (byte i = 0; i < octree_length; i++) {
        zox_tst_check(byte3_octree_array_index(octree_positions[i]) == i,
            "octree_positions[%i] maps to index [%i]", i, byte3_octree_array_index(octree_positions[i]));
    }
    for (byte d = 0; d <= 8; d++) {
        zox_tst_check(octree_size(d) == (1u << d), "octree_size(%i) is [%i]", d, octree_size(d));
    }
    init_side_child_indices();
    for (byte axis = 0; axis < 3; axis++) {
        for (byte side = 0; side < 2; side++) {
            byte seen = 0;
            for (byte j = 0; j < 4; j++) {
                byte i = side_child_indices[axis][side][j];
                zox_tst_check(((i >> axis) & 1) == side,
                    "side child [%i] is not on axis [%i] side [%i]", i, axis, side);
                seen |= 1 << i;
            }
            byte other = 0;
            for (byte j = 0; j < 4; j++) {
                other |= 1 << side_child_indices[axis][!side][j];
            }
            zox_tst_check((seen | other) == 0xff && !(seen & other),
                "axis [%i] sides don't split the 8 children", axis);
        }
    }
    for (byte dir = 0; dir < 6; dir++) {
        zox_tst_check(side_infos[side_infos[dir].opposite].opposite == dir,
            "side_infos [%i] opposite isn't symmetric", dir);
        zox_tst_check(reverse_direction(dir) == side_infos[dir].opposite,
            "side_infos [%i] opposite [%i] != reverse_direction [%i]", dir, side_infos[dir].opposite, reverse_direction(dir));
    }
    TstNode root;
    zox_tst_octree_init(&root, 7);
    zox_tst_check(!octree_is_open(root) && octree_value(root) == 7, "create didn't give a closed node of value 7");
    // a closed tree reads its root value everywhere
    zox_tst_check(getv_TstNode(&root, zox_tst_octree_depth, (byte3) { 31, 0, 17 }) == 7, "closed tree didn't read root value");
    zox_tst_check(getv_TstNode(&root, 0, byte3_zero) == 7, "depth 0 get didn't return the root");
    zox_tst_check(octree_value(octree_part(root, 5)) == 7, "a closed node's part isn't itself");
    // out of bounds never reads, writes or allocates
    byte3 oob[] = { { 32, 0, 0 }, { 0, 32, 0 }, { 0, 0, 32 }, { 255, 255, 255 } };
    for (byte i = 0; i < 4; i++) {
        zox_tst_check(!octree_value(get_TstNode(&root, zox_tst_octree_depth, oob[i])), "oob get [%i] isn't air", i);
        zox_tst_check(!getv_TstNode(&root, zox_tst_octree_depth, oob[i]), "oob getv [%i] returned a value", i);
        zox_tst_check(!set_TstNode(&root, zox_tst_octree_depth, oob[i], 3), "oob set [%i] said it's set", i);
    }
    zox_tst_check(!octree_is_open(root), "oob calls opened the root");
    zox_tst_check(!octree_value(get_TstNode(NULL, 3, byte3_zero)), "get on NULL isn't air");
    zox_tst_check(!getv_TstNode(NULL, 3, byte3_zero), "getv on NULL returned a value");
    // filled is open down to its last level, eights alike read as closed
    root = octree_filled(7, 2);
    zox_tst_check(octree_is_open(root) && count_nodes_TstNode(&root) == 9, "filled to depth 2 has [%u] nodes", count_nodes_TstNode(&root));
    for (byte i = 0; octree_is_open(root) && i < octree_length; i++) {
        const octree_node child = octree_child(root, i);
        zox_tst_check(octree_value(child) == 7 && !octree_is_open(child) && octree_value(octree_part(child, i)) == 7, "filled child [%i]", i);
    }
    // each value to another, open nodes' too
    byte to[256] = { 0 };
    to[7] = 12;
    octree_map_values(&root, to);
    byte in[256] = { 0 };
    octree_values_in(root, in);
    zox_tst_check(octree_value(root) == 12 && in[12] && !in[7] && !in[0], "7 to 12 left root [%i], 7 [%i], 0 [%i]", octree_value(root), in[7], in[0]);
    zox_tst_octree_free(&root);
    zox_tst_check(!octree_is_open(root) && octree_value(root) == 12, "collapse didn't close the root, or lost its value");
}

// --- octree_kinds: each kind of node (dat/nodes.c) written and read back, its bytes, one kind made another by an edit ---
void zox_tst_octree_kinds_check(ecs* world) {
    (void) world;
    zox_tst_check(sizeof(octree_node) == 8, "a node is [%i] bytes", (int) sizeof(octree_node));
    // a leaf of every value
    int wrong = 0;
    for (int v = 0; v < 256; v++) {
        const octree_node leaf = octree_leaf(v);
        wrong += octree_is_open(leaf) || octree_value(leaf) != v;
    }
    zox_tst_check(!wrong, "[%i] leaves lost their value", wrong);
    // 64 voxels, each its own, in one block of memory
    TstNode root = octree_leaf(9);
    for (byte i = 0; i < 64; i++) {
        set_TstNode(&root, 2, (byte3) { i & 3, i >> 2 & 3, i >> 4 }, i + 1);
    }
    for (byte i = 0; i < 64; i++) {
        wrong += getv_TstNode(&root, 2, (byte3) { i & 3, i >> 2 & 3, i >> 4 }) != i + 1;
    }
    zox_tst_check(!wrong && octree_kind(root) == octree_kind_voxels, "[%i] of 64 voxels wrong, kind [%i]", wrong, octree_kind(root));
    zox_tst_check(count_bytes_TstNode(&root) == 8 + sizeof(octree_voxels), "64 voxels took [%u] bytes", count_bytes_TstNode(&root));
    zox_tst_check(octree_kind(octree_child(root, 0)) == octree_kind_eight && octree_value(root) == 9, "an eight's kind [%i], the root's own [%i]",
        octree_kind(octree_child(root, 0)), octree_value(root));
    // a voxel set deeper: eights become nodes, the other voxels stay. 5 levels: 2 of nodes, then 64 voxels
    set_TstNode(&root, 5, (byte3) { 31, 31, 31 }, 200);
    for (byte i = 0; i < 63; i++) {
        wrong += getv_TstNode(&root, 5, (byte3) { (i & 3) * 8, (i >> 2 & 3) * 8, (i >> 4) * 8 }) != i + 1;
    }
    zox_tst_check(!wrong && getv_TstNode(&root, 5, (byte3) { 31, 31, 31 }) == 200 && getv_TstNode(&root, 5, (byte3) { 30, 31, 31 }) == 64,
        "[%i] voxels lost by an edit below them", wrong);
    zox_tst_check(octree_value(root) == 9 && !validate_TstNode(&root, 5), "opened deeper the root's own is [%i]", octree_value(root));
    collapse_TstNode(&root);
    // a coarse lod of eight voxels: their commonest, the first of those as common, air only alone
    const byte eights[4][9] = { { 0, 0, 0, 0, 0, 0, 0, 5, 5 }, { 3, 4, 4, 3, 0, 0, 0, 0, 3 }, { 1, 2, 2, 7, 7, 7, 0, 0, 7 }, { 0 } };
    for (byte e = 0; e < 4; e++) {
        root = octree_leaf(0);
        for (byte i = 0; i < octree_length; i++) {
            set_TstNode(&root, 2, octree_positions[i], eights[e][i]);
        }
        const byte value = getv_TstNode(&root, 1, byte3_zero);
        zox_tst_check(value == eights[e][8], "eight [%i] reads [%i] a lod coarser, expected [%i]", e, value, eights[e][8]);
        collapse_TstNode(&root);
    }
    // set at a lod coarser than its voxels: an eight that's alike takes it, one that isn't keeps its voxels
    root = octree_leaf(1);
    set_TstNode(&root, 2, byte3_zero, 2);
    set_TstNode(&root, 1, (byte3) { 1, 1, 1 }, 6);
    set_TstNode(&root, 1, byte3_zero, 6);
    zox_tst_check(getv_TstNode(&root, 2, (byte3) { 3, 2, 3 }) == 6 && getv_TstNode(&root, 2, byte3_zero) == 2 && getv_TstNode(&root, 2, (byte3) { 1, 0, 0 }) == 1,
        "a coarse set gave [%i], and beside an edit [%i]", getv_TstNode(&root, 2, (byte3) { 3, 2, 3 }), getv_TstNode(&root, 2, (byte3) { 1, 0, 0 }));
    collapse_TstNode(&root);
    // 8 closed nodes, then an edit in one: they become 64 voxels
    const byte values[octree_length] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    root = zox_tst_octree_eight(values);
    zox_tst_check(octree_kind(root) == octree_kind_open, "8 closed ones joined are kind [%i]", octree_kind(root));
    set_TstNode(&root, 2, (byte3) { 3, 3, 3 }, 50);
    zox_tst_check(octree_kind(root) == octree_kind_voxels && getv_TstNode(&root, 2, (byte3) { 3, 3, 3 }) == 50 &&
        getv_TstNode(&root, 2, (byte3) { 2, 3, 3 }) == 8 && getv_TstNode(&root, 2, byte3_zero) == 1, "8 closed ones edited are kind [%i]", octree_kind(root));
    collapse_TstNode(&root);
    // a chunk of 16 a side with nothing alike in it: 1 and 8 blocks of nodes, 64 of voxels
    root = octree_leaf(0);
    for (int i = 0; i < 4096; i++) {
        set_TstNode(&root, 4, (byte3) { i & 15, i >> 4 & 15, i >> 8 }, 1 + (i * 7 + i / 16) % 250);
    }
    const uint worst = 8 + 9 * sizeof(octree_nodes) + 64 * sizeof(octree_voxels);
    zox_tst_check(count_bytes_TstNode(&root) == worst, "a full chunk is [%u] bytes, worked out [%u]", count_bytes_TstNode(&root), worst);
    zox_log("[tst] [metric] octree_kinds a chunk with nothing alike [%u] bytes", count_bytes_TstNode(&root));
    collapse_TstNode(&root);
}

// --- octree_set_get: single sets, inherit vs clean, random fill against a dense reference ---
void zox_tst_octree_set_get_check(ecs* world) {
    (void) world;
    TstNode root;
    // inherit: siblings keep the parent's value
    zox_tst_octree_init(&root, 4);
    byte3 p = { 5, 9, 30 };
    zox_tst_check(set_TstNode(&root, zox_tst_octree_depth, p, 2), "set said it couldn't");
    zox_tst_check(getv_TstNode(&root, zox_tst_octree_depth, p) == 2, "getv after set");
    zox_tst_check(getv_TstNode(&root, zox_tst_octree_depth, (byte3) { 4, 9, 30 }) == 4, "inherited sibling lost the parent value");
    zox_tst_check(getv_TstNode(&root, zox_tst_octree_depth, (byte3) { 0, 0, 0 }) == 4, "far voxel lost the root value");
    zox_tst_check((int) count_nodes_TstNode(&root) == 1 + 8 * zox_tst_octree_depth,
        "one set opened [%i] nodes, expected [%i]", (int) count_nodes_TstNode(&root), 1 + 8 * zox_tst_octree_depth);
    // shallower reads stop at the open node above, a walk by child finds the same leaf
    octree_node node = root;
    byte steps = 0;
    for (byte d = zox_tst_octree_depth; d-- > 0 && octree_is_open(node); steps++) {
        zox_tst_check(octree_is_open(get_TstNode(&root, steps, (byte3) { p.x >> (d + 1), p.y >> (d + 1), p.z >> (d + 1) })),
            "the node [%i] down to the leaf isn't open", steps);
        node = octree_child(node, (p.x >> d & 1) | (p.y >> d & 1) << 1 | (p.z >> d & 1) << 2);
    }
    zox_tst_check(steps == zox_tst_octree_depth && !octree_is_open(node) && octree_value(node) == 2, "walked [%i] down to [%i]", steps, octree_value(node));
    zox_tst_octree_free(&root);
    // clean: siblings are 0
    zox_tst_octree_init(&root, 4);
    zox_tst_check(set_clean_TstNode(&root, zox_tst_octree_depth, p, 2), "set_clean failed");
    zox_tst_check(getv_TstNode(&root, zox_tst_octree_depth, p) == 2, "getv after set_clean");
    zox_tst_check(getv_TstNode(&root, zox_tst_octree_depth, (byte3) { 4, 9, 30 }) == 0, "set_clean sibling isn't 0");
    zox_tst_octree_free(&root);
    // every corner and the middle
    zox_tst_octree_init(&root, 0);
    const byte m = zox_tst_octree_size - 1;
    byte3 corners[] = { {0,0,0}, {m,0,0}, {0,m,0}, {m,m,0}, {0,0,m}, {m,0,m}, {0,m,m}, {m,m,m}, {16,16,16}, {15,15,15} };
    for (byte i = 0; i < 10; i++) {
        set_TstNode(&root, zox_tst_octree_depth, corners[i], i + 1);
    }
    for (byte i = 0; i < 10; i++) {
        zox_tst_check(getv_TstNode(&root, zox_tst_octree_depth, corners[i]) == i + 1,
            "corner [%ix%ix%i] reads [%i]", corners[i].x, corners[i].y, corners[i].z,
            getv_TstNode(&root, zox_tst_octree_depth, corners[i]));
    }
    zox_tst_octree_free(&root);
    // random fill, sparse and dense
    static byte reference[zox_tst_octree_volume];
    int fills[] = { 50, 2000, 40000 };
    for (byte f = 0; f < 3; f++) {
        zox_tst_octree_seed = 1234 + f;
        zox_tst_octree_fill_random(&root, reference, fills[f], 6);
        zox_tst_octree_compare(&root, reference, fills[f] == 50 ? "sparse" : fills[f] == 2000 ? "medium" : "dense");
        // overwrite everything with one value, tree reads it everywhere
        for (int i = 0; i < zox_tst_octree_volume; i++) {
            set_TstNode(&root, zox_tst_octree_depth, zox_tst_octree_position(i), 3);
        }
        memset(reference, 3, zox_tst_octree_volume);
        zox_tst_octree_compare(&root, reference, "overwrite");
        zox_tst_octree_free(&root);
    }
}

// --- octree_reduce: reduce keeps every voxel, collapses what it can ---
void zox_tst_octree_reduce_check(ecs* world) {
    (void) world;
    static byte reference[zox_tst_octree_volume];
    TstNode root;
    int fills[] = { 30, 3000, 40000 };
    for (byte f = 0; f < 3; f++) {
        zox_tst_octree_seed = 99 + f;
        // few values, so plenty of uniform branches form
        zox_tst_octree_fill_random(&root, reference, fills[f], 2);
        int before = (int) count_nodes_TstNode(&root);
        reduce_TstNode(&root);
        int after = (int) count_nodes_TstNode(&root);
        zox_tst_octree_compare(&root, reference, "reduced");
        zox_tst_check(after <= before, "reduce grew the tree [%i] -> [%i]", before, after);
        zox_tst_check(!zox_tst_octree_count_reducible(root),
            "reduce left [%i] uniform branches open", zox_tst_octree_count_reducible(root));
        // reducing twice changes nothing
        reduce_TstNode(&root);
        zox_tst_check((int) count_nodes_TstNode(&root) == after, "second reduce changed the tree");
        zox_tst_octree_free(&root);
    }
    // a fully uniform tree collapses to its root
    zox_tst_octree_init(&root, 0);
    for (int i = 0; i < zox_tst_octree_volume; i++) {
        set_TstNode(&root, zox_tst_octree_depth, zox_tst_octree_position(i), 5);
    }
    zox_tst_check(reduce_TstNode(&root) == 1, "uniform reduce didn't report a collapse");
    zox_tst_check(!octree_is_open(root) && octree_value(root) == 5, "uniform tree didn't collapse to root value 5, value [%i]", octree_value(root));
    zox_tst_octree_free(&root);
    // setting a voxel back to its region's value then reducing collapses the path again
    zox_tst_octree_init(&root, 2);
    byte3 p = { 17, 3, 29 };
    set_TstNode(&root, zox_tst_octree_depth, p, 8);
    set_TstNode(&root, zox_tst_octree_depth, p, 2);
    reduce_TstNode(&root);
    zox_tst_check(!octree_is_open(root) && octree_value(root) == 2, "set then unset didn't reduce back to a closed root");
    zox_tst_octree_free(&root);
    // collapse frees the children
    root = octree_filled(1, 1);
    collapse_TstNode(&root);
    zox_tst_check(!octree_is_open(root), "collapse didn't free the root's children");
}

// --- octree_optimize: parent values become the mode (or max) of their children, leaves untouched ---
void zox_tst_octree_optimize_check(ecs* world) {
    (void) world;
    // typed (voxels): air is skipped, so a mostly air node takes its solid value
    const byte values[8] = { 0, 0, 0, 0, 0, 2, 3, 3 }, air[8] = { 0 };
    TstNode root = zox_tst_octree_eight(values);
    optimize_TstNode(&root);
    zox_tst_check(octree_value(root) == 3, "typed optimize picked [%i], expected solid mode [3]", octree_value(root));
    for (byte i = 0; i < 8; i++) {
        zox_tst_check(octree_value(octree_child(root, i)) == values[i], "optimize changed leaf [%i]", i);
    }
    zox_tst_octree_free(&root);
    // all air stays air
    root = zox_tst_octree_eight(air);
    optimize_TstNode(&root);
    zox_tst_check(octree_value(root) == 0, "all air optimized to [%i]", octree_value(root));
    zox_tst_octree_free(&root);
    // basic (lights): air counts, plain mode
    TstBasicNode basic = zox_tst_octree_eight(values);
    optimize_TstBasicNode(&basic);
    zox_tst_check(octree_value(basic) == 0, "basic optimize picked [%i], expected mode [0]", octree_value(basic));
    optimize_by_max_TstBasicNode(&basic);
    zox_tst_check(octree_value(basic) == 3, "optimize_by_max picked [%i], expected [3]", octree_value(basic));
    // deeper: max propagates bottom up
    zox_tst_check(set_TstBasicNode(&basic, 4, (byte3) { 15, 15, 15 }, 200), "basic deep set failed");
    optimize_by_max_TstBasicNode(&basic);
    zox_tst_check(octree_value(basic) == 200, "optimize_by_max didn't propagate a deep max, root [%i]", octree_value(basic));
    zox_tst_check(getv_TstBasicNode(&basic, 4, (byte3) { 15, 15, 15 }) == 200, "optimize_by_max changed a leaf");
    zox_tst_check(reduce_TstBasicNode(&basic) == 0, "basic reduce collapsed a non uniform tree");
    collapse_TstBasicNode(&basic);
    // random: optimize never changes any leaf
    static byte reference[zox_tst_octree_volume];
    zox_tst_octree_seed = 777;
    zox_tst_octree_fill_random(&root, reference, 5000, 5);
    optimize_TstNode(&root);
    zox_tst_octree_compare(&root, reference, "optimized");
    zox_tst_octree_free(&root);
}

// --- octree_clone_move: deep copies, moves, collapse ---
void zox_tst_octree_clone_move_check(ecs* world) {
    (void) world;
    static byte reference[zox_tst_octree_volume];
    TstNode src;
    TstNode dst;
    zox_tst_octree_seed = 4242;
    zox_tst_octree_fill_random(&src, reference, 4000, 4);
    clone_TstNode(&dst, &src);
    zox_tst_octree_compare(&dst, reference, "clone");
    zox_tst_check((int) count_nodes_TstNode(&dst) == (int) count_nodes_TstNode(&src), "clone node count differs");
    // writing to the source leaves the clone alone
    for (int i = 0; i < 2000; i++) {
        set_TstNode(&src, zox_tst_octree_depth, zox_tst_octree_random_position(), 9);
    }
    zox_tst_octree_compare(&dst, reference, "clone after source edits");
    zox_tst_octree_free(&src);
    zox_tst_octree_compare(&dst, reference, "clone after source freed");
    // move hands over the tree and resets the source
    TstNode moved;
    zox_tst_octree_init(&moved, 0);
    move_TstNode(&moved, &dst);
    zox_tst_check(!octree_is_open(dst) && octree_value(dst) == 0, "move didn't reset the source to the default value");
    zox_tst_octree_compare(&moved, reference, "moved");
    zox_tst_octree_free(&moved);
    // clone of a closed node
    zox_tst_octree_init(&src, 11);
    clone_TstNode(&dst, &src);
    zox_tst_check(!octree_is_open(dst) && octree_value(dst) == 11, "clone of a closed node");
    // collapse on a basic tree clears it, keeps the value
    TstBasicNode basic;
    basic = octree_leaf(1);
    set_TstBasicNode(&basic, 3, (byte3) { 1, 2, 3 }, 5);
    collapse_TstBasicNode(&basic);
    zox_tst_check(!octree_is_open(basic) && octree_value(basic) == 1, "collapse didn't clear children or lost the value");
}

// --- octree_queries: max value, contains, bounds ---
void zox_tst_octree_queries_check(ecs* world) {
    (void) world;
    static byte reference[zox_tst_octree_volume];
    TstNode root;
    for (byte f = 0; f < 4; f++) {
        zox_tst_octree_seed = 31 + f;
        // mostly air, a few solids, so the bounds are interesting
        zox_tst_octree_init(&root, 0);
        memset(reference, 0, zox_tst_octree_volume);
        int count = f == 0 ? 0 : 1 + (zox_tst_octree_rand() % 40);
        for (int i = 0; i < count; i++) {
            byte3 p = zox_tst_octree_random_position();
            // keep some inside a smaller box
            if (f == 2) {
                p.x %= 12; p.y %= 5; p.z %= 20;
            }
            byte value = 1 + zox_tst_octree_rand() % 9;
            set_TstNode(&root, zox_tst_octree_depth, p, value);
            reference[zox_tst_octree_index(p)] = value;
        }
        if (f == 3) {
            reduce_TstNode(&root);
        }
        byte max = 0;
        byte has[256] = { 0 };
        int3 bounds = int3_zero;
        for (int i = 0; i < zox_tst_octree_volume; i++) {
            byte v = reference[i];
            has[v] = 1;
            if (v > max) {
                max = v;
            }
            if (v) {
                byte3 p = zox_tst_octree_position(i);
                if (p.x + 1 > bounds.x) bounds.x = p.x + 1;
                if (p.y + 1 > bounds.y) bounds.y = p.y + 1;
                if (p.z + 1 > bounds.z) bounds.z = p.z + 1;
            }
        }
        byte tree_max = get_max_value_TstNode(&root);
        zox_tst_check(tree_max == max, "[%i] max value [%i], expected [%i]", f, tree_max, max);
        for (byte v = 1; v < 12; v++) {
            byte is_in = is_in_TstNode(&root, v);
            zox_tst_check(is_in == has[v], "[%i] is_in_octree [%i] says [%i], expected [%i]", f, v, is_in, has[v]);
        }
        const int3 tree_bounds = get_bounds_TstNode(&root, zox_tst_octree_depth);
        zox_tst_check(int3_equals(tree_bounds, bounds),
            "[%i] bounds [%ix%ix%i], expected [%ix%ix%i]", f,
            tree_bounds.x, tree_bounds.y, tree_bounds.z,
            bounds.x, bounds.y, bounds.z);
        zox_tst_octree_free(&root);
    }
    // a solid closed root fills the whole volume
    zox_tst_octree_init(&root, 1);
    const int3 full = get_bounds_TstNode(&root, zox_tst_octree_depth);
    zox_tst_check(full.x == zox_tst_octree_size && full.y == zox_tst_octree_size && full.z == zox_tst_octree_size,
        "solid root bounds [%ix%ix%i]", full.x, full.y, full.z);
    zox_tst_octree_free(&root);
    // a model as wide as 256 voxels and past it
    const byte deep[2] = { 8, 9 };
    for (byte i = 0; i < 2; i++) {
        const int length = octree_size(deep[i]);
        zox_tst_octree_init(&root, 1);
        const int3 all = get_bounds_TstNode(&root, deep[i]);
        zox_tst_check(int3_equals(all, int3_single(length)), "bounds at depth [%i] are [%ix%ix%i]", deep[i], all.x, all.y, all.z);
        zox_tst_octree_free(&root);
    }
    // face_same_at_depths: a face at a fine depth against a coarse one, as every face cell read both ways
    const byte depth_pairs[4][2] = { { 1, 3 }, { 2, 5 }, { 3, 5 }, { 4, 5 } };
    const int fills[3] = { 6, 60, 3000 };
    int wrong = 0, same = 0, faces = 0;
    for (byte f = 0; f < 3; f++) {
        zox_tst_octree_fill_random(&root, reference, fills[f], 3);
        optimize_TstNode(&root);
        for (byte pair = 0; pair < 4; pair++) {
            const byte coarse = depth_pairs[pair][0], fine = depth_pairs[pair][1];
            const int size = octree_size(fine), shift = fine - coarse;
            for (byte dir = 0; dir < 6; dir++) {
                const byte axis = dir / 2, a = axis == 0 ? 1 : 0, b = axis == 2 ? 1 : 2;
                byte expected = 1;
                for (int u = 0; u < size && expected; u++) for (int v = 0; v < size; v++) {
                    byte cell[3];
                    cell[axis] = (dir & 1) ? size - 1 : 0;
                    cell[a] = u;
                    cell[b] = v;
                    const byte3 at = { cell[0], cell[1], cell[2] };
                    if (getv_TstNode(&root, fine, at) !=
                        getv_TstNode(&root, coarse, (byte3) { at.x >> shift, at.y >> shift, at.z >> shift }))
                    {
                        expected = 0;
                        break;
                    }
                }
                wrong += face_same_at_depths_TstNode(&root, coarse, fine, dir) != expected;
                same += expected;
                faces++;
            }
        }
        zox_tst_octree_free(&root);
    }
    zox_tst_check(!wrong, "face_same_at_depths wrong on [%i] of [%i] faces", wrong, faces);
    zox_tst_check(same && same < faces, "faces the same [%i] of [%i]: both answers checked", same, faces);
}

// --- octree_neighbors: adjacent leaves inside a chunk and across to neighbour chunks ---
void zox_tst_octree_neighbors_check(ecs* world) {
    (void) world;
    const byte depth = 3;
    const byte size = 1 << depth;
    const byte max = size - 1;
    // center tree with a unique value per voxel, neighbours uniform (10 + dir)
    TstNode center;
    zox_tst_octree_init(&center, 0);
    for (byte x = 0; x < size; x++) for (byte y = 0; y < size; y++) for (byte z = 0; z < size; z++) {
        set_TstNode(&center, depth, (byte3) { x, y, z }, 1 + x + y * size + z * size * size % 100);
    }
    TstNode sides[6];
    const TstNode* neighbors[6];
    for (byte dir = 0; dir < 6; dir++) {
        zox_tst_octree_init(&sides[dir], 10 + dir);
        // give each neighbour one marked voxel on the face touching the center
        byte3 face = { 2, 5, 6 };
        byte axis = dir >> 1;
        byte touching = (dir & 1) ? 0 : max;
        if (axis == 0) face.x = touching; else if (axis == 1) face.y = touching; else face.z = touching;
        set_TstNode(&sides[dir], depth, face, 50 + dir);
        neighbors[dir] = &sides[dir];
    }
    int mismatches = 0;
    for (byte x = 0; x < size; x++) for (byte y = 0; y < size; y++) for (byte z = 0; z < size; z++) {
        for (byte dir = 0; dir < 6; dir++) {
            byte3 p = { x, y, z };
            int3 moved = move_position((int3) { x, y, z }, dir);
            byte expected;
            if (moved.x >= 0 && moved.x < size && moved.y >= 0 && moved.y < size && moved.z >= 0 && moved.z < size) {
                expected = getv_TstNode(&center, depth, int3_to_byte3(moved));
            } else {
                byte3 wrapped = int3_to_byte3(reverse_position(moved, dir, size));
                expected = getv_TstNode(&sides[dir], depth, wrapped);
            }
            TstNode n = octree_leaf(0);
            const byte there = get_neighbor_TstNode(&center, neighbors, dir, p, depth, &n);
            if (!there || octree_value(n) != expected) {
                if (!mismatches) {
                    zox_loge("[tst] neighbor at [%ix%ix%i] dir [%i] gave [%i], expected [%i]",
                        x, y, z, dir, octree_value(n), expected);
                }
                mismatches++;
            }
        }
    }
    zox_tst_check(!mismatches, "[%i] neighbor lookups wrong", mismatches);
    // the marked face voxels are found from the center's matching edge
    for (byte dir = 0; dir < 6; dir++) {
        byte3 p = { 2, 5, 6 };
        byte axis = dir >> 1;
        byte edge = (dir & 1) ? max : 0;
        if (axis == 0) p.x = edge; else if (axis == 1) p.y = edge; else p.z = edge;
        TstNode n = octree_leaf(0);
        const byte there = get_neighbor_TstNode(&center, neighbors, dir, p, depth, &n);
        zox_tst_check(there && octree_value(n) == 50 + dir, "dir [%i] didn't find the marked face voxel, got [%i]", dir, octree_value(n));
    }
    // no neighbours: edges give 0, inside still works
    TstNode none;
    zox_tst_check(!get_neighbor_TstNode(&center, NULL, 0, (byte3) { 0, 3, 3 }, depth, &none), "edge without neighbours returned a node");
    zox_tst_check(get_neighbor_TstNode(&center, NULL, 1, (byte3) { 0, 3, 3 }, depth, &none), "inside lookup without neighbours failed");
    const TstNode* missing[6] = { 0 };
    zox_tst_check(!get_neighbor_TstNode(&center, missing, 3, (byte3) { 1, max, 1 }, depth, &none), "edge with a NULL neighbour returned a node");
    zox_tst_check(!get_neighbor_TstNode(&center, neighbors, 6, byte3_zero, depth, &none), "invalid dir returned a node");
    zox_tst_octree_free(&center);
    for (byte dir = 0; dir < 6; dir++) {
        zox_tst_octree_free(&sides[dir]);
    }
    // is_on_edge_octree
    zox_tst_check(is_on_edge_octree(depth, (int3) { 0, 3, 3 }, direction_left), "left edge not detected");
    zox_tst_check(!is_on_edge_octree(depth, (int3) { 0, 3, 3 }, direction_right), "inside reported as edge");
    zox_tst_check(is_on_edge_octree(depth, (int3) { 3, 3, max }, direction_front), "front edge not detected");
}

// --- octree_nearby: the 27 chunk getv_nearby used by lights, with locks ---
void zox_tst_octree_nearby_check(ecs* world) {
    (void) world;
    const byte depth = 3;
    const byte size = 1 << depth;
    TstBasicNode trees[27];
    const TstBasicNode* octrees[27];
    spinlock lock_values[27];
    spinlock* locks[27];
    for (byte i = 0; i < 27; i++) {
        trees[i] = octree_leaf(100 + i);
        octrees[i] = &trees[i];
        spinlock_init(&lock_values[i]);
        locks[i] = &lock_values[i];
    }
    const byte center = OCTREE_INDEX(0, 0, 0);
    zox_tst_check(center == 13, "OCTREE_INDEX(0,0,0) is [%i]", center);
    set_TstBasicNode(&trees[center], depth, (byte3) { 4, 4, 4 }, 7);
    int mismatches = 0;
    for (sbyte ox = -1; ox <= 1; ox++) for (sbyte oy = -1; oy <= 1; oy++) for (sbyte oz = -1; oz <= 1; oz++) {
        byte3 positions[] = { { 0, 0, 0 }, { 7, 7, 7 }, { 4, 3, 4 }, { 0, 7, 3 } };
        for (byte k = 0; k < 4; k++) {
            byte3 p = positions[k];
            int rx = p.x + ox, ry = p.y + oy, rz = p.z + oz;
            sbyte cx = rx < 0 ? -1 : rx >= size ? 1 : 0;
            sbyte cy = ry < 0 ? -1 : ry >= size ? 1 : 0;
            sbyte cz = rz < 0 ? -1 : rz >= size ? 1 : 0;
            byte3 local = { (rx + size) % size, (ry + size) % size, (rz + size) % size };
            byte expected = getv_TstBasicNode(&trees[OCTREE_INDEX(cx, cy, cz)], depth, local);
            byte got = getv_nearby_TstBasicNode(octrees, locks, p, depth, (sbyte3) { ox, oy, oz }, 255);
            if (got != expected) {
                if (!mismatches) {
                    zox_loge("[tst] nearby [%ix%ix%i] + [%ix%ix%i] gave [%i], expected [%i]",
                        p.x, p.y, p.z, ox, oy, oz, got, expected);
                }
                mismatches++;
            }
        }
    }
    zox_tst_check(!mismatches, "[%i] nearby lookups wrong", mismatches);
    zox_tst_check(getv_nearby_TstBasicNode(octrees, locks, (byte3) { 4, 4, 3 }, depth, (sbyte3) { 0, 0, 1 }, 255) == 7,
        "nearby didn't read the center's detail voxel");
#ifndef zox_windows
    // locks are released after every read
    for (byte i = 0; i < 27; i++) {
        zox_tst_check(!atomic_load(&lock_values[i].held), "lock [%i] left locked", i);
    }
#endif
    // missing chunk and too deep give the oob value
    octrees[OCTREE_INDEX(-1, 0, 0)] = NULL;
    zox_tst_check(getv_nearby_TstBasicNode(octrees, locks, (byte3) { 0, 2, 2 }, depth, (sbyte3) { -1, 0, 0 }, 77) == 77,
        "missing neighbour didn't give the oob value");
    zox_tst_check(getv_nearby_TstBasicNode(octrees, locks, byte3_zero, 7, sbyte3_zero, 66) == 66, "depth 7 didn't give the oob value");
    zox_tst_check(getv_nearby_TstBasicNode(NULL, locks, byte3_zero, depth, sbyte3_zero, 55) == 55, "NULL octrees didn't give the oob value");
    for (byte i = 0; i < 27; i++) {
        collapse_TstBasicNode(&trees[i]);
    }
}

// --- octree_leaks: every way of freeing a tree gives back all its memory (glibc only) ---
//  - skipped under AddressSanitizer (build.sh --memory), its malloc doesn't fill mallinfo2,
//      and it checks leaks itself
#if defined(__GLIBC__) && !defined(__SANITIZE_ADDRESS__)
#include <malloc.h>

static inline long zox_tst_octree_heap() {
    struct mallinfo2 info = mallinfo2();
    return (long) info.uordblks;
}

// builds a deep random tree, values in [0, 3) so reduce has work to do
static inline void zox_tst_octree_build(TstNode* root, int count) {
    zox_tst_octree_init(root, 0);
    for (int i = 0; i < count; i++) {
        set_TstNode(root, zox_tst_octree_depth, zox_tst_octree_random_position(), zox_tst_octree_rand() % 3);
    }
}

// runs a build + free many times, a leak grows the heap by far more than the slack
#define zox_tst_octree_leak_rounds 20
#define zox_tst_octree_leak_slack 16384

static inline void zox_tst_octree_leak_check(const char* label, int mode) {
    zox_tst_octree_seed = 555;
    TstNode root;
    TstNode copy;
    // warm up so malloc's own bookkeeping is allocated
    zox_tst_octree_build(&root, 3000);
    zox_tst_octree_free(&root);
    const long before = zox_tst_octree_heap();
    long built = 0;
    for (int r = 0; r < zox_tst_octree_leak_rounds; r++) {
        zox_tst_octree_build(&root, 3000);
        if (!r) {
            built = zox_tst_octree_heap() - before;
        }
        if (mode == 0) {
            collapse_TstNode(&root);
        } else if (mode == 1) {
            collapse_TstNode(&root);
        } else if (mode == 2) {
            move_TstNode(&copy, &root);
            collapse_TstNode(&copy);
        } else if (mode == 3) {
            reduce_TstNode(&root);
            collapse_TstNode(&root);
        } else if (mode == 4) {
            clone_TstNode(&copy, &root);
            collapse_TstNode(&root);
            collapse_TstNode(&copy);
        } else if (mode == 5) {
            optimize_reduce_TstNode(&root);
            collapse_TstNode(&root);
        }
        zox_tst_check(!octree_is_open(root), "[%s] left children on the root", label);
    }
    const long grown = zox_tst_octree_heap() - before;
    zox_tst_check(built > zox_tst_octree_leak_slack, "[%s] building only used [%li] bytes, test can't see leaks", label, built);
    zox_tst_check(grown < zox_tst_octree_leak_slack,
        "[%s] leaked [%li] bytes over [%i] rounds (one tree is [%li] bytes)",
        label, grown, zox_tst_octree_leak_rounds, built);
}

void zox_tst_octree_leaks_check(ecs* world) {
    (void) world;
    zox_tst_octree_leak_check("close", 0);
    zox_tst_octree_leak_check("collapse", 1);
    zox_tst_octree_leak_check("move", 2);
    zox_tst_octree_leak_check("reduce", 3);
    zox_tst_octree_leak_check("clone", 4);
    zox_tst_octree_leak_check("optimize_reduce", 5);
    // close keeps the value
    TstNode root;
    zox_tst_octree_init(&root, 6);
    set_TstNode(&root, zox_tst_octree_depth, (byte3) { 1, 2, 3 }, 9);
    collapse_TstNode(&root);
    zox_tst_check(!octree_is_open(root) && octree_value(root) == 6, "close lost the value, [%i]", octree_value(root));
}
#else
void zox_tst_octree_leaks_check(ecs* world) {
    (void) world;
    zox_log("[tst] octree_leaks needs glibc mallinfo2 (and no AddressSanitizer), skipped");
}
#endif

// --- octree_validate: the invariant check passes good trees, and catches each broken invariant once ---
void zox_tst_octree_validate_check(ecs* world) {
    (void) world;
    static byte reference[zox_tst_octree_volume];
    TstNode root;
    zox_tst_octree_seed = 7;
    zox_tst_octree_fill_random(&root, reference, 2000, 4);
    zox_tst_check(!validate_TstNode(&root, zox_tst_octree_depth), "a random tree broke its invariants");
    optimize_reduce_TstNode(&root);
    zox_tst_check(!validate_TstNode(&root, zox_tst_octree_depth), "an optimized tree broke its invariants");
    zox_tst_check(validate_TstNode(&root, zox_tst_octree_depth - 1) > 0, "children below a shallower depth passed");
    // the dump walks the same tree, a line a node to its depth
    TstNode small;
    zox_tst_octree_init(&small, 1);
    set_TstNode(&small, 1, (byte3) { 1, 0, 0 }, 2);
    dump_TstNode(&small, 1);
    zox_tst_check(count_nodes_TstNode(&small) == 9, "a one depth tree has [%u] nodes", count_nodes_TstNode(&small));
    collapse_TstNode(&small);
    zox_tst_octree_free(&root);
}

// octree_from_grid: a tree built from a grid (octree_fill_grid's layout) reads as it, fully reduced, and back to the
//  same grid; with high (the data's bounds), cubes past it 0 leaves and the rest the same
void zox_tst_octree_from_grid_check(ecs* world) {
    (void) world;
    static byte reference[zox_tst_octree_volume];
    static byte grid[zox_tst_octree_volume];
    static byte back[zox_tst_octree_volume];
    const int length = zox_tst_octree_size;
    int fills[] = { 30, 3000, 40000 };
    for (byte f = 0; f < 3; f++) {
        zox_tst_octree_seed = 199 + f;
        TstNode filled;
        zox_tst_octree_fill_random(&filled, reference, fills[f], 3);
        zox_tst_octree_free(&filled);
        for (int i = 0; i < zox_tst_octree_volume; i++) {
            const byte3 p = zox_tst_octree_position(i);
            grid[(p.x * length + p.y) * length + p.z] = reference[i];
        }
        TstNode root;
        zox_tst_octree_init(&root, 0);
        root = octree_from_grid(0, zox_tst_octree_depth, int3_zero, grid,
            length, (int3) { length, length, length });
        zox_tst_octree_compare(&root, reference, "from a grid");
        zox_tst_check(!zox_tst_octree_count_reducible(root), "built from a grid with [%i] uniform branches open",
            zox_tst_octree_count_reducible(root));
        octree_fill_grid(root, 0, zox_tst_octree_depth, int3_zero,
            int3_zero, back, length, 0);
        zox_tst_check(!memcmp(grid, back, zox_tst_octree_volume), "from a grid and back [%i] differs", f);
        zox_tst_octree_free(&root);
    }
    // its data in a corner (as a body in its tree's cube): built with high, the same as without
    const int3 high = { 10, 20, 7 };
    for (int i = 0; i < zox_tst_octree_volume; i++) {
        const byte3 p = zox_tst_octree_position(i);
        const byte value = p.x < high.x && p.y < high.y && p.z < high.z ? 1 + (zox_tst_octree_rand() % 3) : 0;
        reference[i] = value;
        grid[(p.x * length + p.y) * length + p.z] = value;
    }
    TstNode root;
    zox_tst_octree_init(&root, 0);
    root = octree_from_grid(0, zox_tst_octree_depth, int3_zero, grid,
        length, high);
    zox_tst_octree_compare(&root, reference, "from a grid with its bounds");
    zox_tst_octree_free(&root);
}

#include "components.c"

void zox_tsts_octrees(ecs* world) {
    const double timeout = 30;
    zox_components_tst_octrees(world);
    zox_tst_add("octree_basics", zox_tst_octrees_ready, zox_tst_octree_basics_check, timeout);
    zox_tst_add("octree_kinds", zox_tst_octrees_ready, zox_tst_octree_kinds_check, timeout);
    zox_tst_add("octree_set_get", zox_tst_octrees_ready, zox_tst_octree_set_get_check, timeout);
    zox_tst_add("octree_reduce", zox_tst_octrees_ready, zox_tst_octree_reduce_check, timeout);
    zox_tst_add("octree_optimize", zox_tst_octrees_ready, zox_tst_octree_optimize_check, timeout);
    zox_tst_add("octree_clone_move", zox_tst_octrees_ready, zox_tst_octree_clone_move_check, timeout);
    zox_tst_add("octree_from_grid", zox_tst_octrees_ready, zox_tst_octree_from_grid_check, timeout);
    zox_tst_add("octree_queries", zox_tst_octrees_ready, zox_tst_octree_queries_check, timeout);
    zox_tst_add("octree_neighbors", zox_tst_octrees_ready, zox_tst_octree_neighbors_check, timeout);
    zox_tst_add("octree_nearby", zox_tst_octrees_ready, zox_tst_octree_nearby_check, timeout);
    zox_tst_add("octree_leaks", zox_tst_octrees_ready, zox_tst_octree_leaks_check, timeout);
    zox_tst_add("octree_validate", zox_tst_octrees_ready, zox_tst_octree_validate_check, timeout);
    zox_tst_add("octree_components", zox_tst_octrees_ready, zox_tst_octree_components_check, timeout);
}
