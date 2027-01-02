// What each kind of block node does, on its tag: its step (ModelNodeStep), and what it draws if that's the vox's voxels (ModelNodeDraw)
//  - a graph's runner finds it there, by its stack or node by node: a new kind is a function here and its line in set_block_steps

static void block_draw_voronoi(ModelDraw* d) {
    voronoi3(d->voxels, d->depth, d->range, d->dark, model_byte_input(d->s, zox_id(PinA)), &d->random);
}

static void block_draw_noise(ModelDraw* d) {
    vnoise3(d->voxels, d->depth, d->range, d->dark, &d->random);
}

static void block_draw_erode(ModelDraw* d) {
    for (byte side = 0; side < 6; side++) {
        if (side != direction_down) {
            vnoise3_spray_side(d->voxels, d->depth, 0, (byte2) { 1, 5 }, side, &d->random);
        }
    }
}

static void block_draw_field(ModelDraw* d) {
    block_node_field(d->voxels, d->depth, d->range);
}

static void block_draw_layer(ModelDraw* d) {
    block_node_layer(d->voxels, d->depth, d->range, &d->random);
}

static void block_draw_border(ModelDraw* d) {
    block_node_border(d->voxels, d->depth, d->range, d->dark);
}

static void block_draw_strata(ModelDraw* d) {
    block_node_strata(d->voxels, d->depth, d->range, &d->random);
}

static void block_draw_pebbles(ModelDraw* d) {
    ecs* world = d->world;
    const color fill = model_byte_input(d->s, zox_id(PinB)) ? zox_getv(d->vox, SecondaryColor) : zox_getv(d->vox, Color);
    const byte stone = block_pebble_colors(d->colors, color_to_color_rgb(fill));
    block_node_pebbles(d->voxels, d->depth, stone, model_byte_input(d->s, zox_id(PinA)), &d->random);
}

static void block_draw_roots(ModelDraw* d) {
    block_node_roots(d->voxels, d->depth, d->dark, model_byte_input(d->s, zox_id(PinA)), &d->random);
}

static void block_draw_sun(ModelDraw* d) {
    block_node_sun(d->voxels, d->depth, d->range);
}

static void block_draw_grain(ModelDraw* d) {
    block_node_grain(d->voxels, d->depth, d->range, &d->random);
}

static void block_draw_veins(ModelDraw* d) {
    const byte rarity = rarity_level(d->world, d->vox), count = model_byte_input(d->s, zox_id(PinA));
    block_node_veins(d->voxels, d->depth, d->range, count ? count : 6 + rarity * 2, 6 + rarity * 3, rarity >= 2, &d->random);
}

static void block_draw_tufts(ModelDraw* d) {
    ecs* world = d->world;
    const byte height = zox_has(d->vox, RubbleHeight) ? zox_getv(d->vox, RubbleHeight) : 4;
    const uint count = zox_has(d->vox, RubbleCount) ? zox_getv(d->vox, RubbleCount) : 200;
    build_vox_tufts(d->voxels, d->depth, d->range, height, count, (uint) zox_getv(d->vox, Seed));
}

static void block_draw_creepers(ModelDraw* d) {
    ecs* world = d->world;
    const ModelJoins alone = { .side = 4 };
    const int* edges = stack_input(d->s, zox_id(PinA), zox_id(IntValue));
    const ModelJoins* joins = zox_has(d->vox, ModelJoins) ? zox_get(d->vox, ModelJoins) : &alone;
    build_vox_creepers(d->voxels, d->depth, d->range, edges ? *edges : 0, joins, &d->random);
}

static void block_draw_bones(ModelDraw* d) {
    ecs* world = d->world;
    const color* input = stack_input(d->s, zox_id(PinColor), zox_id(ColorValue));   // none: the vox's own
    const color fill = input ? *input : zox_getv(d->vox, Color);
    build_vox_bones(d->voxels, d->depth, block_bone_colors(d->colors, color_to_color_rgb(fill)), &d->random);
}

static void block_draw_decay(ModelDraw* d) {
    byte is_bone[256];
    const byte hollow = block_bones_of(d->colors, is_bone);
    build_vox_decay(d->voxels, d->depth, is_bone, hollow, model_byte_input(d->s, zox_id(PinA)), &d->random);
}

static void block_draw_toss(ModelDraw* d) {
    build_vox_toss(d->voxels, d->depth, model_byte_input(d->s, zox_id(PinA)), &d->random);
}

static void block_draw_rubble(ModelDraw* d) {
    block_node_rubble(d->voxels, d->depth, d->range, d->dark, &d->random);
}

static void block_draw_fall(ModelDraw* d) {
    block_node_fall(d->voxels, d->depth, &d->random);
}

static void block_draw_growth_rings(ModelDraw* d) {
    block_node_growth_rings(d->voxels, d->depth, d->range, d->dark, &d->random);
}

