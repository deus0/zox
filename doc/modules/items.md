# Items

What an item entity is: its tag, its stack count, where a block item's place is planned. The module also holds the
item graph's nodes and a slot manager function others call when an item is given. It brings in items_ui, consumables and loot.

| Where | What |
|---|---|
| `src/items/com/` | the tags: `Item`, `ItemBlock`, `GenerateBlockItems` (a realm's blocks' items to make: its work), `ItemVox`, `ItemConsumable`, `Coin`, `Sword`, the graph nodes (`ItemSpawnVoxNode`, `ItemBakeNode`, `ItemSpawnNode`), `QuantityDirty`, `ItemLink` and `WieldSkill` links |
| `src/items/sys/` | block placement planning, a sword's swing, zero-quantity items going, the dirty tag coming off |
| `src/items/eve/` | a place swing's hit placing the block, a changed quantity telling the journal |
| `src/items/fun/` | stack counts and splitting, a user's item count and taking, multi-block placement, a slot manager |
| `src/items/tst/` | its tests, see below |

## Components
| Name | What it holds |
|---|---|
| `Item` | a tag: the entity is an item |
| `ItemBlock` | a tag: an item that places a block, linked by `BlockLink` |
| `GenerateBlockItems` | a tag: a realm's work of making its blocks' items |
| `ItemVox` | a tag: an item with a vox model |
| `ItemConsumable` | a tag: an item that is consumed |
| `Coin` | a tag: money, its value level a `ByteValue` (ins/coin.c) |
| `Sword` | a tag: a held blade of a metal, swung when used (sys/swing.c) |
| `ItemSpawnVoxNode`, `ItemBakeNode`, `ItemSpawnNode` | a consumable graph's nodes: pins as inputs and outputs (consumables/ins/graph.c) |
| `ItemOffset` | int3: where the item sits in its blueprint's voxels, held or worn |
| `ItemHeldSize` | float: held this wide, metres, whatever its model's voxels (a zoxball) |
| `Quantity` | byte: the stack count, saved in its owner's journal |
| `GivenFirst` | a tag on a slot manager: items given go in it before the inventory |
| `QuantityDirty` | a tag: the count changed in place, its journal hears of it |
| `ItemPlaceAim` | `BlockPlace`: terrain, realm, base cell, size, value, direction, data; planned at a block item's swing's start |
| `ItemLink`, `WieldSkill` | links: a new element linked to all uis; a weapon's skill, equipped in a hand's held slot |

## Loot

[src/items/loot](../../src/items/loot): what a chest, a character killed or a block smashed gives. Everything is an entity,
and a game spawns its own: the engine has no group. With none, a chest is empty and a kill drops only what it carried.

| Entity | Components |
|---|---|
| loot group (`spawn_loot_group`), its realm's child | `LootGroup`, its loots its ordered children; `LootOne` gives one of them, their chances its shares |
| loot (`spawn_loot`), its group's child | `ItemLink` (a realm's item), `SpawnChance` (in a hundred), `Quantity` (1 up to it) |
| loot of a group (`spawn_loot_of`), its group's child | `LootLink` (another group, rolled in its place), `SpawnChance` |

- `LootLink` is also on whatever gives loot: a dungeon, a chest, a character's kind, a block that smashes.
- `loot_roll(world, group, seed)` returns the items and how many of each. It makes nothing, its caller does, and disposes it.
- The same seed gives the same loot. Each loot rolls from the seed and its place in its group, so one added at the end changes
  none before it.
- A group that's in itself stops 8 deep, with an error.
- `GenerateLoot` is a realm's work of making its groups, for the game's own step.

## Worth

`item_worth(world, item)` ([fun/worth.c](../../src/items/fun/worth.c)) is what one of a realm's items is worth, in its basest coins. It's worked
out from the item each time, nothing keeps it.

- A base for its kind (the ground's blocks, blocks somebody made, what's worn or held), and more for what it does: what it restores,
  its skill's or its block's damage, the stats it adds.
- All of it doubled for each rarity up of what it's made of: its own rarity tag, or its block's. A game tags what it makes of a metal or a dye.
- A coin is worth its level's, ten of the one under it.
- What somebody would give for it is their own factor on top.

