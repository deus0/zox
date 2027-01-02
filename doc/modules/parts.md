# Parts

Parts owns body parts, gear, their attachment slots, body combination, and the shared Parts window. Gear and body are one module, one folder each of com, pre, ins, sys, eve and tst.
See [body_equips.md](../features/body_equips.md) for models, anchors, gear generation, and visual tests.

## Ownership

A part or gear item is the authoritative attachment definition:

- `BodyPart` or `EquipItem` says whether the item is a body part or gear. `BodyItem` was a duplicate UI filter and is gone;
  `BodyModel` remains on a model group, not an item.
- `SlotType`, `SlotAnchor`, and `PartOffset` describe how that item attaches. Offsets are in blueprint voxels (fun/gear.c), the same at any Character Res.
- `PartCoarser` is how many depths coarser than a body it's used at, 0 for a chest or clothes, 1 for a limb. Its depth is worked out from Character Res each time
  (`get_item_model_depth`), never kept.
- Item children tagged `PartSlot` define slots the item provides. Each has its accepted `PartDefinitionLink`, anchor,
  offset, body/gear slot tag, and optional `PartSide` (`part_side_left`, `part_side_right`, or `part_side_any`).
- A user item reaches its realm definition through Flecs `IsA`; model and attachment data are not copied into every user item.

A runtime slot instantiates its item-owned definition. `DataLink` points to its equipped item. The slot, not the shared
item definition, owns calculated `PartPosition`, `PartSize`, and `PartIndex`: these are per-character results of body
combination. Do not copy a parent bone's position onto a slot or mesh merely to avoid traversal.

## Dynamic bodies

Attaching or reattaching a part instantiates the child slot definitions supplied by its item. Removing the part removes
that child slot subtree. A removed bicep therefore removes the forearm/hand attachment path and prevents a forearm being
placed there; reattaching it recreates those sockets from the definition, never by reusing deleted entity IDs.
Slots are not a fixed humanoid list: hips can provide a tail slot, a quadruped can provide four leg branches, and future
parts can define other combinations. The initial character builder owns the initial tree; item observers handle later
changes. Attachment identity is type, side and anchor, with matching children reused. Slots link their icons through
many-target `ElementLinks`, so several UIs can represent one part and Flecs removes those links on destruction.

Side-specific definitions instantiate only on a matching limb. This preserves left/right slot types and signed offsets
without requiring separate models. Empty gear slots retain their definition and friendly tooltip after an item is removed.

A hand's `HeldSlot` tagged `SlotOnBack` is its hand's child, but its item is placed by the chest and moves with its bone
(combine.c, bones.c); each more on the back goes over the last (`body_build` back). `SlotDrawn` takes it off the body.

## A body grown whole

