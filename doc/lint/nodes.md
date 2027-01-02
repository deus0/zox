# Nodes, to fix

What the nodegraphs' code does that it shouldn't. Written by `bash bsh/lint/nodes.sh --save`, do not edit.

## Pins with a tag of their own

A node's pin needs no component to say which one it is. Its type is a tag, an input or an output (`NodeInput`, `NodeOutput` now, to be
`InputPin`, `OutputPin`), an input links to a graph variable or an output, and its name (`ZoxName`) tells it from the node's others
(decided 2027-01-02).

- [203] tags, [94] of them used in two places or fewer: where its file's word is read and its node's step
- By module: models/flesh 71, textures 38, models/limbs 21, builder 19, models/wear 18, nodes 14, sounds 12, models/wfc 5, levels 4, models 1
- `PinA` to `PinD` go too
- Which ones: the last list here

## Functions that ask for one kind after another

More than 4 kinds asked of a node in one function. A new kind is then an edit there too, and the last is found after all the others. A kind
has its function on its tag instead, as number nodes do ([numbers](../../src/nodes/fun/numbers.c): `NodeNumber`).

| Function | Kinds | Place |
|---|---|---|
| `block_node` | 28 | src/models/sys/block.c |
| `block_node_voxels` | 21 | src/models/sys/block.c |
| `level_graph_run` | 18 | src/levels/fun/build.c |
| `model_step` | 15 | src/models/sys/stack.c |
| `texture_step` | 13 | src/textures/sys/draw.c |
| `flesh_node` | 11 | src/models/flesh/sys/run.c |
| `model_flesh_node_step` | 10 | src/models/flesh/sys/run.c |
| `sound_step` | 10 | src/sounds/sys/graph_nodes.c |
| `texture_value_step` | 8 | src/textures/sys/values.c |
| `block_pattern_node` | 7 | src/models/sys/block_patterns.c |
| `model_block_pattern_step` | 7 | src/models/sys/block_patterns.c |
| `model_block_step` | 7 | src/models/sys/block.c |
| `level_graph_ready` | 5 | src/levels/fun/build.c |
| `level_look_name` | 5 | src/levels/fun/build.c |

## Settings kept on the node, to be pins