## Systems and events
| Name | File | What it does |
|---|---|---|
| `item_activate_system` | sys/activate.c | a block item used (Activate, its press), on the workers in `zoxp_contacts`, its user's view settled: asks for its swing (`ItemSwingAsked`) and plans its block's place (aimed cell, turned to where its user looks, a clinging one to the side aimed at) into `ItemPlaceAim` |
| `item_swing_system` | sys/swing.c | a `Sword` used: asks for its user's swing (its animation, no hit of its own yet) |
| `item_swing_asked_event` | eve/swing.c | `ItemSwingAsked`, at the merge: the user's skeleton swings, a block item's to what its ray hits |
| `quantity_zero_system` | eve/quantity_zero.c | an item with no quantity goes, unless the current swing is still using it |
| `quantity_dirty_system` | sys/state.c | takes `QuantityDirty` off |
| `item_quantity_saved_event` | eve/_.c | on a quantity's add: marks it modified so its journal hears (saves) |
| `on_place_hit` | eve/place.c | a place swing's hit mark: its block item places where its user aims now |

## Functions others use
| Name | Used by |
|---|---|
| `give_item` (fun/slot_manager.c): the one way to give an item, the `GivenFirst` slots (an actionbar) then the inventory | src/actions/eve/give.c, src/pickups/fun/collision.c, src/quests/fun/reward.c |
| `add_item_to_slot_manager` (fun/slot_manager.c): into these slots only | tests (src/quests, src/controllers, zoxel) |
| `count_user_items`, `take_user_items` (fun/_.c) | src/quests (eve/collect.c, fun/reward.c, tst/collect.c, tst/reward_drop.c) |
| `item_use_count`, `item_use_one` (consumables/sys/consume.c): so many of a stack used up, its slot and label told | src/pickups/ins/drop.c, src/pals |
| `block_toggle` (fun/multi_block.c) | src/vodes/activations/sys/activate.c, src/vodes/chests/fun/open.c, src/vodes/doors/fun/_.c |
| `multi_block_removed` (fun/multi_block.c) | src/pickups/sys/drops.c |
| `multi_block_fits` (fun/multi_block.c) | src/items/sys/activate.c |
| `get_item_quantity` (fun/_.c) | src/controllers/tst/split.c |

## Tests
| Name | What it checks |
|---|---|
| `all_items`, `item_names` (tst/all_given.c) | the All Items cheat gives every realm item a slot; each held item is named as its realm item, not its entity's name with its id |
| `items_given_together` (tst/given_together.c) | items given in one frame all go in: a stack counted up, a slot each, refused when they're full |
| `give_item` (tst/give_item.c) | an item given goes on the actionbar first, stacks there, then in the inventory, refused when both are full |
| `bite_hitch` (tst/bite_hitch.c) | a long frame doesn't skip a swing's marks: each fires once, in order |
| `block_data_queue` (tst/block_data_queue.c) | a voxel's block data goes in with it, is saved and read back, and is gone when air is queued there |
| `drink_sips` (tst/drink_sips.c) | a potion drunk a sip at a time: each sip restores its share, the last mark restores nothing |
| `furniture_place` (tst/furniture.c) | a bed and a door placed are bigger than a block, their meshes sitting on the block's bottom |
| `furniture_fillers` (tst/furniture_fillers.c) | a bed or door fills its box with a filler block; breaking either takes its base too |
| `ground_removed` (tst/ground_removed.c) | grass and a flower go, and drop their items, when the block under them does; a solid block on ground stays |
| `held_grip` (tst/held_grip.c) | a held item's size and grip: its voxels line up with the hand's, its grip's middle on the hand |
| `icon_tooltip` (tst/icon_tooltip.c) | an item icon's tooltip says how many of a stack, or the slot a piece of gear goes in |
| `item_graph` (tst/item_graph.c) | a cookie by the consumable item graph is the same as by the old route: same voxels, same baked texture |
| `item_sizes` (tst/item_sizes.c) | vox items held or dropped are as big as each other: model extent matches mesh extent |
| `item_names_case` (tst/names.c) | names lowercase in data, found in any case, shown capitalised |
| `quantity_zero_swing` (tst/quantity_zero.c) | the last held item survives its current swing, then goes; an unused zero stack goes at once |
| `vode_links_unload` (tst/vode_links.c) | a wide and a tall block vox across chunk edges unloaded and reloaded, their parts still found, no dangling links |
| `vode_links_stream` (tst/vode_links_stream.c) | the same across chunk edges in streamed land, the streamer leaves and comes back |
| `loot_roll` (loot/tst/roll.c) | a group's chances and quantities, one of many, the same seed the same loot with one added at the end |
| `item_worth` (tst/worth.c) | rarer is worth more, its own or its block's, so is what heals, harms or adds to stats, a coin its level's |
| `loot_nested` (loot/tst/roll.c) | a group in a group gives its loot, one in itself ends |
| `perf_vode_edits`, `vode_edits_stress` (tst/vode_edits_perf.c) | many block voxes placed and removed, their phases timed over rounds |
