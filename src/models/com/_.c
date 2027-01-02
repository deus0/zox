#include "../wfc/com/_.c"
#include "../limbs/com/_.c"
#include "../wear/com/_.c"
#include "../flesh/com/_.c"

zox_tag(Model);
zox_tag(PinCutout);
zox_tag(VoxFile);
zox_tag(ModelGroup);
zox_tag(ModelCharacter);
zox_tag(BakeModel);
zox_tag(UpdateRendererLod);      // an owner at a new RenderDepth: its renderer child's lod mesh to link (sys/renderer_lod.c)
// a model node's kind (set_model_node_kind): its process's events and systems filter on it
zox_tag(ModelColorsNode);
zox_tag(ModelFillNode);         // an ellipsoid in each box of its "shape" input
zox_tag(ModelPaintNode);
zox_tag(ModelSizeNode);
zox_tag(ModelBoxNode);          // a fill as a box from a corner, voxel 0 cuts air (a shirt's neck)
zox_tag(ModelSprinkleNode);     // "count" seeded dots of its "voxel" in the air on a surface (crumbs, sprinkles)
zox_tag(ModelSpeckleNode);      // "count" seeded spots painted on a surface (chocolate chips, freckles)
zox_tag(ModelStripesNode);      // "count" upright stripes of its "voxel" down the front of its box, over its surface (a shirt's)
zox_tag(ModelScatterNode);      // its PinA "voxel" by its PinB "chance" (a percent) in each voxel, seeded (sys/scatter.c)
zox_tag(ModelEndNode);
zox_tag(ModelMutateNode);       // the model's colours mutated by its seed (eve/mutate.c)
zox_tag(ModelTracesNode);       // "count" circuit traces of its "voxel" over the model's surface (eve/traces.c)
zox_tag(ModelLedsNode);         // lights chasing along the box's 12 edges, a step a frame (eve/leds.c)
zox_tag(ModelRuneNode);         // a seeded rune on its core through each face's middle, on active frames (eve/rune.c)
zox_tag(ModelHollowNode);       // a box in MaskOctree, its visible inside cut away leaving its "thickness"
zox_tag(ModelFillShapeNode);    // fill boxes from its "shape" input, a Shape3Union or scaled shape output
zox_tag(ModelShapeNode);        // makes a box shape (its "position" and "size" inputs) for its "shape" output (eve/shape.c)
// a block's nodes (shades, voronoi, bark, box...) have their tags in nod, a file a kind
zox_tag(ModelGraphNode);     // another file's nodes in place of it, then on: its NodeGraphLink, a copy of its own (nodes' io/lines.c)
zox_tag(ModelSurfaceNode);      // the voxels seen of a colour ("voxel") drawn as a material (NodeSurface), in shades of it
zoxc_byte(NodeSurface);         // a surface node's material (surface_type)
#include "joins.c"
#include "run_shape.c"
#include "run.c"
#include "node_draw.c"
// what a model node's kind does, on its tag (nod/_.c): its step on a run's vox, and what it draws if that's voxels
zoxc_function(ModelNodeStep, void, ecs*, ModelRun*, const StackRun*, entity);
zoxc_function(ModelNodeDraw, void, ModelDraw*);
#include "run_level.c"
#include "run_report.c"
zox_tag(ModelGraph);        // a model graph (spawn_model_graph): it can be previewed (eve/snapshot.c)
zox_tag(BlockGraph);        // one that is a block (its file's first line, io/lines.c): what the block is, on it, a block each realm (terrains/voxel/ins/graph_blocks.c)
zox_tag(BlockKindLink);     // a block graph to the tag its blocks get (BlockClayPot), for the code that looks for their kind
zox_tag(ItemGraph);         // one that is an item's
zox_tag(GraphFile);         // a graph's file of res/graphs, its AssetLink the graph
zoxc_byte(EyeRidge);
zoxc_byte3(EyeSize);
zoxc_byte3(CellGrid);         // a cells node's cells across the block on each axis (bricks 4, 8, 4)
#include "motif.c"
#include "surface.c"
zoxc_byte(PlaceType);
// animations: a VoxAnimation (a model group) whose children are its frames (spawn_blueprint_animation)
zox_tag(VoxAnimation);        // a model group of an animation's frames, played in ModelFrame order
zoxc_byte(AnimationFps);      // a VoxAnimation's frames a second
zoxc_byte(ModelFrame);        // a frame's place in its VoxAnimation, its nodes read it (leds chase by it)
zoxc_byte(ModelFrameTarget);  // the frame a vox heads for, a frame at a time (its Rate a second: vox_crack_system)
// a crack vox (fun/crack.c): its cracks (textures' VoxCracks) shown on its own model's voxels (its CloneVoxLink's)
zox_tag(VoxCracksDirty);      // its cracks changed (a new hit): the frame shown is made again
zox_tag(VoxGaps);             // its cracks are voxels gone, no crack colour (fun/gaps.c)
zox_tag(ModelActive);         // a frame of an animation shown while its block is on (rune lights on it)
zox_tag(ShapeModelLink);      // a model's that takes another's voxels (ModelRun shape): made again it takes them again
zox_tag(ActiveModelLink);     // a block's model while it's on (its chunk's ActiveOctree), its ModelLink while off
zox_tag(ModelAnimated);       // a block (and its block voxes) whose models are VoxAnimations (vodes3 animate)
// voxes
zoxc_byte(RubbleHeight);
zoxc_byte(VoxUniqueColors);
zoxc_int(RubbleCount);
zoxc_float(VoxColorRange);

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingBlockRes);
zox_tag(SettingOutlines);
zox_tag(SettingTerrainRes);

