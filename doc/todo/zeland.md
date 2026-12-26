# Zeland
Zeland ([its design](../design/zeland.md)): a small young game, smooth land to wander in third person. Room to try things.
Its reference is Lil Gator Game: few restrictions on how you move, many toys to play with.

**Contents:** [The base](#the-base) · [Add-ons](#add-ons) · [The land](#the-land) · [Decided](#decided) · [Reference](#reference)

## The base
Walking, running, turning, jumping and the camera, right before anything's put on top.
- its character is a placeholder: capsules on a skeleton (`spawn_capsule_body`, src/bones/ins/capsule_body.c), so it steps, balances,
  braces and uses its hands as any body does ([bones.md](../modules/bones.md)). Its shape is one table to change
- the action button (left click, RT, the touch attack button) picks up the rock ahead, or puts down what it holds
- a head that lags behind the body, and a body that leans into sharp turns (a skeleton's lean is there already)
- the feel is judged by eye: `--record` makes a video of any test that draws ([tests.md](../engine/tests.md)); numbers by tst
  `move_feel_turn`

## Add-ons
Each its own state over the base movement, which stays as it is without them.
- **Climbing**: any steep land, walked up as walking is, hands and feet on it. The hands' wall probe (`SurfaceProbe`) answers on
  smooth land already
- **Gliding**: jumping again in the air opens it; slow to fall, turned by the stick, let go to drop
- **Sliding**: down a slope on something (a shield, a crate lid): the slope's pull, little grip, steered by leaning
- **Stamina**, if climbing and gliding need a limit: full again the moment it lands
- **Ragdoll** for fun, on a button: bodies go limp already (`Limp`)
- **Mesh colliders**: a rock collides as a box round it now, so it rests on its box's corners and not its own faces. A convex hull
  of its mesh would do for rocks ([colliders](../modules/colliders.md))
- **More to do with rocks**: throwing, stacking, rolling downhill

- **Land in chunks**: the smooth terrain is one mesh and one grid of heights. In chunks, as voxel land is, bodies would be kept by the chunk
  they're in, so each looks for neighbours in its own and those beside it, not among all of the island's (`loose_near_system` asks
  everyone now); far chunks could rest and draw simpler, and the island grow
  back from 256m to 512 (a quarter of the land since 2026-12-27, so it can be full of trees and rocks)

## The land
What's on the island to see, after A Short Hike's: flat colours in big pixels, olive and yellow greens against orange paths and teal
water, shadows warm and never black. Colour Grading and Pixelation are on ([rendering.md](../modules/rendering.md#colour-grading)).
- **Trees**: they stand but aren't solid, bodies walk through them: a trunk to bump into, brace on and climb
- **The sea from afar** is covered in outlines (stripes in big pixels, all dark without): flat water seen at a low angle isn't an edge
- **Bushes, flowers and tufts of grass**: small bright spots (yellow, white) to break up the green
- **Ground colours**: patches of light and dark grass, bare rock where it's steep, sand by the sea
- **Paths**: trodden orange earth that leads the eye from the start to the peak
- **Rivers, a lake and a waterfall**: teal, a pale line where water meets land, white foam where it falls
- **Bridges**: planks over the rivers, on the paths
- **Cliffs and big boulders**: pale pinkish rock with drawn cracks, to climb and glide from
- **Trails in the air**: thin white lines behind a glide, and leaves or birds that show the wind
- **Places to find**: a camp, a hut, a lookout, a few others to talk to
- **Weather and time of day**: each its own grade on the camera, eased from one to the next

## Decided
- its character is chibi, between Lil Gator Game, A Short Hike and Animal Crossing: a sphere head, a capsule body, capsule arms and
  legs, on the same skeleton as zoxel's (decided 2026-12-26)
- the action button picks up what's ahead and puts it down; few actions, little game code (decided 2026-12-26)

## Reference
What its makers said:
- few restrictions on movement, many toys; stamina refills as you land; walking and climbing are blended as one; the head lags
  and the body leans by code over the walk; a big head and arms make small moves read; anything that wobbles is a chain of
  bones each with its own physics ([Game Developer](https://gamedeveloper.com/design/the-exaggerated-animations-and-tottering-wobble-bones-of-lil-gator-game))
- Breath of the Wild inspired the play, A Short Hike the style ([Fanatical](https://www.fanatical.com/en/blog/fanatical-interview-with-megawobble))
- nothing found on its camera, or how its climbing, gliding and sliding are tuned
