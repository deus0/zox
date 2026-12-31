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

Facing matters more than it sounds. A seat with four fifths of its surface in place could still look wrong, because light shows which way a surface turns. The places where one form runs into the
next, seat into thigh or neck into shoulder, are where people see it first.

A reference is only compared with. Its broad shapes are learnt from, none of it is copied, and it's never in the game or its repository.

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
