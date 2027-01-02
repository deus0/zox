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
// a block's (sys/block.c, doc/plans/block_vox_nodes.md): its vox's settings, its palette's layout
zox_tag(ModelShadesNode);       // the palette: VoxUniqueColors shades of Color (VoxColorRange), the fracture dark
zox_tag(ModelVoronoiNode);      // "regions" seeded regions (0 none), their borders the dark (voronoi3)
zox_tag(ModelNoiseNode);        // a random shade per voxel, not the dark (vnoise3)
zox_tag(ModelOutlineNode);      // the cube's 12 edges black (vox_outlines)
zox_tag(ModelRampNode);         // the palette: Count brightening steps of Color (sand)
zox_tag(ModelErodeNode);        // air eaten 1 to 5 deep into every side but the bottom (vnoise3_spray_side)
zox_tag(ModelDarkNode);         // the palette's dark the vox's SecondaryColor (bricks' mortar)
zox_tag(ModelCellsNode);        // a grid of cells (CellGrid), gaps and chipped edges the dark, rows staggered (bricks)
zox_tag(ModelMotifNode);        // a bold pattern over the cube, its palette its own (NodeMotif, gen/motifs.c: cobbles, columns, scales..)
zox_tag(ModelRingsNode);        // rings about the y axis in the shades' lower half, brighter and darker by turns (wood)
zox_tag(ModelBandNode);         // a shell on the 4 sides in the shades' upper half, darkened, streaked (wood's bark)
zox_tag(ModelFieldNode);        // waves through the cube, a voxel's height on the palette (sand)
zox_tag(ModelLayerNode);        // a band of random shades over the top (a grass top)
zox_tag(ModelBorderNode);       // the latest shades' voxels next to another layer above or below: their dark (a seam)
zox_tag(ModelTuftsNode);        // RubbleCount seeded stalks up to RubbleHeight (grass: build_vox_tufts)
zox_tag(ModelFallNode);         // its voxels fall: dropped, then slid off heaps' edges till they settle (debris)
zox_tag(ModelRubbleNode);       // piles of small stones on the floor, chips around them (rubble, debris)
zox_tag(ModelCreepersNode);     // vines on the back, or all it holds (ModelJoins): its "edges" where they cross its sides (gen/creepers.c)
zox_tag(ModelBonesNode);        // bones grown inside a body part, in shades of its PinColor, none the vox's Color (gen/decay.c)
zox_tag(ModelDecayNode);        // a body part's flesh rotted off its bones, its PinA "decay" percent of it (gen/decay.c)
zox_tag(ModelTossNode);         // what's made dropped on the floor its PinA "count" times, each turned its own way (gen/toss.c)
zox_tag(ModelGrowthRingsNode);  // rings about the y axis, light wood and a dark line by turns, wavering (wood's ends)
zox_tag(ModelBarkNode);         // bark shades added, a shell on the 4 sides of plates and vertical grooves (wood)
zox_tag(ModelStrataNode);       // bands across the cube a shade lighter or darker (rock, earth)
zox_tag(ModelPebblesNode);      // "count" stones, a greyed lighter colour added, darker rims ("secondary": of SecondaryColor)
zox_tag(ModelRootsNode);        // Count thin dark roots down from the top (dirt under grass)
zox_tag(ModelSunNode);          // lit from above: the top lighter, the bottom darker, under air lighter
zox_tag(ModelGrainNode);        // each voxel a shade up or down at random (fine grain)
zox_tag(ModelVeinsNode);        // veins of the latest shades wandering over the faces ("count", 0: 6), more, longer, glinting for a rarer
                                //  vox (rarity_level: an ore's)
