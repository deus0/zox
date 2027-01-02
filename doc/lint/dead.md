# Dead code, to look at

Functions and components named nowhere but where they are declared, in the engine, its tests, the samples and the games ([5] were
there to ask). Written by `bash bsh/lint/shape.sh --save`, do not edit.

- What may be of use later stays, if it is worth it. Some are there so that every backend or type has the same functions
- **pasted**: a macro could put its name together from pieces, so it may be used
- A system here is registered nowhere, it never runs

| Kind | Name | Place | Note |
|---|---|---|---|
| component | `SystemLink` | src/_/com/_.c | |
| component | `EntityDirty` | src/_/com/_.c | |
| component | `Size3` | src/_/com/_.c | |
| function | `find_array_element_with_id` | src/_/flecs/fun/find.c | |
| function | `debug_profiler_begin` | src/_/flecs/fun/profiler.c | |
| function | `debug_profiler_end` | src/_/flecs/fun/profiler.c | |
| function | `debug_print_ecs_frame` | src/_/flecs/fun/profiler.c | |
| function | `zox_debug_print_systems` | src/_/flecs/fun/systems.c | |
| function | `zox_debug_print_modules` | src/_/flecs/fun/systems.c | |
| function | `zox_debug_print_components` | src/_/flecs/fun/systems.c | |
| function | `update_ecs_local` | src/_/flecs/fun/update.c | |
| function | `color_rgb_from_float3` | src/_/fun/_.c | |
| function | `color_rgb_flip` | src/_/fun/_.c | |
| function | `zero_memory` | src/_/fun/_.c | |
| function | `color_grayscale_a` | src/_/fun/color.c | |
| component | `TrackMaxSystem` | src/_/time/com/_.c | |
| function | `get_total_time_seconds` | src/_/time/fun/time.c | |
| component | `Achievement` | src/achievements/com/_.c | |
| function | `spawn_action` | src/actions/pre/action.c | |
| component | `IconAction` | src/actions/ui/com/_.c | |
| component | `Wanderer` | src/ai/com/_.c | |
| component | `NaviBuilt` | src/ai/navi/com/_.c | |
| function | `get_window_position` | src/apps/fun/screen.c | |
| function | `apps_is_extension_supported` | src/apps/glut/_.c | |
| function | `zox_app_set_monitor_e` | src/apps/glut/_.c | |
| function | `zox_set_app_maximized` | src/apps/glut/_.c | |
| function | `on_destroyed_Renderer` | src/apps/sdl/com/_.c | pasted |
| function | `on_destroyed_Context` | src/apps/sdl/com/_.c | pasted |
| function | `on_destroyed_SDLWindow` | src/apps/sdl/com/_.c | pasted |
| function | `get_window_size_without_header` | src/apps/sdl/fun/app.c | |
| function | `on_destroyed_SdlGameController` | src/apps/sdl/inputs/com/gamecontroller.c | pasted |
| function | `gamepad_is_any_input` | src/apps/sdl/inputs/sys/controller.c | |
| function | `zox_sdl_print_supported_renderers` | src/apps/sdl/wrp/sdl2.c | |
| function | `zox_sdl_set_window_display_mode` | src/apps/sdl/wrp/sdl2.c | |
| function | `zox_sdl_get_version` | src/apps/sdl/wrp/sdl2.c | |
| function | `zox_sdl_opengl_es_supported` | src/apps/sdl/wrp/sdl2.c | |
| function | `debug_sdl_display_event` | src/apps/sdl/wrp/sdl3.c | |
| function | `resize_canvas` | src/apps/sdl/wrp/webasm.c | pasted |
| function | `pick_biome` | src/biomes/fun/presets.c | |
| component | `BlockWeaponRack` | src/blocks/com/_.c | |
| component | `BlockCanGroup` | src/blocks/com/_.c | |
| function | `byte3_on_edge_axis` | src/blocks/dat/block_sides.c | |
| function | `generate_random_voxel_color` | src/blocks/fun/_.c | |
| component | `WalkSpeed` | src/bones/com/_.c | |
| function | `ik_arm_stretch` | src/bones/ik/fun/arm.c | |
| function | `spine_neck_local` | src/bones/ik/sys/spine.c | |
| function | `spawn_camera2D_follower` | src/cameras/cameras2/pre/camera2.c | |
| component | `CameraViewing` | src/cameras/com/_.c | |
| function | `get_label_camera_euler` | src/cameras/fun/debug.c | pasted |
| function | `get_label_camera_position` | src/cameras/fun/debug.c | pasted |
| function | `get_label_camera_planes` | src/cameras/fun/debug.c | pasted |
| function | `get_label_camera_frustum` | src/cameras/fun/debug.c | pasted |
| function | `spawn_free_camera` | src/cameras/ins/free.c | |
| function | `frustum_draw_system` | src/cameras/sys/camera_draw_frustum_system.c | |
| function | `spawn_many_characters2D` | src/characters/characters2/fun/spawn_many.c | |
| function | `PrintBobSpawnSystem` | src/characters/characters2/sys/bob_spawn_system.c | |
| function | `block_direction_of_placer` | src/chunks/chunks3/fun/block_data.c | |
| function | `local_to_real_position_character` | src/chunks/chunks3/fun/positioning.c | |
| function | `get_positionl_byte3_2` | src/chunks/chunks3/fun/positioning.c | |
| component | `Clan` | src/clans/com/_.c | |
| function | `open_quadtree_node` | src/collections/quadtrees/fun/root.c | |
| function | `convert_to_ascii_text` | src/collections/strings/fun/convert_to_ascii.c | |
| function | `convert_text_to_zext` | src/collections/strings/fun/names.c | |
| function | `get_text_length` | src/collections/strings/fun/names.c | pasted |
| function | `clone_str` | src/collections/strings/fun/strings.c | pasted |
| component | `BasicCollider` | src/colliders/colliders3/com/_.c | |
| function | `color_to_float3` | src/colors/fun/color.c | |
| function | `color_from_float3` | src/colors/fun/color.c | |
| function | `get_label_realm_colors` | src/colors/fun/debug_label.c | |
| function | `generate_hsv_v_s` | src/colors/fun/hsv.c | |
| function | `seed_to_color_rgb` | src/colors/fun/hsv_rgb.c | |
| function | `get_label_player_character2D` | src/controllers/controllers2/fun/label.c | |
| function | `get_label_character2_player` | src/controllers/controllers2/fun/label.c | pasted |
| component | `Character3Player` | src/controllers/controllers3/com/_.c | |
| function | `get_player_linked_things` | src/controllers/controllers3/fun/_.c | |
| function | `get_label_player_character3D` | src/controllers/controllers3/fun/labels.c | |
| function | `get_label_player_grounded` | src/controllers/controllers3/fun/labels.c | |
| function | `get_label_player_chunk_position` | src/controllers/controllers3/fun/labels.c | |
| component | `Recipe` | src/crafting/com/_.c | |
| function | `get_player_game` | src/games/fun/_.c | |
| component | `Sphere` | src/geometry/com/_.c | |
| component | `Plane` | src/geometry/com/_.c | |
| component | `Cylinder` | src/geometry/com/_.c | |
| component | `LineData2D` | src/geometry/lines/lines2/com/_.c | |
| function | `spawn_canvas_edge_lines` | src/geometry/lines/lines2/fun/canvas_lines.c | |
| function | `spawn_grid2D` | src/geometry/lines/lines2/fun/grid2D.c | |
| function | `get_new_line_position` | src/geometry/lines/lines2/fun/line.c | |
| function | `set_line_element_real_position2` | src/geometry/lines/lines2/fun/line.c | |
| function | `get_line_element_mid_point` | src/geometry/lines/lines2/fun/line.c | |
| function | `spawn_line2D_square` | src/geometry/lines/lines2/fun/square.c | |
| function | `offset_line_points` | src/geometry/lines/lines2/ins/ui_line.c | |
| function | `line2d_element_system` | src/geometry/lines/lines2/sys/element.c | |
| function | `draw_frustum` | src/geometry/lines/lines3/fun/frustrum.c | |
| function | `debug_line` | src/geometry/lines/lines3/fun/line.c | |
| function | `prefab_add_cube_lines_shrink` | src/geometry/lines/lines3/pre/cube.c | |
| function | `spawn_line3_thickness_alpha` | src/geometry/lines/lines3/pre/line.c | |
| function | `zox_frames_flash` | src/graphics/fun/frames.c | |
| function | `zox_gif_recording` | src/graphics/fun/gif.c | |
| function | `zox_gpu_render_as_lines` | src/graphics/headless/_.c | |
| function | `zox_gpu_enable_set_attribute_float2` | src/graphics/headless/fun/attributes.c | |
| function | `zox_gpu_enable_attribute_float3` | src/graphics/headless/fun/attributes.c | |
| function | `zox_gpu_set_sub_buffer_float3` | src/graphics/headless/fun/buffers.c | |
| function | `zox_gpu_set_sub_buffer_color` | src/graphics/headless/fun/buffers.c | |
| function | `zox_gpu_array_buffer_byte` | src/graphics/headless/fun/buffers.c | |
| function | `zox_gpu_ubo_set_matricies` | src/graphics/headless/fun/ubo.c | |
| function | `zox_gpu_float4x4_array` | src/graphics/headless/fun/uniform.c | |
| function | `zox_gpu_float3_array` | src/graphics/headless/fun/uniform.c | |
| function | `zox_gpu_color_rgb` | src/graphics/headless/fun/uniform.c | |
| function | `test_compute_shader` | src/graphics/opengl/fun/compute.c | |
| function | `is_frame_buffer_supported` | src/graphics/opengl/fun/fbo.c | |
| function | `check_geometry` | src/graphics/opengl/fun/geometry.c | |
| function | `check_opengl_rbo` | src/graphics/opengl/fun/rbo.c | |
| function | `button_event_volume_increase` | src/huds/fun/menu_options.c | |
| function | `button_event_volume_decrease` | src/huds/fun/menu_options.c | |
| function | `link_window_to_taskbar` | src/huds/fun/taskbar.c | |
| function | `is_dpad_button` | src/inputs/dat/gamepad_flags.c | |
| function | `apply_joystick_deadzone` | src/inputs/fun/deadzone_util.c | |
| function | `spawn_gamepad` | src/inputs/pre/gamepad.c | |
| function | `zevice_finger_reset_system` | src/inputs/sys/reset.c | |
| function | `get_label_player_items` | src/items/fun/label.c | |
| function | `link_as_new_item` | src/items/fun/linked.c | |
| function | `level_path_find` | src/levels/fun/path.c | |
| function | `fetch_neighbors_sunlight_queues` | src/lights/lights3/fun/fetch.c | |
| function | `is_chunk_generating_sunlights` | src/lights/lights3/fun/prefab.c | |
| function | `byte_divf` | src/maths/fun/byte.c | |
| function | `is_odd` | src/maths/fun/byte.c | |
| function | `byte2_multiply_int` | src/maths/fun/byte2.c | |
| function | `byte2_array_index` | src/maths/fun/byte2.c | |
| function | `byte2_on_edge` | src/maths/fun/byte2.c | |
| function | `byte3_on_edge_xz` | src/maths/fun/byte3.c | |
| function | `byte3_scalef` | src/maths/fun/byte3.c | |
| function | `byte3_inverse_scale` | src/maths/fun/byte3.c | |
| function | `byte3_add_byte3_p` | src/maths/fun/byte3.c | |
| function | `byte3_modulus_byte` | src/maths/fun/byte3.c | |
| function | `find_closest_point2` | src/maths/fun/closest_point.c | |
| function | `float2_to_float3_z` | src/maths/fun/conversion.c | |
| function | `float3_from_byte3` | src/maths/fun/conversion.c | |
| function | `int2_to_byte2` | src/maths/fun/conversion2.c | |
| function | `float2_to_rotation` | src/maths/fun/conversion2.c | |
| function | `adjust_point_along_normal` | src/maths/fun/double3.c | |
| function | `float_div` | src/maths/fun/float.c | |
| function | `absf` | src/maths/fun/float.c | |
| function | `float2_multiply_float_p` | src/maths/fun/float2.c | |
| function | `float2_divide_float2` | src/maths/fun/float2.c | |
| function | `float2_highest` | src/maths/fun/float2.c | |
| function | `float2_lowest` | src/maths/fun/float2.c | |
| function | `float2_normalize_p` | src/maths/fun/float2.c | |
| function | `normalize2D` | src/maths/fun/float2.c | |
| function | `float3_magnitude` | src/maths/fun/float3.c | |
| function | `float3_half` | src/maths/fun/float3.c | |
| function | `float3_sign2` | src/maths/fun/float3.c | |
| function | `float3_halve` | src/maths/fun/float3.c | |
| function | `float3_divide_float_p` | src/maths/fun/float3.c | |
| function | `float3_flip` | src/maths/fun/float3.c | |
| function | `quaternion_to_float3x3` | src/maths/fun/float3x3.c | |
| function | `float3x3_to_float4` | src/maths/fun/float3x3.c | |
| function | `float4_divide_float_safe` | src/maths/fun/float4.c | |
| function | `float3_to_float4` | src/maths/fun/float4.c | |
| function | `float4x4_forward` | src/maths/fun/float4x4.c | |
| function | `float6_scale_p` | src/maths/fun/float6.c | |
| function | `grow_bounds` | src/maths/fun/float6.c | |
| function | `int_absf` | src/maths/fun/int.c | |
| function | `int2_up` | src/maths/fun/int2.c | |
| function | `int2_left` | src/maths/fun/int2.c | |
| function | `int2_right` | src/maths/fun/int2.c | |
| function | `int2_in_bounds` | src/maths/fun/int2.c | |
| function | `int2_sub_int2` | src/maths/fun/int2.c | |
| function | `int2_max` | src/maths/fun/int2.c | |
| function | `int2_normalize` | src/maths/fun/int2.c | |
| function | `int2_array_index2` | src/maths/fun/int2.c | |
| function | `int2_down` | src/maths/fun/int2.c | |
| function | `int3_reverse_up` | src/maths/fun/int3.c | |
| function | `int3_reverse_back` | src/maths/fun/int3.c | |
| function | `int3_reverse_front` | src/maths/fun/int3.c | |
| function | `get_direction_int2` | src/maths/fun/int3.c | |
| function | `int3_div` | src/maths/fun/int3.c | |
| function | `int3_add_int3` | src/maths/fun/int3.c | |
| function | `int3_multiply_int_p` | src/maths/fun/int3.c | |
| function | `int3_to_node_index` | src/maths/fun/int3.c | |
| function | `int3_move_left` | src/maths/fun/int3.c | |
| function | `int3_move_right` | src/maths/fun/int3.c | |
| function | `int3_move_down` | src/maths/fun/int3.c | |
| function | `int3_move_up` | src/maths/fun/int3.c | |
| function | `int3_move_back` | src/maths/fun/int3.c | |
| function | `int3_move_front` | src/maths/fun/int3.c | |
| function | `int3_reverse_left` | src/maths/fun/int3.c | |
| function | `int3_reverse_right` | src/maths/fun/int3.c | |
| function | `int3_reverse_down` | src/maths/fun/int3.c | |
| function | `int4_xy` | src/maths/fun/int4.c | |
| function | `int4_zw` | src/maths/fun/int4.c | |
| function | `float4x4_inverse_position` | src/maths/fun/math.c | |
| function | `float4x4_view_matrix` | src/maths/fun/math.c | |
| function | `float4_divide` | src/maths/fun/math.c | |
| function | `float4_reverse` | src/maths/fun/math.c | |
| function | `float4x4_scale` | src/maths/fun/math.c | |
| function | `float3_reverse` | src/maths/fun/math.c | |
| function | `float4x4_scale3` | src/maths/fun/math.c | |
| function | `next_power_of_two_root_safe` | src/maths/fun/pow.c | |
| function | `quaternion_from_normal` | src/maths/fun/quaternion.c | |
| function | `quaternion_magnitude` | src/maths/fun/quaternion.c | |
| function | `print_quadrant` | src/maths/fun/quaternion.c | |
| function | `test_quaternion_math` | src/maths/fun/quaternion.c | |
| function | `quaternion_normalized` | src/maths/fun/quaternion.c | |
| function | `get_delta_rotation` | src/maths/fun/quaternion.c | |
| function | `float6_rand_range` | src/maths/fun/randf.c | |
| function | `sbyte3_to_byte3` | src/maths/fun/sbyte3.c | |
| function | `uint2_equals` | src/maths/fun/uint2.c | |
| function | `clamp01` | src/maths/noise/noise.c | |
| function | `simplex_fun_1D` | src/maths/noise/noise.c | |
| function | `should_place_grass` | src/maths/noise/noise.c | |
| function | `simplex_fun_2D` | src/maths/noise/noise.c | |
| function | `generate_noise_2D` | src/maths/noise/noise_2.c | |
| function | `is_entire_bounds_in_frustum` | src/maths/planes/bounds.c | |
| function | `print_plane` | src/maths/planes/debug.c | |
| function | `calculate_planes_from_frustum_d3_outwards` | src/maths/planes/frustum_d3.c | |
| function | `calculate_plane_from_points_f3` | src/maths/planes/frustum_f3.c | |
| function | `fake_plane_data` | src/maths/planes/tests.c | |
| function | `test_plane_checks` | src/maths/planes/tests.c | |
| function | `test_float4x4_inverse` | src/maths/planes/tests.c | |
| function | `print_planes` | src/maths/planes/tests.c | |
| function | `test_calculate_plane_from_points` | src/maths/planes/tests.c | |
| function | `create_test_planes_position` | src/maths/planes/tests.c | |
| function | `test_calculate_planes_from_frustum` | src/maths/planes/tests.c | |
| function | `test_planes_again` | src/maths/planes/tests.c | |
| function | `create_test_planes` | src/maths/planes/tests.c | |
| function | `fake_plane_data_old` | src/maths/planes/tests.c | |
| function | `get_voxel_indices` | src/meshing/meshing3/dat/mesh.c | |
| function | `get_chunk_mesh_chunk` | src/meshing/meshing3/fun/materials.c | |
| function | `prefab_add_mesh_basic` | src/meshing/meshing3/pre/_.c | |
| component | `EyeRidge` | src/models/com/_.c | |
| component | `EyeSize` | src/models/com/_.c | |
| component | `PlaceType` | src/models/com/_.c | |
| function | `flesh_bone_end` | src/models/flesh/fun/mass.c | |
| function | `spawn_model_nodegraph` | src/models/fun/nodegraph.c | |
| function | `build_vox_orientation_test` | src/models/fun/orientation.c | |
| function | `voctree_fill_sphere` | src/models/fun/sphere.c | |
| function | `build_vox_tiles` | src/models/fun/tiles.c | |
| function | `spawn_realm_block_blueprint` | src/models/ins/block_blueprint.c | |
| function | `spawn_model_ore` | src/models/ins/blocks_solids.c | |
| function | `find_graph_file` | src/models/ins/files.c | |
| function | `spawn_vox_generated` | src/models/ins/vox_generated.c | |
| function | `spawn_prefab_process_model` | src/models/pre/process.c | |
| function | `debug_midi_file` | src/musics/cnv/midi.c | |
| component | `PlaylistEnabled` | src/musics/com/_.c | |
| component | `Looping` | src/musics/com/_.c | |
| function | `generate_name_malloc` | src/names/sys/generate.c | |
| component | `PacketData` | src/networking/com/_.c | |
| function | `on_destroyed_SocketLink` | src/networking/com/socket_link.c | pasted |
| function | `dispose_windows_sockets` | src/networking/fun/_.c | |
| function | `debug_ip4` | src/networking/fun/ip.c | |
| function | `process_work_start` | src/nodes/eve/_.c | |
| function | `can_have_characters` | src/npcs/fun/_.c | |
| function | `key_down_toggle_npc_movement` | src/npcs/set/_.c | |
| function | `update_statistics_particles3D` | src/particles/particles3/_.c | |
| function | `get_count_particle3D_emitters` | src/particles/particles3/fun/debug.c | |
| function | `add_tag_shoe_slot` | src/parts/com/_.c | |
| function | `add_tag_hat_slot` | src/parts/com/_.c | |
| component | `EquipIcon` | src/parts/com/_.c | |
| component | `BodyUnique` | src/parts/com/_.c | |
| function | `add_tag_equip_slot` | src/parts/com/_.c | |
| function | `add_tag_shirt_slot` | src/parts/com/_.c | |
| function | `add_tag_shorts_slot` | src/parts/com/_.c | |
| function | `spawn_blueprint_skirt` | src/parts/ins/clothes.c | |
| function | `spawn_blueprint_robe` | src/parts/ins/clothes.c | |
| function | `spawn_realm_cloth` | src/parts/ins/graph_clothes.c | |
| function | `find_item_graph` | src/parts/ins/graph_clothes.c | |
| function | `is_frame_body_part` | src/parts/ins/menu.c | |
| function | `is_data_body_part` | src/parts/ins/menu.c | |
| function | `spawn_player_menu_equipment` | src/parts/ins/parts_window.c | |
| function | `is_frame_equip_item` | src/parts/ins/parts_window.c | |
| function | `is_data_equip_item` | src/parts/ins/parts_window.c | |
| function | `int3_set_d` | src/physics/physics3/collisions3/dat/axis.c | |
| function | `float3_set_d` | src/physics/physics3/collisions3/dat/axis.c | |
| function | `collision_response_system` | src/physics/physics3/collisions3/sys/response.c | |
| component | `Flying` | src/physics/physics3/com/_.c | |
| function | `physics3_add_alpha_world` | src/physics/physics3/fun/_.c | |
| function | `spawn_pickup_basic` | src/pickups/ins/pickup.c | |
| function | `unlock_achievement` | src/platforms/steam/fun/game_store.c | |
| function | `test_steam_cloud` | src/platforms/steam/io/test_steam_io.c | |
| function | `camera_point_to_ray_f3` | src/raycasts/sys/camera_rays.c | |
| function | `region_position_to_tunk_position` | src/regions/fun/_.c | |
| function | `spawn_frame_buffer_object` | src/rendering/cameras/com/frame_buffer.c | |
| function | `on_destroyed_FrameBufferLink` | src/rendering/cameras/com/frame_buffer.c | pasted |
| function | `spawn_render_buffer` | src/rendering/cameras/com/render_buffer.c | |
| function | `on_destroyed_RenderBufferLink` | src/rendering/cameras/com/render_buffer.c | pasted |
| function | `get_texture_size` | src/rendering/com/_.c | pasted |
| component | `MeshClearCache` | src/rendering/com/_.c | |
| function | `on_destroyed_ColorsGPULink` | src/rendering/com/colors_gpu_link.c | pasted |
| function | `on_destroyed_VaoGPULink` | src/rendering/com/gpu_mesh.c | pasted |
| function | `on_destroyed_MeshCommandGPULink` | src/rendering/com/gpu_mesh.c | pasted |
| function | `on_destroyed_MeshFence` | src/rendering/com/gpu_mesh.c | pasted |
| function | `on_destroyed_ComputeGPULink` | src/rendering/com/gpu_mesh.c | pasted |
| function | `on_destroyed_GridGPULink` | src/rendering/com/gpu_mesh.c | pasted |
| function | `on_destroyed_TilemapUVsGPULink` | src/rendering/com/gpu_mesh.c | pasted |
| function | `on_destroyed_MaterialGPULink` | src/rendering/com/material_gpu_link.c | pasted |
| function | `on_destroyed_MeshGPULink` | src/rendering/com/mesh_gpu_link.c | pasted |
| function | `on_destroyed_ShaderGPULink` | src/rendering/com/shader_gpu_link.c | pasted |
| function | `on_destroyed_TextureGPULink` | src/rendering/com/texture_gpu_link.c | pasted |
| function | `on_destroyed_UboGPULink` | src/rendering/com/ubo_gpu_link.c | pasted |
| function | `on_destroyed_UvsGPULink` | src/rendering/com/uvs_gpu_link.c | pasted |
| function | `prefab_set_mesh_uvs_float` | src/rendering/fun/mesh.c | |
| function | `restore_material` | src/rendering/pre/material.c | |
| component | `BasicMesh2` | src/rendering/rendering2/com/_.c | |
| function | `on_destroyed_BoneIndexGPULink` | src/rendering/rendering3/com/bone_index.c | pasted |
| function | `has_mesh` | src/rendering/rendering3/dat/instance_render_command.c | pasted |
| function | `shader_uniform` | src/rendering/shd/fun/errors.c | |
| function | `shader_attribute` | src/rendering/shd/fun/errors.c | |
| function | `get_shader_source` | src/rendering/shd/fun/get.c | |
| function | `spawn_material_source` | src/rendering/shd/ins/shader.c | |
| function | `spawn_file_shader` | src/rendering/shd/pre/file_shader.c | |
| function | `get_full_file_path` | src/saves/pathing/fun/path.c | |
| function | `convert_file_path_slashes` | src/saves/pathing/fun/path.c | |
| function | `create_new_save_directory` | src/saves/pathing/fun/save_dir.c | |
| function | `delete_save_directory` | src/saves/pathing/fun/save_dir.c | |
| function | `sensed_from` | src/senses/fun/sense.c | |
| component | `SettingBit` | src/settings/com/_.c | |
| function | `zoxs_get_byte` | src/settings/fun/byte.c | |
| function | `zoxs_set_byte_silently` | src/settings/fun/byte.c | |
| function | `zoxs_limit_byte` | src/settings/fun/byte.c | |
| function | `aura_remove_system` | src/skills/auras/sys/remove.c | |
| function | `get_label_player_skills` | src/skills/fun/label.c | |
| function | `can_place_icon_in_skill_frame` | src/skills/ui/fun/icon.c | |
| function | `voice_is_vowel` | src/sounds/bop/voice.c | |
| function | `on_destroyed_SoundRead` | src/sounds/com/mixer.c | pasted |
| function | `on_destroyed_SoundPeaks` | src/sounds/com/mixer.c | pasted |
| function | `on_destroyed_SoundStretch` | src/sounds/com/mixer.c | pasted |
| function | `on_destroyed_MixerMuffle` | src/sounds/com/mixer.c | pasted |
| function | `on_destroyed_MixerOutput` | src/sounds/com/mixer.c | pasted |
| function | `on_destroyed_SoundData` | src/sounds/com/sound_data.c | pasted |
| function | `spawn_prefab_sound_file_instance` | src/sounds/pre/sound_file_instance.c | |
| function | `get_volume_label` | src/sounds/set/volume.c | |
| component | `Planet` | src/space/com/_.c | |
| component | `Asteroid` | src/space/com/_.c | |
| component | `Star` | src/space/com/_.c | |
| function | `debug_can_jump` | src/stats/fun/label.c | |
| function | `add_label_stat_state` | src/stats/fun/label.c | |
| function | `add_label_stat_value` | src/stats/fun/label.c | |
| function | `get_label_player_stats` | src/stats/fun/label.c | |
| function | `get_label_player_element_links` | src/stats/fun/label.c | |
| function | `get_statbars_count` | src/stats/ui/fun/debug.c | |
| function | `spawn_prefab_frame_stat` | src/stats/ui/pre/frame.c | |
| function | `spawn_prefab_menu_stats` | src/stats/ui/pre/menu.c | |
| component | `Stream2` | src/streaming/com/_.c | |
| function | `aabb_in_frustum_fast` | src/streaming/sys/frustum.c | |
| function | `unstuck_system` | src/terrains/voxel/collisions/sys/unstuck.c | |
| function | `get_linked_terrain` | src/terrains/voxel/com/_.c | |
| component | `FlatlandChunk` | src/terrains/voxel/com/_.c | |
| component | `ChunkTerrain` | src/terrains/voxel/com/_.c | |
| function | `update_terrain_statistics` | src/terrains/voxel/dat/terrain_statistics.c | |
| function | `get_terrain_id` | src/terrains/voxel/fun/_.c | |
| function | `get_chunk_index` | src/terrains/voxel/fun/_.c | |
| function | `calculate_terrain_chunks_count` | src/terrains/voxel/fun/_.c | |
| function | `get_chunk_index_2` | src/terrains/voxel/fun/_.c | |
| function | `get_chunk_index_3` | src/terrains/voxel/fun/_.c | |
| function | `on_terrain_settings_changed` | src/terrains/voxel/set/resolution.c | |
| component | `GrassTexture` | src/textures/com/_.c | |
| component | `SandTexture` | src/textures/com/_.c | |
| component | `StoneTexture` | src/textures/com/_.c | |
| component | `ObsidianTexture` | src/textures/com/_.c | |
| component | `CenterVoxTexture` | src/textures/com/_.c | |
| component | `DirtTexture` | src/textures/com/_.c | |
| function | `clear_texture_data` | src/textures/fun/clear.c | |
| function | `swap_textures` | src/textures/fun/swap.c | |
| component | `SaveTexture` | src/textures/io/com/_.c | |
| function | `spawn_texture_filepath` | src/textures/io/pre/texture.c | |
| function | `texture_save_system` | src/textures/io/sys/save.c | |
| function | `add_animated_noise_texture` | src/textures/pre/noise_texture.c | |
| function | `path_grid_road` | src/towns/fun/astar.c | |
| function | `path_grid_terrain` | src/towns/fun/astar.c | |
| function | `path_grid_circle` | src/towns/fun/astar.c | |
| component | `StaticTransform` | src/transforms/com/_.c | |
| component | `CanvasPosition` | src/transforms/layouts/com/_.c | |
| component | `BoundToCanvas` | src/transforms/layouts/com/_.c | |
| component | `ListPosition` | src/transforms/layouts/containers/com/_.c | |
| function | `alignment_to_anchor` | src/transforms/layouts/dat/alignment.c | |
| function | `limit_element` | src/transforms/layouts/fun/limits.c | |
| function | `get_ui_real_position2_parent` | src/transforms/layouts/fun/position2.c | |
| function | `get_ui_real_position2_canvas` | src/transforms/layouts/fun/position2.c | |
| function | `int2_scale2` | src/transforms/layouts/sys/layout2.c | |
| function | `get_layout_local_position3` | src/transforms/layouts/sys/layout3.c | |
| component | `Transform3Dirty` | src/transforms/transforms3/com/_.c | |
| component | `CameraTransform` | src/transforms/transforms3/com/_.c | |
| function | `set_rotation_from_parents` | src/transforms/transforms3/fun/_.c | |
| function | `set_position_from_parents` | src/transforms/transforms3/fun/_.c | |
| function | `trigger_canvas_fade_out` | src/ui/canvas2/fun/fading.c | |
| function | `spawn_zigel3` | src/ui/canvas3/ins/zigel3.c | |
| component | `Element2D` | src/ui/com/_.c | |
| function | `reverse_anchor_element_position2_with_header` | src/ui/fun/anchor.c | |
| function | `anchor_element_position2_with_header` | src/ui/fun/anchor.c | |
| function | `fix_text_for_screen_size` | src/ui/fun/resize.c | |
| function | `fix_for_screen_size` | src/ui/fun/resize.c | |
| function | `toggle_ui` | src/ui/fun/toggle.c | |
| component | `GlyphDirty` | src/ui/glyphs/com/_.c | |
| function | `print_glyph` | src/ui/glyphs/fun/ttf.c | |
| function | `load_font_style` | src/ui/glyphs/io/font_style.c | |
| function | `save_font_style` | src/ui/glyphs/io/save.c | |
| function | `get_zigels_count` | src/ui/glyphs/pre/_.c | |
| component | `ClickType` | src/ui/interaction/com/_.c | |
| function | `navigation_active_tab` | src/ui/navigation/sys/navigation.c | |
| function | `key_down_toggle_keyboard_navigation` | src/ui/set/_.c | |
| component | `AnimateText` | src/ui/texts/com/_.c | |
| function | `text_rows` | src/ui/texts/fun/character.c | |
| function | `get_zexts_count` | src/ui/texts/fun/text.c | |
| function | `print_entity_zext` | src/ui/texts/fun/text.c | |
| function | `handle_touch_down` | src/ui/touch/sys/joysticks.c | |
| function | `test_key_element_front2D` | src/ui/widgets/fun/debug.c | |
| function | `spawn_prefab_button_icon` | src/ui/widgets/pre/button_icon.c | |
| function | `spawn_prefab_scrollbar_handle` | src/ui/widgets/pre/scrollbar_handle.c | |
| component | `WindowRaycastTarget` | src/ui/windows/com/_.c | |
| function | `create_default_window_spawn_data` | src/ui/windows/dat/window.c | |
| function | `header_spawn_system` | src/ui/windows/sys/header.c | |
| component | `HasVodes` | src/vodes/com/_.c | |
| component | `Weather` | src/weathers/com/_.c | |
| function | `xr_debug_gl_state` | src/xr/openxr/gl.c | |
| function | `float4_to_xr_quaternion` | src/xr/openxr/helpers.c | |
| function | `float3_to_xr_vector` | src/xr/openxr/helpers.c | |
