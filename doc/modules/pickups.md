| `PickupDropper` | link: who dropped it by hand, on the pickup |
| `ActionDrop` | tag: the input action that drops, bound in `MapGameplay` (`ins/actions.c`) |
# Pickups

Dropped items in the world: how they come to be (a character's death, a broken or smashed block), how they move as a
body (pop out, fall, turn, settle by physics) and how they pass to whoever takes them. It uses physics, transforms,
colliders and the chunk/block data of what dropped.

A pickup prefab is a sphere collider whose `OverlapEvent` is `on_overlap_pickup` (`src/pickups/pre`): a `PickUpperer`
that overlaps one past its `PickupTime` is linked as its taker (`PickupTaker`), on a worker. At the merge `pickup_taker_event`
(`eve/taker.c`) starts the take — the pickup stops being a body (`pickup_body_stop`), lerps to the picker and `pickup_ending` adds it to their actionbar or inventory, then tags the picker `PickupTaken`.

One with an `ExperienceValue` is experience, not an item: `pickup_ending` gives it to its taker's level (`experience_add`).

A 2D one is the same prefab's twin (`prefab_pickup2`, both `spawn_prefab_pickup*` by `set_prefab_pickup`), spawned by
`spawn_pickup2` with a picture (a texture group, its flow played). It's no body: `pickup2_touch_system` finds who's within
their `SphereRadius` of it and the rest is shared.

## Dropping by hand

The drop action (`ActionDrop`, G or d-pad down) throws what the picked actionbar slot holds a little ahead of its
character, which is how players trade. Let go in a tap it drops one, held half a second the whole stack
(src/actions/sys/drop.c). `drop_slot_item(world, character, slot, count)` does the drop: the stack loses them as when used
up, so the slot, the held model and the label follow, and the game log says so. A skill, an empty slot and a body part
are left be, and what is worn is in no actionbar slot.

The pickup links who dropped it (`PickupDropper`). Anyone else can take it after `pickup_delay` (0.5 s), the dropper
only `pickup_dropper_delay` (3 s) after that, so it is not drawn straight back. A dropper that has gone changes nothing.

## Components
`PickupDropper` and `ActionDrop` are declared in `com/_.c`, the older ones in `src/pickups/_.c`.

| Name | What it holds |
|---|---|
| `Pickup` | tag: a dropped item in the world, on the pickup prefab |
| `PickUpperer` | tag: on whoever can take pickups |
| `PickupTaker` | link: who touched it first, on the pickup: it flies to them |
| `PickupTaken` | tag: an event, added to the taker when a pickup is taken, removed at the merge by `pickup_taken_event` |
| `PickupItemLink` | link: the item just taken, on its taker |
| `PickedUp` | state: the pickup's state, `pickup_state_none/trigger/pickup/end` (`dat/pickup_states.c`) |
| `PickupTime` | double: when it can be picked up from, 0 at once |

## Systems and events
Registered in `src/pickups/sys/_.c`.

| Name | File | What it does |
|---|---|---|
| `character_item_drop_system` | `sys/drops.c` | drops a character's items into the world as pickups; its body parts rarely (a roll), its gear and inventory always; and what its kind's loot group gives (`LootLink` on its prefab, [items.md](items.md#loot)) |
| `terrain_item_drop_system` | `sys/drops.c` | a voxel removed from a chunk drops its block item, or what a smashable block's loot group gives; flowing water's edits drop nothing |
| `pickup2_touch_system` | `sys/touch2.c` | a 2D pickup in a `PickUpperer`'s reach (`SphereRadius`) is taken, as `on_overlap_pickup` |
| `pickup_sound_system` | `sys/sounds.c` | on a taken pickup: a coin clinks by its metal (`ByteValue`), anything else plays "pickup2" |
| `pickup_taken_event` | `fun/collision.c` | an observer on `PickupTaken`: removes the tag at the merge |

## Functions others use
None in `fun/`. The way in is `ins/`: `spawn_item_world` and `spawn_item_world_from_meta` (`ins/pickup.c`) spawn a world item,
`give_or_drop_item` there gives a character an item or drops it at its feet when it has no room (a quest's reward, what's bought),
and `drop_slot_item` (`ins/drop.c`) drops by hand, used by src/actions.

## Tests
- `pickup_dropper` (`tst/dropper.c`, manual): another takes a dropped item as soon as anyone may, its dropper only after
  its longer wait, and a dropper gone holds nobody up
- `body_drops` (`tst/body_drops.c`): a dying character drops what it carries, a part of its body rarely, two more rarely, never all
  of it
- `loot_kill` (`tst/loot_kill.c`): a character killed drops its kind's loot group, a kind with none nothing
- `coin_drop` (`tst/drop.c`): a dropped coin is a body — it pops, falls turning, bounces, settles on the ground; picked
  up it lands in the inventory and clinks by its metal's pitch
- `pickup_count_timing` (`tst/timing.c`): the inventory quantity changes only after the world item reaches the player
- `pickup_delay` (`tst/timing.c`): a freshly spawned world item is not pickable until its `PickupTime` passes
- `pickup_two_pickers` (`tst/two_pickers.c`): two touch a pickup in the same frame, one is given it, in 3D and 2D
- `pickup_taken` (`tst/pickup_taken.c`): a taken pickup tells its taker — one `PickupTaken` edge per pickup, the
  taker's `PickupItemLink` reads the item, the tag is removed at the merge so taking again fires again
- `dropped_vox_item` (`tst/vox_item.c`): a dropped vox item's mesh is its model's cloned (`MeshCloneLink`), the same
  path as an item in a hand, and it draws