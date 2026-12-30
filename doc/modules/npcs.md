# NPCs

The characters that live in the terrain: a region's npc density comes from its towns, and each terrain chunk spawns its
npcs while its spawn zone is active. Kept ones (a pal, `NpcKept`) survive streaming, ghosts float over the ground, and
the module's settings (spawn rate, range, no npcs) are spawned under the settings entity. Folders: com (components), sys (systems),
fun (functions), set (its key and limits), pre (prefabs), dbg, tst.

## Components

| Name | What it holds |
|---|---|
| `CharactersSpawned` | tag, the terrain spawned its npcs |
| `NpcSpawnZone` | byte, the zone a chunk spawns in, dirty: spawns wait till it settles |
| `ChunkCharacters` | link, a terrain chunk to the npcs it spawned, their home; on unlink they despawn unless `NpcKept` |
| `ElderLink` | link, a terrain chunk to its town's elder; on unlink with the chunk here it spawns its npcs again |
| `PopulationMap` | arrayd byte, a region's npc density per chunk column, 0 to 255 |
| `GeneratePopulation` | tag, a region's `PopulationMap` to make |
| `NpcHome` | byte, an npc's index in its home chunk's spawns, it comes back as itself, saved |
| `HomeLink` | link, a villager to the house it sleeps in, one a bed |
| `NpcKept` | tag, streaming leaves it be, its home doesn't spawn it again |
| `HomeChunk` | int3, a kept one's home chunk's place, saved |
| `SettingNpcSpawn`, `SettingNpcRange`, `SettingNoNpcs` | tags, the module's settings |

## Systems and events

All registered in `sys/_.c` (`zox_systems_characters3_terrain`).

| Name | File | What it does |
|---|---|---|
| `character_items_spawn_system` | `sys/items.c` | zoxp_spawn: on a character's `GenerateCharacter` dirty, spawns its inventory items into it |
| `population_map_system` | `sys/population.c` | zoxp_update: fills a region's `PopulationMap` from its towns |
| `region_population_generate_event` | `sys/population.c` | an observer on the `GenerateCounter` add (no `Region`, not `Generating`): begins the `GeneratePopulation` step |
| `characters_can_spawn_system` | `sys/can_spawn.c` | zoxp_update: sets each terrain chunk's `NpcSpawnZone` active, with hysteresis: on within `character_spawn_distance`, off one chunk past it, lod changes don't despawn |
| `terrain_characters_despawn_system` | `sys/despawn.c` | zoxp_update: clears `CharactersSpawned` on chunks whose zone went inactive |
| `npc_despawn_system` | `sys/despawn.c` | zoxp_update: removes an npc past its spawn distance or in an unloaded chunk, unless `NpcKept` |
| `terrain_characters_spawn_system` | `sys/spawn.c` | zoxp_spawn: spawns npcs per a chunk's `PopulationMap`, at most 4 a frame, links `ChunkCharacters`; the one with a town's middle its elder too (`sys/elder.c`) |
| `npc_zone_heat_system` | `sys/heat.c` | zoxp_update: a chunk has the heat npcs walk by ([navi](navi.md)) while its `NpcSpawnZone` is active |
| `npc_home_system` | `sys/homes.c` | zoxp_update: a villager with no house takes the closest in its town with a bed free, one whose beds others have gives it up |
| `npc_day_system` | `sys/homes.c` | zoxp_update: asks for a villager's way home at dusk and out in the morning |
| `ghost_hover_system` | `sys/ghost.c` | zoxp_update: eases a ghost's `Velocity3D` so its bottom hovers over the ground under it (no gravity) |
| `npcs_settings_event`, `npcs_settings_on_dirty` | `sys/settings.c` | observers: apply the settings, `SettingNpcSpawn` sets `character_spawn_rate_max` to its value + 1, `SettingNpcRange` sets `character_spawn_distance`, `SettingNoNpcs` sets `disable_npcs` |

## How they move

