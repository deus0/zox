# Character art

How a person is made: not sculpted by hand and not a model from a file, but grown by a graph, bones first, and measured till it's right. What we want them to look like is in
[art.md](art.md), this is how we get there. What sculptors, film tools and papers do is in [sculpting.md](../research/sculpting.md).
The tools and nodes named here come into the engine with the new bodies ([current.md](../todo/current.md), the art pass).

## The idea

A sculptor pushes clay till it looks right. We write down why it looks right: this bone is so long, this muscle runs from here to there, fat sits here. The body comes out of
those lines. It takes longer the first time, and then:

- **It can be changed after.** Longer legs or more muscle is a number, and everything over it follows. Genes are those numbers ([genetics.md](genetics.md))
- **It holds for others.** Muscle, fat and skin work alike on any skeleton: a man, a giant, a beast, something with four arms
- **What's inside is there.** A skeleton or a ghoul is the same body with layers gone ([undead.md](undead.md))
- **Any size of voxel.** The same graph is drawn small in the game and very fine for a picture

The first two people are Eve and Adam. They're the same layers with other numbers.

## The layers

Each is a small text file, a graph of a few lines to about a hundred, and can be looked at alone:

| | What its lines say |
|---|---|
| bones | how tall, how many heads, how wide the shoulders and hips, where the knee is |
| muscles | a strand from one bone to a place on another, thick in the middle, thin at its ends. Each belongs to a group |
| fat | pads over them, soft, some of them hanging |
| face | eyes in their sockets, nose, lips, ears |
| skin | one cover over all of it, tight or loose by place, and it sinks a little where two groups of muscle meet |
| strokes | a brush's line on the finished skin: a fold, a collarbone |
| hair | rows of locks from the scalp, from the nape up, each lying over the ones below |

Eve is a list of those files, and her bones are the shared ones with her own numbers:

```
model eve
graph file=eve_bones
graph file=muscles
graph file=fat
graph file=eyes
graph file=skin
```

Lengths are in heads, as artists count them, so a small person and a giant are drawn by the same lines. The lines themselves are in [models.md](../modules/models.md).

## The loop

1. **Silhouette.** Flat black, from four sides. If that's wrong nothing over it helps
2. **Grey clay.** One colour, soft light, no block steps, turning. Lumps, pinches and tubes show here. Colour hides them, so it waits
3. **Layers side by side.** Muscles, fat and skin in a row, the reference at the end, each row another angle. It shows which layer is wrong, so that one is fixed and not the one over it
4. **Measure** the spots that look off
5. **Change the deepest layer that's wrong,** and look at all of it again
6. When she's right: hair, clothes and their folds, then light and movement

## Measuring a shape

An eye says that something is off and seldom what. So a body is held against a reference, a 3D mesh whose shape we like, in the same light and at the same height:

- **Silhouette on silhouette,** first. Both flat, one colour where they agree and another where either sticks out, from every side. It says how much is the same, and how wide neck, waist, hips, thigh,
  knee, calf and ankle are on both, and how high. The widths from one side can agree while those from the next don't, so waist to hips is read from the front, the side and between
- **Laid over it,** both see through, with how wide and deep each is at every height. Good for the outline, blind to what's inside it
- **By spots.** A camera looks at one place, a hip or a cheek, and each point of the surface gets two answers: how far in front of the reference's it is, and whether it faces the same way.
  Two pictures (blue sticks out, orange falls short; red faces wrongly) and two scores in a hundred

- **By its edges.** Up the height, how far each edge is from the middle on both, in numbers (`view_body --only edges`). It's the one that says what to change

Facing matters more than it sounds. A seat with four fifths of its surface in place could still look wrong, because light shows which way a surface turns. The places where one form runs into the
next, seat into thigh or neck into shoulder, are where people see it first.

A reference is only compared with. Its broad shapes are learnt from, none of it is copied, and it's never in the game or its repository.

### Edges that flow

A clean body has few, long curves: hip to knee, knee to heel, neck to shoulder. One that's nearly right and still looks lumpy has curves that turn too soon, and a score of the whole hides it. Read the
edges down a column instead:

| What the numbers do | What it is |
|---|---|
| + then - along one edge | a curve that turns too soon: a form ends at once where it should taper |
| + on one side and - on the other, all along | a bone in the wrong place, no muscle will mend it |
| the same width, but higher or lower | a form that sits at the wrong height, its size is right |
| - on both sides | too thin there |

Then find what makes that edge: take out one line of a graph at a time and read it again. Mostly a single line moves it and the rest do nothing, so there's no need to guess. Two from Eve:

- The gap between her legs closed too low. Of twelve things one closed it, a thin layer of fat all round each thigh. It lies on the outside now
- Her thigh went straight down and then in at once over the knee. Of thirteen muscles one made that edge, and its widths fell from 0.118 to 0.027 over its last half. Ending at 0.066 it runs into the
  knee, within a voxel of the reference from hip to calf

Smoothing the skin a lot isn't a way there. It takes the bumps and the form with them, and she got thinner and worse with each step of it. A little of it once the forms are right does help, see below.

### A calm surface

How near a body is to a reference and how clean it is are two questions. The second is asked of any body (`view_body --only quality`), and a good sculpt says what the answer should be: how far each place turns
away from what's on both sides of it, and how far the outlines bend in all. A plain round limb is 0.

- The reference looked cleaner than Eve long after she was near it. The picture showed why: thin lines down her thighs and calves, where one muscle meets the next, and one across the knee
- Look at the finer grain (`--depth 9`). A coarse one hides seams that a light finds later
- Smoothing wide takes seams away and wears the body thin with them: her outline fell from 93 to 79 in a hundred the same. Smoothing that gives back the volume it takes (`keep=1` on the skin) leaves only the
  seams gone: with `soft` at 0.25 her outline stayed, and she came nearer to the reference too
