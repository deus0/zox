# Clothes that fit the body that wears them

Agreed 2026-12-29, clothes that follow the body, on one condition: they don't tear or smear as it moves, which the trial's did. That's put right for the
body and today's clothes (Joints and layers), and the fit is held to the same check
([current.md](../todo/current.md) 0.3). Decided the same day: the shape is read from the body's own voxels,
clothes are fitted again when it changes, and it may grow towards a cloth simulation.

## Today
- A shirt is boxes worked out from the chest's numbers, a model for each of the 6 builds. A body between two wears the nearest
- With the merchants' suits a realm makes 58 clothes models for 22 items (counted in the code), worn or not. A new build adds a model to every shirt,
  a new dye 5. Suits come in 2 builds, so the belly of a merchant both muscular and fat
  comes through his waistcoat
- A body and its clothes are placed in one grid by `combine_vox_system`, on a worker. At that moment every voxel of the bare body and the part it
  belongs to is there, at full detail (about 31 by 63 by 20), read as an array. Nothing uses it to shape the cloth
- Cloth with no room (a sleeve by the ribs) is cut out after. Those are the gaps at armpits and elbows
- Anything put on or off (`BodyDirty`) places the whole body again and makes its bones and meshes again. A changed `BodyBuild` alone does nothing

## The way
Cloth is grown out from the body's voxels, as a node in the item's graph. The result, a **fit**, is a model kept with the item and shared by every body
of that shape.

A trial in the combine (thrown away) did this for five builds of merchant and villager. Skin showing where cloth should be, in voxels:

| | lean | muscular | average | fat | both |
|---|---|---|---|---|---|
| merchant, now / trial | 76 / 8 | 75 / 0 | 0 / 47 | 10 / 21 | 302 / 13 |
| villager, now / trial | 137 / 0 | 179 / 0 | 199 / 0 | 249 / 0 | 277 / 0 |

What the trial left: a thin arm lying against a coat, the 47 and 21 of the average and fat merchants (not traced yet, the suits of today are made for
those two), and legs that go through coat tails in a stride. Step 1 brings the first two to 0, step 4 is for the tails.

Not chosen: growing it inside each body's combine, with no model kept. It's less code, but every body pays for its cloth each time it's built, it can't
be seen or tuned as a graph, and alike bodies share nothing.

## What a cloth is
Its graph, tuned in the editor as any other. New nodes, beside today's colours, paint, stripes and box:
- **wear**: the parts it covers and how far down the last one (a short sleeve half the upper arm), how loose it is in voxels, how thick, and how
  straight it falls: tight follows every curve, loose drops straight from what sticks out, a belly or the shoulders
- **part**: where a part of this body is, its corner and size, for the nodes after it. A button line, a pocket or a neck is put by the chest, not at a number
- **edge**: paints or cuts along its ends: hem, cuff, collar
- **hang**: cloth past where the body holds it: from which edge, how long, behind or all round. A slit is a box cut out

## How a fit is made
1. `body_combine_system` (a worker) lists the body's parts as now. For a cloth it looks in the item's models for one made round the same parts at the same
   places. A fit keeps what it was made round in the lists a body has already (`CombineList`, `CombinePositions`, `CombineHeights`), so nothing new is stored
2. None there: the item is tagged, and a short system on the main thread spawns the model. One is made at a time for an item, so two alike bodies get one
3. Its graph runs as any model's. The wear and hang steps go to a worker and the run waits for them, as it does for wfc. The rest keeps the
   4 ms a frame graphs have
4. The body waits for it, as it waits for models now. One already standing keeps its old look till then
5. The combine places the fit as it is. Each of its voxels knows its body part already, so the search for that is gone

Another dye takes the voxels of the fit and its own colours, as suits do now. An item on its own (its icon, on the ground) is its fit on the average body.

## Joints and layers
Every joint of ten merchants and ten villagers (five builds, bare and dressed) put through all it can do, alone then together, 860 poses a body
(`view_character <kinds> --builds --bare --joints`). What tore and smeared, traced 2026-12-29 and put right in how a body is placed, so it holds for a fit too
([skeletons.md](../features/skeletons.md)):
- Loose bits at an elbow: where an arm and a hip touch, whichever was placed last lost its voxels. A thin or round body's forearm was slivers, bare too
- Cloth of a sleeve left on the trousers: a coat covers all that hangs from the chest, legs too, so a sleeve painted the thigh it hung into
- Skin drawn out from leg to leg, and at the shoulders: a part one voxel wide between two others, or a corner where three meet
- Skin through cloth in a bend: the hollow between them
- Trousers like one sheet: two legs of one colour a voxel apart. Each moves with its own bones, nothing to put right
- The foot through its shoe: only the trial's, its shoe left out the part search. A step 5 shoe moves with the ankle alone

