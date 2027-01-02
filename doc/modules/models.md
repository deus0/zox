# Models

How voxel model data is generated and owned. See [Nodes](nodes.md) for execution details, [Shapes](shapes.md) for shape
entities, and [Voxel Meshing](../features/voxel_meshing.md) for turning the resulting voxels into meshes.

## Model data

A model owns its `VoxelNode`, palette (`ColorRGBs` and optional glow), `NodeDepth`, `ChunkSize`, and generation state.
`prefab_vox_data` is the data-only base; other prefabs add LOD meshes, rendering, animation, or block behaviour.
`Generating` remains on the model while its blueprint runs. The end node computes bounds, reduces any `MaskOctree`
and marks `VoxelNodeDirty`; `Generating` goes when the run ends.

A model's run is a component on the model (`ModelRun`): its graph, its next step, its seed, its palette range, its
size node's box; its create shape nodes' boxes are an array beside it (`ModelRunShapes`, any number, removed
with it). Both are made and read in the same run, so not entities (made in a
system they'd only be found next frame). A model's own values of its graph's variables are its own `NodeVariable`
children, as a process's (`model_run_set`, nodes' `node_variable_own`, deleted with it), any number; its runs read
them in place of the graph's (`StackRun.own`). Shared blueprint nodes must not hold per-run state. One run per variant
or animation frame, no process entity (a model isn't a `NodeRun`: its graph runs by its stack all at once, not walked
node by node by the nodes module's systems).

## Node architecture

How a model graph is built and run, from the graph down (nodes module: [nodes.md](nodes.md), "Graphs and variables").

```text
NodeGraph "head"  (spawn_model_graph: a "size" variable, Byte3Value zero)
├── NodeVariable "size"                     graph defaults; a model has its own (model_run_set)
├── NodeVariable "box" → ValueLink / value  more variables a game adds: values, or references (a shape)
└── start: size node → colors → shape node → fill node → ... → end   (NodeLink chain, each the last one's child)
                              │  NodeOutput "shape"      ▲ NodeInput "shape" wired to it (wire_node_input)
                              └──────────────────────────┘
```

- **The graph** (`spawn_model_graph(world, parent, name, first)`): a `NodeGraph` root owning its nodes and variables,
  named (`ZoxName`) for the editor. Every model blueprint is one: slime, cookie, critters (wfc), the gravity cube, body
  parts and clothes. `model_graph_run(world, graph, model)` runs it on a model: its stack (`GraphStack`, nodes/fun/stack.c,
  compiled once per graph, again after an edit) runs its nodes in order, all at once (sys/stack.c), within a frame
  budget (4 ms, 30 in debug builds); a run past it goes on next frame from its next step.
  The models that blocks' faces are baked from (`BlockFacesModel`) go before all others (`model_stack_blocks_system`): the tilemap
  waits on every one, and every chunk's mesh on the tilemap (tst block_models_first).
- **A shape shared** (`model_graph_run_shape(world, graph, model, shape)`): the model takes the voxels and mask of another once that's
  made (`ModelRun.shape`), and its own graph only colours them. For the same thing in other materials.
- **Pins**: a node's `NodeInput` and `NodeOutput` children, tagged by role (`PinShape`, `PinSize`; models' own
  `PinSource`, `PinDetail`, `PinCutout`), found by `find_node_pin` (architecture.md "Types are tags"). An input is wired (`VariableLink`) to a graph
  variable or a node's output, or holds its own value (a value component, or `ValueLink` to an entity), like an
  unwired Unreal pin with a default. A step reads an input (`stack_input`) as the run's own value by the variable's name, else the graph's
  variable, else the input itself.