A kind can have a body of its own in place of its realm's parts: one model graph grows all of it, and it's cut at its joints into part items (`spawn_body_set`, ins/body_set.c;
the cut is [models'](models.md)). The kind links it (`BodySetLink`), and `character_body_spawn_system` builds its characters from it (`body_set_attach`): each item's slot
definitions say what goes on it, so another anatomy is another list of parts. From there it's a body as any other: its slots, combine, bones, Parts window and despawn.

- Its parts attach by `body_anchor_cut`: as far from their parent as they were on that body (`body_cut_place`), and turn at its own joints, in place of typed offsets and box pivots
- Left and right are items of their own
- As fine as a realm's parts: grown at `body_whole_depth()`, two depths past Character Res (6 at 4, 9 at 7). Parts are placed in `ushort3`, a
  body at 9 is over the 255 a byte holds. Its parts' models are one or two depths less, whichever each fits in: one that is too big for its own says so in the log
- A person is a graph file and a name: a game grows its bodies with its realm's parts (zoxel's `spawn_people_bodies`) and makes a kind for each `BodySet` by its name
- It has no gear slots yet, so the game doesn't dress it

## Builds

A body's `BodyBuild` (muscle x, fat y, hunch z, 0 to 1) comes from its character's genes ([genetics.md](genetics.md)), as do its height
(`HeightFloat`), its arms (`ArmReach`, times their own length; a wearer's `ArmLength` in metres goes over it) and its skin (`SkinShade`). None of
these needs a model of its own: they're applied as its parts are combined, so any body can have them. Without genes it's an average body.
A realm's chest, hips and limbs have one model per build
in their model group (`part_builds_spawn`, fun/build.c; the game's 6: average first, lean, muscular, fat, both, hunched): one
graph per part, its lobes create shape nodes placed and sized by graph variables (`at0`, `lobe0` on), each model's run
setting its own from the part's shape (`limb_lobes`, `hips_lobes`, `chest_lobes`, with the part's weight: how much muscle
and fat show on it). A part's blueprint is `body_build_reach` (1.4) times its average width; its lobes start at 0 across,
so its bounds are its voxels'. The group holds its first model's build. `body_combine_system` places each part's model
nearest the body's build (`part_build_model`) and waits for all of a part's builds to generate. A shirt has a model
a build too (`gear_builds_spawn`: a blueprint each, fitted to its build alone by `chest_fit_boxes`), the body wearing
its build's at its own size (`combine_fitted`); one fitted round every build was the fattest's on a lean body, its
sides out by the hanging arms, their bones moving the torso. Clothes without builds are stretched across with the
part they cover: its vox's width and depth over its group's first's (chunks3's `combine_over_size`). Heights don't
change. The combine (chunks3's `combine_vox_system`) unpacks each part once (`octree_fill_grid`), places
into a grid and builds the body's voxels and bones once (`octree_from_grid`). Clothes voxels take their bones by
growing the body's parts through the cloth and its hollow inside the clothes' `MaskOctree`, a cellular automaton a layer
at a time, only the unset read each layer (doc/features/skeletons.md): so a garment's bones follow its mask's shape. At Block
Res 4 cloth is a voxel thick, a side and a sleeve can be one wall: posed models (arms out) for those. Tests: `body_builds` (a limb's builds, clearly thinner to broader,
the nearest picked), `view_character villager
--builds` (a tool, [tools.md](../engine/tools.md): one across builds).

A person's head is a model of its own (`body_head_model`, ins/head.c), made with its head item and gone with it: its realm's head's graph, run with the
character's `Face` (eyes, nose, ears, eye colour) as the graph's variables. It takes a `SimulationLod`: 0 is its own, further off it keeps its realm's head, as one without
a `Face` does. Npcs all live at 0, so 0 is what's asked. A head of its own is placed by its realm's head's size, so hats and eyewear, cut for that, sit where they did, and
a nose and ears stand out past it. Test: `head_own`.

A hunch (its build's z) is a hump on its chest's model and its skeleton's `SpineStoop` ([bones.md](bones.md)). `SkinShade` is its parts' colours
times it, its gear's their own (chunks3's `CombineShade`). A kind's own look is data on it, kept by its npcs: its genes, and
`WearLinks` (the realm items it always wears or holds, `equip_worn_items` in sys/equip.c).
`LeansOnHeld` is a kind that leans on what its right hand's held slot has ([actions.md](actions.md)), `WalkStride` its steps' length,
of an ordinary one's. A hood (ins/hood.c) turns with the head inside the cowl of a `cloth_draped` shirt, which stands off the chest
so a head held up from a stoop bares no neck.
Clothes by marks in ins/clothes.c: `cloth_draped` is a cloth over one shoulder, its shorts a `Skirt` (both legs in one,
`combine_skirt`; where an arm hangs against it the cloth is laid further in, `combine_skirt_give`). One piece can cover a whole limb (trousers to the shoes): each of its voxels follows the part it's by, so it
bends at the knee. Where two parts would touch their cloth is left out, and the skin behind it takes the cloth's colour
(`combine_flesh_colour`, tst `combine_skirt`). Flesh that takes a cell from cloth takes it whole, so the cloth's cut there can't bare the
bone in it (tst `combine_beside`). Tests: `kind_wears`, `body_builds` (the hump), `town_elder` (all of it worn).

## Clothes that fit

A cloth whose graph has a **wear** node is made round the body that wears it (`src/models/wear`). Its model for one body's shape is a **fit**. The game's are
files, a cloth each ([below](#a-cloth-as-a-file)): everyone's shirts, vests and shorts, a merchant's coat, waistcoat and trousers, Eve's skirt and an elder's. The top of the elder's robe, shoes, gloves and plate
are on the old way above till their step of [the plan](../plans/clothes_fit.md).

- `spawn_realm_item_wear` (ins/realm_equip.c) makes the item. Its own model is the fit on the average body, for its icon and on the ground:
  `wear_average_system` lists the realm's own parts as they'd be placed. `WearModel` marks it. Fits are its siblings in its model group
- A fit keeps the parts it was made round (`CombineList`, `CombinePositions`, `CombineHeights`, `CombineSlots`..) and each voxel's part (`BoneNode`, its
  place in those lists + 1). A body has the same lists, `CombineSlots` being what each part is
- `wear_part` (fun/parts.c) is the one table from a slot to what cloth can be on: chest, hips, arm, leg. A new kind of body adds its slots there

Nodes:

- **wear**: how much of each it covers (`chest` from its bottom up, `hips`, `arms`, `legs` from their tops down), `loose` in blueprint voxels, `fall` from 0 (cut in
  to every curve) to 1 (one width down from what sticks out), `stiff` from 0 (linen) to 1 (felt), `flare` how much further out its hem is cut than it would hang (a `joined` one, under the hips), `folds` how far it stands out where it gathers, `shade` the colour under those,
  `joined` for one piece round both legs. `weave` is how it's woven (`twill`, `knit`, `rib`, else `plain`), its threads showing in `thread`'s colour. A second one goes over the first, and gives way to it where their parts aren't joined, so a coat's sleeves come after its body
- **part**: a box from and to a share of a part's own (0 its low side, 1 its high one, past either too) painted, or cut out with voxel 0. `taper` 1 is a v down to a point, -1 one
  up to it. `fill` puts cloth there too: a collar. Both arms are one box, so what's cut by the legs cuts a sleeve beside them: sleeves go after it
- **edge**: the last rows of the cloth on a part painted, or cut off: a hem, a cuff (each arm's at its own end), a waistband (`end=high`). With `hold` the wear node before it hung with
  that end tight on the body, so a wide sleeve gathers over its cuff. `stitch` is the colour of a row of stitches beside it
- **hang**: what's under the middle of the hips hangs loose, in `pieces` side by side round them (2 a coat's tails, 8 a skirt), each `bones` one under the other. The last of a graph

What hangs:

- `wear_hang` (sys/hang.c) gives each voxel its bone, as a part past those the cloth was made round, and keeps each one's box (`WearHangs`). The body has them as parts of its own
  (`body_hangs_add`, a `combine_hang` entry each) and a bone each (`spawn_hang_bones`), if that's no more than `zox_bones_max`. Else it moves with the hips
- It's a shell, closed all round, that goes past an arm beside it on its inside (`tube_arms`, tst `cloth_shell`). With no room between them the leg there takes its colour (`wear_hang_dye`). Pieces side by side are joined. Between what hangs and a leg there's a voxel of room: a cloth under it there gives way, and the leg behind takes its colour
- Near ones swing (`HangBone`, [bones.md](bones.md#tentacles)). Further off they're still on the hips, as the rest of a far body is on its poses

How a wear step hangs its cloth (sys/tube.c, sys/worker.c, on a worker):

1. A sheet of points goes round the trunk, and one round each limb it covers, a row every two blueprint voxels. It's as long round as the body in it and its looseness, by `fall` as long as the widest above
2. It falls for 30 steps (fun/drape.c): pulled down, its links kept their length, pushed out of the body. Its top is held. The same body gives the same cloth, there's no clock and nothing random in it
3. At a finer Character Res it's then made into a sheet of twice the points each way, from where it lies, and falls 12 steps more, twice at most. The coarse one hangs it, so a cloth hangs
   alike at any, the finer ones lay it on the body and fold what's too long
4. Folds stand out at the elbows, the knees, over the shoe and under the arms, a short slanting ridge each, two at a joint
5. What's inside the sheet is cloth, each voxel its nearest part's, and the points are gone. Two legs share the room between them evenly, a straight gap down it
6. Each voxel on its outside knows which thread round it it is, half a blueprint voxel wide and as many as meet all the way round. The weave and the stitches go by those, so they follow the cloth

A run of these nodes in a row is one step of the model's run, on one grid.

The rules it keeps:

- The cloth is filled to the skin, the skin under it takes its colour two voxels deep, cloth beside
  a part its own isn't joined to is left out. Beside its own cloth a voxel of no part is kept there, which only colours clothes under it

On a body:

1. `body_combine_system` lists its parts, then `body_fits_place` asks `wear_fit` for each cloth's fit: one with exactly the same parts at the same places
2. None yet: `WearFit` on the item's model says which body wants one, `wear_fit_spawn_system` spawns it (one an item a frame) and its graph runs. The body
   stays `BodyDirty` and wears what it did till they're all made
3. `combine_fit_place` (chunks3) places it as it is, no search for whose each voxel is

Skin the cloth could not tell was bare (by an arm, or where parts parted) takes its colour as the body is placed, by row (chunks3's `combine_skin_dye`).
What of a fit hangs out from under the edge of the one over it (each falls its own way) takes that one's colour, and what stands out past it is tucked in: shorts under a shirt (`combine_fit_over`, tst `combine_tuck`).
Long hair leaves room for cloth under it, so it lies over a shirt.
Another dye has the first's shape (`ShapeModelLink`): its fit takes the voxels and parts of the first's for that body, and runs only
the same graph's colours. Tests: `wear_fit`, `cloth_drape`, `wear_hang`, `combine_hang`. `view_character merchant --builds --joints` says
what shows through in any pose.

### A cloth as a file

A `.graph` file in the game's `res/graphs/clothes/`, no build needed ([the short form](../io/nodes.md#short-form)):

```
# a shirt: short sleeves, buttons down its front, a hem and cuffs
item shirt slot=shirt fill=cloth
tint cloth
tint fold brightness=0.75
colors trim color=leather
wear voxel=cloth shade=fold chest=1 hips=0.6 arms=0.45 loose=0.5 fall=0.3
part buttons voxel=trim of=chest from=0.48,0,0.5 to=0.52,0.95,2
part collar voxel=trim of=chest from=0.34,0.98,0.2 to=0.66,1.06,0.8 fill=1
edge hem voxel=trim of=hips
edge cuffs voxel=trim of=arms
```

- `slot` makes every realm an item of it, for anyone to wear. The one called as its slot (`shirt`, `shorts`) is what players start in. Without it, only code that asks for the file by its
  name makes one (`find_item_graph`, `spawn_realm_cloth`): a merchant's suit, one a dye
- `fill` and each `colors` line are picks of the realm's theme. Code can give its own by their labels: a realm's clothes get its colours for gear as `fill` and `trim`
- `x` is across, `y` up, `z` ahead, so a front is `z` from 0.5 to 2

## Character Res changed

Bodies there follow it (eve/character_res.c, sys/refine.c), as blocks do ([models.md](models.md#block-res-changed)):

1. `parts_character_res_changed` (eve/character_res.c) tags every part's and gear's models `RefinePart` and gives each body a `BodyAgain`, the frames it waits, so only a few
   are combined a frame
2. `part_refine_event` has the models (a finger's is a prefab, under its hand's item) made again at it by their graphs, on the same entities, all of a part's builds and a head of one's own too. A garment in
   another's shape takes it again (`ShapeModelLink`). A cloth made round bodies lists the average one again and its other fits go, made again as bodies ask (`wear_model_refine`).
3. A body grown whole is grown again and its parts cut from it once that is done (`CutModel`).
4. `body_again_system` sets `BodyDirty` once its parts are made. From there it's as when a hat is put on: the old mesh draws till the new one's ready, and bones keep
   their pose

A body changed to a Character Res is the one built at it. It's its character's height at any. Gear from a `.vox` file has no graph and keeps its voxels. Test: `body_character_res`.

## Parts UI

Body is the first tab and Gear the second. Body lists installed parts only: an empty body socket is not a phantom limb.
Gear retains empty equipment slots so users know where to place items. Empty slots use the shared data-icon tooltip path,
so mouse, touch, and navigator selection all show the same placement guidance. Removing a bicep and hand from the complete
17-part fixture leaves 14 installed parts, both while the window refreshes and after closing and reopening it.

Slot positions come from each slot's `PartPosition` / `PartSize`, with bones and slot ancestors as fallbacks. The layout
rotates those 3D centres by its view-angle argument (front view is 0), projects to x/y, scales uniformly and orders slots by
hierarchy depth. Overlapping slots move equally in opposite directions, then the whole layout is centred; no fixed body shape
or mirror constraint is used. Optional `PartSide` mirrors the icon's x scale to match the part model, without constraining its
position. Shared freeform scrolling provides horizontal and vertical overflow, with `ListMargins` retained at both extremes.
Body slots have depth-shaded parent/child lines between frame edges; Gear has none. `parts_tabs` and `body_views` capture the
complete humanoid's real positions and both tabs; `body_views` also drags the vertical handle to its bottom through the pointer.

## Focused tests

- `part_slot_definitions`: item-owned definitions, side filtering, inherited attachment data, accepted-part links,
  child-slot removal, and recreation on reattachment.
- `parts_slot_layout`: view-angle projection, symmetric collision relaxation, and non-overlapping placement.
- `parts_tabs`: one Parts taskbar registration, Body-first selection, 17 installed parts, overflow, two empty gear slots,
  the empty Hat tooltip, and 14 installed parts after removing a hand and bicep, both refreshed and reopened.
- `body_views`: the generated character's real Body/Gear data, feet, mirrored icons, no cooldown overlays, Body connectors,
  hidden-page line visibility, proportional scrollbar readiness and a real drag to the vertical scroll limit.
  `bsh/tools/body_parts.sh` saves the body/UI comparison.
- `slot_type_validation`: typed attachment validation after the Parts/Equipment module merge.
