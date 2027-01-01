#include "kind.c"
zox_tag(BuilderGraph);          // a build's graph, its nodes (io/lines.c says what each takes):
//  shapes
zox_tag(BuilderBoxNode);
zox_tag(BuilderPlaneNode);
zox_tag(BuilderCylinderNode);
zox_tag(BuilderStairsNode);
zox_tag(BuilderPrismNode);
zox_tag(BuilderRampNode);
zox_tag(BuilderArchNode);
zox_tag(BuilderPipeNode);
zox_tag(BuilderPolygonNode);
zox_tag(BuilderFaceNode);
zox_tag(BuilderMeshNode);
zox_tag(BuilderRevolveNode);
zox_tag(BuilderBallNode);
zox_tag(BuilderTubeNode);
zox_tag(BuilderRingNode);           // an outline round a middle, or part of the way
zox_tag(BuilderCoilNode);
//  on a geometry
zox_tag(BuilderExtrudeNode);
zox_tag(BuilderInsetNode);
zox_tag(BuilderSubdivideNode);
zox_tag(BuilderSliceNode);
zox_tag(BuilderCutNode);
zox_tag(BuilderTransformNode);
zox_tag(BuilderAlignNode);
zox_tag(BuilderMirrorNode);
zox_tag(BuilderRepeatNode);
zox_tag(BuilderFlipNode);
zox_tag(BuilderDeleteNode);
zox_tag(BuilderRoughenNode);
zox_tag(BuilderCombineNode);
zox_tag(BuilderJoinNode);
//  further: along a path, bent, by another shape, rounded, strewn, each piece its own
zox_tag(BuilderSweepNode);
zox_tag(BuilderFollowNode);
zox_tag(BuilderTwistNode);
zox_tag(BuilderTaperNode);
zox_tag(BuilderBendNode);
zox_tag(BuilderBulgeNode);
zox_tag(BuilderCarveNode);
zox_tag(BuilderOverlapNode);
zox_tag(BuilderUniteNode);
zox_tag(BuilderBevelNode);
zox_tag(BuilderSmoothNode);
zox_tag(BuilderThickenNode);
zox_tag(BuilderScatterNode);
zox_tag(BuilderJitterNode);
zox_tag(BuilderPaintNode);
zox_tag(BuilderVaryNode);
//  how its corners are lit, and a texture lies on them
zox_tag(BuilderRecalculateNormalsNode);
zox_tag(BuilderSetNormalsNode);
zox_tag(BuilderBakeLightNode);
zox_tag(BuilderUvMappingNode);
zox_tag(BuilderSetUvNode);
zox_tag(BuilderTextureTransformNode);
//  what it's drawn with
zox_tag(BuilderMaterialNode);
zox_tag(BuilderMaterialPropertiesNode);
zox_tag(BuilderTextureNode);
zox_tag(BuilderApplyMaterialNode);
zox_tag(BuilderApplyTextureNode);
//  what's put in the world
zox_tag(BuilderGenerateMeshNode);
zox_tag(BuilderPlaceNode);
zox_tag(BuilderSpawnMeshNode);
zox_tag(BuilderInstanceMeshNode);
zox_tag(BuilderArrayNode);
zox_tag(BuilderSetTransformNode);
zox_tag(BuilderParentNode);
zox_tag(BuilderOriginNode);
zox_tag(BuilderGraphNode);          // another file's graph, what it places its own
zox_tag(BuilderPartNode);           // all it would place as one geometry (fun/steps_graph.c)
// what's on a wire: a graph's variable has the one it carries, so only what fits is wired (fun/kinds.c). Its byte says nothing, the value is its
//  run's (dat/run.c): a tag has no size for a file's variable to be made of (nodes' node_line_variable)
zoxc_byte(GeometryValue);        // faces to work on
zoxc_byte(MeshValue);            // what's drawn of one
zoxc_byte(MaterialValue);        // how it's drawn
zoxc_byte(TextureValue);         // a picture
zoxc_byte(TransformValue);       // a place, a turn and a scale
zoxc_byte(PlacedValue);          // something in the world
// pins of its own
zox_tag(PinFaces);               // which faces, by the way they look (builder_faces_words)
zox_tag(PinAbove);               // and metres their middle is over
zox_tag(PinBelow);
zox_tag(PinScale);
zox_tag(PinMaterial);
zox_tag(PinColorRole);           // what its colour's for (ColorRole), by name: the theme's, where there is one
zox_tag(PinMetal);               // how much of a metal a material is, and how rough
zox_tag(PinDull);
zox_tag(PinBy);                  // a transform
zox_tag(PinOwner);                  // what's parented to
zox_tag(PinSurface);                // a geometry it's put on
zox_tag(PinPoints);              // a corner each
zox_tag(PinRounded);              // metres round at an outline's corners
zox_tag(PinCornered);               // and at a path's
zox_tag(PinPath);                // a point along a path each
zox_tag(PinEvery);               // of the faces: each so many'th
zox_tag(PinChance);              // a share of them, by a seed
zox_tag(PinRoll);                // that seed
zox_tag(PinLooking);             // those that face a way

zox_tag(Build);                 // a graph's name (ZoxName), what it makes its children
zox_tag(BuilderSolidLink);      // a tag what's solid of a build is given
zox_tag(BuilderDone);             // all of it's there
zox_tag(BuilderWaits);            // a graph it needs isn't read yet
zox_tag(BuilderWrong);            // a name it asked for has values its graph can't take
zox_tag(BuilderPiece);            // something a graph placed: its sections and what's solid of it its children
zox_tag(BuilderSection);          // a mesh of one material
zox_tag(BuilderSolid);            // a SolidBox of one
zox_tag(BuilderSource);           // a mesh with a name graphs can start from (mesh from=)
zox_tag(BuilderTextureWaits);     // its texture (TextureLink) isn't drawn yet