- **Shapes are inputs**: fill, box, fill shape, hollow, paint, sprinkle and speckle nodes read their box from their
  `PinShape` input (hollow also `PinCutout`). `spawn_node_model_at` gives a node its own box shape as that input's value;
  `spawn_node_model_fill_shape` / `_hollow_shape` reference a union or scaled shape. Fill draws an ellipsoid in each
  box (a cylinder or cone round its centre when it links a realm's cylinder or cone definition, `spawn_node_model_fit`),
  box and fill shape the box; paint and sprinkle use the shape's bounds.
- **Create shape node** (`spawn_node_model_shape(world, position, size)`, eve/shape.c): a box from its "position" and
  "size" inputs out of its "shape" output, the run's own box (`ModelRun` shapes). Wire a fill's "shape" to it, and
  its inputs to graph variables, and each run can have its own shape (tst model_shape_node). A graph made in a system
  (a realm's) can't find its new pins to wire till the merge: make its pins wired (`spawn_node_input` with the
  variable or output) as the potion's liquid does.
- **Run again with an input** (a potion, ins/potion.c): one graph, its liquid's box the graph's "liquid";
  `potion_model_run` runs it on a model at a level, again on the same model as it's drunk (its colours cleared first:
  colour nodes add theirs), no model per level (tst potion_level)
- **Size**: the size node sets the run's size (`ModelRun.size`), `model_run_size` reads it, and shapes scale to it
  before the depth shift. It replaced the `ModelSize` component.
- **Threads**: the stack runs on the main thread (a preview's snapshots are entities). A wfc step is the exception:
  it adds `GenerateWfc` and the run waits, `model_wfc_system` makes it on worker threads (a realm's critters together),
  then the run goes on from the step after.
- **Previews** (eve/snapshot.c, the editor's graph view): `spawn_model_preview(world, graph, holder)` runs a model
  graph on a model of its own, tagged `StackSnapshots`: as each step finishes it's copied to a `NodeSnapshot` with a
  baked icon; runs without the tag make none. Registered with `add_node_preview` (texture graphs have theirs), and
  "shape3" as a node kind (`add_node_kind`) for the editor's menu.

## Operations

Model node operations (a tag each: `ModelFillNode`, `ModelBoxNode`...) include colours, ellipsoid fill, box fill/cut, paint, size, sprinkle/speckle, WFC, palette
mutation, traces, LEDs, runes, hollow, Fill Shape, WFC2, and end. Their data and catalogue are in
[howto/nodes.md](../howto/nodes.md).

Operations run in execution order and normally mutate the model's voxel or palette data. Shape operations are the
exception: union and scale nodes produce separate shape entities, which Fill Shape and Hollow consume.

- `spawn_node_model_fill_shape(world, outer, voxel, depth)` fills the linked outer geometry.
- `spawn_node_model_hollow_shape(world, outer, inner, depth)` writes the linked outer geometry into
  `MaskOctree` and cuts the linked inner geometry from the model.
- Parent any private geometry explicitly. Realm geometry can be linked from multiple blueprints.
  See [Shapes ownership](shapes.md#ownership).
- A hollow with no "cutout" input cuts its box's inside its "thickness" (PinA) voxels in, after scaling (the gear's hollows).

The shirt uses one outer union for its torso and sleeves and one centred scaled output for its inner cutout. This avoids
cutting each overlapping piece independently. Its outer mask still covers shell and enclosed empty cells for bone
fitting; it is not a rendered surface and is not replaced by the inner cutout.

### WFC submodule

[WFC](../../src/models/wfc/_.c) owns the WFC and WFC2 nodes, components, worker, solver, tests, and
benchmarks. Its node constructors build standard model graphs, and its components register under the
`models` ECS scope. The parent stack queues WFC work and resumes when the worker clears `GenerateWfc`.
The worker reads the source octrees and palettes, passes voxel grids to the solver, and writes the result
back to the model.

The [solver manifest](../../src/models/wfc/fun/_.c) separates patch extraction, overlap compatibility,
constraints, propagation, feature placement, collapse, and generation. Both nodes use the same collapse
and propagation code. WFC2 adds two-input guide and volume preparation.

### WFC shape inputs

Both WFC nodes accept four optional Shape3 inputs. Connect a graph variable's `ValueLink`
to a shape entity and wire the variable to the corresponding pin. The same realm-owned
shape can feed several graphs. Shapes is sampled on the worker into a private mask for
the output box. The input shape keeps its parent, bounds and transforms.

| Mode | Pin | Behaviour |
|---|---|---|
| Guide | `PinShape` | Favours solid cells inside and air outside. Target-volume WFC2 adjusts the body near its existing surface and can project donor relief beyond the guide. |
| Contain | `PinWfcContain` | Allows solid cells only inside the shape. |
| Exclude | `PinCutout` | Requires air inside the shape. |
| Fill | `PinWfcFill` | Requires solid cells inside the shape. The solver or target-volume body supplies their material. |

The inputs share the realm library's 16-unit authoring frame. For example, a box from
`(4, 4, 4)` to `(12, 12, 12)` spans the middle half of each output axis at every depth.
The output box clips the mask. Primitives, unions, translated or scaled shapes, and subtractions
use the Shapes occupancy evaluator. Use one composite per pin to combine several regions
with the same mode. For example, wire a shell volume to Fill and its inner cavity to Exclude.
The required volume can also be the result of subtracting the cavity from its outer shape.

Contain, Exclude, and Fill can act together. A voxel required both solid and air fails before
collapse. Hard requirements continue to apply when generation retries or relaxes its WFC rules.
With all four inputs disconnected, the node uses its existing generation path.

For example, attach a realm shape to an existing WFC node's Contain input.

```c
const entity allowed = child_named(world, realm, zox_id(Shape3), "head");
const entity volume = spawn_node_variable(world, graph, "allowed volume");
zox_link(world, volume, ValueLink, allowed);
wire_node_input(world, node, zox_id(PinWfcContain), volume);
```

If the blueprint is being built in a deferred system, give the variable to
`spawn_node_input` when creating the pin.

### WFC2

`ModelWfc2Node` takes two voxel models. Its `source` and `detail` input pins each resolve a `ValueLink`, normally
through separate graph variables. An optional box selects a region of the detail model. An empty box uses the
whole model. In the graph editor, select the `mode` variable and enter `0` for Blend or `1` for Shaped.

- **Blend** takes the mean of the two box sizes. It samples both models on that grid so they contribute equally to
  patch learning and occupancy votes. A seeded split provides transition patches between their palettes.
- **Shaped** uses the first model's box and silhouette. A colour guide carries the second model's materials and
  surface details onto that silhouette. Native-size, asymmetric runs retain guide accents and their exposed faces
  as the solver fills the remaining choices.

Both modes merge referenced palette entries by RGB and glow before patch extraction. Voxel zero is air and the
merged palette can represent up to 255 distinct materials. Material preferences and feature constraints are independent
of occupancy weights. Both modes use the existing collapse solver on the worker threads. The model seed controls the
result. Source models should be ready for reading before the graph runs.

Blueprints can set `wfc_rule_target_volume` to use the first input's box in either mode. WFC2 groups
face-connected non-body materials into surface features, retaining the buried parts of each connected
region when measuring its thickness. Its donor-facing support and exposed faces determine the direction
of projection. Occupied bounds align the donor to the target, and relief starts at the target surface.
Features detached from the donor body are excluded. When a supported feature would be clipped by the
fixed output box, the target reserves limited space along that axis. Small grids expose the largest clipped feature by
recessing adjacent supported body voxels on the outer layer.

WFC2 collapses on a lattice of at most 18 cells along the longest axis. The final projection
preserves connected feature footprints at the requested resolution. The seed varies relief by component,
and the collapsed grid limits optional extension. Blend allows more relief and mixes the dominant
materials. Shaped follows the target more closely and uses the donor's dominant material.
The worker logs failed generation and relaxed-rule fallbacks separately.

`spawn_blueprint_chicken_head` uses the target-volume rule in Shaped with a generated human head and the head
region of `chicken.vox`. Its Guide input borrows the realm's composite head shape. The donor eyes, beak
and comb keep their surface relief. The chicken head's two modes compare in rows, each starting with a source model followed by seeds
23, 24, and 25. The top row is Shaped and the bottom row is Blend. Set
`zox_tst_chicken_head_depth` to 4, 5, or 6 and `zox_tst_model_compare_angle=front` for the front view.
With `zox_tst_wfc2_metrics=1`, the fixture also benchmarks seeds 23–54 in each mode.
Set `zox_tst_wfc2_unconstrained=1` for the same comparison with the Guide input disconnected.

### Automatic WFC feature discovery

Enable `WfcAutoFeatures` on a WFC or WFC2 node to detect significant surface sites from its voxel input. The scan
uses face-connected material regions, exposed faces, and local solid spans to find small markings, thin bridges, and
protrusions. Sites record their material cluster, solid neighbours, and matching reflections around the occupied
bounds. Collapse gives higher priority to anchored sites and weights compatible patches by material and local
occupancy. Target-volume WFC2 can also restore selected source markings and extremities after projection, where a
face neighbour supports them and shape constraints allow them.

Select the WFC node in the editor inspector to change its byte properties. Use `--set node:STEP:PROPERTY=VALUE`
to change the same properties in the Nodegraph CLI.

| Property | Range | Default | Effect |
| --- | --- | ---: | --- |
| `WfcAutoFeatures` | 0 or 1 | 0 | Enables discovery and preservation. Existing WFC rules still apply. |
| `WfcFeatureStrength` | 0–100 | 65 | Increases the weight of matching features. At 0, generation uses the legacy path. |
| `WfcFeatureScale` | 1–8 voxels | 3 | Sets the radius of the local solid-span test. |
| `WfcFeatureSensitivity` | 0–100 | 55 | Higher values admit weaker surface signals. |
| `WfcAnchorStrength` | 0–100 | 65 | Prioritizes the feature's position relative to the input and controls full-resolution restoration. |
| `WfcVariationStrength` | 0–100 | 35 | Higher values give the solver more freedom to change a feature's neighbourhood and restore fewer exact protrusion sites. |

Start with the listed defaults after enabling discovery. In the chicken head run, strength 35, 65, and 90 put
62%, 71%, and 79% of feature sites at the mapped coordinates. All three strengths produced 24 distinct occupancy
grids. Keep strength 65 as a starting point across different inputs, or try 90 when exact placement is the priority.

#### Depth-4 comparison

Each off/on pair used identical inputs and seeds 666–697. Whole chicken, flower, and cavalier hat used the same
imported model on both inputs. The chicken head used a generated base head and the cropped chicken donor.
Retention counts mapped source sites with a matching feature class at the expected cell or one face-neighbour away.
Placement counts matches at the expected cell. Diversity counts distinct occupancy grids by hash, and connectivity
is the fraction of occupied voxels in the largest face-connected piece. Time is mean WFC time per seed, excluding
diagnostics, and RSS is process peak. The four model batches ran concurrently.

| Input | Retention off → on | Placement off → on | Distinct grids off → on | Connectivity off → on | WFC ms off → on | Peak RSS MiB off → on |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Chicken head | 50.0% → 86.3% | 50.0% → 71.1% | 24 → 24 | 100% → 100% | 70.7 → 45.9 | 36.8 → 38.2 |
| Whole chicken | 99.4% → 99.9% | 41.4% → 63.3% | 3 → 32 | 100% → 100% | 22.6 → 22.9 | 34.5 → 32.4 |
| Flower | 52.1% → 62.3% | 18.5% → 30.6% | 17 → 32 | 100% → 100% | 37.6 → 36.9 | 36.7 → 36.6 |
| Cavalier hat | 86.9% → 96.9% | 66.2% → 80.0% | 4 → 4 | 99.3% → 99.3% | 38.8 → 38.4 | 32.2 → 31.2 |

All 256 runs produced models. See [Nodegraph tooling](../engine/tools.md#nodegraph) for the command and feature exports.

### Hierarchical WFC

Set `WfcHierarchy` to 1 on a WFC or WFC2 node to solve successively finer lattices. Each coarse training cell
pools the occupancy and dominant occupied material of its corresponding input region. The existing WFC solver
solves the coarsest lattice first. Its occupancy then biases the next solve. Cells with competing patch
choices can still vary their material and surface detail. The original feature and hard shape constraints
continue to apply. Only unanimous hard shape constraints are transferred to coarse cells. The final pass
uses the complete mask. A failed coarse solve is skipped, and the finer solve can retry without the parent
preference. With target-volume WFC2, the finer solve refines the projected body while keeping the placement
of donor markings and enforcing the full-resolution mask.

| Property | Range | Default | Effect |
| --- | --- | ---: | --- |
| `WfcHierarchy` | 0 or 1 | 0 | Enables multi-scale generation. |
| `WfcHierarchyLevels` | 1–4 | 2 | Counts the final solver lattice and any coarser passes. Lattices shorter than four cells along their longest side are skipped. |
| `WfcPatternScale` | 2–4 | 2 | Sets the resolution step between passes. |
| `WfcStructureStrength` | 0–100 | 75 | Increases the occupancy bias inherited from the previous pass. |
| `WfcVariationStrength` | 0–100 | 35 | Reduces the inherited bias. At 100, there is no inherited bias. |
| `WfcFeatureStrength` | 0–100 | 65 | Weights detected local features when `WfcAutoFeatures` is enabled. |

Set the properties in the model node's inspector or pass them through
`bsh/tool.sh nodegraph --set node:STEP:PROPERTY=VALUE`.

#### Hierarchy comparison at depth 4

Each pair used target-volume Shaped WFC2, automatic features enabled, and seeds 666–697. Flower and cavalier hat
used the same model for both inputs. The chicken head used the generated base head and the cropped chicken donor.
The hierarchical run used two levels, pattern scale 2, structural strength 75, and variation 35. Occupancy
intersection-over-union measures similarity to the source in the output box. Retention counts source feature sites
matched by class at their mapped cell or a face neighbour. Connectivity measures the share of solid voxels in the
largest face-connected piece. WFC time excludes diagnostics. The three paired batches ran concurrently.

| Input | Occupancy IoU off → on | Feature retention off → on | Distinct grids off → on | Connectivity off → on | Failures off → on | Mean WFC ms off → on | Peak RSS MiB off → on |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Chicken head | 98.9% → 98.5% | 86.3% → 85.9% | 24 → 32 | 100% → 100% | 0 → 0 | 65.6 → 71.9 | 38.0 → 41.3 |
| Flower | 48.8% → 48.8% | 62.3% → 62.3% | 32 → 32 | 100% → 100% | 0 → 0 | 35.6 → 37.9 | 35.0 → 37.0 |
| Cavalier hat | 95.4% → 95.1% | 96.9% → 96.9% | 4 → 32 | 99.3% → 99.3% | 0 → 0 | 36.7 → 56.9 | 34.4 → 33.7 |

Use two levels at 75/35 when silhouette variety is the priority. Three levels at strength 90 and variation 15
kept the head closer to the source (98.7% IoU and 86.3% retention) while making 31 distinct grids. That configuration
produced 21 distinct hat grids at 95.3% IoU. Keep hierarchy off for the flower configuration above, where the
additional pass did not change the results.

## Limbs

`src/models/limbs`: nodes any graph can use for what branches or hangs (a tree, a root, a coral, antlers, a jelly), as wfc in
the models scope. A tree is five of them (zoxel/src/trees/ins/tree.c), a jelly three (zoxel/src/characters/sys/jelly.c).

- **limbs** grows tapered limbs from its "source", another limbs node's output, or one up from the floor's middle with
  none wired. A pin a value (limbs/com says each). Lengths and radii are its parent limb's times these, so a graph is any
  size. A range (`Float2Value`) is picked once a model, then varied a limb by the same pin's "vary"
  - with a "ring" they grow evenly round their parent's start (its "from" under 0: below it), that much of its radius out,
    and hang down: strands
- **clumps** puts a rough round at the end of each of its source's limbs. A voxel's only drawn if every one from it in to
  the middle is, so none floats
- **bell** is a hollow dome open under, in the middle of the cube, its rim in lobes: one limb of one piece, to grow others
  from. With a rim of 0 and a thick wall it's a solid ball
- All draw in the latest shades (`shades`, then limbs, then `shades` with "secondary", then clumps), and only into air:
  where two limbs meet the first keeps its voxels
- A model keeps its pieces (`ModelLimbs`, parents first) and each voxel's piece (`BoneNode`, its place + 1; past 254 its
  parent's). `CombineBones` says each piece's bone, as a body's parts do. The run adds and clears these itself
  (`model_limbs_begin`), nothing to add to a model by hand
- They're drawn a limb's piece or a clump a step, so a frame's budget is passed by one at most. A model with `LimbsLike`
  grows another's limbs by its seed, turned a little by its own
- `limbs_trunk_block` says which block the first limb goes through at a height, up to its first fork: what's solid of a
  tree. Each limb's way and thickness is in `ModelLimbs`, each voxel's piece in `BoneNode`
- `limbs_body_begin` draws an entity on a skeleton of a grown model, `limbs_body_end` ends it, its
  model grown yet or not.
  `spawn_limbs_body(world, model, position, rotation)` stands one in the world by itself with its limbs as bones
  (`limb_bones_system`, once the model is done): a ball joint along each piece the graph made a bone, bending as easily as
  it's thin ([sway](bones.md#swaying-in-the-wind)). Past `zox_bones_max` bones a piece moves with its parent
- Limbs that hang (a "ring") are [tentacles](bones.md#tentacles), a bell's bone a `BellBone`. The bodies of all of them count to
  `zox_bones_max`, 64: 12 strands of 4 or 5 pieces and a bell are 57
- A kind of character with a grown model (`ModelLink` and `SkeletonOwner` both) has a body of its limbs, no parts
  (`character_children_spawn_system`), its box its bell (`FleshSize`). Its `CoreLink` is a model shown solid in that limb: a see
  through body's glowing core
- A limb is never thinner than 0.87 of a voxel (half its diagonal), else it had gaps
- Tst: `model_limbs` (a seed's voxels are the same each time, each limb starts on its parent, no voxel is loose)

## Flesh
A body grown from the inside out by a graph (`src/models/flesh`), its lengths in heads. One file a layer, a file of files runs them in order: bones, muscles,
fat, face, skin. A node only adds to what the skin node draws at the end, so it's the last:

| Line | What it is |
|---|---|
| `skeleton` | a person's bones from proportions: how tall, how many heads, shoulders (`shoulders` wide, `slope` down and `shoulders_back`), hips, legs, and how much muscle and fat |
| `flesh` | a mass round a bone, up to six rings of width and depth along it |
| `strand` | a line from a place on one bone to a place on another, thick or thin along it: a bone, a muscle. `hole=1` cuts it out |
| `pad` | a soft place that lies over what's under it: fat, a full muscle, a hollow. It can hang, and be firm at its edge |
| `feature` | where the strands and marks after it go and how big they are: an eye, an ear, a mouth |
| `mark`, `cover` | a shape painted on the front of a bone, and round under a ledge there (an eyelid), a colour over part of one |
| `stroke` | a brush's line on the skin itself, after it has settled: a fold, a collarbone, the edge of an arm |
| `smooth` | a place where the skin smooths over more (`much`), as wide and long as it says, or less with `much` under 0. A place gets 1 at most, so where `even` is 1 a line can only take away |
| `skin` | all of it as voxels, smoothed over by `soft` as far as `even` says |
| `hair` | a row of locks from the scalp, combed down over what's drawn before it: from the nape up, so upper rows lie over lower ones. The last one draws them all as one surface |

- A skin settles over what's under it, so a groove between two strands or pads is filled. All over it wipes out what muscle and fat built up, so `even` is low (0.3) and
  `smooth` lines say where a groove shouldn't show. `face` is the same for a head and hands. A limb goes into the trunk as softly as it's smooth there: under an arm it isn't.
  What should be seen as a line is a stroke
- The shape is the muscles' and the fat's: once those two match what it's compared with, the skin only wraps them. `wrap=1` fills what lies between and is never under the
  fat, 0 settles fat's own bumps too. A mass the skin's file adds hides what's missing under it
- `keep=1` on a skin gives back what settling wears off: a form keeps its size and only what's narrower than `soft` goes. With no `keep` a `soft` past 0.1 wears a leg thin, with it 0.25 takes the
  seams between muscles away and leaves her outline. It does what `flat` and `wrap` were for, so both are 0 with it. What's narrow and should stay (the valley down a chest or a seat, a foot) gets a
  `smooth` line under 0, laid over the valley and not over its sides. Not where two legs meet, or there's a pinhole.
  It settles over muscle as over fat, so a limb thinner than it settles over wears through: a wrist gets such a line too.
  A line reaches all round its place, so a wide one at a chest left the ribs showing on her back: put it well out in front (`push=0.8`). The wider it settles the longer a body takes
- `stroke on=chest at=0.2,0.35 aside=0.1,0.9 push=0.5 width=0.13 high=-0.05 firm=0.6`: from, to and a bow as a strand's, on both sides. `high` over 0 raises the
  skin, under 0 presses it in, more by `muscle`, `fat` and `bust` as a pad is. `firm` 0 is round, 1 comes to an edge. It lies on the skin nearest to its line
  (`push` needn't be right, only on its side), fades at both its ends and adds up with others
- Seen as clay without the steps of its voxels: `view_model --grey --smooth` ([tools.md](../engine/tools.md#view_model-any-model-lit-turning-or-as-a-shape))
- `crease` on a skin sinks it where two groups of muscle meet, and where a group's two sides do, so nobody draws each line. It goes by the `group` of a strand's line, fades the
  deeper the muscles lie under fat and where they thin into tendons. In heads: 0.04 is soft, past 0.06 it cuts into flat muscles
- Hair goes in a file of its own over the skin, with its colour and a `cover` of the scalp in the same one, so a gap shows no skin. Each `hair` line only lays its locks out, by how far they are from the body
  that's drawn: down the head, off the face, over the shoulders, behind them for what grows behind the ears. The last line draws them all at once, solid down to the skin where they lie on it, and two locks
  meet in a clean crease. Few and broad locks show best (`width` 0.2 to 0.3, `radius` 0.15 to 0.25, some 50 in all). Rows from the nape up, then a lock before each ear (`over=1 locks=2`) and the fringe (`over=1`)
  last. `lift` under 0 clings to the head, for a short cut. A lock comes to a point, so a fringe that ends at the brows is made longer than the way there (1). `vary` turns locks apart too: a short row shows slits over 0.35.
  A row is one piece that hangs, as a body has 64 bones at most. Past a neck hair is still its head's part, so clothes aren't made round it. From there on a long lock lies a little off the skin, where clothes go
- Judged by a sheet of four layers from four sides and what it's compared with under them: a graph that ends in a skin after the bones, the muscles, the fat, then all of it, and
  the mesh, one `view_model` with one `--camera`
- A model with `ModelPart` is one part of its body alone: a bone it starts at and its side. All of the graph runs, only the skin leaves the rest out, so its voxels are the ones the whole has
  there. Parts are cut at the joints whatever body it is (`fun/part.c`): a head has its neck, a waist is halved between hips and chest. It takes nearly as long as the whole
- All of a body's parts come from one growth: `model_cut_from` makes a model a part of a whole one, grown or still growing, and `model_cut_system` cuts each on a worker (`sys/cut.c`). Each has its corner at 0,
  `ModelCut` keeps where that was and its joint. The same voxels as the part made alone
- Tst: `flesh_strokes`, `flesh_smooth`, `flesh_keep`, `flesh_crease`, `flesh_hang`, `flesh_shoulders`, `flesh_hair`, `flesh_part`

## Poly models
`src/models/poly`: triangles from a seed, no voxels, each face its own colour for the lit material. `spawn_rock_mesh` makes a boulder that
fills a box (`rock_generate`, pure: a ball of 80 faces, its corners pushed in, its sides cut flat); the same seed is the same rock.

`spawn_tree_mesh` stands a tree on its foot's middle, by a seed and a `tree_form`: its kind, height, crown and trunk radius, how far up
its leaves start and its two colours. `tree_form_new(kind, height)` gives a kind's usual one, any of it changed after. `tree_generate`
(pure, up to 504 triangles) builds it of closed pieces pushed into each other: a five ring trunk that leans and bows, up to four branches,
then leaves by kind (`tree_fir` tiers of cones, `tree_broad` a ball on the trunk and each branch, `tree_tall` one long ball), and last
fits it to its height and crown. The mesh is the entity's own, gone with it, as a rock's; one draw each. Tst: `rock_shape`, `tree_shape`.
Pictures: `bash bsh/tool.sh view_trees`.

**By graphs**: `res/graphs/poly` are models built by [the builder's](builder.md) lines, in every game. `spawn_build(world, parent, "cake layers=3", at,
turn)` puts one in the world, its values after its name, each file's own at its top. Metres, fronts to the south.

| Model | Values |
| :--- | :--- |
| `cake` | `radius layers height filling`, `cover` how far down its icing comes (0 to 1), `cherries cherry candles candle ring`, `rim` of its plate, colours `sponge cream icing fruit wax board` |
| `telephone` | `width depth height handset grip`, buttons `rows columns button gap`, colours `shell dark face` |
| `desk` | `width depth height top leg inset`, `drawers drawer drawer_wide`, `panel` at its back, colours `board frame front` |
| `keyboard` | `rows columns pad tops space`, `key gap tall thick border tilt`, colours `body keys others marks`. As large as its keys take |
| `portal_gun` | `claws`, colours `shell dark light band`. Held at 0,0,0 by its grip, it points north |
| `gate_leaf` | `wide high gap thick`, colours `metal dark light`: half of a door that fills a doorway so wide and high (1.5 by 2.2 or more), for a level's `door slide= look=` ([levels](levels.md)) |
| `gate_frame` | `wide high deep heavy`, colours `metal pale light`: a frame round that doorway through a wall so thick |
| `monitor` | `wide high raised lines`, colours `shell glass text` |
| `chair` | `seat wide back feet`, colours `cloth frame` |
| `column`, `tree`, `street_lamp`, `fountain`, `courtyard` | at the top of each: a town square and what's in it |
| `pressure_plate` | `size high`, colour `light`. Of `plate_frame`, that stays, and `plate_pad`, that goes down: a level's `switch look= frame=` |
| `lift_platform`, `lift_frame` | `size high thick`: a deck on a ram, and its collar and rails. A level's `lift look= frame=` |
| `ceiling_light`, `camera` | hang from a ceiling, and off a wall to the south |
| `wall_monitor` | `wide high reach tilt`, what it shows `lines bars seed`, colours `shell dark glass text warn` |
| `wall_panel` | `size out lean`: a cast slab four rams push out of a wall |
| `observation_window` | `wide high deep panes`, `blinds` how far down they are, 0 to 1 |
| `bridge_emitter` | `wide`, `reach` metres of light, 0 off |
| `workstation` | `width height screens away seed`, colours `text cloth mug lampshade`: a desk with all that's on it, and its chair |
| `crate` | `size high deep`, colours `light shell band dark`: a level's `crate look=` |
| `robot` | `tall eyes smooth`, colours `band light`. A line a bone, `robot_head` to `robot_foot`, a person's build: worn by a body ([bones](bones.md#a-body-of-a-model)) |

A picture of any, with its values: `bash bsh/tool.sh view_poly "cake layers=4"` ([tools](../engine/tools.md#poly-models)).

Tst: `poly_graphs`. What any model could use is a line of the builder's, a file here only puts lines together.

## Scaling and writes

A model-size node can scale blueprint coordinates to a variant's bounds. The model writer then shifts them from the
blueprint depth to the model depth. Linked shape boxes receive the same transforms per leaf. Octree writes hold the
model's write lock, matching other generation paths.

## Block Res changed

`block_depth_set` (sys/settings.c) sets the depth, then `block_models_refresh` (ins/refine.c) goes over every block there:

- **Lower**: no model is touched. The vodes' chunks get `UpdateVodesLod`, so what's placed is drawn at a coarser lod.
- **Higher**: a model coarser than it's now drawn at gets its new depth and its graph runs again on it
  (`model_graph_run` keeps it, `NodeGraphLink`), within the usual budget a frame. It's the same entity, so placed
  blocks, their state and what they hold stay. Its lod meshes stand for finer depths and draw as they were till meshed
  again. Its voxels shrink as they grow in number, so it's as big in the world. Changed again meanwhile, its run
  starts over at the last depth.
- **Solid blocks**: their faces bake again at the new size, then the tilemap from them.
- A model with no graph (a `.vox` file's) keeps its depth. A cracked block keeps its cracks at the depth it was hit at.
- A bigger block's lods shift by its size (`block_extra_depth`), not by its model's depth against Block Res.

## Ownership and tests

Node links own the operation graph through non-fragmenting parents. Shape ownership is described in
[Shapes](shapes.md). A model's run is its own component, gone with it.

Useful checks:

```sh
bash bsh/tst.sh model_nodes
bash bsh/tst.sh model_shape_node
bash bsh/tst.sh model_wfc_node
bash bsh/tst.sh model_wfc2_node
bash bsh/tst.sh perf_wfc
bash bsh/tst.sh model_limbs
bash bsh/tst.sh model_snapshots
bash bsh/tst.sh all --module shapes
bash bsh/tst.sh model_views
```
