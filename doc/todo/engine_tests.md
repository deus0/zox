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
- [ ] `town_villagers`, `town_villagers_xr`
- [ ] `town_elder`: what it wears is `kind_wears`' already
- [ ] `stream_npcs`
- [ ] `npc_kept`

## The body itself: a body of boxes
`zox_tst_npc_bodies_ready`, src/npcs/tst/people.c
- [ ] `body_death`
- [ ] `body_sim`
- [ ] `body_joints`
- [ ] `body_stairs`
- [ ] `chest_weights`
- [ ] `ghost_body`
- [ ] `dialogue_aim`
- [ ] `parts`
- [ ] `icon_bake`

## A player, with a body or items of its own
- [ ] `player_camera`
- [ ] `free_roam_pose`
- [ ] `touch_actions`
- [ ] `move_feel`, `move_feel_10fps`
- [ ] `physics_turn`: waits for a player's character, a sample without one never has it
- [ ] `coop_join_continue`
- [ ] `coop_map_markers`

## A slime, a home
- [ ] `slime_tentacle`, `slime_tentacle_wall`
- [ ] `home_ground`

## A whole game begun
- [ ] `gpu_restore_game` (remade 2026-12-29 with a built chunk and particles): a skeleton drawn in a void added to it, its bone mesh let go of and made again (src/rendering/rendering3/fun/gpu.c): a bare skinned body fixture is wanted
- [ ] `coop_continue`, `coop_gamepad_reconnect`: two players in a void, a save each
- [ ] `network_join_game`: the join and the seed it brings, no land to load

## A game's data: the engine's rule taken out
- [ ] `block_break_streaming_world` finds no block to break in any of its six tries, with zoxel too (seen 2026-12-30). It passed on 2026-12-22. Whether its search
      or the game changed is not known: look at what its first stage finds, then make it a bare one if it can be