// on a texture's graph: what's drawn of it for builds, one a seed and size whoever asks for it, its children
#define builder_textures_most 16
typedef struct {
    struct { int seed, size; entity e; } made[builder_textures_most];
    int count;
} BuilderTextures;
zoxc_custom(BuilderTextures);

void zox_components_builder(ecs* world) {
    zoxd(BuilderTextures);
    zoxd(BuilderKind);
    zoxd_tag(BuilderGraph);
    zoxd_tag(BuilderBoxNode);
    zoxd_tag(BuilderPlaneNode);
    zoxd_tag(BuilderCylinderNode);
    zoxd_tag(BuilderStairsNode);
    zoxd_tag(BuilderPrismNode);
    zoxd_tag(BuilderRampNode);
    zoxd_tag(BuilderArchNode);
    zoxd_tag(BuilderPipeNode);
    zoxd_tag(BuilderPolygonNode);
    zoxd_tag(BuilderFaceNode);
    zoxd_tag(BuilderMeshNode);
    zoxd_tag(BuilderRevolveNode);
    zoxd_tag(BuilderBallNode);
    zoxd_tag(BuilderTubeNode);
    zoxd_tag(BuilderRingNode);
    zoxd_tag(BuilderCoilNode);
    zoxd_tag(BuilderExtrudeNode);
    zoxd_tag(BuilderInsetNode);
    zoxd_tag(BuilderSubdivideNode);
    zoxd_tag(BuilderSliceNode);
    zoxd_tag(BuilderCutNode);
    zoxd_tag(BuilderTransformNode);
    zoxd_tag(BuilderAlignNode);
    zoxd_tag(BuilderMirrorNode);
    zoxd_tag(BuilderRepeatNode);
    zoxd_tag(BuilderFlipNode);
    zoxd_tag(BuilderDeleteNode);
    zoxd_tag(BuilderRoughenNode);
    zoxd_tag(BuilderCombineNode);
    zoxd_tag(BuilderJoinNode);
    zoxd_tag(BuilderSweepNode);
    zoxd_tag(BuilderFollowNode);
    zoxd_tag(BuilderTwistNode);
    zoxd_tag(BuilderTaperNode);
    zoxd_tag(BuilderBendNode);
    zoxd_tag(BuilderBulgeNode);
    zoxd_tag(BuilderCarveNode);
    zoxd_tag(BuilderOverlapNode);
    zoxd_tag(BuilderUniteNode);
    zoxd_tag(BuilderBevelNode);
    zoxd_tag(BuilderSmoothNode);
    zoxd_tag(BuilderThickenNode);
    zoxd_tag(BuilderScatterNode);
    zoxd_tag(BuilderJitterNode);
    zoxd_tag(BuilderPaintNode);
    zoxd_tag(BuilderVaryNode);
    zoxd_tag(BuilderRecalculateNormalsNode);
    zoxd_tag(BuilderSetNormalsNode);
    zoxd_tag(BuilderBakeLightNode);
    zoxd_tag(BuilderUvMappingNode);
    zoxd_tag(BuilderSetUvNode);
    zoxd_tag(BuilderTextureTransformNode);
    zoxd_tag(BuilderMaterialNode);
    zoxd_tag(BuilderMaterialPropertiesNode);
    zoxd_tag(BuilderTextureNode);
    zoxd_tag(BuilderApplyMaterialNode);
    zoxd_tag(BuilderApplyTextureNode);
    zoxd_tag(BuilderGenerateMeshNode);
    zoxd_tag(BuilderPlaceNode);
    zoxd_tag(BuilderSpawnMeshNode);
    zoxd_tag(BuilderInstanceMeshNode);
    zoxd_tag(BuilderArrayNode);
    zoxd_tag(BuilderSetTransformNode);
    zoxd_tag(BuilderParentNode);
    zoxd_tag(BuilderOriginNode);
    zoxd_tag(BuilderGraphNode);
    zoxd_tag(BuilderPartNode);
    zoxd_byte(GeometryValue);
    zoxd_byte(MeshValue);
    zoxd_byte(MaterialValue);
    zoxd_byte(TextureValue);
    zoxd_byte(TransformValue);
    zoxd_byte(PlacedValue);
    zoxd_tag(PinFaces);
    zoxd_tag(PinAbove);
    zoxd_tag(PinBelow);
    zoxd_tag(PinScale);
    zoxd_tag(PinMaterial);
    zoxd_tag(PinColorRole);
    zoxd_tag(PinMetal);
    zoxd_tag(PinDull);
    zoxd_tag(PinBy);
    zoxd_tag(PinOwner);
    zoxd_tag(PinSurface);
    zoxd_tag(PinPoints);
    zoxd_tag(PinRounded);
    zoxd_tag(PinCornered);
    zoxd_tag(PinEvery);
    zoxd_tag(PinChance);
    zoxd_tag(PinRoll);
    zoxd_tag(PinLooking);
    zoxd_tag(PinPath);
    zoxd_tag(Build);
    zoxd_nf_link(BuilderSolidLink);
    zoxd_tag(BuilderDone);
    zoxd_tag(BuilderWaits);
    zoxd_tag(BuilderWrong);
    zoxd_tag(BuilderPiece);
    zoxd_tag(BuilderSection);
    zoxd_tag(BuilderSolid);
    zoxd_tag(BuilderSource);
    zoxd_tag(BuilderTextureWaits);
}
