# Parts

Parts owns body parts, gear, their attachment slots, body combination, and the shared Parts window. Gear and body are one module, one folder each of com, pre, ins, sys, eve and tst.
See [body_equips.md](../features/body_equips.md) for models, anchors, gear generation, and visual tests.

## Ownership

A part or gear item is the authoritative attachment definition:

- `BodyPart` or `EquipItem` says whether the item is a body part or gear. `BodyItem` was a duplicate UI filter and is gone;
  `BodyModel` remains on a model group, not an item.
- `SlotType`, `SlotAnchor`, and `PartOffset` describe how that item attaches. Offsets are in blueprint voxels (fun/gear.c), the same at any Block Res.
- `PartCoarser` is how many depths coarser than a body it's used at, 0 for a chest or clothes, 1 for a limb. Its depth is worked out from Block Res each time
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
`combine_skirt`; where an arm hangs against it the cloth is laid further in, `combine_skirt_give`). `cloth_vee` is a waistcoat's, a shirt and cravat (the garment's third
colour) in its neck; a shirt's blueprint given `tails` is a coat, for the armour slot over it: open in front, lapels, tails, its
sleeves to the wrist. One piece can cover a whole limb (trousers to the shoes): each of its voxels follows the part it's by, so it
bends at the knee. Where two parts would touch their cloth is left out, and the skin behind it takes the cloth's colour
(`combine_flesh_colour`, tst `combine_skirt`). Flesh that takes a cell from cloth takes it whole, so the cloth's cut there can't bare the
bone in it (tst `combine_beside`). Tests: `kind_wears`, `body_builds` (the hump), `town_elder` (all of it worn).

## Block Res changed

Bodies there follow it (eve/block_res.c, sys/refine.c), as blocks do ([models.md](models.md#block-res-changed)):

1. `parts_block_res_changed` (eve/block_res.c) tags every part's and gear's models `RefinePart` and gives each body a `BodyAgain`, the frames it waits, so only a few
   are combined a frame
2. `part_refine_event` has the models (a finger's is a prefab, under its hand's item) made again at it by their graphs, on the same entities, all of a part's builds and a head of one's own too. A garment in
   another's shape takes it again (`ShapeModelLink`).
3. `body_again_system` sets `BodyDirty` once its parts are made. From there it's as when a hat is put on: the old mesh draws till the new one's ready, and bones keep
   their pose

A body changed to a Block Res is the one built at it. It's its character's height at any. Gear from a `.vox` file has no graph and keeps its voxels. Test: `body_block_res`.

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
