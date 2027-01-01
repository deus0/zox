# Tests that wait for a time, to fix

Tests that go on after some seconds or frames, not once what they wait for is there. Enough on a fast machine alone, not on a loaded one:
they're the first to look at when one fails now and then. How to fix one: [tests](../engine/tests.md). Written by
`bash bsh/lint/style.sh --waits`, do not edit.

- `lint_style` fails on a new one. Found by the names: a clock (`t < 2`), or a count (`frames`, `frame`, `ticks`, `step`, `wait`) against a number
- Not counted: a limit past 100 frames where a test gives up, and a few frames in a row of nothing changing (`settled >= 3`)
- One that measures over a time or presses a key for some frames can be right as it is

| Test | Waits | In seconds | In frames | What |
|---|---|---|---|---|
| src/xr/tst/menu.c | 14 | 1 | 13 | `xr_menu_frames == 25`, `xr_menu_frames > 30`, `xr_menu_frames > 10`, `xr_menu_frames == 60`, `xr_menu_frames > 60`, `xr_menu_frames < 4`, `xr_menu_frames < 6`, `xr_play_frames >= 20`, `xr_play_frames < 24`, `xr_play_frames >= 30`, `xr_play_frames >= 60`, `xr_play_frames < 120`, `xr_play_time < 5` |
| src/controllers/tst/third_person_inputs.c | 12 | 1 | 11 | `tpi_frames < 9`, `tpi_frames < 30`, `tpi_frames < 20`, `tpi_time < 1.5`, `tpi_frames < 5`, `tpi_frames < 40`, `tpi_frames < 10` |
| src/editor/tst/nodegraph_view.c | 12 | 0 | 12 | `frames < 3`, `frames > 30`, `frames < 4`, `frames < 8` |
| src/sharing/tst/moves.c | 11 | 0 | 11 | `frame < 60`, `frame >= 60` |
| src/controllers/tst/touch_play.c | 8 | 1 | 7 | `tp_frames < 5`, `tp_frames < 20`, `tp_walk_time < 2.0`, `tp_frames < 40` |
| src/rendering/tst/gpu_restore.c | 7 | 0 | 7 | `gra_frames < 60`, `gra_frames < 10`, `gr_frames < 5`, `gr_frames < 10`, `gr_ready_frames < 2`, `gr_frames < 2` |
| src/xr/tst/list_scroll.c | 7 | 0 | 7 | `xr_scroll_frames <= 30`, `xr_scroll_frames > 30`, `xr_scroll_frames < 10`, `xr_scroll_frames > 60`, `xr_scroll_frames >= 10`, `xr_scroll_frames < 20`, `xr_scroll_frames > 50` |
| src/controllers/tst/touch_punch.c | 6 | 2 | 4 | `tpu_frames < 5`, `tpu_frames < 20`, `t < 1.5`, `tpu_frames < 10`, `tpu_frames < 12` |
| src/neurals/tst/neurons.c | 6 | 0 | 6 | `frame == 10`, `frame == 12`, `frame == 15`, `frame >= 15`, `frame < 10`, `frame < 12` |
| src/controllers/tst/view_hits.c | 5 | 5 | 0 | `t < 0.6`, `t < 1.5`, `t < 0.2`, `t < 1` |
| src/vodes/activations/tst/gravity_cube.c | 5 | 2 | 3 | `gc_time < 3`, `gc_frames < 60`, `gc_frames < 600` |
| src/controllers/tst/touch_actions.c | 4 | 0 | 4 | `ta_frames < 3`, `ta_frames == 10`, `ta_frames == 60` |
| src/huds/tst/options_tabs.c | 4 | 0 | 4 | `otabs_video_frames < 10`, `otabs_video_frames < 60` |
| src/ui/render_textures/tst/cameras.c | 4 | 0 | 4 | `viewport_frames < 10`, `viewport_frames < 60`, `viewport_frames >= 60` |
| src/ui/texts/tst/_.c | 4 | 0 | 4 | `text_frames < 60`, `scale_frames < 60`, `scale_started < 2`, `fit_frames >= 10` |
| src/vodes/vodes3/tst/block_break.c | 4 | 0 | 4 | `break_frames < 30`, `break_frames < 180`, `break_clear_frames < 5` |
| src/bones/tst/skeleton_arms_step.c | 3 | 0 | 3 | `skeleton_arms_frames < 0`, `skeleton_arms_step >= 20` |
| src/controllers/tst/gamepad_reconnect.c | 3 | 3 | 0 | `t < 0.1`, `t < 2`, `t < 0.3` |
| src/controllers/tst/player_camera.c | 3 | 3 | 0 | `t < 0.1` |
| src/controllers/tst/player_game_saves.c | 3 | 3 | 0 | `pgs_time < 2`, `pgs_time < 3` |
| src/controllers/tst/punch.c | 3 | 0 | 3 | `punch_frames < 120`, `punch_frames < 2` |
| src/controllers/tst/tooltip_flick.c | 3 | 0 | 3 | `tf_frames < 24`, `tf_frames < 84` |
| src/editor/tst/hierarchy_spawned.c | 3 | 0 | 3 | `step < 40`, `step == 40`, `step < 160` |
| src/editor/tst/inspector_shrink.c | 3 | 0 | 3 | `step < 20`, `step == 20`, `step < 50` |
| src/huds/tst/options_disabled.c | 3 | 0 | 3 | `odisabled_frames < 120`, `odisabled_frames < 20` |
| src/npcs/tst/body_sim.c | 3 | 0 | 3 | `body_sim_frames < 60`, `body_sim_frames < 30`, `body_sim_frames > 60` |
| src/npcs/tst/npcs_after_load.c | 3 | 0 | 3 | `nal_spawned < 8`, `nal_arrived < 30`, `nal_streamed < 8` |
| src/parts/tst/body_views.c | 3 | 0 | 3 | `body_views_frames < 5`, `body_views_frames < 60`, `body_views_frames < 20` |
| src/physics/tst/long_frame.c | 3 | 0 | 3 | `lf_frames < 10`, `lf_frames <= 10` |
| src/timing/tst/_.c | 3 | 0 | 3 | `clock_frames >= 30`, `clock_frames >= 10`, `life_frames >= 10` |
| src/towns/tst/town_maps.c | 3 | 1 | 2 | `town_fixture_maps_frames <= 300`, `t < 256`, `homes_frames <= 300` |
| src/ui/tooltips/tst/back_to_back.c | 3 | 0 | 3 | `frames < 60` |
| src/ui/widgets/tst/_.c | 3 | 0 | 3 | `input_frames < 30`, `input_frames >= 30` |
| src/ui/widgets/tst/pan_view.c | 3 | 0 | 3 | `frames < 3`, `frames < 4` |
| src/ui/widgets/tst/sdl_text.c | 3 | 0 | 3 | `sdl_text_frames < 6`, `sdl_text_frames < 30` |
| src/ui/windows/tst/toggle_group.c | 3 | 0 | 3 | `frames < 4`, `frames < 30` |
| src/vodes/signs/tst/words.c | 3 | 0 | 3 | `frames < 300`, `frames < 10` |
| src/xr/tst/lean.c | 3 | 0 | 3 | `xr_body_frames == 448`, `xr_body_frames == 478`, `xr_body_frames == 668` |
| src/apps/sdl/tst/alt_tab.c | 2 | 0 | 2 | `sat_frames < 2`, `sat_frames < 120` |
| src/apps/sdl/tst/core.c | 2 | 0 | 2 | `sdl_frames < 60`, `sdl_frames >= 60` |
| src/apps/sdl/tst/touch.c | 2 | 0 | 2 | `st_frames < 10` |
| src/apps/sdl/tst/vulkan_surface.c | 2 | 0 | 2 | `svs_waited >= 10` |
| src/controllers/tst/free_roam_pose.c | 2 | 2 | 0 | `t < 1.5`, `t < 1` |
| src/editor/tst/nodegraph_sounds.c | 2 | 0 | 2 | `frames < 8` |
| src/geometry/tst/filter.c | 2 | 0 | 2 | `filter_frames <= 10`, `filter_frames < 10` |
| src/huds/tst/menus.c | 2 | 0 | 2 | `frames >= 60` |
| src/huds/tst/mouse.c | 2 | 0 | 2 | `mouse_frames < 120` |
| src/huds/tst/split_screen.c | 2 | 0 | 2 | `sscreen_frames <= 120` |
| src/huds/tst/tooltip_blink.c | 2 | 0 | 2 | `tb_frames < 120`, `tb_frames < 60` |
| src/items/tst/block_data_queue.c | 2 | 0 | 2 | `bdq_frames < 120` |
| src/items/tst/furniture_fillers.c | 2 | 0 | 2 | `ffill_frames < 120` |
| src/items/tst/ground_removed.c | 2 | 0 | 2 | `ground_frames < 120` |
| src/items/tst/vode_edits_perf.c | 2 | 0 | 2 | `pve_frames < 600`, `pve_frames < 10` |
| src/items/tst/vode_links.c | 2 | 0 | 2 | `frames < 300`, `vl_frames < 300` |
| src/items/tst/vode_links_stream.c | 2 | 0 | 2 | `vls_frames < 1200`, `vls_frames < 300` |
| src/neurals/tst/text.c | 2 | 0 | 2 | `frame > 50` |
| src/npcs/tst/balance_fall.c | 2 | 0 | 2 | `balance_fall_frame > 40`, `balance_fall_frame < 300` |
| src/npcs/tst/body_joints.c | 2 | 0 | 2 | `body_joints_frames == 60`, `body_joints_frames == 61` |
| src/npcs/tst/npc_attacks.c | 2 | 0 | 2 | `attack_void_frames >= 12` |
| src/npcs/tst/npc_feel.c | 2 | 2 | 0 | `t < 8`, `t < 4` |
| src/parts/tst/handling_views.c | 2 | 0 | 2 | `frames < 60`, `frames >= 60` |
| src/portals/tst/dispose.c | 2 | 0 | 2 | `pds_frames < 20` |
| src/skills/tst/burn_death.c | 2 | 0 | 2 | `bd_frame == 10`, `bd_frame == 20` |
| src/skills/tst/play_dead.c | 2 | 0 | 2 | `pd_frames < 10`, `pd_at < 0.3` |
| src/stats/tst/experience.c | 2 | 0 | 2 | `kill_frames > 60`, `kill_frames > 70` |
| src/terrains/voxel/tst/chunk_mesh_flicker.c | 2 | 0 | 2 | `dip_frame > 15`, `cmf_frames > 10` |
| src/terrains/voxel/tst/lod_flyby.c | 2 | 0 | 2 | `flyby_frames == 40`, `frames > 20` |
| src/terrains/voxel/tst/perf.c | 2 | 0 | 2 | `perf_settled_frames < 3` |
| src/terrains/voxel/tst/stream_unload.c | 2 | 0 | 2 | `unload_frames < 10`, `tdelete_frames < 120` |
| src/terrains/voxel/tst/water_splash.c | 2 | 0 | 2 | `splash_frames < 60`, `splash_frames < 12` |
| src/textures/tst/restore.c | 2 | 0 | 2 | `tr_frames < 60` |
| src/towns/tst/sea.c | 2 | 1 | 1 | `shot_time < 0.5`, `lake_streamed < 4` |
| src/ui/texts/tst/recolor.c | 2 | 0 | 2 | `trc_frames < 5`, `trc_frames < 20` |
| src/ui/tooltips/tst/gone.c | 2 | 0 | 2 | `tg_frames < 60`, `tg_frames >= 60` |
| src/ui/widgets/tst/icon_clone.c | 2 | 0 | 2 | `frame == 15`, `frame < 30` |
| src/_/tst/_.c | 1 | 0 | 1 | `frames < 0` |
| src/bones/tst/locomotion.c | 1 | 0 | 1 | `steps > 20` |
| src/bones/tst/locomotion_shoved.c | 1 | 1 | 0 | `t < 1` |
| src/caves/tst/carve.c | 1 | 0 | 1 | `cc_frames < 4` |
| src/characters/tst/doorway.c | 1 | 0 | 1 | `gap_frames > 60` |
| src/characters/tst/swim.c | 1 | 1 | 0 | `swim_time < 5` |
| src/controllers/tst/camera_walk.c | 1 | 0 | 1 | `cw_frame > 90` |
| src/controllers/tst/jump_tap.c | 1 | 1 | 0 | `t < 1.1` |
| src/controllers/tst/jump_uneven.c | 1 | 0 | 1 | `ju_frames > 40` |
| src/controllers/tst/physics_turn.c | 1 | 1 | 0 | `pt_time < 3` |
| src/controllers/tst/split.c | 1 | 0 | 1 | `split_frames < 120` |
| src/controllers/tst/walk_bob.c | 1 | 1 | 0 | `t < 0.1` |
| src/controllers/tst/walk_view.c | 1 | 1 | 0 | `t < 0.1` |
| src/dialogues/tst/resize.c | 1 | 0 | 1 | `began < 5` |
| src/dungeons/tst/states.c | 1 | 0 | 1 | `dcs_frames < 5` |
| src/editor/tst/music_editor.c | 1 | 0 | 1 | `frames < 4` |
| src/editor/tst/title_icon.c | 1 | 0 | 1 | `wait >= 60` |
| src/geometry/lines/lines2/tst/render.c | 1 | 0 | 1 | `frames >= 10` |
| src/geometry/lines/lines3/tst/_.c | 1 | 1 | 0 | `lines_start_time < 0.6` |
| src/huds/tst/exit.c | 1 | 0 | 1 | `exit_frames < 30` |
| src/huds/tst/mouse_leave.c | 1 | 0 | 1 | `ml_frames < 120` |
| src/huds/tst/options.c | 1 | 0 | 1 | `options_frames < 120` |
| src/huds/tst/realm_forget.c | 1 | 0 | 1 | `realm_forget_frames < 2` |
| src/huds/tst/realm_info.c | 1 | 0 | 1 | `realm_info_frames < 120` |
| src/huds/tst/realm_name.c | 1 | 0 | 1 | `rname_frames < 120` |
| src/huds/tst/scroll.c | 1 | 0 | 1 | `scroll_frames < 60` |
| src/huds/tst/terminal_wheel.c | 1 | 0 | 1 | `frames < 60` |
| src/huds/tst/tooltips.c | 1 | 0 | 1 | `tooltips_frames < 120` |
| src/maps/tst/menu_map.c | 1 | 0 | 1 | `frames < 60` |
| src/maps/tst/npc_markers.c | 1 | 0 | 1 | `nm_frames >= 12` |
| src/neurals/tst/clusters.c | 1 | 0 | 1 | `frame >= 40` |
| src/neurals/tst/growth.c | 1 | 0 | 1 | `frame > 10` |
| src/neurals/tst/paces.c | 1 | 0 | 1 | `frame >= 10` |
| src/nodes/tst/_.c | 1 | 0 | 1 | `nodes_frames > 60` |
| src/npcs/tst/block_vox_hits.c | 1 | 0 | 1 | `bvhits_frames < 3600` |
| src/npcs/tst/dialogue_aim.c | 1 | 0 | 1 | `daim_frames < 600` |
| src/npcs/tst/find_quest.c | 1 | 0 | 1 | `find_frames < 60` |
| src/npcs/tst/furniture_rotation.c | 1 | 0 | 1 | `frot_frames < 600` |
| src/npcs/tst/npc_talk.c | 1 | 0 | 1 | `talk_frames < 240` |
| src/npcs/tst/quest_dialogue.c | 1 | 0 | 1 | `qd_frames < 60` |
| src/npcs/tst/settings_apply.c | 1 | 0 | 1 | `settings_frames > 10` |
| src/particles/particles3/tst/fade_fps.c | 1 | 0 | 1 | `frame >= 20` |
| src/parts/tst/arm_length.c | 1 | 0 | 1 | `arm_length_frames < 5` |
| src/parts/tst/feet_removed.c | 1 | 0 | 1 | `feetr_frames < 5` |
| src/parts/tst/punch_views.c | 1 | 1 | 0 | `t < 0` |
| src/pickups/tst/vox_item.c | 1 | 0 | 1 | `dvi_frames < 300` |
| src/quests/tst/reward_drop.c | 1 | 0 | 1 | `step == 12` |
| src/rendering/cameras/post_processing/tst/_.c | 1 | 0 | 1 | `noise_frames >= 10` |
| src/skills/tst/aura_particles.c | 1 | 0 | 1 | `aura_frames < 30` |
| src/sounds/tst/_.c | 1 | 0 | 1 | `sound_frames >= 10` |
| src/terrains/tst/gpu_restore_game.c | 1 | 0 | 1 | `grg_frames < 600` |
| src/terrains/tst/mesh_fade.c | 1 | 0 | 1 | `mfade_frames < 3` |
| src/terrains/voxel/tst/block_frames.c | 1 | 1 | 0 | `t < 4` |
| src/terrains/voxel/tst/glow_relight.c | 1 | 0 | 1 | `frames >= 10` |
| src/terrains/voxel/tst/oil.c | 1 | 1 | 0 | `oil_time < 20` |
| src/terrains/voxel/tst/stream_seams_world.c | 1 | 0 | 1 | `seamsw_frames < 10` |
| src/terrains/voxel/tst/world_only.c | 1 | 0 | 1 | `world_frames < 5` |
| src/textures/tst/border.c | 1 | 0 | 1 | `tb_frames < 4` |
| src/textures/tst/graph.c | 1 | 0 | 1 | `tg_frames < 4` |
| src/textures/tst/nodes.c | 1 | 0 | 1 | `tn_frames < 6` |
| src/towns/tst/home_ground.c | 1 | 0 | 1 | `empty_frames > 60` |
| src/towns/tst/map_markers.c | 1 | 0 | 1 | `tm_frames >= 12` |
| src/towns/tst/sea_faces.c | 1 | 0 | 1 | `seaf_begin < 8` |
| src/towns/tst/town_furniture.c | 1 | 0 | 1 | `wl_frames < 30` |
| src/ui/glyphs/tst/_.c | 1 | 1 | 0 | `t < 0` |
| src/ui/render_textures/tst/post_processing.c | 1 | 0 | 1 | `pp_frames < 10` |
| src/ui/widgets/tst/mask_select.c | 1 | 0 | 1 | `msel_frames < 20` |
| src/ui/windows/tst/clip3.c | 1 | 0 | 1 | `clip3_frames < 8` |
| src/ui/windows/tst/rows_fit3.c | 1 | 0 | 1 | `rows3_frames < 12` |
| src/ui/windows/tst/tooltip_fit3.c | 1 | 0 | 1 | `tipfit3_frames >= 10` |
| src/ui/windows/tst/twins3.c | 1 | 0 | 1 | `twins3_frames < 5` |
| src/vodes/activations/tst/_.c | 1 | 0 | 1 | `bact_frames < 5` |
| src/vodes/activations/tst/door_rays.c | 1 | 0 | 1 | `dr_frames < 300` |
| src/vodes/activations/tst/gravity_cube_vode.c | 1 | 0 | 1 | `gcv_seen < 5` |
| src/vodes/signs/tst/place.c | 1 | 0 | 1 | `frames < 20` |
| src/xr/tst/body_fixture.c | 1 | 0 | 1 | `xs_fixture_frames < 5` |
| src/xr/tst/eye_shapes.c | 1 | 0 | 1 | `xr_shapes_frames < 3` |
| src/xr/tst/frustum.c | 1 | 1 | 0 | `t < 4` |
| src/xr/tst/huds_fixture.c | 1 | 0 | 1 | `xh_frames < 10` |
| src/xr/tst/ui_over.c | 1 | 0 | 1 | `xr_uo_frames < 6` |
