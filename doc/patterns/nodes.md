# Node graphs, processes and variables

A node is a function with:
- in: the previous node's `NodeLink` to it
- inputs: pins tagged by role (`PinCount`), each its own value, a graph variable (`VariableLink`) or an entity
  (`ValueLink`: a fill's shape)
- a kind tag (`ModelFillNode`) saying which function
- an output: `NodeLink` to its next node

Model and texture graphs run by their stacks, the graph compressed for speed: the chain compiles to steps and the module's runner calls
each kind's step function (models/sys/stack.c, textures/sys/draw.c), nothing added per run. Dialogue and quests run as processes
(below). That function is on the kind's tag ([how a graph runs](../modules/nodes.md#how-a-graph-runs)), never found by asking a node for
each kind by turns. Both are in a file of the module's `nod` folder, listed in its `nod/_.c` ([models/nod](../../src/models/nod/_.c)).

## A node's settings are input pins

What a user may change on a node is an input pin, never a component the step reads off the node or the model. A pin holds its
own value or is wired to a graph variable, so one graph serves many: a race's decay is one variable, not a graph each.

```c
// spawned: PinA, named, a byte of its own (models/ins/node.c)
const entity decay = spawn_node_model_byte(world, zox_id(ModelDecayNode), "decay", 100);
// its step reads it: the run's own, else the graph's variable, else the pin's
const byte percent = model_byte_input(s, zox_id(PinA));
```

- A shared role where there is one (`PinColor`, `PinShape`), else `PinA`, `PinB`, `PinC` with a name (`spawn_node_input_named`)
- On and off settings too, a byte pin of 0 or 1, not a tag on the node: the editor can switch it, and a graph compiles its pins to
  steps once (`GraphStack`), so they cost a run nothing
- One value a pin, named for it. A range is a `Float2Value`, least and most: nothing else shares a pin
- Each kind has a default for the editor's create menu (`add_graph_node_kind`, `models/_.c`)
- What a node works out for others (a palette's range) is its output, kept on what runs the graph ([who has the data](../modules/nodes.md#who-has-the-data)).
  Model nodes still keep it in `ModelRun`, to go

## Processes

Use a graph when several runs share a blueprint. The graph owns nodes, pin wiring and default variables.
Each process owns its current node, overrides and outputs. Writing a shared default during a run leaks
one instance's choices into every other run.

## Build once, run twice

This immediate fixture uses the same calls as [node_variables](../../src/nodes/tst/variables.c).
The graph's first link selects the entry node. Two beacon effects can now choose different pulse counts.

```c
const entity graph = spawn_nodegraph(world, 0, "beacon pulses");
const entity start = spawn_node_leaf(world, prefab_node);
new_link_single_node(world, graph, start);
const entity pulses = spawn_node_variable(world, graph, "pulses");
zox_setv(pulses, IntValue, 2);

const entity a = spawn_process(world, graph, 0);
const entity b = spawn_process(world, graph, 0);
const entity own = node_variable_write(world, a, "pulses");
if (own) {
    zox_setv(own, IntValue, 3);
}
zox_tst_check(own && own != pulses && node_variable(world, a, "pulses") == own &&
    zox_getv(own, IntValue) == 3, "first process did not resolve its own override");
zox_tst_check(node_variable(world, b, "pulses") == pulses && zox_getv(pulses, IntValue) == 2,
    "second process lost the shared default");
```

`node_variable` reads the process value first and falls back to the graph. `node_variable_write` creates
or reuses a local value. Store the returned entity before invoking a setter macro. For typed input data,
`node_variable_override` checks the type and avoids allocating an identical override.

## Integrate a run

1. For a deferred spawn, initialize overrides on `ProcessStart` when the graph and target links are available.
   [Startup](../../src/nodes/sys/start.c) sets `CurrentNodeLink` and schedules `Begin` for the node.
2. Handle the node's `Begin` in its owner. Identify pins by role tag. Read through `node_input_typed` and
   keep results on the process with `node_output_write`. See [graph helpers](../../src/nodes/fun/graph.c).
3. For asynchronous work, `process_work_start` ties the job to its waiting process. The worker's `End`
   lets the [completion observer](../../src/nodes/eve/_.c) advance the node.
4. For a generated target, follow [NodeGraphLinker](../../src/nodes/sys/linker.c). Its `NodeProcessLink`
   tracks one run. Another `Generate` waits on the target while busy. Removing the linker deletes the
   waiting process. Parenting it to the target would mix it with ordinary children.

Run `bash bsh/tst.sh node_variables_run --module nodes`. Check process isolation and cleanup, and compare
the [serialized graph before and after](../../src/nodes/tst/immutable.c). See [node types](../howto/nodes.md)
and [process lifecycle](../modules/nodes.md).
