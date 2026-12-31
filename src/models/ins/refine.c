// Block Res raised: the block models coarser than they're drawn at made again finer by their graphs (NodeGraphLink), on
//  the same entities, so what links them stays as it is (a placed block, open, holding things)
//  - as big in the world: its voxels as much smaller as there are more
//  - its lod meshes stand for a depth as much finer, and draw as they were till they're meshed again; its run is
//    budgeted a frame (sys/stack.c)

// a model made again at another depth (a block's only finer, a body's parts coarser too: parts/eve/block_res.c)
void model_refine(ecs* world, entity model, byte depth) {
    const int finer = depth - zox_getv(model, NodeDepth);
    zox_setm(model, NodeDepth, depth);
    zox_setm(model, ChunkSize, int3_single(octree_size(depth)));
    zox_setm(model, BlockScale, ldexpf(zox_getv(model, BlockScale), -finer));
    if (zox_has(model, VoxLods)) {
        zox_setm(model, RenderDepth, depth);
        zox_setm(model, MaxRenderDepth, depth);
    }
    if (zox_has(model, RubbleHeight) && finer > 0) {     // a grass's stalks, as many and as high (ins/grass.c)
        const int by = octree_size(finer);
        zox_setm(model, RubbleHeight, (zox_getv(model, RubbleHeight) + 1) * by - 1);
        zox_setm(model, RubbleCount, zox_getv(model, RubbleCount) * by * by);
    }
    spinlock* lock = zox_octree_lock(world, model);
    zox_octree_lock_begin(lock);
    VoxelNode* voxels = zox_getm(model, VoxelNode);
    collapse_VoxelNode(voxels);
    octree_set_value(voxels, 0);
    resize_ColorRGBs(zox_getm(model, ColorRGBs), 0);
    if (zox_has(model, MaskOctree)) {       // a hollow's, or its new run draws over the old one
        MaskOctree* mask = zox_getm(model, MaskOctree);
        collapse_MaskOctree(mask);
        octree_set_value(mask, 0);
    }
    zox_octree_lock_end(lock);
    if (zox_has(model, ColorGlows)) {
        resize_ColorGlows(zox_getm(model, ColorGlows), 0);
    }
    iter it = zox_children(world, model);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity mesh = it.entities[i];
            if (zox_has(mesh, VoxLodMesh)) {
                zox_setm(mesh, RenderDepth, int_max(0, zox_getv(mesh, RenderDepth) + finer));
            }
        }
    }
    const entity graph = zox_get_link(world, model, NodeGraphLink);
    if (zox_valid(graph)) {
        model_graph_run_shape(world, graph, model, zox_get_link(world, model, ShapeModelLink));
    } else {
        zox_add(model, CutModel);       // a part of a whole body, cut again once that is (flesh/sys/cut.c)
        zox_add(model, Generating);
    }
}

// a block's model, or each of its group's, extra depths past a block's (a bed's 1), if it's drawn finer than it is
static void block_model_refine(ecs* world, entity model, byte extra) {
    if (!zox_valid(model)) {
        return;
    }
    if (zox_has(model, ModelGroup)) {
        iter it = zox_children(world, model);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                block_model_refine(world, it.entities[i], extra);
            }
        }
        return;
    }
    const byte finest = block_furniture_depth(extra), drawn = byte_min(block_depth + extra, finest);
    if (zox_has(model, NodeDepth) && zox_getv(model, NodeDepth) < drawn && zox_valid(zox_get_link(world, model, NodeGraphLink))) {
        model_refine(world, model, zox_has(model, VoxLods) ? finest : drawn);
    }
}

// a solid block's faces baked again at Block Res, once its model's made, then its realm's tilemap from them
static void block_faces_bake(ecs* world, entity block) {
    const int2 size = int2_single(octree_size(block_depth));
    byte baked = 0;
    iter it = zox_children(world, block);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity face = it.entities[i];
            if (zox_has(face, VoxBakeSide) && zox_getv(face, TextureSize).x != size.x) {
                zox_setm(face, TextureSize, size);
                generate_begin(world, face, zox_id(GenerateVoxTexture));
                baked = 1;
            }
        }
    }
    const entity realm = zox_get_parent(world, block);
    if (baked && zox_valid(realm)) {
        zox_add(realm, BlocksTilemapUpdate);
    }
}

// every realm's blocks at Block Res now
void block_models_refresh(ecs* world) {
    zox_each_begin(Block);
        if (zox_has(e, BlockTree)) {
            continue;       // its voxels are as big at any Block Res
        }
        const byte extra = block_extra_depth(world, e);
        block_model_refine(world, zox_get_link(world, e, ModelLink), extra);
        block_model_refine(world, zox_get_link(world, e, ActiveModelLink), extra);
        if (zox_has(e, BlockBaked)) {
            block_faces_bake(world, e);
        }
    zox_each_end();
}
