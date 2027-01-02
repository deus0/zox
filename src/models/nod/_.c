// The model nodes' kinds, a file each: its tag and what it does. Here each is defined with its function, as the events are in eve/_.c
//  - a step (ModelNodeStep) is run on its run's model, by its graph's stack or node by node
//  - one that only draws (ModelNodeDraw) is given the voxels, locked, its palette's range and dark, and the run's random state (ModelDraw)
//  - small kinds that belong together share a file. What kinds in different files use is in fun (fun/block.c)
//  - so far a block's. The other modules' and models' own are on their way here (doc/todo/nodes.md)
// its palette
#include "shades.c"
#include "ramp.c"
#include "colour.c"
#include "hue.c"
// fills the cube, or a box of it
#include "box.c"
#include "noise.c"
#include "field.c"
#include "layer.c"
#include "cells.c"
#include "motif.c"
#include "growth_rings.c"
#include "rings.c"
// shades or marks what's there
#include "border.c"
#include "strata.c"
#include "sun.c"
#include "grain.c"
#include "veins.c"
#include "pebbles.c"
#include "roots.c"
#include "bark.c"
#include "outline.c"
// stands in the cube
#include "plants.c"
#include "stems.c"
#include "rubble.c"
// takes from what's there, or moves it
#include "erode.c"
#include "fall.c"
#include "bones.c"

// the step of a kind that draws: its vox's voxels locked while it does, the run's random state carried on from it
static void model_draw_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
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
    zox_get(kind, ModelNodeDraw)->value(&draw);
    zox_octree_lock_end(write_lock);
    run->seed = draw.random;
}

#define zox_model_node(kind, does) \
    zoxd_tag(kind); \
    zox_set(zox_id(kind), ModelNodeStep, { does })

#define zox_model_node_draw(kind, does) \
    zox_model_node(kind, model_draw_step); \
    zox_set(zox_id(kind), ModelNodeDraw, { does })

void zox_nodes_models(ecs* world) {
    zox_model_node(ModelShadesNode, block_node_shades);
    zox_model_node(ModelDarkNode, block_node_dark);
    zox_model_node(ModelRampNode, block_node_ramp);
    zox_model_node(ModelTintNode, block_node_tint);
    zox_model_node(ModelToneNode, block_node_tone);
    zox_model_node(ModelSwatchNode, block_node_swatch);
    zox_model_node_draw(ModelHueNode, block_draw_hue);
    zox_model_node(ModelBlockBoxNode, block_node_box);
    zox_model_node_draw(ModelVoronoiNode, block_draw_voronoi);
    zox_model_node_draw(ModelNoiseNode, block_draw_noise);
    zox_model_node_draw(ModelFieldNode, block_draw_field);
    zox_model_node_draw(ModelLayerNode, block_draw_layer);
    zox_model_node_draw(ModelCellsNode, block_draw_cells);
    zox_model_node(ModelMotifNode, block_node_motif);
    zox_model_node_draw(ModelGrowthRingsNode, block_draw_growth_rings);
    zox_model_node_draw(ModelRingsNode, block_draw_rings);
    zox_model_node_draw(ModelBandNode, block_draw_band);
    zox_model_node_draw(ModelBorderNode, block_draw_border);
    zox_model_node_draw(ModelStrataNode, block_draw_strata);
    zox_model_node_draw(ModelSunNode, block_draw_sun);
    zox_model_node_draw(ModelGrainNode, block_draw_grain);
    zox_model_node_draw(ModelVeinsNode, block_draw_veins);
    zox_model_node_draw(ModelPebblesNode, block_draw_pebbles);
    zox_model_node_draw(ModelRootsNode, block_draw_roots);
    zox_model_node_draw(ModelBarkNode, block_draw_bark);
    zox_model_node_draw(ModelOutlineNode, block_draw_outline);
    zox_model_node_draw(ModelTuftsNode, block_draw_tufts);
    zox_model_node_draw(ModelCreepersNode, block_draw_creepers);
    zox_model_node_draw(ModelStemsNode, block_draw_stems);
    zox_model_node_draw(ModelRubbleNode, block_draw_rubble);
    zox_model_node_draw(ModelErodeNode, block_draw_erode);
    zox_model_node_draw(ModelFallNode, block_draw_fall);
    zox_model_node_draw(ModelTossNode, block_draw_toss);
    zox_model_node_draw(ModelBonesNode, block_draw_bones);
    zox_model_node_draw(ModelDecayNode, block_draw_decay);
}
