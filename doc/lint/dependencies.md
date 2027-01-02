# Module dependencies

Modules that call into more than 8 others, to look at: nothing fails. Written by `bash bsh/lint/deps.sh --save`, do not edit.

- Direct ones only. A function, a type or a variable counts, components and tags don't: data is how modules should meet
  ([decoupling](../engine/architecture.md#decoupling-modules))
- Tests, `dbg/` and the debug module aren't counted, nor is what all use (`_`, `maths`, `collections`, `transforms`, `timing`)
- What a module uses of each: `bash bsh/lint/deps.sh --list <module>`. Every link there is: [dependencies](../stats/dependencies.md)
- Look at who owns the work before the count: the owner does it, from a tag or an event. A module that brings others together
  can be right as it is

| Module | Depends on | By one name |
|---|---|---|
| pals | 34 | 11 |
| vodes | 30 | 8 |
| xr | 29 | 8 |
| controllers | 27 | 10 |
| characters | 26 | 8 |
| skills | 26 | 9 |
| huds | 25 | 8 |
| editor | 23 | 5 |
| items | 22 | 7 |
| terrains | 22 | 1 |
| npcs | 20 | 10 |
| stats | 20 | 11 |
| towns | 18 | 6 |
| ai | 17 | 6 |
| parts | 17 | 4 |
| quests | 17 | 10 |
| actions | 15 | 3 |
| models | 15 | 2 |
| ui | 15 | 4 |
| bones | 13 | 3 |
| dialogues | 12 | 5 |
| pickups | 12 | 6 |
| portals | 12 | 1 |
| turrets | 12 | 8 |
| dungeons | 11 | 6 |
| sky | 10 | 5 |
| logs | 9 | 2 |
| textures | 9 | 3 |
| vegetation | 9 | 3 |

## By one name

The links of those modules that hang on a single name, the first to look at.

| Module | Uses | Name | Place |
|---|---|---|---|
| actions | chunks | `block_direction_offset` | src/actions/sys/placement_gizmo.c |
| actions | pickups | `drop_slot_item` | src/actions/sys/drop.c |
| actions | skills | `spawn_user_skill` | src/actions/eve/give.c |
| ai | cameras | `is_camera_positive_z` | src/ai/sys/steer.c |
| ai | geometry | `debug_linec` | src/ai/sys/flee_system.c |
| ai | names | `generate_name` | src/ai/ins/character.c |
| ai | physics | `physics3_flatten` | src/ai/sys/move.c |
| ai | rendering | `mesh_fade_in` | src/ai/ins/character.c |
| ai | skills | `disable_skill_costs` | src/ai/fun/skills.c |
| bones | blocks | `zox_block_material_solid` | src/bones/sys/skeleton_gpu.c |
| bones | graphics | `zox_gpu_compute_supported` | src/bones/sys/skeleton_meshes.c |
| bones | weathers | `zox_wind` | src/bones/sys/sway.c |
| characters | blocks | `block_level_of` | src/characters/jump/sys/swim.c |
| characters | colliders | `spawn_capsule_collider` | src/characters/player_characters/ins/walker.c |
| characters | colors | `find_color` | src/characters/characters2/ins/character.c |
| characters | events | `delay_event` | src/characters/player_characters/sys/journal.c |
| characters | musics | `play_realm_music` | src/characters/player_characters/sys/spawn.c |
| characters | names | `generate_name` | src/characters/player_characters/sys/spawn.c |
| characters | settings | `zox_settings_set_by_args` | src/characters/set/_.c |
| characters | ui | `ClickEventData` | src/characters/fun/buttons.c |
| controllers | animations | `zox_lerp_float` | src/controllers/controllers3/eve/camera_look.c |
| controllers | chunks | `default_vox_scale` | src/controllers/controllers3/sys/head_camera.c |
| controllers | events | `delay_event` | src/controllers/controllers2/sys/game_start.c |
| controllers | items | `step_ahead` | src/controllers/controllers3/sys/auto_jump.c |
| controllers | names | `generate_name` | src/controllers/net/bodies.c |
| controllers | rendering | `is_render_fog` | src/controllers/controllers3/sys/shortcuts.c |
| controllers | saves | `has_save_game_file` | src/controllers/controllers2/sys/game_start.c |
| controllers | sharing | `share_open` | src/controllers/net/sys/share.c |
| controllers | terrains | `poly_ground` | src/controllers/controllers3/fun/orbit_free.c |
| controllers | vodes | `block_use_aimed` | src/controllers/controllers3/sys/talk.c |
| dialogues | animations | `zox_lerp_float` | src/dialogues/sys/player.c |
| dialogues | characters | `character_up` | src/dialogues/sys/face.c |
| dialogues | combat | `zox_combat_peace` | src/dialogues/eve/talk.c |
| dialogues | events | `delay_event` | src/dialogues/eve/_.c |
| dialogues | names | `name_text` | src/dialogues/ins/ui.c |
| dungeons | blocks | `spawn_block_texture` | src/dungeons/fun/realm_blocks.c |
| dungeons | huds | `place_toast` | src/dungeons/eve/_.c |
| dungeons | items | `chunk_block_position` | src/dungeons/sys/chests.c |
| dungeons | names | `generate_grim_name` | src/dungeons/ins/dungeon.c |
| dungeons | realms | `world_height` | src/dungeons/sys/spawn.c |
| dungeons | textures | `spawn_texture_graph_skull` | src/dungeons/sys/map_marker.c |
| editor | cameras | `main_cameras` | src/editor/viewers/ins/scene.c |
| editor | huds | `huds3_spawn_root` | src/editor/ins/fps.c |
| editor | players | `zox_players` | src/editor/eve/graph_command.c |
| editor | realms | `local_realm` | src/editor/eve/menubar.c |
| editor | terrains | `local_terrain` | src/editor/eve/menubar.c |
| huds | characters | `player_add_streamer` | src/huds/fun/game_ui.c |
| huds | chunks | `disable_terrain_lods` | src/huds/ins/settings.c |
| huds | events | `delay_event` | src/huds/eve/end.c |
| huds | musics | `play_menu_music` | src/huds/eve/end.c |
| huds | particles | `spawn_particle2D_emitter` | src/huds/fun/hold.c |
| huds | rendering | `max_layers2D` | src/huds/fun/game_ui.c |
| huds | streaming | `stream_near_chunks` | src/huds/sys/load_chunks.c |
| huds | terrains | `end_game_delay_fade` | src/huds/eve/end.c |
| items | characters | `prefab_character3_player` | src/items/ui/_.c |
| items | meshing | `spawn_texture_from_vox` | src/items/consumables/ins/consumable.c |
| items | names | `name_text` | src/items/ui/eve/icon.c |
| items | players | `get_player_index` | src/items/sys/activate.c |
| items | saves | `save_identify_child` | src/items/ins/user.c |
| items | stats | `get_user_stat_from_realm` | src/items/consumables/sys/consume.c |
| items | terrains | `block_filler_voxel` | src/items/fun/multi_block.c |
| logs | animations | `zox_lerp_float_ins` | src/logs/ui/ins/line.c |
| logs | events | `delay_event` | src/logs/net/fun/field.c |
| models | graphics | `zox_gpu_compute_supported` | src/models/ins/vox_lods.c |
| models | ui | `curve` | src/models/flesh/com/_.c |
| npcs | geometry | `spawn_arrow3D` | src/npcs/sys/spawn.c |
| npcs | items | `spawn_user_item` | src/npcs/sys/items.c |
| npcs | models | `spawn_vox_material_see_through` | src/npcs/fun/ghost.c |
| npcs | names | `generate_name` | src/npcs/fun/name.c |
| npcs | particles | `add_prefab_particle3_streamer` | src/npcs/fun/ghost.c |
| npcs | regions | `prefab_region` | src/npcs/pre/_.c |
| npcs | sky | `realm_sky_light` | src/npcs/fun/homes.c |
| npcs | slots | `zox_get_empty_slot` | src/npcs/sys/items.c |
| npcs | streaming | `set_entity_render_disabled` | src/npcs/sys/despawn.c |
| npcs | terrains | `find_way2` | src/npcs/npcs2/sys/chase.c |
| pals | blocks | `block_place_range` | src/pals/pre/_.c |
| pals | colors | `color_to_color_rgb` | src/pals/sys/use.c |
| pals | geometry | `spawn_line3c` | src/pals/sys/use.c |
| pals | logs | `game_log_add_name` | src/pals/eve/faint.c |
| pals | meshing | `spawn_model_icon` | src/pals/fun/icon.c |
| pals | names | `name_text` | src/pals/fun/effects.c |
| pals | parts | `spawn_body_posed` | src/pals/fun/icon.c |
| pals | projectiles | `launch_projectile` | src/pals/fun/ball.c |
| pals | sharing | `share_is_copy` | src/pals/fun/target.c |
| pals | textures | `clone_texture_file_to_entity` | src/pals/ui/window.c |
| pals | vrays | `zox_raycast_type_none` | src/pals/pre/_.c |
| parts | geometry | `spawn_ui_line2` | src/parts/ins/parts_window.c |
| parts | meshing | `spawn_texture_from_vox` | src/parts/ins/realm.c |
| parts | names | `child_named` | src/parts/ins/chest.c |
| parts | stats | `add_source_stats` | src/parts/eve/stats.c |
| pickups | characters | `prefab_character3_player` | src/pickups/pre/_.c |
| pickups | events | `delay_event2` | src/pickups/fun/collision.c |
| pickups | logs | `game_log_add_name` | src/pickups/fun/collision.c |
| pickups | physics | `zox_default_gravity` | src/pickups/fun/body.c |
| pickups | stats | `experience_add` | src/pickups/fun/collision.c |
| pickups | vegetation | `grown_tree_height` | src/pickups/sys/drops.c |
| portals | physics | `physics3_up` | src/portals/sys/traverse.c |
| quests | characters | `get_player_character` | src/quests/fun/marker.c |
| quests | events | `delay_event` | src/quests/eve/action.c |
| quests | maps | `minimap_size` | src/quests/ui/ins/tracker.c |
| quests | markers | `spawn_marker` | src/quests/sys/marker.c |
| quests | names | `name_text` | src/quests/ui/fun/tracker.c |
| quests | particles | `spawn_particle3D_emitter` | src/quests/eve/action.c |
| quests | pickups | `give_or_drop_item` | src/quests/fun/reward.c |
| quests | saves | `save_identify_child` | src/quests/ins/user.c |
| quests | sounds | `spawn_jingle` | src/quests/eve/action.c |
| quests | textures | `files_hashmap_textures` | src/quests/ins/realm.c |
| skills | blocks | `BlockDamageUpdate` | src/skills/fun/damage.c |
| skills | geometry | `spawn_line3` | src/skills/auras/sys/collide.c |
| skills | logs | `game_log_add_name` | src/skills/fun/damage.c |
| skills | names | `name_text` | src/skills/ui/sys/tooltip.c |
| skills | players | `zox_player_state_playing` | src/skills/skills2/sys/auto.c |
| skills | saves | `save_identify_child` | src/skills/ins/user.c |
| skills | sharing | `share_is_copy` | src/skills/fun/damage.c |
| skills | sounds | `spawn_sound_effect` | src/skills/auras/sys/sounds.c |
| skills | textures | `files_hashmap_textures` | src/skills/ins/realm.c |
| sky | animations | `zox_lerp_float_ins` | src/sky/eve/_.c |
| sky | apps | `noskybox` | src/sky/sky2/sys/render.c |
| sky | realms | `realm_generating` | src/sky/sky3/sys/spawn.c |
| sky | textures | `spawn_texture_frame` | src/sky/sky2/ins/clouds.c |
| sky | weathers | `zox_wind` | src/sky/sky2/sys/clouds.c |
| stats | animations | `zox_animation_shrink` | src/stats/sys/death_animation.c |
| stats | bones | `get_skeleton` | src/stats/ui/ins/mugshot.c |
| stats | cameras | `zox_camera_state_first_person` | src/stats/sys/world_labels.c |
| stats | combat | `zox_combat_peace` | src/stats/sys/regen.c |
| stats | names | `name_text` | src/stats/sys/world_labels.c |
| stats | particles | `spawn_particle3D_emitter` | src/stats/sys/level_up.c |
| stats | physics | `movement_lock` | src/stats/sys/death.c |
| stats | realms | `realm_generating` | src/stats/sys/character.c |
| stats | rendering | `spawn_mesh3_clone` | src/stats/ui/ins/mugshot.c |
| stats | saves | `save_identify_child` | src/stats/ins/user.c |
| stats | sharing | `share_is_copy` | src/stats/fun/state.c |
| terrains | nodes | `StackData` | src/terrains/voxel/ins/graph_blocks.c |
| textures | apps | `zox_sdl_dispose_surface` | src/textures/io/fun/png.c |
| textures | colors | `find_color_pick` | src/textures/io/lines.c |
| textures | names | `name_is` | src/textures/io/lines.c |
| towns | characters | `prefab_character3_player` | src/towns/sys/start.c |
| towns | huds | `place_toast` | src/towns/eve/_.c |
| towns | mountains | `mountain_range_closing` | src/towns/fun/settled.c |
| towns | names | `generate_name` | src/towns/ins/elder_house.c |
| towns | terrains | `block_filler_voxel` | src/towns/sys/walls.c |
| towns | tunks | `prefab_tunk2` | src/towns/pre/_.c |
| turrets | colors | `find_color` | src/turrets/eve/shot.c |
| turrets | items | `chunk_edited` | src/turrets/fun/data.c |
| turrets | lights | `fetch_nearby_chunks` | src/turrets/sys/sight.c |
| turrets | physics | `physics3_rotation_turn` | src/turrets/fun/aim.c |
| turrets | players | `players_playing` | src/turrets/fun/level.c |
| turrets | projectiles | `user_shoot_point` | src/turrets/eve/shot.c |
| turrets | senses | `sense_line_clear` | src/turrets/sys/sight.c |
| turrets | skills | `spawn_user_skill` | src/turrets/ins/turret.c |
| ui | events | `delay_event` | src/ui/docks/sys/docks.c |
| ui | geometry | `spawn_ui_line2` | src/ui/widgets/ins/panel.c |
| ui | nodes | `StackRun` | src/ui/glyphs/pre/graph.c |
| ui | sounds | `spawn_sound_effect` | src/ui/fun/toggle.c |
| vegetation | blocks | `block_cube_blocks` | src/vegetation/fun/trees.c |
| vegetation | realms | `world_height` | src/vegetation/sys/chunks.c |
| vegetation | terrains | `block_filler_voxel` | src/vegetation/fun/trees.c |
| vodes | colors | `vary_color` | src/vodes/vodes3/sys/unique.c |
| vodes | events | `delay_event` | src/vodes/wares/eve/talk.c |
| vodes | logs | `game_log_add_name` | src/vodes/wares/fun/carry.c |
| vodes | names | `name_text` | src/vodes/wares/fun/price.c |
| vodes | pickups | `give_or_drop_item` | src/vodes/wares/fun/carry.c |
| vodes | saves | `save_identify_child` | src/vodes/chests/fun/open.c |
| vodes | slots | `spawn_slot_non_fragment` | src/vodes/chests/fun/open.c |
| vodes | terrains | `gravity_dirty_around` | src/vodes/activations/sys/activate.c |
| xr | colors | `color_to_color_rgb` | src/xr/fun/eye_render.c |
| xr | items | `block_is_solid_at` | src/xr/fun/body.c |
| xr | physics | `physics3_flatten` | src/xr/fun/body.c |
| xr | players | `zox_players` | src/xr/fun/body.c |
| xr | raycasts | `prefab_add_raycasts3D` | src/xr/pre/camera.c |
| xr | realms | `world_height_default` | src/xr/_.c |
| xr | sharing | `share` | src/xr/fun/eye_render.c |
| xr | streaming | `prefab_add_streamer` | src/xr/pre/camera.c |
