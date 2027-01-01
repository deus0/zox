# Graphs

The nodegraph window shows a node graph ([nodes](../modules/nodes.md)): its nodes as panels, their links as lines,
its variables in [a panel of their own](#variables). It floats over the game view; one at a time per canvas (opening another replaces it).

![a head model's graph: fill nodes linked from its start, each step's preview icon above](img/graph.png)

## Opening one

- the inspector's **open graph** row, on a graph or a node in one
- a graph's hierarchy row, right clicked: **open graph**
- New > Graph in the menubar: [a new graph](#a-new-graph)
- a `.graph` file clicked in Files: [saving and opening](#saving-and-opening)
- all graphs of a realm as an image: `bash bsh/tool.sh view_graph`

## Looking around

- right drag pans, the wheel zooms (it opens fitted to the window)
- laid out from the graph's starts: a column a step along, each node in the column it's first reached, past 8
  columns wrapping into bands
- a link to a NodeTrue node is green, to a NodeFalse node red
- a pin that uses a variable names it in a yellow tag, with no wire to follow: `<-` reads it, `->` writes it. Click a tag to
  inspect its variable and light up its row and each tag of it
- each type has its colour, on pins, wires and the variables' dots. Point at a pin's or a variable's dot and it says its type and
  what's on it; zoomed out too far to read, a pin's name and tag do too
- nodes put over each other are drawn apart, the places they were put at stay
- wires go round the nodes, moved ones too, and beside each other; those from one pin or node share their way
- a panel's click inspects its node
- a model graph shows a preview: the graph run on a model of its own, each node's step an icon above it (the clicked
  node's bigger)
- a build's graph does too: under each node the shape as it is after it, or what it places, a material a ball of its colour.
  An edit draws them again
- a graph's **output** shows what it makes, **empty** while that's nothing. It's what there is once the last step has run, no value is
  wired to it. A model's is a node; a build has none in its file, one is drawn after its last node with all it places
- an edit or a click changes only what's different on the screen, the rest stays as it was

## Variables

The panel in the window's top left lists the graph's variables: a dot of its type's colour, its name and its value. Its title
folds it away and back (it starts folded in a small window).

- the list scrolls by the wheel or its bar when there are more than fit
- type in **find** for the variables with each word in their name, type or value (`color`, `float speed`). Enter picks the first,
  the **x** beside it clears it
- **+** shows the types instead (vector, byte, integer, float, color, float vector, range), its search ready to type in: click one
  or Enter for the first. The new variable is unfolded, its name ready to type
- a variable's arrow unfolds it: its name, its value (Enter sets either) and **x** to delete it. Several can be open at once
- click a variable to choose it: inspected, lit up where it's used, wired to the next input clicked
- drag one onto an input to wire it there: the pin names it
- drag one onto empty space to place it on the graph, a pill with a socket: drag from its socket to each input it's for. Use one
  where a few nodes close together read the same variable

A placed variable is only how the graph is drawn. Its wires read the variable itself, place it as often as you like, and
**remove** on one (a right click) takes the pill away with its wires turned back to names. It's saved with the graph.

## Editing

- drag a node by its title, a placed variable by its name: its wires follow, going round what's in their way
- drag from a pin to another to wire them, from a node's right white socket to a node's left to run one after the other
- drag from a pin to empty space: a menu of what it could go to, its search ready to type in. Enter takes the first, made there
  and wired (an input's menu has the variables it takes as well)
- a right click (let go without dragging) on empty space: the create menu, with the same search
  - **+ vector**, **+ float**, ...: a variable of that type
  - **+ shape3** (and any kind a module registers with `add_node_kind`): a node where you clicked, not linked yet;
    drag from **Start** to the first
  - **save graph**, **open saved**: [saving and opening](#saving-and-opening)
  - **next seed**, **hide steps** (a model's or a build's graph's preview): run it again on the next seed, fold its icons away
- wires by clicks: an output pin (right edge) or a variable, then an input pin (left edge, its name or socket); a created node goes
  into the chain just before the node it feeds
- a right click on a wired input or its tag: **Disconnect**
- a value: unfold a variable in the panel, or a pin's own field; type (`12 12 12` for a size) and Enter, the preview runs again
- a right click on a node or variable: **delete**; a deleted node's chain closes up around it

The menu keeps its size at any zoom, and opens upward when you click in the view's lower half.

![the create menu](img/graph_menu.png) ![a variable's value typed in](img/graph_value.png)

## By commands

`/graph` edits a graph by lines, in the [terminal](../howto/terminal.md) or through the
[control pipe](../howto/playtest.md#playing-from-a-shell-the-control-pipe) of a running game, one with no window too
(`--headless`). It does what the window's clicks do by the same functions, so it refuses what they refuse, and a window open on
the graph shows each edit as it's made.

```text
/graph load desk
/graph show desk
/graph variable desk float width
/graph set desk width 1.5
/graph add desk repeat 400 -120
/graph wire desk width 35460.count
/graph save desk
```

| `/graph ...` | Does |
|---|---|
| `list [word]` | the graphs there are, by number and name |
| `new <name>` / `load <name or path>` | an empty graph, or one of `res/graphs/` |
| `show <graph>` / `show <graph> <node>` | its variables and nodes, each pin with its value or what it's wired to; or all of one node |
| `kinds <graph>` | the kinds of node it can have |
| `add <graph> <kind> [x y]` | a node, where |
| `variable <graph> <type> [name]` | a variable: `vector`, `byte`, `integer`, `float`, `color`, `float_vector` or `range` |
| `place <graph> <node or variable> x y` | a node moved, a variable placed on the graph |
| `set <graph> <variable or node.pin> <value>` | a value, a node's property too (`node.property`) |
| `wire <graph> <variable or node.pin> <node.pin>` / `unwire <graph> <node.pin>` | an input wired from the first, or not wired |
| `link <graph> <node or start> <node>` | the second run after the first; said again, not |
| `name <graph> <variable> <new name>` | a variable's name |
| `delete <graph> <node or variable>` | deleted, the chain closed up around a node |
| `save <graph>` / `open <graph>` | its file written, or the window opened on it |

- A graph, node or variable goes by its name, `_` for a space, or by the number `show` gives it (two with one name). `.` is the graph
  in the window.
- What a line makes is there for the next line.
- The window stays fitted to the graph as lines edit it, till you pan, zoom or drag in it.

## Sound graphs

Each node of a sound graph ([audio](../modules/audio.md#sound-graphs)) shows the sound as far as it: the whole second
in white, its shape close up in yellow.

- Point at a wave and a play symbol shows over it. Click it to play that node's sound, again to pause, again to go on.
- One plays at a time: another node's wave clicked plays in its place.
- An edit while one plays starts it again with the edit.
- The create menu has each kind of [sound node](../modules/audio.md#sound-graphs). A number's input takes a node's sound too.
- A step louder than full scale (an envelope for a cutoff) is shown and played at full scale.

## A new graph

New > Graph makes a graph named `graph 1`, `graph 2`, ...: in zoxel a model graph with a `size` variable and its output
(models sets `node_graph_spawn_new`), else an empty plain one. Link nodes after **Start** and each other: they go before the output.
With no colors node its shapes are grey. It opens in the window and is selected (the inspector shows
it, its hierarchy row is highlighted).

## Saving and opening

- save: the window's menu **save graph**, or the graph's hierarchy row's right click **save graph**: writes
  `res/graphs/<its name>.graph`, over what was there
- open: a `.graph` in Files (`res/graphs/`), clicked: loads it as a new graph, opens and selects it; the window's
  **open saved** loads its graph's file into the window
- each open is a new graph: open a file twice and there are two

The file is text: each entity under the graph (nodes, pins, variables, shapes) with its prefab, parent, name, tags,
plain data components as hex bytes, and links to the others ([nodes.md](../modules/nodes.md)). Prefabs are named
without their spawn ids, so a file opens in any build. Components with hooks (arrays) aren't saved.

Tests: `nodegraph_view`, `nodegraph_layout`, `nodegraph_routes`, `nodegraph_references`, `nodegraph_spread`, `nodegraph_follow`, `nodegraph_variables`, `nodegraph_variables_list`, `nodegraph_edit`, `nodegraph_values`, `nodegraph_sounds`,
`nodegraph_save`, `graph_command`, `graph_files`.
A scripted playtest of it all with the mouse and keys, screenshots after each step: the tool `editor_playtest`.
