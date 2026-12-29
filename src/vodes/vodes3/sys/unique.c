// blocks one of a kind up close (doc/design/blocks.md, Variety): a block with a BlockUniqueGraph (flowers, debris, vines, trees)
//  - within vodes_unique_distance chunks each of its block voxes gets a model of its own, its child: the graph run on
//    its DNA, a seed from its place in the world, so it's the same each time and nothing is saved
//  - it shows the shared model till its own is meshed, and again once it's further off (its own deleted)
//  - one of limbs (a tree) is drawn on a skeleton of them, bending in the wind, a depth finer than the shared one:
//    its limbs are the shared one's, turned a little (LimbsLike), its leaves its own, so the change is hardly seen
//  - vodes_unique_a_frame begun a frame
//  - work to do (UpdateVodesUnique) is on a chunk that has some (VodesUnique), as one spawns or its distance changes

// a block vox's block in the world
static inline int3 vode_place(ecs* world, entity vode, entity chunk) {
    const int length = octree_size(zox_getv(chunk, NodeDepth));
    return int3_add(int3_scale(zox_getv(chunk, ChunkPosition), length), byte3_to_int3(zox_getv(vode, VoxelLocalPosition)));
}

// how one looks: its shared model's colours, varied by its block's BlockUniqueColor, its graph's shapes by its DNA
static entity spawn_vode_own_model(ecs* world, entity vode, entity chunk, entity graph) {
    const entity shared = zox_get_link(world, vode, ModelLink);
    zox_assume_value(shared, Seed, 0);
    const int3 place = vode_place(world, vode, chunk);
    const lint dna = position_seed((uint) zox_getv(shared, Seed), place);
    const entity block = zox_get_link(world, vode, BlockLink);
    const float vary = zox_has(block, BlockUniqueColor) ? zox_getv(block, BlockUniqueColor) : 0;
    const color fill = zox_getv(shared, Color);
    // only seen up close: its finest mesh alone, at Block Res now (the shared one can be finer), as big as it; none if its
    //  skeleton draws it, a depth finer
    const byte finest = zox_getv(shared, MaxRenderDepth), limbs = zox_has(shared, ModelLimbs);
    const byte depth = limbs ? finest + 1 : byte_min(finest, block_model_depth());
    const entity e = limbs ? spawn_vox_unmeshed(world, vode, "unique", depth) :
        spawn_vox_lods_from(world, vode, "unique", depth, depth, NULL);
    zox_setv(e, BlockScale, zox_getv(shared, BlockScale) * octree_size(finest) / octree_size(depth));
    zox_setv(e, Seed, dna);
    zox_setv(e, Color, vary > 0 ? vary_color(fill, dna, vary) : fill);
    if (limbs) {
        zox_setv(e, LimbsLike, zox_getv(shared, Seed));
    }
    if (zox_has(shared, VoxUniqueColors)) {
        zox_setv(e, VoxUniqueColors, zox_getv(shared, VoxUniqueColors));
        zox_setv(e, VoxColorRange, zox_getv(shared, VoxColorRange));
    }
    set_block_vox_graph(world, e, graph);
    if (zox_has(shared, SecondaryColor)) {
        const color second = zox_getv(shared, SecondaryColor);
        zox_setv(e, SecondaryColor, vary > 0 ? vary_color(second, dna + 1, vary * 2) : second);
    }
    if (zox_has(block, BlockClinging) && zox_has(chunk, BlockDatas)) {
        ModelJoins joins = { .place = place };
        joins.side = get_block_joins(zox_get(chunk, BlockDatas), zox_getv(vode, VoxelLocalPosition), &joins.joins);
        zox_set_ptr(e, ModelJoins, joins);
    }
    zox_add(e, UniqueModel);
    zox_add(e, UniqueModelNew);
    zox_link(world, vode, UniqueModelLink, e);
    return e;
}

static void vode_show_shared(ecs* world, entity vode) {
    const entity block = zox_get_link(world, vode, BlockLink);
    const entity model = zox_get_link(world, block, ModelLink);
    const entity shared = block_vox_model(world, model, vode_place(world, vode, zox_get_link(world, vode, ChunkLink)));
    if (zox_has(vode, SkeletonOwner)) {
        limbs_body_end(world, vode);
        zox_add(vode, RendererInstance);
        zox_setv(vode, RenderDepth, block_model_render_depth(world, block, shared,
            camera_distance_to_block_depth(zox_getv(zox_get_link(world, vode, ChunkLink), RenderDistance))));
    }
    zox_delete(zox_get_link(world, vode, UniqueModelLink));
    zox_unlink_all(world, vode, UniqueModelLink);
    zox_set_link(world, vode, ModelLink, shared);
    instance_lod_link(world, vode, shared, zox_getv(vode, RenderDepth));
}

