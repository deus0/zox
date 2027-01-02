# Nodes
The node graphs themselves: how they run, their kinds and pins, the editor's window of them. What's made with them (a block, a body, land, a structure) is in
its own area's list. How they work now: [modules/nodes.md](../modules/nodes.md). What the lint finds: [lint/nodes.md](../lint/nodes.md). Done items
move to [done.md](done.md).

**Contents:** [Where it's going](#where-its-going) · [Blocks first](#blocks-first) · [Then the other modules](#then-the-other-modules) · [Pins](#pins) ·
[Kinds](#kinds) · [Made by graphs](#made-by-graphs) · [The editor](#the-editor) · [From before the stack](#from-before-the-stack) · [Elsewhere](#elsewhere)

## Where it's going
Decided 2027-01-02:
- a graph is nodes, their pins and the links between them, and it can run as that, node by node
- its stack is the same graph compressed for the runtime ([the two ways](../modules/nodes.md#how-a-graph-runs)). Both stay
- what a kind does is a function on its tag, the same one either way. Nothing asks a node for each kind by turns
- few components: a pin is an input or an output, and no tag says which
- a kind is in its module's `nod` folder: a file with its tag and what it does, small ones that belong together in one, what several files use in
  `fun`. `nod/_.c` is where they are defined, each with its function, as events are in `eve/_.c`

Small steps, a commit each, later and not all at once. A step that only moves code makes the same: each step's voxels, pixels or samples compared before and after.

## Blocks first
The example the others follow, made right before they start:
- [x] what each kind does on its tag, 35 kinds, each the same as before (2027-01-02)
- [x] a file a kind in models/nod, its tag in it (2027-01-02)
- [x] a test that tries every kind, and fails for a new one without a case (tst block_kinds, 2027-01-02)
- [ ] a block's graph run both ways, node by node and by its stack, a test that both make the same voxels
- [ ] a kind told in one place: its function, its pins and their defaults. Today voronoi's are in three files (nod/noise.c, its line in io/lines.c, its pin's
  name again in ins/block_graphs.c)
- [ ] its [pins](#pins) the new way: held (2027-01-02), the 8 tags the blocks use are read in 12 modules, so a pass of its own and not a part of this
- [ ] what nodes work out kept by entities, not in `ModelRun` ([who has the data](../modules/nodes.md#who-has-the-data), 2027-01-02): splitting it into smaller
  components wouldn't help, the links are what's missing. It keeps its graph, its shape and how far it is. With the [pins](#pins), as it needs new ones:
  - a palette node's range and dark, a size node's size: an output pin each, linked to the nodes that use it, a run's value of it on its model
  - the stack reads a run's own value of an output, as it does of a variable (`stack_input_own`, only variables today)
  - a run's steps go on in one system, where an entity made isn't there till the merge after: its values are made as it begins, and only written by steps
  - the seed last: each node's from its model's and its place makes other voxels than today, so agreed on first
  - one kind first, and its time and memory measured with many blocks made at once, before the 35

## Then the other modules
In this order, each kind's function on its tag, in the module's `nod` folder:
- [ ] sounds (`sound_step`, 10 kinds), next, as the cleaner example (2027-01-02). A commit each, every graph's samples the same as before:
  - [x] a test that runs all 10 kinds and fails for a new one without a case (tst sound_kinds, 2027-01-02)
  - [x] each kind's function on its tag, a hook, in a `nod` folder ([sounds/nod](../../src/sounds/nod/_.c)). Their shared input reading is
    in fun/signal.c (2027-01-02)
  - [x] run by nodes' runner, `SoundNodeStep` and `SoundStep` gone (2027-01-02, [how](../modules/nodes.md#the-runner)). No wave for each node: an entity is
    written over by the node that reads it last, the synths' 6 to 13 nodes have 2 or 3. The preview still keeps each node's, made on a worker now
  - [x] the 6 in code (the organ, 5 synths) moved into files in `res/graphs/sounds` ([how to write one](../patterns/sounds.md)), the same samples (2027-01-02). The
    old recipes below are written as files from the start
  - [x] the graph tool opens any graph that's a file by its name, `--template synth_pad` (2027-01-02). Those in code it has are still a list kept by hand (coin, wfc,
    texture-frame), till they're files too
  - [ ] no links from node to node (`NodeLink`), only the wires (2027-01-02, for later, looked at again with the pictures of the graphs): a sound's order is worked out from its output back through what each input
    reads, when its stack is made, so a node the output doesn't need isn't run. Their graph holds the nodes, its output node is where it starts. Needs: the
    stack's order in fun/stack.c, the editor drawing and adding a node without a chain, saving, and a loop of wires refused. Talk and quests keep the links, they
    are which way it goes. Textures and models keep them till what they draw on is passed along a pin: their order is only in the links now
  - [ ] sounds wired to number nodes (add, pick): a sound's runner has no function for them, so its files have only named values
  - [x] samples of one built in code: [sound](../../sam/nodes/sound/_.c), a ping, and [synth](../../sam/nodes/synth/_.c), a part at a time (2027-01-02)
  - [ ] a graph run both ways, node by node and by its stack, the same samples
  - [ ] its 12 pin tags gone, the new way: `src/nodes` and the editor first, only the editor reads them besides
  - [ ] the old recipes as graphs (2027-01-02): the commented ones in sounds/bop/unsorted.c (a breathy mix of saw, triangle and noise, sine and square
    harmonics with fm, a stacked sine with tremolo and vibrato), each listened to, its comment gone once it's a graph. A square is a pulse of half width and
    fm an oscillator's phase wired to another. There's no triangle yet: a kind of its own. Tremolo and vibrato are the note's, not the base sound's
    ([plan](../plans/sounds.md), 3)
- [ ] textures (`texture_step`, 13, `texture_value_step`, 8): the list other modules add their kinds to (`add_texture_step`, 32 at most, kept outside the ECS)
  goes too
- [ ] the other model nodes (`model_step`, 15: fill, paint, size, colours...)
- [ ] flesh and limbs (`flesh_node`, `model_flesh_node_step`, `limb_node`)
- [ ] levels (`level_graph_run`, 18): last, as its steps share the place they're at
- dialogue and quests run by `Begin` already: nothing to do

Then, as they change when things run, agreed on first:
- [ ] one runner in `src/nodes`. It has the graphs, their stacks and reading an input, but the loop over the steps is written again by each module that
  runs one: models (sys/stack.c), textures (sys/draw.c, sys/sub.c, ins/group.c), sounds (sys/graph.c), items (consumables/ins/graph.c), levels (fun/build.c,
  twice) and the builder (fun/steps_graph.c). A graph in a graph is done
  three ways (`ModelGraphNode`, `LevelGraphNode`, `NodeGraphNode`). A frame's budget and a repeat are shared already, asked for by each. Nodes runs the steps and
  calls a kind's function, a module has only its kinds and what starts a run. Sounds are on it ([how](../modules/nodes.md#the-runner)), the others to come
  - one hook for every module's kinds, `NodeStep`, given only the run: no struct a module (decided 2027-01-02). `ModelDraw` and the
    builder's `builder_step` go, `ModelNodeStep` becomes it
  - a kind's function gets its data through its node's links: the runner's own value of what a pin is linked to, else the graph's default, else the pin's.
    `stack_input` does this for variables, outputs are to be the same
  - what's being made is an entity of its own, passed along the links (decided 2027-01-02), not components on the runner: it has its variables and
    how far it is. A node that makes a sound has it as its output, one that changes it does so in place and passes it on (`InPlaceLink`, as textures).
    An item's graph passes its model and texture so already
  - the entity goes along the links, never a pointer to its component: a node's function gets that itself, for as long as it runs. A pointer is wrong once the
    entity changes its components, and can't be kept a frame, saved or shown
  - a node that makes one is the same for every module, "new entity": its "prefab" input is what it's made of, a variable or its own (`ValueLink`), its output
    the entity. Or a variable has one that's there already, as an instrument's sound is. The prefab says what's on it, so what it may be wired to
  - so far the prefab is given by what starts the run, and what nodes pass along isn't drawn as nodes of its own. The variable and the "new entity" node
    come with the first graph that has to choose
  - one made in a system isn't there till the merge after: what a run needs is made as it begins, as many as its links say, those nothing keeps
    deleted as it ends. Kept ones get `NodeGraphOutput`
  - a number a node works out is on the runner, or only in the run's slots when nothing needs it past the call (a number node's are)
- [ ] what a run needs before its first node and lets go after its last, by the kinds in it: `model_limbs_begin` and `model_flesh_begin` are called by name
  in the models' runner, and `model_flesh_end` takes flesh's 8 components off every model. An entity under the runner made by the kind that needs it, gone
  with the run ([who has the data](../modules/nodes.md#who-has-the-data)), so the runner knows neither. With flesh and limbs above
  - it's node data, so a pin passes it on (2027-01-02): a skeleton node's output is its body, each flesh node's wired to it and changes it in place, the
    skin reads it last. Limbs the same
- [ ] one `Begin` event that calls the same functions, so any model, texture or sound graph runs without its stack
- [ ] heavy kinds on worker threads, as wfc and wear are

## Pins
No tag of their own (decided 2027-01-02, in place of the generic `PinA`, `PinB`, `PinC` of 2026-12-22). 203 tags go, in `src/nodes` first with the old way
beside it, then a module at a time, flesh the first (71 of its 95 components), and the old way last:
- in the graph: an input or an output by its tag, linked to what it reads, its place among its node's as a function's argument
- in the stack: those links as indices, a step's input by its place, read with no search. A name is only the editor's and a file's
- **the value on a pin is its default**: what it reads with no link, and its type is that value's (`ByteValue`, `ColorValue`). A node is made with its
  kind's pins, each with its default on it, from the kind's list (`NodeLine` has it)
- the editor lays them out in their order, no `PinA` for it
- defaults are in two places today, the kind's list and its step's code (`texture_input_byte(run, role, default)`): graphs made in code that go without a pin
  are found first and keep what they get now
- what's worked out isn't a default (decided 2027-01-02): the code that spawns the model or texture works it out and sets it on what the graph runs on, as its
  own value of a graph variable (`model_run_set`, as its colours are), and the pin links to that variable. The kind's function only reads its pins.
  So a rarer ore's veins and glow (`rarity_level` in nod/veins.c, fun/block.c) and a texture's whole width (textures/sys/draw.c) move to their spawners

- [ ] settings kept on nodes made pins, with its module's ([pattern](../patterns/nodes.md#a-nodes-settings-are-input-pins)): `NodeSurface`, `NodeMotif`,
  `CellGrid`, `NodeDepth`, the wfc nodes'

## Kinds
- Nodes split up, one small task each (approved 2026-12-24):
	- [ ] models: the first solid voxel in from a face found once, for rune and traces (each has its own)
	- [ ] models: a box's 12 edges a shape of shapes3, the gravity cube's neon edges one fill node
	- [ ] models: rune's glyph apart from its stamp on a face (after the first)
	- [ ] models: leds light every Nth voxel, moved on by the frame, of the shape they're given (after the second)
	- [ ] textures: the gradient a node of its own, out of fill shape2
	- [ ] textures: a region node (shape, inset, width, corner) read by fill shape2, gradient, bevel, noise and border, the
	  frame graph's shared (after the gradient)
	- the same output each time: gravity_cube_model logs its voxels' hash, texture_graphs compares pixels
	- traces and wfc stay whole, each does one job
- The colour node: hsv limits (like the size node's), and a reference name the fill node uses instead of set
  values
- [nodes] more than one output from a graph (2027-01-02, for later, seems useful): a sound's tone and its noise apart, a texture with its mask, a model with
  its joints. With [who has the data](../modules/nodes.md#who-has-the-data) most of it is there: an output is a graph variable a node writes, the run's own
  value of it on what runs it, and who made the run reads the ones it wants. An item's graph does it so (its model, texture and item:
  items/consumables/ins/graph.c). To settle: what a stack takes as the sound or texture when there are two (the last step's today), one nobody reads not made,
  and the next two lines
  - a tag for them, `NodeGraphOutput`: on each entity under the runner that the run produced, told apart from its own inputs and from what nodes
    only pass on. On the graph's variable too, as `NodeVariable` is on both, so a run knows which it makes. As it ends those stay, what was passed on goes
- [nodes] typed outputs (under consideration, no design approved): a model's output node takes what the step before it left. A pin of its own for each thing a graph makes
  (a model's voxels, a part's joints), so only what fits is wired to it, as a build's "spawn mesh" and a texture's output
  are. What a design has to settle (2027-01-01): a model's steps all work on one model, wires would have to pass an entity along. Who owns
  what's between two steps, when it's copied (two wires from one pin) and when it goes. Builds do it already: each run keeps
  its own shapes by its variables' places, all freed at its end (src/builder/dat/run.c)
- [nodes] set nodes (2027-01-01): a node that writes a graph's variable, dropped from the variables' panel as a get or a set. For
  dialogues most: what was said or chosen remembered, and branched on later. Writes go to the process's own value
  (`node_variable_write`), the graph's stays as it was
- after the graph stack: a multi wfc node (wave function collapse over several input models: a head model and a chicken
  makes chicken heads, a wearable); a chicken drops one 10% of the time
  - new section on pages
- Nodegraph shape groups: let a group own related fill, cutout, paint, and hollow-mask nodes and their shared fitting
  data, instead of apparel functions managing long parallel lists of individual fill nodes. Connect the group's data
  into its nodes so garments and other models can describe regions and volumes more directly. Follow-up from the
  apparel `MaskOctree` and `ModelHollowNode` work; not part of the initial bone-fitting fix.
- An icon's radius per texture (IconRadius went, every icon had the default): a "radius" pin, as "corner"
- Graphs of more than one texture (layers, masks): scratch textures the process owns, the output node copying in
- A spawn spots node, for some variation

## Made by graphs
- Refactor generation to use nodegraphs
	- textures
	- block vox models
	- flesh out node processes to have more functions, using observers and nodes
	- write more tests to maintain this
- all textures generated by graphs: textures/fun crack, noise, water, graybox, draw, then the glyphs (masks); each
  identical to the old output by a compare test, the old generator then removed; the glyphs one shared graph (a
  blueprint) by the letter's shape and size
- all vox block models by graphs: models/fun furniture, rubble, tiles, noisey, the same way
- Block vox generation systems (i.e. bricks_model_generation_system) and models (soil, stone) as node graphs, so
  functions are reused
- Nodegraphs linked from the realm (NodegraphLinks); soil and blocks' models and textures from nodegraphs
- The block graphs' file level variables (36 `entity block_graph_*`, models/ins/block_graphs.c, blocks/ins) into ECS: children of
  the realm found by their block
- Texture generation by node graph and node process
- Realms by node graph

## The editor
- The nodegraph window names other modules' nodes: step labels and ends from texture and model tags, which graphs preview,
  pin types, model properties called directly (editor/ins/nodegraph_collect.c, value.c, preview.c). Each module registers
  its own, as add_graph_node_kind and add_node_preview do (from the review of the window, 2026-12-22).

## From before the stack
Written when textures and models ran as processes (before 2026-12-14): to check, some are likely done by it.
- Speed: a node costs about two frames (a frame graph ~14, a hovered button's colour shows that late): later flatten a
  texture graph into one gpu compute pass (its nodes a shader's steps); a cpu time budget running nodes within a frame
  works but can be slow
- End says whose work it was: a texture regenerated mid run, the old step's End can end the new process's step
- Texture graph cpu: pins looked up by name each draw, ~9 process variables made per run (3.4x the old cpu,
  texture_nodes.md "Performance"): cache a node's pins, set only the variables that differ from the graph's
- Node graph variables, set per process: i.e. a head blueprint's l_eye_size and r_eye_size feeding its paint
  sphere's fill node through an input node
- A node process entity shifts its seed as it runs, so each node gets a different random
- A size node with min and max, shifted to the model's depth: one blueprint for every slime size, no float3 ratio
  when spawning models; blueprints vary their size by seed with it

## Elsewhere
Left where they are, as they're that list's or are in its order:
- this week's: a check of every graph file ([current.md](current.md), 32), new blocks from files (12), textures from files (14), trees and rocks (31)
- bugs of graphs and their window: [bugs.md](bugs.md)
- structures and land from graphs, dialogue's condition node, sounds by graphs: [next.md](next.md). Icons as graphs: [ui.md](ui.md#icons-as-node-graphs)
- what was awkward writing samples with nodes: [samples.md](samples.md#awkward-in-the-engine)