- The lines that were left were ridges of muscle, which the skin was never let under. Free to settle over them too, her surface came close to the reference's: 27 in a hundred lumps at depth 9 where it was 30, the reference has 22
- A valley that's part of the form (down a chest, a seat) and small forms (a foot) are as narrow as a seam, so they're told to settle less. So is a wrist: the numbers leave arms out and said all was well, the picture showed hands with no wrists. Always look at the whole figure
- Do it last. On forms that are wrong it only hides them

### Eyes

An eye that's only painted on looks flat from three quarters and from the side. An anime eye needs a little anatomy, four things, and they have to read with no paint on them:

- **The socket** is cut into the head, wider than the eye and open at the bottom, where it runs into the cheek with no rim
- **The eye is a piece of its own, set back in there and nearly flat.** Anime eyes are too tall and wide for a ball: a round one big enough bulges out of the face. Models either use a flat or slightly hollow
  piece, or have no eyeball at all and paint the white on the back of the socket. It has to be smaller than its socket, one that's wider comes out at the side of the face
- **The upper lid is a ledge** out over the eye, highest over the iris and running past the outer corner. The shadow under it does more for the eye than any colour
- **The lashes** are the ledge's edge, one thick dark arch and a flick at its outer end. The lower lid is a short soft line

Then the paint: the white, darker under the lid, an iris with a dark rim, dark above and light below, a pupil and one light. White shows below the iris as well, or it looks like it drips.

A slightly hollow eye has a use of its own: from the side the iris stays in sight, and it seems to look at whoever looks at it. Many models get the same with a second shell turned inside out, which voxels have no need of.

- Look at the form alone first, all its `mark` lines taken out. No eyes there means no eyes later
- In a graph: `strand hole=1` the socket, a `strand` with `flat=0.3` the eye, a `strand` with a `bow` forward the lid, then the marks. A mark goes round under a ledge too
- Read on it: [flat and solid eyes](https://cgpaws.substack.com/p/customizing-3d-eyes-for-vrm), [eyes from the side](https://80.lv/articles/here-s-how-you-make-3d-characters-eyes-look-prettier-from-the-sides),
  [the inside out shell](https://80.lv/articles/tutorial-achieve-3d-anime-eye-effect-from-side-view)

### Nudging

Once the forms are there a small program helps with the numbers. It moves each a little, sees what that does to the surface, and works out which few to change, and by how much, to come closer. It's how bodies are
fitted to 3D scans too.

It can't invent a shape. Where a muscle is missing it bends its neighbours to cover for it, the score goes up and the body looks worse. Shape first, by hand and by anatomy, then nudge.

## What we learnt

- **The picture decides, the score helps.** A seat scored 82 in a hundred and was plainly the wrong shape, and a form can score badly and look right, or better than the reference. So look first, side by side,
  and ask what simple shape it is. Numbers say where to look and whether something moved
- **The skin isn't where the shape is.** A skin that smooths everything hides mistakes and wipes out what muscle and fat built up. Once those two are right it only has to wrap them
- **If muscles look wrong, look at the bones.** A muscle can't sit right on a bone in the wrong place
- **Round forms are mostly fat.** A seat's round shape is its pads and the fold under them, not the muscle's outline
- **Fat is of two kinds.** What clings follows the muscle under it, what hangs has the shape gravity gives it. A hanging form drawn as a dome looks like a ball stuck on
- **Forms need an end.** Full muscles with valleys between them read as a body. Even ones that melt together read as a tube
- **A muscle's last width is the curve.** What a strand is at its thin end decides if it runs into the next form or stops above it
- **When both scores stand still, change the measure.** Eight tries at sizes gave nothing, the edges gave the next five points
- **One part is never right alone.** A fixed hip looks off until the thigh and waist by it are fixed too
- **Turn it.** The front is the easiest side, most mistakes are at the side, at the back or three quarters round
- **Anime isn't loose anatomy.** It has fewer forms, and they have to be in the right place all the more

## Tools

All but the last are one tool, `view_model` ([tools.md](../engine/tools.md)), which draws with no window and works on a block, an item or a creature as well:

| | |
|---|---|
| silhouette, grey, smooth, groups | the looks to judge by: black, one colour, no steps, each muscle group in a colour of its own |
| sheet | many angles or values in one picture |
| silhouette with over | two silhouettes on each other, scored and measured |
| `view_body` | the one to run after each change: the layers beside the mesh, the outline, the edges, the score, and how clean its form is |
| over, spot | held against a mesh, whole or a place at a time |
| layers | one film: bones, then muscle, fat and skin grow over each other as she turns |
| post | a slow turn and large stills, to show |
| `nodegraph` | the graph itself, its nodes and pins |

## How fine

One step finer is half the size of a voxel. A person at Block Res 4 is 128 voxels tall, 256 at 5 and 512 at 6. 512 is what the muscles and the turning pictures are made and judged at, and the shape has
to hold at 128 too, where it's mostly seen.

## Next

- a stroke that builds up as clay does, filling to a level along a muscle
- a body begun from a sketch: its outline gives the first numbers, the forms inside stay work by hand
- other people from the same layers, short, tall, broad and heavy, to see that the shapes hold
- clothes that hang on it by its own surface, and hair that moves
- the whole body cut into parts for the game, where an arm is an item that can come off, with its layers seen where it's cut

What's left to do is in [current.md](../todo/current.md) and [next.md](../todo/next.md).