// furniture's (a bed, a door, a lamp, a chest): a palette colour a node, a box a node
zox_tag(ModelTintNode);         // a colour: the vox's Color times its "brightness", or that one's "complement"
zox_tag(ModelSwatchNode);       // a colour: its input (PinColor), a graph variable its model sets its own of
zox_tag(ModelGraphNode);     // another file's nodes in place of it, then on: its NodeGraphLink, a copy of its own (nodes' io/lines.c)
zox_tag(ModelToneNode);         // a colour: an earlier one of the palette's, lighter or darker, its hue turned
zox_tag(ModelBlockBoxNode);     // a box of its "voxel", Shape3Position and Shape3Size in u (a 16th of a block)
zox_tag(ModelSurfaceNode);      // the voxels seen of a colour ("voxel") drawn as a material (NodeSurface), in shades of it
zoxc_byte(NodeSurface);         // a surface node's material (surface_type)
typedef struct {
    int3 place;                 // its block in the world
    uint joins;                 // the sides it holds and the edges it crosses (chunks3 fun/block_joins.c), 0 its side alone
    byte side;                  // the side its back is turned to
} ModelJoins;                   // a model of its own for one place (a clinging block up close), its creepers grown to fit
zoxc_custom(ModelJoins);
zox_tag(ModelHueNode);          // the shades' upper half a hue of its own, each shade near it (flowers' petals)
zox_tag(ModelStemsNode);        // stems up from the bottom in the shades' lower half, tops in the upper (flowers)
typedef struct {
    entity pin;                 // a create shape node's output
    byte3 position, size;
} ModelRunShape;
zoxc_arrayd(ModelRunShapes, ModelRunShape);    // a model's run's create shape nodes' boxes (made and read in its run:
                                                //  not entities), with its ModelRun
typedef struct {
    entity graph;
    entity shape;               // another model whose voxels it takes first, once made: its graph its colours alone, 0 none
    lint seed;                  // its random state, 0 till a node seeds it from its model's
    byte step;                  // its next step: it goes on from it after a wfc (GenerateWfc) or past a frame's budget
    byte begun;                 // its size and own values found, its first step may be next again after
    uint ran;                   // nodes run before its next, those of graphs in its graph too: what nodes seed by, so a graph in files is as one
    int part;                   // more of its step to do (a limbs node's: limbs/sys/run.c), 0 when it's all done
    byte waiting;               // its step before a wfc, its snapshot (a preview's) taken once it's done
    byte palette;               // its palette nodes set: range, dark (model_run_has_range, model_run_has_dark: sys/block.c)
    byte2 range;
    byte dark;
    byte sized;                 // its size set (a size node's box, its "size" variable's), nodes after scale to it
    byte3 size;
} ModelRun;                 // a model's graph run by its stack (sys/stack.c), on the model till it's done; its own
                            //  values its model's variables (model_run_set)
zoxc_custom(ModelRun);
// on a model node's kind: what its step does on a run's vox (sys/block_kinds.c)
typedef void ModelStepWork(ecs* world, ModelRun* run, const StackRun* s, entity vox);
typedef struct {
    ModelStepWork* step;
} ModelNodeStep;
zoxc_custom(ModelNodeStep);
// what a kind that draws voxels is given: its vox's, its palette's range and dark (voxels), its run's random state
typedef struct {
    ecs* world;
    const StackRun* s;
    entity vox;
    VoxelNode* voxels;
    ColorRGBs* colors;
    byte depth, dark;
    byte2 range;
    uint random;
} ModelDraw;
typedef void ModelDrawWork(ModelDraw* draw);
// on such a kind: what it draws
typedef struct {
    ModelDrawWork* draw;
} ModelNodeDraw;
zoxc_custom(ModelNodeDraw);
typedef struct {
    entity graph;
    byte step;                  // its next, once the graph in it is done
} ModelRunLevel;
zoxc_arrayd(ModelRunLevels, ModelRunLevel);    // the graphs a model's run is inside of, its own first: with its ModelRun, whose graph and step
                                                //  are the innermost's
