# Main thread systems that don't spawn or render, to fix

Systems of the main thread that create no entity and draw nothing, themselves or in what they call. The workers wait while one runs, so it's a
`zox_system`, on the workers ([thread safety](../engine/thread_safety.md#keeping-merges-few)). Written by `bash bsh/lint/style.sh --mainthread`, do not edit.

- `lint_style` fails on a new one
- Some need it for another reason: state outside flecs, or `zox_system_immediate` to see its own changes at once. Look before moving one
- Not counted: the drawing phases, a tree by depth (`cascade`), what talks to the window or the speakers, samples, tests and `dbg/`

| System | Registered by | Phase | Place |
|---|---|---|---|
| `chunk_edits_collect_system` | `zox_system_1` | zoxp_spawn | src/chunks/chunks3/edits/sys/_.c |
| `edits_share_system` | `zox_system_1` | zoxp_spawn | src/chunks/chunks3/net/sys/_.c |
| `sphere_collide_system` | `zox_system_ctx_1` | zoxp_spawn | src/colliders/colliders3/sys/_.c |
| `dungeon_block_system` | `zox_system_1` | zoxp_spawn | src/dungeons/sys/_.c |
| `timed_event_system` | `zox_system_1` | zoxp_spawn | src/events/sys/_.c |
| `game_state_system` | `zox_system_1` | zoxp_spawn | src/games/sys/_.c |
| `input_actions_system` | `zox_system_1` | zoxp_inputs_extract | src/inputs/sys/actions.c |
| `item_activate_system` | `zox_system_1` | zoxp_spawn | src/items/sys/_.c |
| `map_view_system` | `zox_system_1` | zoxp_spawn | src/maps/sys/_.c |
| `npc_kinds_share_system` | `zox_system_immediate` | zoxp_writable | src/npcs/copies/sys/_.c |
| `character_restored_equips_system` | `zox_system_1` | zoxp_spawn | src/parts/sys/_.c |
| `frame_samples_system` | `zox_system_1` | zoxp_time | src/plots/prof/sys/_.c |
| `system_time_add_system` | `zox_system_1` | zoxp_dbg_begin | src/plots/prof/sys/_.c |
| `system_delta_log_system` | `zox_system_1` | zoxp_dbg_begin | src/plots/prof/sys/_.c |
| `save_identify_system` | `zox_system_immediate` | zoxp_writable | src/saves/sys/_.c |
| `share_identify_system` | `zox_system_immediate` | zoxp_writable | src/sharing/sys/_.c |
| `tunk_unload_system` | `zox_system_1` | zoxp_spawn | src/terrains/voxel/sys/_.c |
| `root_lines2_system` | `zox_system_1` | zoxp_hierarchy | src/transforms/transforms2/sys/_.c |
| `ui3_raycast_system` | `zox_system_ctx_1` | zoxp_hierarchy | src/ui/canvas3/sys/_.c |
| `navigation_slider_system` | `zox_system_1` | zoxp_spawn | src/ui/navigation/sys/_.c |
| `navigation_tabs_system` | `zox_system_1` | zoxp_spawn | src/ui/navigation/sys/_.c |
| `text_fit_system` | `zox_system_1` | zoxp_spawn | src/ui/texts/sys/_.c |
| `input_field_system` | `zox_system_1` | zoxp_spawn | src/ui/widgets/sys/_.c |
| `xr_frame_begin_system` | `zox_system_1` | zoxp_begin | src/xr/fun/runtime.c |

## Spawn only in what they call, to look at

These create nothing in their own code, something they call does, maybe rarely. Only that part needs the main thread: the rest could be on the
workers, with a tag for what to spawn. Not a rule, nothing fails.

| System | Registered by | Phase | Place |
|---|---|---|---|
| `player_drop_system` | `zox_system_1` | zoxp_spawn | src/actions/sys/_.c |
| `sdl_events_system` | `zox_system_1` | zoxp_begin | src/apps/sdl/sys/_.c |
| `body_model_system` | `zox_system_1` | zoxp_spawn | src/bones/sys/_.c |
| `skeleton_meshes_system` | `zox_system_1` | zoxp_spawn | src/bones/sys/_.c |
| `builder_watch_system` | `zox_system_1` | zoxp_spawn | src/builder/sys/_.c |
| `player_begin_system` | `zox_system_1` | zoxp_spawn | src/characters/player_characters/sys/_.c |
| `character_journal_system` | `zox_system_immediate` | zoxp_writable | src/characters/player_characters/sys/_.c |
| `chunk_edits_keep_system` | `zox_system_1` | zoxp_spawn | src/chunks/chunks3/edits/sys/_.c |
| `net_body_equips_system` | `zox_system_1` | zoxp_spawn | src/controllers/net/sys/_.c |
| `player_dialogue_system` | `zox_system_1` | zoxp_spawn | src/dialogues/sys/_.c |
| `dialogue_end_system` | `zox_system_1` | zoxp_spawn | src/dialogues/sys/_.c |
| `map_dungeon_marker_system` | `zox_system_ctx_1` | zoxp_spawn | src/dungeons/sys/_.c |
| `music_editor_system` | `zox_system_1` | zoxp_spawn | src/editor/sys/_.c |
| `net_realm_receive_system` | `zox_system_1` | zoxp_spawn | src/games/net/sys/_.c |
| `raycast_crosshair_system` | `zox_system_1` | zoxp_spawn | src/huds/sys/_.c |
| `navigator_shift_system` | `zox_system_1` | zoxp_spawn | src/huds/sys/_.c |
| `item_consume_system` | `zox_system_1` | zoxp_spawn | src/items/consumables/sys/_.c |
| `level_build_system` | `zox_system_1` | zoxp_spawn | src/levels/sys/_.c |
| `chunk_mesh_transition_system` | `zox_system_1` | zoxp_spawn | src/lights/lights3/transitions/sys/_.c |
| `chat_receive_system` | `zox_system_1` | zoxp_spawn | src/logs/net/sys/_.c |
| `map_npc_marker_system` | `zox_system_ctx_1` | zoxp_spawn | src/maps/sys/_.c |
| `nodegraph_tool_system` | `zox_system_immediate` | zoxp_update | src/models/_.c |
| `limb_bones_system` | `zox_system_1` | zoxp_spawn | src/models/limbs/sys/bones.c |
| `model_stack_blocks_system` | `zox_system_1` | zoxp_spawn | src/models/sys/_.c |
| `model_stack_system` | `zox_system_1` | zoxp_spawn | src/models/sys/_.c |
| `music_play_system` | `zox_system_1` | zoxp_spawn | src/musics/sys/_.c |
| `pal_use_system` | `zox_system_1` | zoxp_spawn | src/pals/sys/_.c |
| `zoxball_settle_system` | `zox_system_1` | zoxp_spawn | src/pals/sys/_.c |
| `zoxball_beam_system` | `zox_system_1` | zoxp_spawn | src/pals/sys/_.c |
| `zoxball_in_hand_system` | `zox_system_1` | zoxp_spawn | src/pals/sys/_.c |
| `zoxball_missed_system` | `zox_system_1` | zoxp_spawn | src/pals/sys/_.c |
| `pal_release_system` | `zox_system_1` | zoxp_spawn | src/pals/sys/_.c |
| `pal_follow_system` | `zox_system_1` | zoxp_spawn | src/pals/sys/_.c |
| `pals_journal_system` | `zox_system_immediate` | zoxp_writable | src/pals/sys/_.c |
| `pals_window_system` | `zox_system_1` | zoxp_spawn | src/pals/ui/_.c |
| `pals_call_system` | `zox_system_1` | zoxp_spawn | src/pals/ui/_.c |
| `parts_window_refresh` | `zox_system_1` | zoxp_spawn | src/parts/sys/_.c |
| `collision_debug_system` | `zox_system_1` | zoxp_spawn | src/physics/physics3/collisions3/sys/_.c |
| `pickup2_touch_system` | `zox_system_ctx_1` | zoxp_spawn | src/pickups/sys/_.c |
| `portal_surface_system` | `zox_system_1` | zoxp_spawn | src/portals/sys/_.c |
| `portal_views_system` | `zox_system_ctx_1` | zoxp_hierarchy | src/portals/sys/_.c |
| `quest_handin_system` | `zox_system_immediate` | zoxp_writable | src/quests/sys/_.c |
| `sense_notice_system` | `zox_system_ctx_1` | zoxp_spawn | src/senses/sys/_.c |
| `share_hear_system` | `zox_system_immediate` | zoxp_writable | src/sharing/sys/_.c |
| `summon2_system` | `zox_system_ctx_1` | zoxp_spawn | src/skills/skills2/sys/_.c |
| `melee_system` | `zox_system_1` | zoxp_spawn | src/skills/sys/_.c |
| `projectile_hit_system` | `zox_system_1` | zoxp_spawn | src/skills/sys/_.c |
| `projectile2_hit_system` | `zox_system_1` | zoxp_spawn | src/skills/sys/_.c |
| `sound_nodegraph_tool_system` | `zox_system_immediate` | zoxp_update | src/sounds/tool/_.c |
| `experience_system` | `zox_system_1` | zoxp_spawn | src/stats/sys/_.c |
| `character_stats_system` | `zox_system_1` | zoxp_spawn | src/stats/sys/_.c |
| `player_character_stats_system` | `zox_system_1` | zoxp_spawn | src/stats/sys/_.c |
| `terminal_stdio_system` | `zox_system_1` | zoxp_spawn | src/terminals/sys/_.c |
| `gravity_debug_system` | `zox_system_1` | zoxp_spawn | src/terrains/voxel/gravity/dbg.c |
| `texture_stack_system` | `zox_system_1` | zoxp_begin | src/textures/sys/_.c |
| `texture_nodegraph_tool_system` | `zox_system_immediate` | zoxp_update | src/textures/tool/sys/_.c |
| `shop_stock_system` | `zox_system_1` | zoxp_spawn | src/towns/sys/_.c |
| `map_town_marker_system` | `zox_system_ctx_1` | zoxp_spawn | src/towns/sys/_.c |
| `map_portal_marker_system` | `zox_system_ctx_1` | zoxp_spawn | src/towns/sys/_.c |
| `auto_hide_system` | `zox_system_1` | zoxp_spawn | src/ui/sys/_.c |
| `chest_parts_system` | `zox_system_1` | zoxp_spawn | src/vodes/chests/sys/_.c |
| `chest_use_system` | `zox_system_1` | zoxp_spawn | src/vodes/chests/sys/_.c |
| `chest_window_system` | `zox_system_1` | zoxp_spawn | src/vodes/chests/sys/_.c |
| `sign_use_system` | `zox_system_1` | zoxp_spawn | src/vodes/signs/sys/_.c |
| `sign_window_system` | `zox_system_1` | zoxp_spawn | src/vodes/signs/sys/_.c |
| `vodes_unique_system` | `zox_system_1` | zoxp_spawn | src/vodes/vodes3/sys/_.c |
| `smash_break_system` | `zox_system_1` | zoxp_spawn | src/vodes/vodes3/sys/_.c |
| `xr_controllers_system` | `zox_system_1` | zoxp_begin | src/xr/fun/runtime.c |
