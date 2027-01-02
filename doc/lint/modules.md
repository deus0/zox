# What modules leave open, to look at

How much of a module others can get at, and what isn't where it's used. Fewer ways in is easier to change. It fails nothing. Written by
`bash bsh/lint/modules.sh --save`, do not edit.

- Which modules depend on many, and the links that hang on a name or two: [dependencies](dependencies.md)
- Asked of the engine, its tests, the samples and the games ([5] were there)

## Functions that could be private

[3642] functions only their own module names, and aren't `static`. A private one is `static`, what's left is what the module is for
([modules](../patterns/modules.md)). Not counted: one a macro names, and one there is for each graphics backend. Which ones:
`bash bsh/lint/modules.sh --list private ui`.

| Module | Open functions | Only it uses |
|---|---|---|
| ui | 475 | 304 |
| models | 251 | 155 |
| rendering | 195 | 146 |
| huds | 185 | 132 |
| vodes | 146 | 131 |
| graphics | 186 | 121 |
| editor | 123 | 114 |
| sounds | 148 | 103 |
| pals | 113 | 101 |
| apps | 108 | 94 |
| builder | 99 | 87 |
| bones | 125 | 76 |
| textures | 116 | 75 |
| chunks | 129 | 74 |
| controllers | 83 | 73 |
| skills | 91 | 73 |
| xr | 76 | 70 |
| terrains | 99 | 66 |
| _ | 186 | 65 |
| parts | 107 | 63 |
| characters | 89 | 59 |
| lights | 76 | 59 |
| meshing | 79 | 58 |
| saves | 111 | 56 |
| transforms | 70 | 56 |
| items | 95 | 55 |
| quests | 59 | 53 |
| stats | 69 | 49 |
| neurals | 48 | 45 |
| ai | 52 | 44 |
| geometry | 61 | 42 |
| inputs | 73 | 42 |
| towns | 39 | 37 |
| networking | 54 | 36 |
| musics | 55 | 35 |
| physics | 56 | 35 |
| nodes | 104 | 34 |
| npcs | 42 | 33 |
| actions | 35 | 32 |
| cameras | 51 | 32 |
| sharing | 39 | 27 |
| dialogues | 36 | 25 |
| logs | 28 | 24 |
| dungeons | 28 | 23 |
| particles | 27 | 23 |
| pickups | 26 | 23 |
| sky | 33 | 23 |
| games | 27 | 21 |
| maps | 27 | 21 |
| portals | 29 | 20 |
| plots | 21 | 19 |
| maths | 38 | 18 |
| turrets | 22 | 18 |
| blocks | 38 | 16 |
| animations | 27 | 15 |
| streaming | 19 | 15 |
| timing | 20 | 15 |
| colors | 38 | 14 |
| combat | 15 | 13 |
| levels | 18 | 13 |
| players | 17 | 13 |
| biomes | 13 | 12 |
| collections | 20 | 12 |
| continents | 14 | 12 |
| mountains | 12 | 12 |
| tunks | 14 | 12 |
| vrays | 15 | 12 |
| caves | 12 | 11 |
| platforms | 11 | 11 |
| senses | 11 | 10 |
| vegetation | 12 | 10 |
| regions | 17 | 9 |
| shapes | 31 | 9 |
| heights | 8 | 8 |
| settings | 18 | 8 |
| colliders | 9 | 7 |
| crafting | 6 | 6 |
| events | 8 | 6 |
| raycasts | 7 | 6 |
| realms | 10 | 6 |
| genetics | 11 | 5 |
| names | 11 | 5 |
| terminals | 13 | 5 |
| markers | 5 | 4 |
| projectiles | 12 | 4 |
| reload | 6 | 4 |
| achievements | 3 | 3 |
| slots | 19 | 3 |
| clans | 2 | 2 |
| classes | 2 | 2 |
| screens | 2 | 2 |
| space | 2 | 2 |
| stories | 2 | 2 |
| weathers | 2 | 2 |
| farming | 1 | 1 |
| jobs | 1 | 1 |
| lores | 1 | 1 |
| races | 1 | 1 |

