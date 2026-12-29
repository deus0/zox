# Graphs

Node graphs are how the game is made: what is generated (textures, vox models, bodies) and what is said and done
(dialogues, quests) are graphs, built and tuned in the editor, by design work as much as by code.

## Making

- one graph per thing made (a frame texture, a block model, a glyph): a blueprint, its variables (colours, sizes,
  shapes, a seed) giving each its variety; no copies of a graph per style
- graphs combine: a node can take other models in (a multi wfc node: a head model and a chicken make chicken heads)
- every generated texture and vox model comes from a graph
- choices are nodes: a dialogue offers its replies (accept or decline a quest) and follows the one chosen
- making things is quick: a window's textures or a new model appear at once, not over seconds
- a graph is made in code or in a file, both the same graph once made (decided 2026-12-29). Code where it makes many: variants, parts repeated by a
  rule, a shape worked out from others. A file where it's one thing of its own, better tuned by hand and looked at again and again. Both stay,
  each with samples to learn it from
- a picture that moves is one graph with flows (idle, walk): a flow says how many frames it has, how fast they go, and what moves in it. The parts
  are the same in each, no frame is drawn by hand
- it makes a group: a child for each flow, its frames that flow's children, a plain texture each, drawn and uploaded once. Those that look the same share
  one, and keep only which flow they're in and where. Showing a frame is picking its texture. Models that move are to get the same shape
- a body in a picture is points that go through key poses, and curves through them: limbs, a torso, sleeves. A joint gives its place at any moment
  of the flow, so what hangs from it (hair, a scarf, a coat's tail) is where it was a little before, later towards its end
- hair is a node that places locks round a head by its seed, each a curve

## The editor

- graphs are designed in the editor: placed, linked, their variables tuned, the result previewed as it changes
- the editor manages creation work: which graphs exist, what uses them, what each makes

What a node is: [nodes.md](nodes.md). How graphs run: [engine/graphs.md](../engine/graphs.md).