// a chunk's block voxes given their own models or the shared ones back; 1 once none are left to give, room: how many more
//  can begin this frame
static byte vodes_unique_dive(ecs* world, entity chunk, const VoxelNode* node, byte is_close, int* room) {
    if (is_linked_VoxelNode(node)) {
        const entity e = get_entity_VoxelNode(node);
        const entity block = zox_valid(e) ? zox_get_link(world, e, BlockLink) : 0;
        const entity graph = zox_valid(block) ? zox_get_link(world, block, BlockUniqueGraph) : 0;
        const byte is_own = graph && zox_valid(zox_get_link(world, e, UniqueModelLink));
        if (!graph || is_own == is_close) {
            return 1;
        } else if (is_own) {
            vode_show_shared(world, e);
        } else if (*room > 0) {
            spawn_vode_own_model(world, e, chunk, graph);
            (*room)--;
        } else {
            return 0;
        }
        return 1;
    }
    byte is_done = 1;
    if (!is_closed_VoxelNode(node) && has_children_VoxelNode(node)) {
        const VoxelNode* kids = get_children_VoxelNode(node);
        for (byte i = 0; i < octree_length; i++) {
            is_done &= vodes_unique_dive(world, chunk, &kids[i], is_close, room);
        }
    }
    return is_done;
}

void vodes_unique_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDistance);
    zox_sys_in(VoxelNode);
    int room = vodes_unique_a_frame;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDistance, distance);
        zox_sys_i(VoxelNode, node);
        const byte is_close = distance->value < vodes_unique_distance;
        if (is_close && room <= 0) {
            continue;   // next frame
        }
        spinlock* lock = zox_octree_lock(world, e);
        zox_octree_read_begin(lock);
        const byte is_done = vodes_unique_dive(world, e, node, is_close, &room);
        zox_octree_read_end(lock);
        if (is_done) {
            zox_remove(e, UpdateVodesUnique);
        }
    }
    zox_sys_on_end();
} zoxd_system(vodes_unique_system);

// one of limbs: its skeleton begun, 1 once it's meshed: it's drawn instead of the shared model's instance
static byte vode_unique_body(ecs* world, entity vode, entity model) {
    if (!zox_has(vode, SkeletonOwner)) {
        zox_setv(vode, RenderDepth, zox_getv(model, MaxRenderDepth));
        limbs_body_begin(world, vode, model);
        return 0;
    }
    const entity skeleton = zox_get_link(world, vode, SkeletonLink);
    if (!zox_valid(skeleton) || !zox_is_linked_any(world, skeleton, ActiveMesh)) {
        return 0;
    }
    zox_remove(vode, RendererInstance);
    return 1;
}

// one's own model meshed at the depth it's seen at: shown
void vode_unique_show_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity vode = zox_get_parent(world, e);
        if (zox_valid(vode) && zox_has(e, ModelLimbs)) {
            if (vode_unique_body(world, vode, e)) {
                zox_set_link(world, vode, ModelLink, e);
                zox_remove(e, UniqueModelNew);
            }
            continue;
        }
        const entity mesh = zox_valid(vode) ? get_model_lod_mesh(world, e, zox_getv(vode, RenderDepth)) : 0;
        if (!mesh || !zox_getv(mesh, MeshRenderCount)) {
            continue;
        }
        zox_set_link(world, vode, ModelLink, e);
        zox_set_link(world, vode, InstanceLink, mesh);
        zox_remove(e, UniqueModelNew);
    }
    zox_sys_on_end();
} zoxd_system(vode_unique_show_system);

// every chunk with some looked at again (the setting changed)
void vodes_unique_refresh(ecs* world) {
    zox_each_begin(VodesUnique);
        zox_add(e, UpdateVodesUnique);
    zox_each_end();
}

// all of them made again (Block Res changed), the shared one shown meanwhile
void vodes_unique_again(ecs* world) {
    zox_each_begin(UniqueModel);
        vode_show_shared(world, zox_get_parent(world, e));
    zox_each_end();
    vodes_unique_refresh(world);
}