## Used by one other module, not by their own

Maybe in the wrong module: where it's used it could be private, and a dependency can go with it. Right as they are: what starts something
up, and what only its owner should know how to do. Left out: the basics all use (`_`, `maths`, `collections`, `transforms`, `timing`).

| Name | Kind | In | Used by | Place |
|---|---|---|---|---|
| `BlockVoxOffset` | component | blocks | models | src/blocks/com/_.c |
| `TertiaryColor` | component | colors | models | src/colors/com/_.c |
| `SecondaryColorRGB` | component | colors | sky | src/colors/com/_.c |
| `CubeLineExtrude` | component | geometry | vrays | src/geometry/lines/lines3/com/_.c |
| `BrainNumbers` | component | neurals | editor | src/neurals/com/script.c |
| `Pendulum` | component | neurals | editor | src/neurals/com/pendulum.c |
| `PlotPaused` | component | plots | editor | src/plots/com/_.c |
| `ScreenOrientation` | component | screens | apps | src/screens/com/_.c |
| `FontSize` | component | ui | editor | src/ui/com/_.c |
| `player_action_ui_move` | function | actions | controllers | src/actions/ui/fun/_.c |
| `set_character3_npc` | function | ai | controllers | src/ai/fun/_.c |
| `spawn_shake_position` | function | animations | combat | src/animations/ins/_.c |
| `lerp_to_entity` | function | animations | pickups | src/animations/fun/lerp.c |
| `lerp_to_position` | function | animations | ui | src/animations/fun/lerp.c |
| `zox_toggle_fullscreen` | function | apps | controllers | src/apps/sys/settings.c |
| `zox_toggle_maximized` | function | apps | controllers | src/apps/sys/settings.c |
| `block_id` | function | blocks | chunks | src/blocks/fun/_.c |
| `realm_block_of_id` | function | blocks | chunks | src/blocks/fun/_.c |
| `spawn_block_texture` | function | blocks | dungeons | src/blocks/ins/single_texture.c |
| `place_blocks_add` | function | blocks | meshing | src/blocks/fun/place.c |
| `place_look` | function | blocks | meshing | src/blocks/fun/place.c |
| `block_sound_of` | function | blocks | terrains | src/blocks/fun/solids.c |
| `balance_shove` | function | bones | characters | src/bones/sys/balance.c |
| `skeleton_palm_out` | function | bones | pals | src/bones/ik/fun/palm.c |
| `bone_gives` | function | bones | terrains | src/bones/muscles/sys/bodies.c |
| `set_builder_group` | function | builder | bones | src/builder/io/lines.c |
| `spawn_build_now` | function | builder | levels | src/builder/ins/build.c |
| `zox_system_character3_move` | function | characters | controllers | src/characters/characters3/sys/_.c |
| `player_add_streamer` | function | characters | huds | src/characters/player_characters/fun/streamer.c |
| `slow_character2` | function | characters | skills | src/characters/characters2/fun/slow.c |
| `real_position_to_chunk_position1` | function | chunks | characters | src/chunks/chunks3/fun/positioning.c |
| `chunk_block_switched` | function | chunks | items | src/chunks/chunks3/edits/fun/switched.c |
| `chunk_takes_blocks` | function | chunks | items | src/chunks/chunks3/fun/chunk_voxels.c |
| `combine_flesh` | function | chunks | models | src/chunks/chunks3/sys/combine.c |
| `fill_octree` | function | chunks | models | src/chunks/chunks3/fun/voctree.c |
| `terrain_keep_edits` | function | chunks | terrains | src/chunks/chunks3/edits/fun/kept.c |
| `chunk_voxel_set_link` | function | chunks | vodes | src/chunks/chunks3/fun/voxel_links.c |
| `chunk_voxel_unlink` | function | chunks | vodes | src/chunks/chunks3/fun/voxel_links.c |
| `local_block_position_to_real_position` | function | chunks | vodes | src/chunks/chunks3/fun/positioning.c |
| `color_rgbs_merge` | function | colors | chunks | src/colors/fun/color_rgb.c |
| `find_color_match` | function | colors | models | src/colors/ins/color.c |
| `find_nearest_color_entity` | function | colors | models | src/colors/ins/color.c |
| `color_to_hsv` | function | colors | parts | src/colors/fun/hsv.c |
| `combat_present_hit` | function | combat | skills | src/combat/fun/_.c |
| `continent_area_read` | function | continents | towns | src/continents/fun/read.c |
| `game_saving_cancel` | function | games | huds | src/games/sys/state.c |
| `debug_linec` | function | geometry | ai | src/geometry/lines/lines3/fun/line.c |
| `spawn_capsule_mesh` | function | geometry | bones | src/geometry/capsules/ins/_.c |
| `spawn_ground_grid` | function | geometry | editor | src/geometry/lines/lines3/pre/ground.c |
| `spawn_ui_line2_v2` | function | geometry | plots | src/geometry/lines/lines2/ins/ui_line.c |
| `spawn_quad_lines` | function | geometry | vrays | src/geometry/lines/lines3/pre/quad.c |
| `vulkan_frame_end` | function | graphics | apps | src/graphics/vulkan/fun/frame.c |
| `vulkan_resize` | function | graphics | apps | src/graphics/vulkan/fun/target.c |
| `vulkan_set_vsync` | function | graphics | apps | src/graphics/vulkan/fun/target.c |
| `vulkan_surface_found` | function | graphics | apps | src/graphics/vulkan/fun/target.c |
| `vulkan_surface_lost` | function | graphics | apps | src/graphics/vulkan/fun/target.c |
| `vulkan_take_extent` | function | graphics | apps | src/graphics/vulkan/fun/target.c |
| `zox_frames_capture` | function | graphics | apps | src/graphics/fun/frames.c |
| `zox_gif_capture` | function | graphics | apps | src/graphics/fun/gif.c |
| `zox_gpu_share_block` | function | graphics | rendering | src/graphics/dat/shared_blocks.c |
| `zox_save_png_rgba` | function | graphics | textures | src/graphics/fun/png.c |
| `vulkan_bind_external_layer` | function | graphics | xr | src/graphics/vulkan/fun/external.c |
| `vulkan_bind_external_target` | function | graphics | xr | src/graphics/vulkan/fun/external.c |
| `vulkan_external_submit` | function | graphics | xr | src/graphics/vulkan/fun/external.c |
| `vulkan_frame_finish` | function | graphics | xr | src/graphics/vulkan/fun/frame.c |
| `vulkan_sim_views` | function | graphics | xr | src/graphics/vulkan/fun/views.c |
| `vulkan_sim_views_copy` | function | graphics | xr | src/graphics/vulkan/fun/views.c |
| `zox_gpu_views_blit` | function | graphics | xr | src/graphics/opengl/fun/multiview.c |
| `zox_gpu_views_end` | function | graphics | xr | src/graphics/opengl/fun/multiview.c |
| `spawn_datagrid_tabs` | function | huds | quests | src/huds/ins/datagrid.c |
| `spawn_datagrid` | function | huds | stats | src/huds/ins/datagrid.c |
| `touch_place_statbars` | function | huds | stats | src/huds/ins/touch.c |
| `get_button_click_state` | function | inputs | apps | src/inputs/fun/click_state.c |
| `spawn_gamepad_new` | function | inputs | apps | src/inputs/pre/gamepad.c |
| `zox_systems_input_actions` | function | inputs | players | src/inputs/sys/actions.c |
| `keyboard_key_released` | function | inputs | ui | src/inputs/fun/keyboard.c |
| `keyboard_take_keys` | function | inputs | ui | src/inputs/fun/keyboard.c |
| `item_held_size` | function | items | actions | src/items/ins/item_vox.c |
| `item_mesh_held_offset` | function | items | actions | src/items/ins/item_vox.c |
| `item_place_fits` | function | items | actions | src/items/sys/activate.c |
| `multi_block_removed` | function | items | pickups | src/items/fun/multi_block.c |
| `light_voxel_opened` | function | lights | vodes | src/lights/lights3/fun/openings.c |
| `light_voxel_shut` | function | lights | vodes | src/lights/lights3/fun/openings.c |
| `spawn_marker` | function | markers | quests | src/markers/ins/marker.c |
| `get_model_bounds` | function | models | characters | src/models/fun/_.c |
| `spawn_vox_cloned_child` | function | models | characters | src/models/ins/vox_children.c |
| `spawn_vox_combined_child` | function | models | characters | src/models/ins/vox_children.c |
| `potion_model_run` | function | models | items | src/models/ins/potion.c |
| `spawn_model_nodegraph_potion` | function | models | items | src/models/ins/potion.c |
| `model_cut_from` | function | models | parts | src/models/flesh/sys/cut.c |
| `spawn_node_model_fit` | function | models | parts | src/models/ins/node.c |
| `spawn_node_model_hollow` | function | models | parts | src/models/ins/node.c |
| `spawn_node_model_hollow_shape` | function | models | parts | src/models/ins/node.c |
| `wear_fit` | function | models | parts | src/models/wear/fun/find.c |
| `chest_mask_part` | function | models | vodes | src/models/fun/furniture.c |
| `limbs_body_end` | function | models | vodes | src/models/limbs/ins/body.c |
| `spawn_block_vox` | function | models | vodes | src/models/ins/block.c |
| `spawn_block_vox_instanced` | function | models | vodes | src/models/ins/block_instanced.c |
| `vox_gap_pieces` | function | models | vodes | src/models/fun/gaps.c |
| `vox_gap_sites` | function | models | vodes | src/models/fun/gaps.c |
| `vox_gaps_hit` | function | models | vodes | src/models/fun/gaps.c |
| `vox_piece_voxels` | function | models | vodes | src/models/fun/gaps.c |
| `music_solo` | function | musics | editor | src/musics/fun/music.c |
| `music_solo_end` | function | musics | editor | src/musics/fun/music.c |
| `play_menu_music` | function | musics | huds | src/musics/fun/music.c |
| `generate_grim_name` | function | names | dungeons | src/names/sys/generate.c |
| `net_browse_end` | function | networking | huds | src/networking/fun/rooms.c |
| `net_room_players` | function | networking | huds | src/networking/fun/rooms.c |
| `net_drop` | function | networking | sharing | src/networking/fun/rooms.c |
| `net_next_loose` | function | networking | sharing | src/networking/fun/loose.c |
| `net_put_loose` | function | networking | sharing | src/networking/fun/loose.c |
| `graph_has_step` | function | nodes | blocks | src/nodes/fun/stack.c |
| `node_number_step` | function | nodes | builder | src/nodes/fun/numbers.c |
| `node_values_given` | function | nodes | builder | src/nodes/fun/numbers.c |
| `nodegraph_reread` | function | nodes | builder | src/nodes/io/load.c |
| `insert_node_before` | function | nodes | editor | src/nodes/fun/graph.c |
| `remove_node` | function | nodes | editor | src/nodes/fun/graph.c |
| `node_graph_runs` | function | nodes | sounds | src/nodes/fun/run.c |
| `node_run_end` | function | nodes | sounds | src/nodes/fun/run.c |
| `node_run_making` | function | nodes | sounds | src/nodes/fun/run.c |
| `spawn_node_run` | function | nodes | sounds | src/nodes/fun/run.c |
| `node_sub_graph` | function | nodes | textures | src/nodes/fun/sub.c |
| `spawn_node_output_in_place` | function | nodes | textures | src/nodes/fun/graph.c |
| `npc_keep` | function | npcs | pals | src/npcs/fun/kept.c |
| `npc_let_go` | function | npcs | pals | src/npcs/fun/kept.c |
| `spawn_body_posed` | function | parts | pals | src/parts/fun/pose.c |
| `physics3_box_move` | function | physics | terrains | src/physics/physics3/collisions3/fun/box.c |
| `physics3_box_push` | function | physics | terrains | src/physics/physics3/collisions3/fun/box.c |
| `physics3_box_settle` | function | physics | terrains | src/physics/physics3/collisions3/fun/box.c |
| `drop_slot_item` | function | pickups | actions | src/pickups/ins/drop.c |
| `unjoin_player` | function | players | huds | src/players/fun/_.c |
| `spawn_plot_graph` | function | plots | editor | src/plots/pre/plot_graph.c |
| `portal_open_in` | function | portals | skills | src/portals/ins/_.c |
| `portal_surface_fit` | function | portals | skills | src/portals/fun/surface.c |
| `spawn_projectile` | function | projectiles | skills | src/projectiles/ins/_.c |
| `spawn_projectile2` | function | projectiles | skills | src/projectiles/ins/_.c |
| `spawn_projectile_model` | function | projectiles | skills | src/projectiles/ins/_.c |
| `user_aim_way` | function | projectiles | skills | src/projectiles/fun/shoot_point.c |
| `user_shoot_point2` | function | projectiles | skills | src/projectiles/fun/shoot_point2.c |
| `region_zones_place_circle` | function | regions | mountains | src/regions/fun/zones.c |
| `tunk_position_to_region_position` | function | regions | terrains | src/regions/fun/_.c |
| `block_position_to_region_position` | function | regions | towns | src/regions/fun/_.c |
| `mesh_clones_move` | function | rendering | bones | src/rendering/rendering3/fun/clones.c |
| `mesh_clone_follow` | function | rendering | items | src/rendering/rendering3/fun/clones.c |
| `clear_mesh` | function | rendering | meshing | src/rendering/fun/mesh_indicies2.c |
| `mesh_clones_sync_gpu` | function | rendering | meshing | src/rendering/rendering3/fun/clones.c |
| `prefab_set_mesh_vertices_float` | function | rendering | sky | src/rendering/fun/mesh.c |
| `set_camera_fog_color` | function | rendering | sky | src/rendering/dat/camera_renderer.c |
| `element3_draw` | function | rendering | ui | src/rendering/rendering3/fun/element3.c |
| `element3_draw_begin` | function | rendering | ui | src/rendering/rendering3/fun/element3.c |
| `element3_draw_end` | function | rendering | ui | src/rendering/rendering3/fun/element3.c |
| `element3_draw_pass` | function | rendering | ui | src/rendering/rendering3/fun/element3.c |
| `element3_prepare` | function | rendering | ui | src/rendering/rendering3/fun/element3.c |
| `load_file_struct_prefix` | function | saves | characters | src/saves/fun/load.c |
| `save_member_changed` | function | saves | characters | src/saves/fun/journal.c |
| `get_folder_name` | function | saves | huds | src/saves/pathing/fun/dir.c |
| `get_save_games` | function | saves | huds | src/saves/pathing/fun/game.c |
| `realm_info_played` | function | saves | huds | src/saves/fun/realm_info.c |
| `realm_played_text` | function | saves | huds | src/saves/fun/realm_info.c |
| `realm_seed_from_text` | function | saves | huds | src/saves/fun/realm_info.c |
| `reset_settings` | function | settings | huds | src/settings/fun/reset.c |
| `shape3_uses_occupancy` | function | shapes | models | src/shapes/shapes3/fun/_.c |
| `shape3_visit_boxes` | function | shapes | models | src/shapes/shapes3/fun/_.c |
| `shape3_visit_occupied` | function | shapes | models | src/shapes/shapes3/fun/_.c |
| `spawn_shape3_box_edges` | function | shapes | models | src/shapes/shapes3/ins/_.c |
| `spawn_shape3_inset` | function | shapes | parts | src/shapes/shapes3/ins/_.c |
| `shape2_depth` | function | shapes | textures | src/shapes/shapes2/fun/_.c |
| `shape2_depth_whole` | function | shapes | textures | src/shapes/shapes2/fun/_.c |
| `shape2_union_add` | function | shapes | textures | src/shapes/shapes2/ins/_.c |
| `spawn_shape2_union` | function | shapes | textures | src/shapes/shapes2/ins/_.c |
| `share_open` | function | sharing | controllers | src/sharing/fun/entries.c |
| `request_sky_blend` | function | sky | biomes | src/sky/fun/colors.c |
| `is_slot_children_empty` | function | slots | parts | src/slots/fun/_.c |
| `is_slot_parent_empty` | function | slots | parts | src/slots/fun/_.c |
| `zox_mixer_stream` | function | sounds | apps | src/sounds/mix/output.c |
| `spawn_footstep_sound` | function | sounds | characters | src/sounds/bop/hits.c |
| `spawn_character_hit_sound` | function | sounds | combat | src/sounds/bop/hits.c |
| `spawn_voice_syllable` | function | sounds | dialogues | src/sounds/bop/voice.c |
| `find_note_index` | function | sounds | musics | src/sounds/wav/note_frequencies.c |
| `spawn_instruments` | function | sounds | musics | src/sounds/bop/instrument_entities.c |
| `spawn_sound_effect_data_at` | function | sounds | pals | src/sounds/fun/effects.c |
| `spawn_coin_clink` | function | sounds | pickups | src/sounds/fun/effects.c |
| `spawn_break_sound_at` | function | sounds | vodes | src/sounds/bop/hits.c |
| `spawn_hit_sound_at` | function | sounds | vodes | src/sounds/bop/hits.c |
| `change_stat_state` | function | stats | skills | src/stats/fun/state.c |
| `get_realm_regen_of` | function | stats | vodes | src/stats/fun/links.c |
| `spawn_terminal_stdio` | function | terminals | huds | src/terminals/ins/stdio.c |
| `tile_line_clear` | function | terrains | senses | src/terrains/chunks2/fun/sight.c |
| `spawn_prefab_texture_noise` | function | textures | blocks | src/textures/pre/noise_texture.c |
| `spawn_prefab_texture_water` | function | textures | blocks | src/textures/pre/noise_texture.c |
| `spawn_texture_dirt` | function | textures | blocks | src/textures/pre/dirt_texture.c |
| `spawn_texture_filename` | function | textures | blocks | src/textures/io/pre/texture.c |
| `spawn_tilemap` | function | textures | blocks | src/textures/pre/tilemap.c |
| `find_texture_for` | function | textures | builder | src/textures/io/lines.c |
| `spawn_texture_graph_skull` | function | textures | dungeons | src/textures/ins/graph.c |
| `add_texture_outline` | function | textures | meshing | src/textures/fun/outline.c |
| `texture_flatten` | function | textures | meshing | src/textures/fun/outline.c |
| `set_block_texture_outline` | function | textures | models | src/textures/ins/graph.c |
| `spawn_texture_graph_doorway` | function | textures | towns | src/textures/ins/graph.c |
| `town_middle_in` | function | towns | npcs | src/towns/fun/town.c |
| `text_truncate` | function | ui | dialogues | src/ui/texts/fun/character.c |
| `context_menu_target` | function | ui | editor | src/ui/widgets/ins/context_menu.c |
| `dock_tab_find` | function | ui | editor | src/ui/docks/fun/tabs.c |
| `item_list_set_disabled` | function | ui | editor | src/ui/widgets/ins/item_list.c |
| `make_list_pannable` | function | ui | editor | src/ui/widgets/fun/pan.c |
| `pan_view_apply` | function | ui | editor | src/ui/widgets/fun/pan.c |
| `pan_view_set_zoom` | function | ui | editor | src/ui/widgets/fun/pan.c |
| `set_fold_arrow` | function | ui | editor | src/ui/widgets/ins/fold_arrow.c |
| `spawn_context_menu` | function | ui | editor | src/ui/widgets/ins/context_menu.c |
| `spawn_fold_arrow` | function | ui | editor | src/ui/widgets/ins/fold_arrow.c |
| `spawn_menubar` | function | ui | editor | src/ui/widgets/ins/menubar.c |
| `spawn_menubar_menu` | function | ui | editor | src/ui/widgets/ins/menubar.c |
| `spawn_pan_grid` | function | ui | editor | src/ui/widgets/ins/panel.c |
| `spawn_panel_socket` | function | ui | editor | src/ui/widgets/ins/panel.c |
| `spawn_panel_wire` | function | ui | editor | src/ui/widgets/ins/panel.c |
| `spawn_styled_panel_field` | function | ui | editor | src/ui/widgets/ins/panel.c |
| `spawn_window_list_at` | function | ui | editor | src/ui/windows/ins/list.c |
| `spawn_window_search_button` | function | ui | editor | src/ui/windows/ins/search.c |
| `window_header_icon` | function | ui | editor | src/ui/windows/ins/header.c |
| `window_search_get` | function | ui | editor | src/ui/windows/sys/search.c |
| `window_search_match` | function | ui | editor | src/ui/windows/sys/search.c |
| `data_ui_return_held` | function | ui | huds | src/ui/containers/fun/transfer.c |
| `spawn_canvas_overlay` | function | ui | huds | src/ui/widgets/ins/overlay.c |
| `spawn_mouse_icon` | function | ui | huds | src/ui/widgets/ins/icon_mouse.c |
| `spawn_prefab_tooltip` | function | ui | huds | src/ui/tooltips/pre/_.c |
| `spawn_window_grid` | function | ui | huds | src/ui/windows/ins/grid.c |
| `toggle_group_add` | function | ui | huds | src/ui/widgets/fun/toggle_group.c |
| `tooltip_scale` | function | ui | huds | src/ui/tooltips/fun/_.c |
| `trigger_canvas_fade_in` | function | ui | huds | src/ui/canvas2/fun/fading.c |
| `trigger_canvas_fade_transition` | function | ui | huds | src/ui/canvas2/fun/fading.c |
| `trigger_canvas_half_fade` | function | ui | huds | src/ui/canvas2/fun/fading.c |
| `data_ui_can_pickup` | function | ui | items | src/ui/containers/fun/transfer.c |
| `block_use_aimed` | function | vodes | controllers | src/vodes/activations/sys/activate.c |
| `block_ware_places` | function | vodes | towns | src/vodes/wares/fun/_.c |
| `spawn_ware` | function | vodes | towns | src/vodes/wares/fun/_.c |
| `ware_sold` | function | vodes | towns | src/vodes/wares/fun/_.c |