static void block_draw_bark(ModelDraw* d) {
    ecs* world = d->world;
    const byte2 bark = block_bark_colors(d->colors, color_to_color_rgb(zox_getv(d->vox, Color)));
    block_node_bark(d->voxels, d->depth, bark, &d->random);
}

static void block_draw_outline(ModelDraw* d) {
    if (!zox_block_outlines) {
        return;
    }
    if (zox_block_outlines == 2) {
        add_to_ColorRGBs(d->colors, color_rgb_black);
    }
    vox_outlines(d->voxels, d->depth, d->colors, zox_block_outlines);
}

// the step of a kind that draws: its vox's voxels locked while it does, the run's random state carried on from it
static void block_step_draw(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity kind = node_kind(world, s->step->node);
    ColorRGBs* colors = zox_getm(vox, ColorRGBs);
    ModelDraw draw = {
        .world = world, .s = s, .vox = vox,
        .voxels = zox_getm(vox, VoxelNode), .colors = colors,
        .depth = zox_getv(vox, NodeDepth),
        .range = run->palette & model_run_has_range ? run->range : (byte2) { 1, colors->length },
        .dark = run->palette & model_run_has_dark ? run->dark : 0,
        .random = block_node_random(world, run, vox),
    };
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    zox_get(kind, ModelNodeDraw)->draw(&draw);
    zox_octree_lock_end(write_lock);
    run->seed = draw.random;
}

static void block_step_swatch(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const color* input = stack_input(s, zox_id(PinColor), zox_id(ColorValue));   // its model's own, else its graph's
    block_node_color(world, run, vox, color_to_color_rgb(input ? *input : color_white), model_byte_input(s, zox_id(PinA)));
}

static void block_step_box(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    (void) run;
    block_node_box(world, s, vox);
}

void set_block_steps(ecs* world) {
    // a palette, or a box
    const struct { entity kind; ModelStepWork* step; } steps[] = {
        { zox_id(ModelShadesNode), block_node_shades }, { zox_id(ModelRampNode), block_node_ramp }, { zox_id(ModelTintNode), block_node_tint },
        { zox_id(ModelToneNode), block_node_tone }, { zox_id(ModelSwatchNode), block_step_swatch }, { zox_id(ModelBlockBoxNode), block_step_box },
    };
    for (size_t i = 0; i < sizeof(steps) / sizeof(*steps); i++) {
        zox_set(steps[i].kind, ModelNodeStep, { steps[i].step });
    }
    // voxels
    const struct { entity kind; ModelDrawWork* draw; } draws[] = {
        { zox_id(ModelVoronoiNode), block_draw_voronoi }, { zox_id(ModelNoiseNode), block_draw_noise }, { zox_id(ModelErodeNode), block_draw_erode },
        { zox_id(ModelFieldNode), block_draw_field }, { zox_id(ModelLayerNode), block_draw_layer }, { zox_id(ModelBorderNode), block_draw_border },
        { zox_id(ModelStrataNode), block_draw_strata }, { zox_id(ModelPebblesNode), block_draw_pebbles }, { zox_id(ModelRootsNode), block_draw_roots },
        { zox_id(ModelSunNode), block_draw_sun }, { zox_id(ModelGrainNode), block_draw_grain }, { zox_id(ModelVeinsNode), block_draw_veins },
        { zox_id(ModelTuftsNode), block_draw_tufts }, { zox_id(ModelCreepersNode), block_draw_creepers }, { zox_id(ModelBonesNode), block_draw_bones },
        { zox_id(ModelDecayNode), block_draw_decay }, { zox_id(ModelTossNode), block_draw_toss }, { zox_id(ModelRubbleNode), block_draw_rubble },
        { zox_id(ModelFallNode), block_draw_fall }, { zox_id(ModelGrowthRingsNode), block_draw_growth_rings }, { zox_id(ModelBarkNode), block_draw_bark },
        { zox_id(ModelOutlineNode), block_draw_outline },
    };
    for (size_t i = 0; i < sizeof(draws) / sizeof(*draws); i++) {
        zox_set(draws[i].kind, ModelNodeStep, { block_step_draw });
        zox_set(draws[i].kind, ModelNodeDraw, { draws[i].draw });
    }
}

// node's kind's step on its run's vox, 1 if it's one that has it on its tag (0: its module's own steps, sys/stack.c)
static byte model_kind_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity kind = node_kind(world, s->step->node);
    if (!kind || !zox_has(kind, ModelNodeStep)) {
        return 0;
    }
    if (zox_has(vox, VoxelNode) && zox_has(vox, ColorRGBs)) {
        zox_get(kind, ModelNodeStep)->step(world, run, s, vox);
    } else {
        zox_loge("[model_kind_step] model [%s] has no vox", zox_getn(vox));
    }
    return 1;
}