typedef struct {
    uint attempts, fallbacks, failures;
    uint hierarchy_solved, hierarchy_skipped;
    size_t peak_wave_bytes;
    double wfc_ms;
    uint feature_sites, feature_matches, feature_on_site, solid, largest_piece;
    uint structure_overlap, structure_union;
    uint64_t occupancy_hash;
    const char* stage_folder;   // borrowed from the CLI request for the lifetime of its run
    byte stage_export_failed;
} ModelRunReport;
zoxc_custom(ModelRunReport);
zox_tag(ModelGraph);        // a model graph (spawn_model_graph): it can be previewed (eve/snapshot.c)
zox_tag(BlockGraph);        // one that is a block (its file's first line, io/lines.c): what the block is, on it, a block each realm (terrains/voxel/ins/graph_blocks.c)
zox_tag(BlockKindLink);     // a block graph to the tag its blocks get (BlockClayPot), for the code that looks for their kind
zox_tag(ItemGraph);         // one that is an item's
zox_tag(GraphFile);         // a graph's file of res/graphs, its AssetLink the graph
zoxc_byte(EyeRidge);
zoxc_byte3(EyeSize);
zoxc_byte3(CellGrid);         // a cells node's cells across the block on each axis (bricks 4, 8, 4)
// a motif node's patterns
typedef enum {
    motif_cobbles,      // rounded stones fitted together
    motif_columns,      // tall posts, broken here and there
    motif_slabs,        // staggered courses
    motif_flakes,       // thin flat plates
    motif_crystals,     // big facets, a light and a dark side each
    motif_ripples,      // wavy layers
    motif_swirls,       // contours, as marble's
    motif_zigzags,      // chevrons
    motif_scales,       // rows of round scales, each over the row under it
    motif_spots,        // round spots with a rim, on a plain ground
    motif_web,          // threads round big cells
    motif_weave,        // strips over and under
    motif_mosaic,       // square tiles, big and small
    // set in a stone's plates
    motif_gems,         // cut diamonds
    motif_cubes,        // square crystals
    motif_seams,        // a slanted seam of shards
    motif_drifts,       // soft mounds, glinting here and there
    motif_fractures,    // straight cracks right through, as glass
    motif_end
} motif_type;
// a motif node's look: which pattern, and how it's drawn
typedef struct {
    byte motif;     // motif_type
    byte size;      // percent of its usual
    byte gap;       // hundredths of a u: the dark between its features
    byte dark;      // percent: the gaps' colour of the block's, sand's soft, stone's deep
    byte contrast;  // percent: how far its shades spread from the block's colour
    byte second;    // percent of its features in the vox's SecondaryColor (they glow: its node's "glow")
    byte third;     // in its TertiaryColor
    byte grain;     // percent of its voxels a shade off, its features' edges as ragged if not hard: soil's crumbs
    byte hard;      // its features' edges lit from above, stone's
} BlockMotif;
zoxc(NodeMotif, BlockMotif);
// what a surface node draws a box as (gen/surfaces.c)
typedef enum {
    surface_wood,       // planks across a wide side, a grain along them, a knot here and there
    surface_staves,     // wood, its planks upright (a barrel)
    surface_rings,      // a log's cut end: rings, a dark rim
    surface_metal,      // a lit rim, a few dents and scratches, rivets along a hoop
    surface_cloth,      // a weave, a stitched hem
    surface_straw,      // short strands
    surface_clay,       // rings from its wheel round it, a speck here and there
    surface_end
} surface_type;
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
    zoxd_tag(ModelShadesNode);
    zoxd_tag(ModelVoronoiNode);
    zoxd_tag(ModelNoiseNode);
    zoxd_tag(ModelOutlineNode);
    zoxd_tag(ModelRampNode);
    zoxd_tag(ModelErodeNode);
    zoxd_tag(ModelFieldNode);
    zoxd_tag(ModelDarkNode);
    zoxd_tag(ModelCellsNode);
    zoxd_tag(ModelMotifNode);
    zoxd_tag(ModelRingsNode);
    zoxd_tag(ModelBandNode);
    zoxd_tag(ModelLayerNode);
    zoxd_tag(ModelBorderNode);
    zoxd_tag(ModelTuftsNode);
    zoxd_tag(ModelFallNode);
    zoxd_tag(ModelCreepersNode);
    zoxd_tag(ModelBonesNode);
    zoxd_tag(ModelDecayNode);
    zoxd_tag(ModelTossNode);
    zoxd_tag(ModelRubbleNode);
    zoxd_tag(ModelGrowthRingsNode);
    zoxd_tag(ModelBarkNode);
    zoxd_tag(ModelStrataNode);
    zoxd_tag(ModelPebblesNode);
    zoxd_tag(ModelRootsNode);
    zoxd_tag(ModelSunNode);
    zoxd_tag(ModelGrainNode);
    zoxd_tag(ModelVeinsNode);
    zoxd_tag(ModelTintNode);
    zoxd_tag(ModelSwatchNode);
    zoxd_tag(ModelGraphNode);
    zoxd_tag(ModelToneNode);
    zoxd_tag(ModelBlockBoxNode);
    zoxd_tag(ModelSurfaceNode);
    zoxd_byte(NodeSurface);
    zoxd(ModelJoins);
    zoxd_tag(ModelHueNode);
    zoxd_tag(ModelStemsNode);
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
