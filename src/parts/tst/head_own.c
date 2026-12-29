// tst: head_own, a character's head's model by the lod asked for (body_head_model), bare: a person's head's graph, no realm
//  - at 0 its own from its Face: a nose and ears make it bigger, its eyes' colour turned round the hues
//  - one with its realm's face comes out as its realm's head, voxel for voxel: what looked right still does
//  - at 1, or without a Face, it keeps its realm's
//  - run: bash bsh/tst.sh head_own
enum { zox_tst_head_faced, zox_tst_head_plain, zox_tst_head_far, zox_tst_head_faceless, zox_tst_heads_count };
static entity zox_tst_head_holder, zox_tst_head_shared, zox_tst_head_kind, zox_tst_head_characters[zox_tst_heads_count], zox_tst_head_parts[zox_tst_heads_count];

// voxel for voxel: a node all of one value may still be split in one of them
static byte zox_tst_same_voxels(const VoxelNode* a, const VoxelNode* b) {
    const byte a_split = has_children_VoxelNode(a), b_split = has_children_VoxelNode(b);
    if (!a_split && !b_split) {
        return a->value == b->value;
    }
    for (byte i = 0; i < octree_length; i++) {
        if (!zox_tst_same_voxels(a_split ? (const VoxelNode*) a->ptr + i : a, b_split ? (const VoxelNode*) b->ptr + i : b)) {
            return 0;
        }
    }
    return 1;
}

static byte zox_tst_head_own_ready(ecs* world) {
    static int step;
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        const byte3 nsize = byte3_single(26);
        zox_defer_begin();     // made in a system, as a realm's are
        const entity holder = zox_new();
        const entity graph = spawn_blueprint_head(world, nsize, nodegraph_max_depth, color_red, color_green);
        zox_set_parent(world, graph, holder);
        const entity shared = spawn_vox_unmeshed(world, holder, "tst_head", 4);
        zox_setv(shared, Seed, 5);
        zox_setv(shared, Color, color_red);
        model_graph_run(world, graph, shared);
        const entity realm_head = zox_new();
        zox_set_parent(world, realm_head, holder);
        zox_set_link(world, realm_head, ModelLink, shared);
        for (byte i = 0; i < zox_tst_heads_count; i++) {
            const entity character = zox_new();
            zox_set_parent(world, character, holder);
            zox_tst_head_characters[i] = character;
            Face face = head_face_plain(nsize);
            if (i != zox_tst_head_plain) {
                face.nose_length = 6;
                face.nose_width = 2;
                face.ears = 3;
                face.eye_turn = 90;
            }
            if (i != zox_tst_head_faceless) {
                zox_set_ptr(character, Face, face);
            }
            zox_tst_head_parts[i] = zox_new();
            zox_set_parent(world, zox_tst_head_parts[i], holder);
            zox_set_link(world, zox_tst_head_parts[i], ModelLink, shared);
        }
        zox_defer_end();
        zox_tst_head_holder = holder;
        zox_tst_head_shared = shared;
        zox_tst_head_kind = realm_head;
        step++;
        return 0;
    }
    if (step == 1) {       // its realm's head is there by the time any spawns
        zox_defer_begin();
        for (byte i = 0; i < zox_tst_heads_count; i++) {
            body_head_model(world, zox_tst_head_characters[i], zox_tst_head_parts[i], zox_tst_head_kind, i == zox_tst_head_far);
        }
        zox_defer_end();
        step++;
        return 0;
    }
    zox_tst_waiting = "the heads made";
    for (byte i = 0; i < zox_tst_heads_count; i++) {
        if (zox_has(zox_get_link(world, zox_tst_head_parts[i], ModelLink), Generating)) {
            return 0;
        }
    }
    return !zox_has(zox_tst_head_shared, Generating);
}

static void zox_tst_head_own_check(ecs* world) {
    const entity shared = zox_tst_head_shared;
    entity models[zox_tst_heads_count];
    for (byte i = 0; i < zox_tst_heads_count; i++) {
        models[i] = zox_get_link(world, zox_tst_head_parts[i], ModelLink);
    }
    zox_tst_check(models[zox_tst_head_far] == shared, "one further off has a head of its own");
    zox_tst_check(models[zox_tst_head_faceless] == shared, "one with no face has a head of its own");
    const entity faced = models[zox_tst_head_faced], plain = models[zox_tst_head_plain];
    if (faced == shared || plain == shared) {
        zox_tst_check(0, "one near has its realm's head");
    } else {
        const int3 size = zox_getv(shared, ChunkSize), own = zox_getv(faced, ChunkSize);
        zox_tst_check(own.z > size.z && own.x > size.x, "a nose and ears left it [%ix%ix%i], its realm's [%ix%ix%i]", own.x, own.y, own.z,
            size.x, size.y, size.z);
        const ColorRGBs *a = zox_get(shared, ColorRGBs), *b = zox_get(faced, ColorRGBs), *c = zox_get(plain, ColorRGBs);
        zox_tst_check(a->length && a->length == b->length && memcmp(a->value, b->value, a->length * sizeof(color_rgb)), "its eyes are its realm's colour");
        zox_tst_check(a->length == c->length && !memcmp(a->value, c->value, a->length * sizeof(color_rgb)), "its realm's face has other colours");
        zox_tst_check(zox_tst_same_voxels(zox_get(shared, VoxelNode), zox_get(plain, VoxelNode)), "its realm's face came out another shape");
        zox_tst_check(!zox_tst_same_voxels(zox_get(shared, VoxelNode), zox_get(faced, VoxelNode)), "its own face came out its realm's");
    }
    zox_delete(zox_tst_head_holder);
}
