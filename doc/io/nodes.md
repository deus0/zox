# Nodegraph files

A `.graph` file holds one graph, in the short form written by hand or the full form the editor saves.

## Short form

The same graph written by hand, a line a node in the order they run ([io/lines.c](../../src/nodes/io/lines.c)). The loader tells the two
forms apart by the first word, so whatever opens a graph opens both.

```
# a comment, to the end of its line
block stool fill=wood decor=1
tint wood
tint dark brightness=0.6
block box voxel=wood position=2,8,2 size=12,2,12
```

| Part | Meaning |
| --- | --- |
| The first line | What the file is and its name: `block <name>`, `item <name>`, `model <name>`, `texture <name>`, then what's known of it as inputs |
| A line's first words | Its node's kind, as the editor shows it (`block box`) |
| A label | Words between the kind and its inputs. A colour's (one word) stands for its number in the lines after |
| `name=value` | An input. Numbers have commas and no spaces between, words are listed when one is wrong |

- An input left out is its default, one with none is needed. The last line a kind of file always has (a block's `end cube=1`) is added when
  it isn't written.
- A wrong line is logged as `file:line: what's wrong, what was expected`, every one of them, and the file isn't loaded.
- A line holds a node's own inputs. A node wired to another's shape or holding a struct (wfc, motifs, creepers, bones) needs the full form.
- `bash bsh/tool.sh nodegraph --schema` lists every node with its inputs and defaults (`lines`).
- A module says what can be written with a `NodeLine` on each kind's tag and on the tag of what a file is, tables of its own:
  [models' are here](../../src/models/io/lines.c), [textures' here](../../src/textures/io/lines.c). There's no list in the reader.
- Files in `res/graphs`, the engine's and its game's, are loaded as the app starts ([graph_file.c](../../src/models/eve/graph_file.c)).
  A `block` is spawned in each realm ([blocks.md](../patterns/blocks.md)), an `item` with a `slot` too, a cloth
  ([parts.md](../modules/parts.md#a-cloth-as-a-file)).

A `graph` line runs another file's nodes at its place in the stack, on the same voxels, limbs and colours, as if they were written there
(models only so far):

```
model eve
graph file=eve_bones jaw=0.2
graph file=muscles
skin voxel=bone shade=bone_dark
```

- `file` is one beside it, by its name alone. It's a whole graph of its own too, its first line and last one passed over here.
- Any other `name=value` is for the first line in it with such an input, `label.name=value` for the line so labelled, and passes on through the
  graph lines in it. One nothing takes is an error.
- Colours' labels go in and out of it: a line after it can use its `bone`.
- Files can be in one another as deep as wanted, each with 112 steps of its own. One that leads back to itself is refused with its line.
- It's a copy: a `surface of=` in it looks back only at its own file's boxes, and a run of it seeds as the one long file would.

## Full form

What `save_nodegraph` and the editor write: a line-oriented description of one ECS graph. Entity
numbers are zero-based file ordinals. Entity 0 is the root. Later entities
represent its nodes, variables, pins, and owned content such as shapes.

| Record | Meaning |
| --- | --- |
| `entity N` | Starts the next entity's records |
| `parent N` | Assigns lifetime ownership to an earlier entity |
| `name TEXT` | Stores its `ZoxName` to the end of the line |
| `is PREFAB` | Names a prefab without its runtime spawn suffix |
| `add QUALIFIED.TAG` | Adds a named ECS tag |
| `set QUALIFIED.COMPONENT HEX` | Stores a plain component as two hexadecimal digits per byte |
| `link QUALIFIED.RELATION N` | Links to a graph entity, including forward references |

The hierarchy controls ownership. `NodeLink` defines execution edges and
`VariableLink` connects input pins to graph variables or node outputs. A
`ValueLink` can point to an owned shape or another graph entity. External
targets are omitted. The CLI records `--bind NAME=FILE` in `settings.txt`;
supply those bindings when replaying a resolved graph.

The editor displays entity 0 as **Start**. Its outgoing execution sockets
edit the root's `NodeLink` entries. Model and stacked texture graphs have one
entry. Process graphs can have several. The Start panel is part of the view
and has no separate record in the file.

Runtime processes, compiled stacks, generation events, and snapshot children
are transient. The editor derives automatic positions and routing when it
opens the graph. The optional `nodes.NodegraphPlace` component preserves an
authored position for a node, including nodes attached to execution. Viewport pan,
zoom, selection, and export dimensions belong to the current view.
The loader also accepts the earlier `editor.NodegraphPlace` name.

Component bytes follow the writing build's C representation. Component
names, layouts, endianness, and prefab names must remain compatible. The
format has no version header, name escaping, portable numeric encoding, or
embedded external asset paths. Names occupy one line and use the engine's 63-byte ZoxName limit. Components requiring
ownership hooks are omitted. The loader can skip IDs or prefabs from modules
that are absent, so opening a graph in a smaller build may omit some data.
The file can hold more than the stack executor can run in one chain (a `graph` node's graph has its own). A compiled
stack holds 112 steps (`node_stack_max`, under the 128 deep flecs lets a graph be), 64 variables and eight inputs per step; a graph past
them is refused or says so as an error.

Model graphs can have a `size` variable of type `Byte3Value`. Generation reads
it by name before the first step, even if the editor shows no wire. A zero
size leaves shapes unscaled. A size node can override the run's initial size.