Components the code reads off a node. What a user may change is an input pin: it can be wired to a variable, and the editor shows it
([patterns](../patterns/nodes.md#a-nodes-settings-are-input-pins)). **Word**: what a graph's file calls it, if it can.

| Setting | Word | Read in |
|---|---|---|
| `CellGrid` | grid | src/models/sys/block_patterns.c |
| `CooldownTime` | - | src/items/consumables/ins/graph.c |
| `DialogueText` | - | src/dialogues/eve/layout.c, src/dialogues/sys/ui.c, src/stories/eve/speech.c |
| `NodeDepth` | depth | src/models/sys/sprinkle.c |
| `NodeMotif` | - | src/models/sys/block_patterns.c |
| `NodeSurface` | of | src/models/sys/surface.c |
| `QuestLink` | - | src/quests/eve/action.c, src/quests/eve/has.c |
| `Shape3InputLink` | - | src/models/sys/fill.c |
| `Shape3Position` | position | src/models/sys/block.c, src/models/sys/fill.c, src/models/wfc/sys/worker.c |
| `Shape3Size` | size | src/models/sys/block.c, src/models/sys/fill.c, src/models/wfc/sys/worker.c |
| `SwingTime` | - | src/items/consumables/ins/graph.c |
| `WarmupTime` | - | src/items/consumables/ins/graph.c |
| `WfcAnchorStrength` | - | src/models/wfc/sys/worker.c |
| `WfcAutoFeatures` | - | src/models/wfc/sys/worker.c |
| `WfcFeatureScale` | - | src/models/wfc/sys/worker.c |
| `WfcFeatureSensitivity` | - | src/models/wfc/sys/worker.c |
| `WfcFeatureStrength` | - | src/models/wfc/sys/worker.c |
| `WfcHierarchy` | - | src/models/wfc/sys/worker.c |
| `WfcHierarchyLevels` | - | src/models/wfc/sys/worker.c |
| `WfcPatternScale` | - | src/models/wfc/sys/worker.c |
| `WfcRules` | - | src/models/wfc/sys/worker.c |
| `WfcStructureStrength` | - | src/models/wfc/sys/worker.c |
| `WfcVariationStrength` | - | src/models/wfc/sys/worker.c |

## Pins and words that don't meet

- [0] pins a file's line can set and no code reads
- [46] pins the code has and no line has a word for: only a graph's full form can hold them

| Pin | Place |
|---|---|
| `PinShape` | src/models/eve/shape.c |
| `PinCutout` | src/models/ins/node.c |
| `PinBellSkirt` | src/models/limbs/ins/node.c |
| `PinBellWall` | src/models/limbs/ins/node.c |
| `PinClumpHeight` | src/models/limbs/ins/node.c |
| `PinCountVary` | src/models/limbs/ins/node.c |
| `PinLength` | src/models/limbs/ins/node.c |
| `PinLengthVary` | src/models/limbs/ins/node.c |
| `PinLimbBark` | src/models/limbs/ins/node.c |
| `PinLimbBones` | src/models/limbs/ins/node.c |
| `PinLimbFlare` | src/models/limbs/ins/node.c |
| `PinLimbFrom` | src/models/limbs/ins/node.c |
| `PinLimbPieces` | src/models/limbs/ins/node.c |
| `PinLimbRadius` | src/models/limbs/ins/node.c |
| `PinLimbRing` | src/models/limbs/ins/node.c |
| `PinLimbRise` | src/models/limbs/ins/node.c |
| `PinLimbTip` | src/models/limbs/ins/node.c |
| `PinLimbWander` | src/models/limbs/ins/node.c |
| `PinLimbs` | src/models/limbs/ins/node.c |
| `PinRough` | src/models/limbs/ins/node.c |
| `PinShorter` | src/models/limbs/ins/node.c |
| `PinSource` | src/models/limbs/ins/node.c |
| `PinSpread` | src/models/limbs/ins/node.c |
| `PinSpreadVary` | src/models/limbs/ins/node.c |
| `PinDetail` | src/models/wfc/ins/node.c |
| `PinWfcContain` | src/models/wfc/ins/node.c |
| `PinWfcFill` | src/models/wfc/ins/node.c |
| `PinWfcMode` | src/models/wfc/ins/node.c |
| `PinAmplitude` | src/sounds/ins/graph.c |
| `PinCutoff` | src/sounds/ins/graph.c |
| `PinDelay` | src/sounds/ins/graph.c |
| `PinFrom` | src/sounds/ins/graph.c |
| `PinHarmonic` | src/sounds/ins/graph.c |
| `PinHertz` | src/sounds/ins/graph.c |
| `PinPhase` | src/sounds/ins/graph.c |
| `PinPulseWidth` | src/sounds/ins/graph.c |
| `PinResonance` | src/sounds/ins/graph.c |
| `PinSound` | src/sounds/ins/graph.c |
| `PinTime` | src/sounds/ins/graph.c |
| `PinTo` | src/sounds/ins/graph.c |
| `PinDark` | src/textures/ins/graph.c |
| `PinFill` | src/textures/ins/graph.c |
| `PinGradient` | src/textures/ins/graph.c |
| `PinInset` | src/textures/ins/graph.c |
| `PinRim` | src/textures/ins/graph.c |
| `PinThickness` | src/textures/ins/graph.c |

## Every pin with a tag of its own

**Uses**: where it's named besides its declaration, tests left out.

| Pin | Uses | Place |
|---|---|---|
| `PinAbove` | 2 | src/builder/com/_.c |
| `PinBelow` | 2 | src/builder/com/_.c |
| `PinChance` | 2 | src/builder/com/_.c |
| `PinCornered` | 2 | src/builder/com/_.c |
| `PinDull` | 2 | src/builder/com/_.c |
| `PinEvery` | 2 | src/builder/com/_.c |
| `PinFaces` | 2 | src/builder/com/_.c |
| `PinLooking` | 2 | src/builder/com/_.c |
| `PinMaterial` | 2 | src/builder/com/_.c |
| `PinMetal` | 2 | src/builder/com/_.c |
| `PinOwner` | 2 | src/builder/com/_.c |
| `PinRoll` | 2 | src/builder/com/_.c |
| `PinBy` | 3 | src/builder/com/_.c |
| `PinPath` | 3 | src/builder/com/_.c |
| `PinRounded` | 3 | src/builder/com/_.c |
| `PinColorRole` | 5 | src/builder/com/_.c |
| `PinPoints` | 5 | src/builder/com/_.c |
| `PinSurface` | 7 | src/builder/com/_.c |
| `PinScale` | 12 | src/builder/com/_.c |
| `PinGives` | 2 | src/levels/com/_.c |
| `PinTakes` | 2 | src/levels/com/_.c |
| `PinTells` | 2 | src/levels/com/_.c |
| `PinKind` | 3 | src/levels/com/_.c |
| `PinCutout` | 6 | src/models/com/_.c |
| `PinAir` | 2 | src/models/flesh/com/_.c |
| `PinAnkle` | 2 | src/models/flesh/com/_.c |
| `PinArch` | 2 | src/models/flesh/com/_.c |
| `PinArmFrame` | 2 | src/models/flesh/com/_.c |
| `PinArms` | 2 | src/models/flesh/com/_.c |
| `PinArmsOut` | 2 | src/models/flesh/com/_.c |
| `PinBeads` | 2 | src/models/flesh/com/_.c |
| `PinBoth` | 2 | src/models/flesh/com/_.c |
| `PinCrease` | 2 | src/models/flesh/com/_.c |
| `PinCreaseWide` | 2 | src/models/flesh/com/_.c |
| `PinCurve` | 2 | src/models/flesh/com/_.c |
| `PinDip` | 2 | src/models/flesh/com/_.c |
| `PinEase` | 2 | src/models/flesh/com/_.c |
| `PinElbow` | 2 | src/models/flesh/com/_.c |
| `PinElbowBend` | 2 | src/models/flesh/com/_.c |
| `PinEven` | 2 | src/models/flesh/com/_.c |
| `PinFace` | 2 | src/models/flesh/com/_.c |
| `PinFoot` | 2 | src/models/flesh/com/_.c |
| `PinFrame` | 2 | src/models/flesh/com/_.c |
| `PinHand` | 2 | src/models/flesh/com/_.c |
| `PinHeads` | 2 | src/models/flesh/com/_.c |
| `PinHigh` | 2 | src/models/flesh/com/_.c |
| `PinHips` | 2 | src/models/flesh/com/_.c |
| `PinHipsTall` | 2 | src/models/flesh/com/_.c |
| `PinHole` | 2 | src/models/flesh/com/_.c |
| `PinJawWidth` | 2 | src/models/flesh/com/_.c |
| `PinKeep` | 2 | src/models/flesh/com/_.c |
| `PinKnee` | 2 | src/models/flesh/com/_.c |
| `PinLean` | 2 | src/models/flesh/com/_.c |
| `PinLegFrame` | 2 | src/models/flesh/com/_.c |
| `PinLegs` | 2 | src/models/flesh/com/_.c |
| `PinLift` | 2 | src/models/flesh/com/_.c |
| `PinNeck` | 2 | src/models/flesh/com/_.c |
| `PinPart` | 2 | src/models/flesh/com/_.c |
| `PinRibs` | 2 | src/models/flesh/com/_.c |
| `PinShoulders` | 2 | src/models/flesh/com/_.c |
| `PinShouldersBack` | 2 | src/models/flesh/com/_.c |
| `PinSlope` | 2 | src/models/flesh/com/_.c |
| `PinSquare` | 2 | src/models/flesh/com/_.c |
| `PinStance` | 2 | src/models/flesh/com/_.c |
| `PinSway` | 2 | src/models/flesh/com/_.c |
| `PinSweep` | 2 | src/models/flesh/com/_.c |
| `PinTall` | 2 | src/models/flesh/com/_.c |
| `PinToesOut` | 2 | src/models/flesh/com/_.c |
| `PinVary` | 2 | src/models/flesh/com/_.c |
| `PinWaist` | 2 | src/models/flesh/com/_.c |
| `PinWrap` | 2 | src/models/flesh/com/_.c |
| `PinDepth` | 3 | src/models/flesh/com/_.c |
| `PinEnds` | 3 | src/models/flesh/com/_.c |
| `PinGroup` | 3 | src/models/flesh/com/_.c |
| `PinOnto` | 3 | src/models/flesh/com/_.c |
| `PinFinish` | 4 | src/models/flesh/com/_.c |
| `PinFlat` | 4 | src/models/flesh/com/_.c |
| `PinHipsAt` | 4 | src/models/flesh/com/_.c |
| `PinJawAt` | 4 | src/models/flesh/com/_.c |
| `PinJawPush` | 4 | src/models/flesh/com/_.c |
| `PinTilt` | 4 | src/models/flesh/com/_.c |
| `PinBow` | 5 | src/models/flesh/com/_.c |
| `PinBust` | 5 | src/models/flesh/com/_.c |
| `PinFirm` | 5 | src/models/flesh/com/_.c |
| `PinBlend` | 6 | src/models/flesh/com/_.c |
| `PinFatLow` | 6 | src/models/flesh/com/_.c |
| `PinHeight` | 7 | src/models/flesh/com/_.c |
| `PinFat` | 8 | src/models/flesh/com/_.c |
| `PinJaw` | 8 | src/models/flesh/com/_.c |
| `PinMuscle` | 8 | src/models/flesh/com/_.c |
| `PinMuscleHigh` | 8 | src/models/flesh/com/_.c |
| `PinBone` | 9 | src/models/flesh/com/_.c |
| `PinPush` | 11 | src/models/flesh/com/_.c |
| `PinAside` | 13 | src/models/flesh/com/_.c |
| `PinStart` | 15 | src/models/flesh/com/_.c |
| `PinBellSkirt` | 2 | src/models/limbs/com/_.c |
| `PinBellWall` | 2 | src/models/limbs/com/_.c |
| `PinCountVary` | 2 | src/models/limbs/com/_.c |
| `PinLength` | 2 | src/models/limbs/com/_.c |
| `PinLengthVary` | 2 | src/models/limbs/com/_.c |
| `PinLimbBark` | 2 | src/models/limbs/com/_.c |
| `PinLimbBones` | 2 | src/models/limbs/com/_.c |
| `PinLimbFrom` | 2 | src/models/limbs/com/_.c |
| `PinLimbPieces` | 2 | src/models/limbs/com/_.c |
| `PinLimbRadius` | 2 | src/models/limbs/com/_.c |
| `PinLimbRing` | 2 | src/models/limbs/com/_.c |
| `PinLimbRise` | 2 | src/models/limbs/com/_.c |
| `PinLimbWander` | 2 | src/models/limbs/com/_.c |
| `PinShorter` | 2 | src/models/limbs/com/_.c |
| `PinSpread` | 2 | src/models/limbs/com/_.c |
| `PinSpreadVary` | 2 | src/models/limbs/com/_.c |
| `PinLimbFlare` | 3 | src/models/limbs/com/_.c |
| `PinClumpHeight` | 4 | src/models/limbs/com/_.c |
| `PinLimbs` | 4 | src/models/limbs/com/_.c |
| `PinRough` | 4 | src/models/limbs/com/_.c |
| `PinLimbTip` | 5 | src/models/limbs/com/_.c |
| `PinWearArms` | 3 | src/models/wear/com/_.c |
| `PinWearChest` | 3 | src/models/wear/com/_.c |
| `PinWearFall` | 3 | src/models/wear/com/_.c |
| `PinWearFill` | 3 | src/models/wear/com/_.c |
| `PinWearFolds` | 3 | src/models/wear/com/_.c |
| `PinWearFrom` | 3 | src/models/wear/com/_.c |
| `PinWearHips` | 3 | src/models/wear/com/_.c |
| `PinWearHold` | 3 | src/models/wear/com/_.c |
| `PinWearJoined` | 3 | src/models/wear/com/_.c |
| `PinWearLegs` | 3 | src/models/wear/com/_.c |
| `PinWearLoose` | 3 | src/models/wear/com/_.c |
| `PinWearShade` | 3 | src/models/wear/com/_.c |
| `PinWearStiff` | 3 | src/models/wear/com/_.c |
| `PinWearTaper` | 3 | src/models/wear/com/_.c |
| `PinWearTo` | 3 | src/models/wear/com/_.c |
| `PinWearEnd` | 4 | src/models/wear/com/_.c |
| `PinWearTall` | 4 | src/models/wear/com/_.c |
| `PinWearPart` | 6 | src/models/wear/com/_.c |
| `PinWfcContain` | 4 | src/models/wfc/com/_.c |
| `PinWfcFill` | 4 | src/models/wfc/com/_.c |
| `PinDetail` | 5 | src/models/wfc/com/_.c |
| `PinWfcMode` | 5 | src/models/wfc/com/_.c |
| `PinSource` | 9 | src/models/wfc/com/_.c |
| `PinCalled` | 1 | src/nodes/com/_.c |
| `PinSeed` | 2 | src/nodes/com/_.c |
| `PinIn` | 3 | src/nodes/com/_.c |
| `PinOut` | 4 | src/nodes/com/_.c |
| `PinD` | 6 | src/nodes/com/_.c |
| `PinValue` | 6 | src/nodes/com/_.c |
| `PinPosition` | 8 | src/nodes/com/_.c |
| `PinCount` | 10 | src/nodes/com/_.c |
| `PinSize` | 15 | src/nodes/com/_.c |
| `PinColor` | 16 | src/nodes/com/_.c |
| `PinShape` | 17 | src/nodes/com/_.c |
| `PinC` | 27 | src/nodes/com/_.c |
| `PinB` | 47 | src/nodes/com/_.c |
| `PinA` | 82 | src/nodes/com/_.c |
| `PinDelay` | 2 | src/sounds/com/_.c |
| `PinHertz` | 2 | src/sounds/com/_.c |
| `PinTime` | 2 | src/sounds/com/_.c |
| `PinPulseWidth` | 3 | src/sounds/com/_.c |
| `PinResonance` | 3 | src/sounds/com/_.c |
| `PinTo` | 4 | src/sounds/com/_.c |
| `PinFrom` | 5 | src/sounds/com/_.c |
| `PinCutoff` | 6 | src/sounds/com/_.c |
| `PinPhase` | 6 | src/sounds/com/_.c |
| `PinHarmonic` | 7 | src/sounds/com/_.c |
| `PinSound` | 8 | src/sounds/com/_.c |
| `PinAmplitude` | 14 | src/sounds/com/_.c |
| `PinCurl` | 2 | src/textures/com/_.c |
| `PinGradient` | 2 | src/textures/com/_.c |
| `PinLag` | 2 | src/textures/com/_.c |
| `PinLike` | 2 | src/textures/com/_.c |
| `PinRim` | 2 | src/textures/com/_.c |
| `PinSide` | 2 | src/textures/com/_.c |
| `PinStretch` | 2 | src/textures/com/_.c |
| `PinSwing` | 2 | src/textures/com/_.c |
| `PinTipColor` | 2 | src/textures/com/_.c |
| `PinToe` | 2 | src/textures/com/_.c |
| `PinUp` | 2 | src/textures/com/_.c |
| `PinCover` | 3 | src/textures/com/_.c |
| `PinDark` | 3 | src/textures/com/_.c |
| `PinShown` | 3 | src/textures/com/_.c |
| `PinSides` | 3 | src/textures/com/_.c |
| `PinSoft` | 3 | src/textures/com/_.c |
| `PinTexture` | 3 | src/textures/com/_.c |
| `PinThickness` | 3 | src/textures/com/_.c |
| `PinFan` | 4 | src/textures/com/_.c |
| `PinOver` | 4 | src/textures/com/_.c |
| `PinTip` | 4 | src/textures/com/_.c |
| `PinBend` | 5 | src/textures/com/_.c |
| `PinInk` | 5 | src/textures/com/_.c |
| `PinOf` | 5 | src/textures/com/_.c |
| `PinRadius` | 5 | src/textures/com/_.c |
| `PinFill` | 6 | src/textures/com/_.c |
| `PinInset` | 6 | src/textures/com/_.c |
| `PinLight` | 6 | src/textures/com/_.c |
| `PinRagged` | 6 | src/textures/com/_.c |
| `PinRound` | 7 | src/textures/com/_.c |
| `PinOffset` | 8 | src/textures/com/_.c |
| `PinOpen` | 8 | src/textures/com/_.c |
| `PinShade` | 8 | src/textures/com/_.c |
| `PinTurn` | 8 | src/textures/com/_.c |
| `PinCorner` | 9 | src/textures/com/_.c |
| `PinHang` | 9 | src/textures/com/_.c |
| `PinWidth` | 28 | src/textures/com/_.c |
| `PinAmount` | 30 | src/textures/com/_.c |
