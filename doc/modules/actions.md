| `DropPressed` | a double, on a player's drop action: when it was pressed, till it is let go or held |
# Actions

An action is a skill a character uses, picked from its action bar. The module keeps the character in step with its active
action: the bar's slot points at it, the hand draws the action's weapon, the character's reach follows it, a block item
gets its placement preview, and `/give` gives a realm's skill or item to a character.

## Components
| Component | What it holds |
|---|---|
| `Action` | a tag, marks an action |
| `ActiveAction` | an entity, the character's current action |
| `ActiveActionDirty` | a state, the active action changed: the hand and the reach update on it |
| `ActionIndex` | a byte, the action's slot in the action bar |
| `HeldAction` | a tag, marks the mesh of an item held in the hand |
| `CarryLink` | a link from a character to what it carries that isn't its own, a shop's ware ([vodes.md](vodes.md#wares)): held over what's picked on its bar, `ActiveAction` 0 meanwhile. A slot picked lets go of it |

## Systems and events
| System or event | File | What it does |
|---|---|---|
| `active_action_system` | `sys/select.c` | maps `ActionIndex` to the actionbar slot's `DataLink` and sets `ActiveAction`, clears it when it dies |
| `drop_pressed_event` | `eve/drop.c` | a player's drop action pressed: keeps when (`DropPressed`) |
| `player_drop_system` | `sys/drop.c` | the drop let go in a tap drops one of the picked slot, held 0.5 s the whole stack (`drop_slot_item`, [pickups.md](pickups.md#dropping-by-hand)) |
| `action_activate_system` | `sys/activate.c` | on the character's `TriggerActionA`, sets the active action's `ActivateBegin`, unless it is dead, the holder plays dead, a weapon it reaches for is not drawn, or it is already activating, warming up or cooling down |
| `active_action_hold_system` | `sys/hold.c` | on `ActiveActionDirty`, draws or puts back the action's weapon, raises the skeleton's shoulder, spawns the held item's mesh under the hand bone tagged `HeldAction`, its fingers closed round one with a grip (`ItemOffset`), hung to the ground if it's leaned on (`LeanStick`) |
| `active_action_restore_system` | `sys/hold.c` | re-triggers `ActiveActionDirty` when a character has an active action but its hand holds no `HeldAction` child (the body was rebuilt) |
| `character_actions_spawn_system` | `sys/character.c` | gives a new character the realm's starting skill in an empty actionbar slot; villagers and monsters get their realm's skill too |
| `active_action_range_system` | `sys/raycaster.c` | on `ActiveActionDirty`, copies the action's `RaycastRange` and `RaycastType` to the character, an empty hand using a range of 1.5 and type 0 |
| `placement_gizmo_system` | `sys/placement_gizmo.c` | sizes the placement gizmo to the block's box a block item would place, over the cell it fits, hidden elsewhere |
| `actionbar_wield_event` | `eve/wield.c` | a weapon given to an actionbar slot: equipped in an empty held slot it fits (the right hand's first), its skill takes the slot's place |
| `wield_mark_event` | `eve/wield.c` | an observer on `SwingMark` (a draw's mark): the picked weapon's held slot gains `SlotDrawn` and the one out loses it, then `ActiveActionDirty` |
| `give_app_event`, `give_arg_event` | `eve/give.c` | the `/give skill` and `/give item` commands: finds the realm's skill or item by name and gives it to the player's character |

## Functions others use
| Function | Does | Used by |
|---|---|---|
| `get_actionbar_slot`, `get_picked_slot` (ui/fun/slot.c) | a character's actionbar slot by its place, and the one it has picked | src/actions/sys/drop.c |
| `wield_skill_of` (fun/wield.c) | a weapon's skill, its own or its kind's | zoxel's src/tst/actions/move_views.c |
| `held_slots` (parts/sys/equip.c) | a character's held slots, one a hand, the right's first | src/actions/tst/held_slots.c, src/actions |
| `wield_slot` (fun/wield.c) | the held slot whose weapon an action uses (the action its skill) | src/actions/sys/activate.c, src/actions/sys/hold.c |
| `wield_drawn` (fun/wield.c) | the held slot whose weapon is out in the hand | |
| `wield_wanted` (fun/wield.c) | the held slot that ought to be out in the hand: `wield_slot`, else for a character that `LeansOnHeld` its right hand's | |
| `wield_drawing` (fun/wield.c) | whether the hand is still on the way to the back's hilt | src/actions/sys/hold.c |

`wield_grip` and `wield_reach` (fun/wield.c) are used only inside src/actions.

## Tests
| Test | Checks |
|---|---|
| drop_action | a drop pressed and let go drops one of the picked slot, held the rest, no other slot touched (manual) |
| drop_thrown | a drop made by the game's own frames is thrown ahead of the character and lies on the floor (manual) |
| action_data_ui | action slots activate on touch and move arbitrary data without becoming item-only |
| gizmo_owner | a raycast gizmo is deleted with its owner, an unowned gizmo is not touched |
| placement_box | the placement gizmo's box for a sized block, matching multi_block_place's cells |
| placement_preview | a block item's preview shows only where placing would go in, hidden where it would not |
| give_command | `/give skill` or `/give item` on a hand built character: learnt, given, unknown names say so |
| action_realm_skills | a character instances its own realm's starting skill |
| castbar_fill | a castbar fills over its character's cast: empty before, full after the warmup |
