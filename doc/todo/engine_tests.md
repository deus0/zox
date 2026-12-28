# Engine tests to remake

Engine tests that need a game's data. Off since 2026-12-28: manual, in no suite, each still runs by name in a game that has
what it asks for (`bash bsh/tst.sh <name>`). They look for a game's people, items, slimes or towns, so they fail in a sample.

How to remake one:
- read what it's for and the system it checks, keep the engine's rule, drop checks of a game's numbers or content
- make what it needs by hand, in a realm of its own ([an engine test brings what it needs](../howto/tests.md#when-a-world-is-needed))
- see it fail with its feature broken, pass in a sample (`zox_tst_game=cube bash bsh/tst.sh <name>`), then take its
  `zox_tst_set_manual` off and move its line to [done.md](done.md)

## Someone there: a character with a collider
`zox_tst_npcs_ready`, src/npcs/tst/people.c
- [ ] `block_vox_hits`
- [ ] `dungeon_monsters`
- [ ] `town_villagers`, `town_villagers_xr`
- [ ] `town_elder`: what it wears is `kind_wears`' already
- [ ] `stream_npcs`
- [ ] `npc_kept`
- [ ] `npc_glance`
- [ ] `quest_marker`
- [ ] `npc_quests`: two quest dialogues and a greeting of its own

## The body itself: a body of boxes
`zox_tst_npc_bodies_ready`, src/npcs/tst/people.c
- [ ] `body_death`
- [ ] `body_sim`
- [ ] `body_joints`
- [ ] `body_stairs`
- [ ] `chest_weights`
- [ ] `ghost_body`
- [ ] `dialogue_aim`
- [ ] `crouch`
- [ ] `parts`
- [ ] `icon_bake`

## A player, with a body or items of its own
- [ ] `player_camera`
- [ ] `free_roam_pose`
- [ ] `input_bindings`
- [ ] `action_shortcuts`
- [ ] `action_wheel`
- [ ] `touch_actions`
- [ ] `move_feel`, `move_feel_10fps`
- [ ] `coop_join_continue`
- [ ] `coop_map_markers`

## A slime, a home
- [ ] `slime_tentacle`, `slime_tentacle_wall`
- [ ] `home_ground`

## A whole game begun
- [ ] `pipeline_syncs`, first of these: nothing else counts the merges of a frame. Bare entities for each pair of systems that must
  have one between them (`zox_tst_merged_between`), and the count
- [ ] `player_spawn`, next: a player put on built land
- [ ] `gpu_restore_game`: a built chunk, a skeleton and particles in a void, let go of and made again on both backends
- [ ] `mesh_fade`: one mesh of a built chunk in a void, as `glow_views` has it
- [ ] `player_states`: the states stepped by their system, no land to load
- [ ] `gamepad_reconnect_keyboard`: a player and its devices alone
- [ ] `spawn_particles`: its emitter and camera in a void
- [ ] `terrain_render`: as `mesh_fade`
- [ ] `auto_jump`: a bare character against a step of blocks
- [ ] `coop_continue`, `coop_gamepad_reconnect`: two players in a void, a save each
- [ ] `network_join_game`: the join and the seed it brings, no land to load

## A game's data: the engine's rule taken out
- [ ] `npc_speed`: a higher level is quicker and watches less long (src/stats/fun/speed.c)
- [ ] `npc_stats`: a character has each of its realm's base stats once, energy and mana full (src/stats/sys/character.c)
- [ ] `hit_sound_links`: a character sounds as its kind does (src/characters/characters3/ins/character.c)