void zox_components_models(ecs* world) {
    zoxd_tag_event(UpdateRendererLod);
    zoxd_tag(VoxFile);
    zoxd_tag(SettingBlockRes);
    zoxd_tag(SettingOutlines);
    zoxd_tag(SettingTerrainRes);

    zoxd_tag(Model);
    zox_components_wfc(world);
    zox_components_limbs(world);
    zox_components_wear(world);
    zoxd_tag(PinCutout);
    zoxd_tag(ModelGroup);
    zoxd_tag(ModelCharacter);
    zoxd_tag(BakeModel);
    zoxd_tag(ModelColorsNode);
    zoxd_tag(ModelFillNode);
    zoxd_tag(ModelPaintNode);
    zoxd_tag(ModelSizeNode);
    zoxd_tag(ModelBoxNode);
    zoxd_tag(ModelSprinkleNode);
    zoxd_tag(ModelSpeckleNode);
    zoxd_tag(ModelStripesNode);
    zoxd_tag(ModelScatterNode);
    zoxd_tag(ModelEndNode);
    zoxd_tag(ModelMutateNode);
    zoxd_tag(ModelTracesNode);
    zoxd_tag(ModelLedsNode);
    zoxd_tag(ModelRuneNode);
    zoxd_tag(ModelHollowNode);
    zoxd_tag(ModelFillShapeNode);
    zoxd_tag(ModelShapeNode);
    zoxd_tag(ModelGraphNode);
    zoxd_tag(ModelSurfaceNode);
    zoxd_byte(NodeSurface);
    zoxd(ModelJoins);
    zoxd(ModelRun);
    zoxd(ModelNodeStep);
    zoxd(ModelNodeDraw);
    zoxd_arrayd(ModelRunShapes);
    zoxd_arrayd(ModelRunLevels);
    zoxd(ModelRunReport);
    zoxd_tag(ModelGraph);
    zoxd_tag(BlockGraph);
    zoxd_nf_link(BlockKindLink);
    zoxd_tag(ItemGraph);
    zoxd_tag(GraphFile);
    zoxd_byte(EyeRidge);
    zoxd_byte3(EyeSize);
    zoxd_byte3(CellGrid);
    zoxd(NodeMotif);
    zoxd_byte(PlaceType);
    zoxd_tag(VoxAnimation);
    zoxd_byte(AnimationFps);
    zoxd_byte(ModelFrame);
    zoxd_byte(ModelFrameTarget);
    zoxd_tag(VoxCracksDirty);
    zoxd_tag(VoxGaps);
    zoxd_tag(ModelActive);
    zoxd_nf_link(ShapeModelLink);
    zoxd_nf_link(ActiveModelLink);
    zoxd_tag(ModelAnimated);
    // TODO: Voxes
    zoxd_byte(RubbleHeight);
    zoxd_byte(VoxUniqueColors);
    zoxd_int(RubbleCount);
    zoxd_float(VoxColorRange);
}