No face is torn on any of the twenty now. Left for the fit, which knows the part each voxel was grown from:
- Skin at rest under the coat, beside the hips: 30 voxels on the lean merchant (5 before this), 22 on the muscular one as before. Not traced (step 1)
- Shorts a voxel off a waist show skin: 4 to 50 voxels at rest on each villager, more in a pose on the lean and fat (step 2)
- Cloth ends at a wrist or ankle move with the hand or foot when that's nearer (step 2, the edge node)
- An open coat's tails show their inside as a leg goes through (step 4)
- Placing a body takes up to twice as long as before, 20 ms against 10 on a lean merchant in the dev build. A fit is made once and shared, so it takes
  what it can of this with it (step 1)

- The cloth and the body in it are one solid shape, and every face of it that shows is cloth. With no room for cloth, the skin's own voxel takes
  its colour. So an armpit has no hole, whatever the body (the rule, step 1 holds it to 0)
- Each voxel moves with the part it was grown from, and parts that are joined blend as skin does. Elbows, knees, waist and neck stretch and stay closed
- An arm and the ribs, or two legs, keep a voxel between them, so they part cleanly. A skirt is closed there and moves with the hips
- A shirt overlaps the hips, trousers reach over the waist: no line of skin as the body leans
- Each slot is a voxel further out: shirt and trousers, then coat, then armour. A coat doesn't need to know which shirt is under it
- Plate keeps its hard shape, sized by the part node

## Loose cloth
A coat's tails, a skirt or a cape drop from the outline of what holds them and rest on what's under them. They move with the hips, or the chest for a cape.
Then each hanging piece gets a bone at its edge, pushed by the legs and lagging behind a turn. Later a row of such bones down it is the start of a cloth
simulation, with the same fit and the same graph. That isn't built here.

## When the body changes
A changed build, part or kind marks the body dirty, as gear does. A cloth whose parts are the same finds the fit it had, only the others are made. The body
itself is still placed as a whole. A fit nobody wears goes after a while.

## Cost
- Measured (dev build with this file optimised, ten bodies at once, a busy PC): a shirt or waistcoat 1.3 to 3 ms, trousers 1.9 to 3.3, a coat 3.7 to 8.
  Once for a shape and an item, on a worker
- Measured there too: the search for each cloth voxel's part, 2.2 to 5.3 ms for every body, goes. Placing a body, 3.5 to 6.4 ms, stays
- Estimated: 22 clothes models with a realm in place of 58, the rest as they're first worn. A town of alike bodies makes at most 6 fits an item
- Not measured: the Quest, and memory. Step 1 measures both

## What goes
The boxes of `spawn_blueprint_shirt` and `spawn_blueprint_shorts`, `gear_builds_spawn`, `chest_fit_boxes`, stretching (`combine_over_size`), the part search
(`combine_parts_resolve`), and the hollow's `MaskOctree`: about 600 lines. An item is on the old way till its step, and the last step removes it.

## Steps
Each lands alone, with its picture of the five builds and a bare test in the engine: a body of a few boxes, no realm.
1. The fit, the wear and part nodes (the viewer and its check are done, 2026-12-29). Coats, waistcoats and trousers of merchants. Test: no skin seen on a
   thin, a wide and a long body, arms down and against the side, and none of the faults above in any pose of `joint_poses`. Picture: merchants before and after
2. Shirts, vests and shorts, with the edge node: hems, cuffs, collars, buttons. Test: a hem and a cuff at the end of each body's own part
3. The body changes. Test: a wider chest makes a new shirt, keeps the trousers' fit, and wears the old till it's ready
4. The hang node: tails, the robe, skirts, then their bone. Test: it hangs clear of what's under it, and a leg forward pushes it
5. Shoes, gloves and plate by the part node. Test: a guard's plate over a shirt on each body
6. The old way removed, fits nobody wears dropped. Test: bodies alike share one, the last gone takes it along

## Seeing it
`view_character <kind> --builds --bare`: each body without its clothes above itself in them. With `--joints` each in every way it can move, in words
("fat merchant: left hip past 4 forward, at worst 126 back: 2 faces torn by city trousers") and a sheet of pictures. `--painted`: by the bones that move it.
In the editor, a cloth's graph previews on a chosen build.

## Decided
1. (2026-12-29) Clothes follow the body as in the trial's pictures, once they hold up in motion

Gone on with as proposed, till it's said otherwise:
2. Tails and skirts get their bone in this work (step 4): legs go through them without it
3. Plate keeps its hard shape, sized to the body
