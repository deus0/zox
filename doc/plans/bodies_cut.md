# Grown bodies cut into the game's parts

Agreed 2026-12-31, the simple way first. The new people ([character_art.md](../design/character_art.md)) go into the game as models for the parts it has. The part system
([parts.md](../modules/parts.md)) stays: slots, items, losing an arm, gear, combining.

## Today
- A realm makes 17 parts, a graph each, the trunk and limbs in up to 6 builds. `body_combine_system` puts them together by anchors and offsets
- A grown body is one model. Each voxel knows its bone (`BoneNode` to `ModelLimbs`), and a bone says what it is (`body_chest`) and on which side

## The cut
Each part is what a cut at the joints would leave of the whole body ([how](#a-part-from-the-wholes-graph)). Characters alike in their genes share them.

| grown bones | part |
|---|---|
| chest, upper half of the waist | chest |
| hips, lower half of the waist | hips |
| head, neck | head |
| shoulder, upper arm, forearm, hand, a side each | the same |
| thigh, shin, foot, a side each | thigh, calf, foot |

- Hair is a piece of its own on the head, so it can be another's or none
- A part's model is the box of its voxels. Its slot's offset is worked out from where it was cut, in place of the numbers typed in the game's `body_parts.c`
- Each side is cut for now. One and its mirror would halve them

## A part from the whole's graph
Agreed 2026-12-31. A body is grown once and its parts cut from it, as a part alone takes nearly as long as the whole. When only some of it changes, those parts are made alone by the same graph: the same voxels either way.

- The skeleton is laid out, a short list of where each joint is, then the bones, muscles and fat of that part and of the parts it joins, as muscles go over a joint. No voxels yet. Then the skin is made only where that part is
- The skin is made a small cube at a time (`skin_cube_draw`), each reading what's round it already. So an arm made alone should be, voxel for voxel, the arm of the whole, and flow on across the joint. That's the first test
- One graph a body, its inputs the genes. No graph per part to keep in step
- It's how a realm's parts are made now: an item, its model, a graph run with its own variables. So builds, Block Res, icons and drops work as they do
- Only what changed is made again: a gene for the hands makes hands. An arm that's off or another's is left alone
- Which voxel is whose, and the rings, are as below (`src/models/flesh/fun/part.c`): by joints, flat across
- The whole takes 1.2 s at depth 6, 3.4 s at 7 and 15.6 s at 8, a step a frame while a realm is made

**Stats.** A part is an item, so it has rpg stats of its own as today, on the item and not on its shape. Losing an arm loses them, another's arm brings its own. How a body's genes
set its parts' stats (more muscle, more strength) isn't decided.

## Shaped whole, and never fixed
Agreed 2026-12-31. Genes shape the whole body, not a part: longer legs, more muscle, wider hips are numbers in its graph ([genetics.md](genetics.md)), and everything over them follows
across the joints. No part has a shape of its own to keep in step.

1. Genes set the graph's inputs
2. Each part item whose shape they change runs the graph again for its part, off the frame
3. The parts are combined as today. Till that's done the old body is drawn

Any change goes through the same way, at any time:

- **Genes change** (an age, a spell, a mutation): its own parts are made again
- **A part comes off**: it stays an item with the shape it had. The body growing again doesn't bring it back
- **Another's part on**: it keeps its first owner's shape, and eases into the new ring. If the body then grows, the ring moves and the part follows
- **Another anatomy** (a tail, four arms): more bones in the graph make more joints, so more parts and more slots

Alike bodies share one growth, by their genes rounded. Someone near has their own, further off the nearest shared one, as decided in [genetics.md](genetics.md).

## What it keeps of the part system
Read again in [parts.md](../modules/parts.md) and [body_equips.md](../features/body_equips.md):

- An item owns how it attaches, a `PartSlot` definition owns the place it offers. So a ring is on both: the item's own end, and the socket of what it goes on. It's in place of
  the anchor and typed offset, for body parts only. Gear keeps its anchors
- Slots are no fixed list of a person's. The cut goes by joints, so a tail or four legs are cut the same way. The game says which slot each is for
- One item serves both sides. A grown arm isn't the same both ways, so the right one is the left's model mirrored as it's placed. The combine can't mirror yet
- The game's left arm is at the low x and its left leg at the high x. A bone's left is the high x for both, so a slot is picked by where the part is
- Offsets are in blueprint voxels to hold at any Block Res. A ring is kept the same way. Exact is only promised at the depth it was cut at
- The combine leaves a gap between parts that aren't joined (thigh and thigh, arm and side), so each closes as they move. Whole again means all but those
- Today's limbs are a depth coarser than the chest (`PartCoarser` 1). Cut ones are as fine as the body, 0
- An arm's length (`ArmReach`, `ArmLength`) stretches it down, its ring stays

## Putting one back
Today's parts are simple shapes that overlap, so any fits any. A grown arm's end is the exact shape of the shoulder it came off, and another's arm is thicker, thinner or
at another slant. So a cut keeps its **ring** on both sides: its middle, how wide and how deep it is.

- Attaching puts ring on ring, the middles together. That's the offset, no typed numbers. Turning a part so its bone lines up with the one it goes on comes later
- The same body's part has the same ring, so it goes back as it was, exactly
- Another's has its first rows scaled across to the ring it goes on, easing to its own size by about a quarter of its length. A big arm on a thin shoulder swells out of it, with no step
- The cut is flat across the joint, not along the ragged edge where two bones' voxels meet, or no ring would match another
- Both sides go a little past it, rounded, so a bent joint opens no gap. A missing part leaves that rounded end
- Skin keeps its own colour each side, so another's arm is seen to be another's

## Steps
1. A part from the whole's graph, and its rings. Tests: a small body's parts made one at a time, then combined, are the whole, voxel for voxel and bone for bone, but for the gaps the combine leaves. A thick body's arm on a thin one meets its
   shoulder with no step and no hole
2. Eve as one kind's body, walking (done, `/summon eve`: [parts.md](../modules/parts.md)). Then taking an arm off and putting it back
3. Slots: hat, face, held, back and armour sit right on the new shapes
4. Genes: they set the graph's inputs (its `muscle` and `fat` in place of the lobes), and a change makes its parts again while it's walked about. A test: legs made longer by a gene, an arm
   that was off stays off, another's arm stays on
5. Clothes: the ones with a wear node are made round whatever body wears them. The older ones (robe, shoes, gloves, plate) are cut for today's boxes
6. A face of one's own (`Face`) by the inputs the eyes, nose and ears files have. **Then Eve is shown in the town**
7. Adam, the same way
8. Bones lined up: a ring knows which way it faces, and another's part is turned to it

## To settle
- **Detail.** A body in the game is about 63 voxels tall. Eve is 7.2 heads tall, so her head is about 9 voxels there, 31 at depth 8 and 62 at depth 9, which her pictures are drawn at. Her body's
  shape should read at 63, her lids, lashes and locks can't. Ways: a finer body near the camera, a finer grid for the head alone, or a simpler painted face for that size
- **Fingers.** Today's hand is a palm and finger pieces, each with a bone, so it can grip. A grown hand is one bone. It needs finger bones, or keeps today's hands at first
- **Cost.** One takes 1.2 s to grow at depth 6, 3.4 s at 7 and 15.6 s at 8, times its builds. A realm waits for them
- **Size.** A combined body has to be under 256 voxels each way (`max_model_length`), which Eve is at depth 8 and not at 9