## Systems that ask for more than 8 components

One that asks for many often does several things, each could be a system.

| System | Components | Place |
|---|---|---|
| `arm_control_system` | 16 | src/bones/sys/arm_control.c |
| `vox_crack_system` | 12 | src/models/sys/crack.c |
| `chunk_gpu_mesh_count_system` | 11 | src/lights/lights3/sys/gpu_mesh.c |
| `chunk_colors_build_system` | 10 | src/meshing/meshing3/sys/build_colored.c |
| `door_swing_system` | 10 | src/vodes/doors/sys/swing.c |
| `render_material2_system` | 10 | src/rendering/rendering2/sys/render_basic.c |
| `terrain_characters_spawn_system` | 10 | src/npcs/sys/spawn.c |
| `brain_act_system` | 9 | src/neurals/sys/brain.c |
| `character2_flow_system` | 9 | src/characters/characters2/sys/flow.c |
| `character3_move_system` | 9 | src/characters/characters3/sys/move.c |
| `cluster_credit_system` | 9 | src/neurals/sys/cluster_credit.c |
| `crack_texture_system` | 9 | src/textures/sys/crack.c |
| `dark_light_system` | 9 | src/lights/lights3/sys/dark.c |
| `feet_plant_system` | 9 | src/bones/ik/sys/feet.c |
| `glyph_spawn_system` | 9 | src/ui/texts/sys/spawn.c |
| `net_journal_receive_system` | 9 | src/networking/sys/journal.c |
| `text_glyph_map_system` | 9 | src/ui/texts/sys/glyph_map.c |
| `textured_transparent_render_system` | 9 | src/rendering/rendering3/sys/textured_render.c |
| `town_roads_system` | 9 | src/towns/sys/roads.c |
| `turret_aim_system` | 9 | src/turrets/sys/aim.c |
| `voxel_light_system` | 9 | src/lights/lights3/sys/editing.c |