As players do: an npc's ai says what it wants, the move every character has walks and turns it by that
([characters.md](characters.md#the-move)).

- the behaviours (wander, attack, flee, follow: `src/ai/sys`) aim it at a `TargetPosition`, to stop `MoveToBuffer` from it
- `npc_move_system` ([ai/sys/move.c](../../src/ai/sys/move.c)) runs after them and turns that into what the move reads: `MoveDirection` to the
  target, shorter over the last metre, `FaceDirection` that way (its threat in a fight), `Running` at its threat or to flee (it backs off at a walk)
- how fast is its speed stat, as a player's: nothing sets an npc's speed. `Stroll` shortens its walk (the main menu's walker, a town's people), but not in a hurry: running, fleeing or fighting)
- a follower walks, unless who leads it says it runs (a pal far behind, `pal_follow_system`)
- talked to, it follows who talks to it till the dialogue ends (`npc_talk_event`, tst npc_talk_follow)
- with a way to go (`PathWaypoints`, asked for by [`navi_path_to`](navi.md#the-way-to-somewhere)) and nothing else up, it goes it point by point
  ([ai/sys/path.c](../../src/ai/sys/path.c)): a fight or talk comes first and it goes on after. It opens a shut door on its way, as a player's use
  does, and shuts it 2 blocks on once nobody's in it (`DoorOpened`, [ai/sys/doors.c](../../src/ai/sys/doors.c)). One it found open it leaves
- between points, and as it wanders, it goes round who and what is in its way: every npc has `WayRound` from its prefab and `way_round_system` ([ai/sys/round.c](../../src/ai/sys/round.c)) sets it, 8 times
  a second on a frame of its own. It looks 1.5 metres ahead, at who's in the chunks round it and at the [heat](navi.md) of the ground, so a shut door and a step are ways and a wall
  and a ledge aren't, and takes the freest way nearest to straight on. For someone in a doorway it waits a second, then they push each other past.
  A wanderer looks at the ground only once someone is in its way, so alone it costs next to nothing
- chasing and fleeing go straight, and bodies push each other past
- a small brain can steer it in its place (`spawn_steer_brain`, [ai/sys/steer.c](../../src/ai/sys/steer.c)), which nothing in the game has: [how they compare](../plans/neurals.md#getting-home)
- a step in its way it hops up by the rule of the player's auto jump: `step_ahead` ([items/fun/step.c](../../src/items/fun/step.c))
- wandering bends its way as it looks around (`npc_look_around`), smooth at any frame rate. What a `Critter` or a `Monster` wanders over
  goes by the [heat](navi.md): a critter heads for ground as warm as where it is or warmer and now and then strays
  to any open ground for 20 seconds (`npc_strays`, by who it is), so they aren't all on the roads, a monster keeps to the mild and the cold, neither
  crosses what nobody can stand on. It goes straight on while there's room, else the longest way to either side, and past its leash home by
  any it can walk

## In 2D

A 2D npc is two entities ([npcs2](../../src/npcs/npcs2/_.c)): its body, a `character2`, and an `Npc2`, its child, that drives it
(`spawn_npc2(world, character, buffer)`). They meet at the body's `Movement2` alone.

| System | On | What it does |
|---|---|---|
| `npc2_target_system` | the npc2 | zoxp_update: its `Target` is the nearest player's character, none while they're paused |
| `npc2_chase_system` | the npc2 | zoxp_update: its body's `Movement2` goes straight there, slowly as it wakes, to stop `MoveToBuffer` from it |
| `character2_move_system` | the body | zoxp_contacts, in [characters2](../../src/characters/characters2/sys/move.c): pushed by its `Movement2` as fast as its `CharacterSpeed`, its picture flipped to face there, then clears it: with nobody asking it stands |
| `character2_crowd_system` | the body | zoxp_contacts: 2D characters keep off each other. Each looks at all, fine for a hundred |

A player's 2D character is still moved by its own system (`controller2_move_system`), not by its `Movement2`.

## Homes and nights

A villager sleeps in a house of its town ([fun/homes.c](../../src/npcs/fun/homes.c), [sys/homes.c](../../src/npcs/sys/homes.c)). Lying in the bed isn't in
yet, it stands by it.

- **Whose:** its `HomeLink`, and the beds are counted by who links to the house. The elder has the elder's house, a merchant their shop, a player's own
  house is left to them. With no bed left it's homeless: it stays out where it spawned
- **When:** at dusk by the realm's sky (`realm_sky_light`). Each calls it night at a light of its own, 0.35 to 0.75,
  so a town turns home over about 20 seconds, not all in a frame
- **How:** it asks for the way (`navi_path_to`), goes it, and stays (`Stays`) by its bed till it's light. It looks if it's there each 8 frames, before it has
  strolled off again. Then back to where it's by day (`HomePosition`), and on as
  it does
- A fight, a talk or following someone comes first. With no way there, or its house past the loaded chunks, it goes on as it did and asks again
  1024 frames on, as does one stuck on its way
- Nothing of it is saved: they move in again each time

## In a room

A room's npcs are run by its host, the others have copies of them ([copies](../../src/npcs/copies/_.c), [sharing.md](sharing.md)).

- What's told of one: its kind, `NpcMade` (its seed and its levels over its kind's), its place and turn, its home (`NpcHome`, `HomePosition`) and that it's `Dead`. A copy is set up as a spawn does, so its name, look, clothes, what it
  holds and its quest come out the same
- A copy has no brain (`Npc`, `Jumper`), so nothing of ai, homes or despawning touches it
- `npc_kinds_share` names a realm's kinds the same on every machine, once they're made
- Anything more an npc of the same kind and seed can differ in has to be `Shared` beside its definition. It has to be on the npc itself: a member that holds a shared value gets an `ID`, and is told with it
- A kept one (a pal) isn't shared
- A client's land spawns none (`RunElsewhere` on its realm, in `characters_can_spawn_system`), the host's does round every peer
- It walks by its `MoveDirection` and `FaceDirection` as every character does (`character3_steer_system`), so what asks for those is right for a copy too
- A door its host's npc opens opens on every machine, so a copy walks through (tst network_lan_door)
- `npc_copy_hide_system` draws a copy as near as an npc is. Whether it's here at all its host says
- Its host gone and this machine the next, it lives here (`npc_copy_taken`): it has its brain again and is its home chunk's, so that doesn't spawn it a second time. With its home not loaded it goes, and is spawned there again
- A hit or a ball does nothing to one yet (`share_is_copy`)

## Functions others use

The rest of `fun/` is `static inline` in its own file (population.c: none exported).

| Name | File | Used by |
|---|---|---|
| `spawn_character3_meta_ghost` | `fun/ghost.c` | `zoxel/src/characters/sys/characters.c`: makes a humanoid kind (prefab) a ghost, one body for every ghost |
| `npc_keep`, `npc_let_go` | `fun/kept.c` | `src/pals/fun/captive.c`: keeps an npc (`NpcKept`, `HomeChunk`) so streaming leaves it be, lets it go |
| `npc_kind_named` | `copies/fun/kinds.c` | `src/pals/fun/save.c`: a kind and its stats by names that stay |
| `npc_own_name` | `fun/name.c` | `src/pals/fun/save.c`: what one is called, by its kind and seed |

## Tests

In `src/npcs/tst`, registered in `tst/_.c` and the test files.

- `population` — a region's npc density by its towns (fun/population.c)
- `region_population` — a region's population map, made once its towns are placed (npcs/sys/population.c)
- `region_generate` — a region goes through every module's work (src/_/fun/generate.c), towns after mountains
- `block_vox_hits` — the ray and collisions find all of a bed and a door (items/fun/multi_block.c)
- `furniture_rotation` — a bed turned to each of four directions (items/fun/multi_block.c, block data)
- `body_sim` — a body near is an active ragdoll's: its parts bodies on their joints (doc/design/physics.md Bodies)
- `body_joints` — a near body's joints stay within their limits (doc/design/physics.md Bodies: joints from generation)
- `body_death` — a dead body falls as a ragdoll and lies (doc/design/physics.md Bodies: its fall is its death)
- `body_stairs` — a body walks up stairs rising smoothly (doc/design/physics.md: stairs are climbed by the feet)
- `ghost_body` — the realm's ghost (doc/design/ghosts.md, fun/ghost.c): a humanoid with no legs, see through
- `npc_spawn_locks` — only asynchronous cloned or combined bodies wait on child-vox bounds
- `chest_weights` — a humanoid's mesh moves with its voxels' bones
- `npc_skeletons` — humanoid npcs get their bodies (they were invisible)
- `npc_feel` — how it moves in numbers, wandering, fleeing and attacking: as fast as a player, stopping by its target (`npc_move_system`, the move), bare npcs at 60 and 10 frames a second
- `npc_walks_by_stat` — half the speed stat is half the walk, before any fight too
- `npc_turn` — a quarter and a half turn end on its target, not swung past it
- `npc_glance` — a humanoid npc's head turns to the player walking by (ai/sys/glance.c, bones/sys/head_look.c)
- `npc_look_around` — with no one to look at its head turns about, half the time ahead: from the time and who it is, nothing kept
- `npc_pounce_aim` (src/ai/tst) — an npc in the air of its pounce goes on at its threat, it backs off once it lands
- `npc_step` (src/ai/tst) — it hops (`step_ahead`) at a solid block at its feet with room above, not at plants, vines or bones
- `dialogue_aim` — in a dialogue the player's view aims at the middle of the speaker's head (bones/sys/head_look.c)
- `links_cleanup` — deleting a link's target removes the link, and owned links delete their holder
- `npc_despawn` — an npc past its current chunk's spawn margin is deleted, one inside it stays, even if its home is inactive
- `stream_npcs` — a streamer crosses chunks, npcs spawn and despawn with their chunks
- `npc_wander` — naturally spawned npcs in a real game move after their spawn initialization
- `npc_leash` — an npc wandering far from home walks back towards it (ai/sys/wander_system.c), manual (its heading alone is ai's `npc_home`)
- `npc_attacks` — an npc the player hits fights back and hurts the player
- `npc_attack_void` — one stationary npc shoots one dummy without a player, terrain or generated game data
- `npc_flee_hurt` — a fighter hurt badly flees its attacker (ai/sys/behaviour_system.c, npc_flee_health), manual (its fleeing alone is ai's `npc_behaviours`)
- `npc_skill_choice` (src/ai/tst) — an npc picks its skill by its threat's distance and what's ready (ai/fun/skills.c), a bare npc; `npc_skill_switch`
  (manual) in a level
- `shoot_burn` (manual) — a shot burns who it hits in a level; the burn alone is `skill_burn` ([skills](skills.md))
- `npc_aura_poison` (manual) — the game's death aura poisons who's in it, in a level; an aura alone is `aura_poison` (skills)
- `npc_path_door` (src/ai/tst) — an npc goes the way it has through a shut door, and shuts it behind it
- `npc_homes` — a bed each, home at dusk, out in the morning, the homeless, a kept one and one talked to
- `npc_route` (src/ai/tst) — an npc on a route (`RouteNext`, src/ai/sys/route.c) goes on to its waypoint's next near it, round again at the end
- `npc_sight` (src/ai/tst) — who an npc sees and fights: ahead, behind, too far, past a wall, the next chunk, a pal, a villager's
  pick (ai/sys/sight.c), bare npcs; `monster_sight` (manual) slimes and a player in a level
- `slime_pounce` — a slime's melee is a pounce (skills/sys/pounce.c)
- `slime_tentacle` — a slime whips its tentacle (skills/sys/tentacle.c)
- `slime_tentacle_wall` — a slime's tentacle stops at a wall (it hit through them)
- `villager_guard` (manual) — a villager fights a slime in a level; the rule alone is `npc_sight`
- `dungeon_monsters` — a dungeon's monster rooms spawn their monsters as a chunk holding their floor spawns its npcs
- `npc2_drives` — a 2D character goes the way its npc2 has it go, stops short of who it goes for, and stands with nobody asking
- `town_villagers` — every town has villagers: each chunk inside a town spawns one at least, its first a villager
- `town_villagers_xr` — the same ready and check as `town_villagers`
- `npc_talk` — game test (bsh/game_tests/run.sh npc_talk): talking to an npc as a player does, aimed at it, a right click, then its gamepad's Next and A till the dialogue ends
- `coop_npc_talk` — the same ready and check as `npc_talk`
- `npc_quests` — some villagers give quests, not all, and not all the same one
- `quest_dialogue` — a quest giver offers its quest to a character without it, then remembers it gave it
- `quest_marker` — a quest giver's marker shows the player's state of its quest, and keeps it when it respawns
- `find_quest` — the starting quest in a whole game: put in a town, its elder there, talked to, 3 cookies (manual)
- `town_elder` — a town has one elder, on its middle, the same again once gone (sys/elder.c)
- `npc_kept` — an npc kept (NpcKept: a pal) through its chunk's streaming, stream_npcs' world and streamer
- `npcs_after_load` — a loaded game has npcs round the player (they were gone after loading, outside towns)
- `npcs_after_load_world` — the same ready and check as `npcs_after_load`, a longer timeout
- `npc_far_hidden` — NPCs past the near distance hide instead of drawing at lod 0, and show again when near
- `settings_apply` — a setting changed reaches its module and is saved: each module's settings observer
- `settings_spawn` — every module's settings are under the settings entity, each once (spawned by its Initialize observers)
- `settings_drag` — one changed every frame (a slider dragged) reaches the game each frame, not only the first
- `settings_load` — a settings file loaded (LoadSettings run) sets the game's values, its bad lines skipped
- `settings_persist` — a file loads at boot, exact values save, then load again after the game's values change
- `settings_restart` — one app launch saves known values, the next launch checks them after boot
