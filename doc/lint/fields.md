# Components with more than one variable, to look at

A component is one value, different meanings never go in one struct ([coding standards](../engine/coding_standards.md#generic-components-and-tags)).
A struct of several is for edge cases. Written by `bash bsh/lint/fields.sh --save`, do not edit.

- [103] components: [64] the engine's, [20] a shader's, [19] of debug tools
- The engine's by module: bones 9, sounds 9, models 6, neurals 6, editor 4, networking 3, transforms 3, ai 2, builder 2, huds 2, nodes 2, sharing 2, cameras 1, geometry 1, inputs 1, items 1, levels 1, parts 1, physics 1, portals 1, rendering 1, shapes 1, slots 1, streaming 1, vodes 1, vrays 1
- One value: `float3`, a colour, a list. A union is one variable, and so is an array
- Right as they are, maybe: what's always read and written together, by one system

## The engine's

| Component | Variables | Place | Their names |
|---|---|---|---|
| `Balance` | 26 | src/bones/com/_.c | velocity, position, rotation, known, meant, pushed, shove, tip, tipping, reach, lean, facing, heading, side, done, turns, held, brace, time, state, failed, catching, means, expected, flight, place |
| `ModelRunReport` | 17 | src/models/com/run_report.c | attempts, fallbacks, failures, hierarchy_solved, hierarchy_skipped, peak_wave_bytes, wfc_ms, feature_sites, feature_matches, feature_on_site, solid, largest_piece, structure_overlap, structure_union, occupancy_hash, stage_folder, stage_export_failed |
| `Handling` | 16 | src/bones/handling/com/_.c | body, point, kind, hands, lifts, braces, leans, had, limbed, time, place, turn, level, load, lean, bend |
| `ModelBody` | 16 | src/models/flesh/com/body.c | head, shoulders, hips, waist, frame, muscle, muscle_high, fat, fat_low, jaw, ribs, arm_frame, leg_frame, hips_tall, bust, feature |
| `RaycastVoxelData` | 16 | src/vrays/com/_.c | result, hit_block, depth, positionl, positionv, positionf, voxel_scale, chunk, is_open, hit, normal, distance, chunk_last, positionl_last, positionv_last, positionf_last |
| `BrainScript` | 15 | src/neurals/com/script.c | lines, inputs, before, folder, brain, line, run, frame, times, played, show, watched, asked, right, wanted |
| `ModelRun` | 13 | src/models/com/run.c | graph, shape, seed, step, begun, ran, part, waiting, palette, range, dark, sized, size |
| `NodeLine` | 13 | src/nodes/com/lines.c | graph, inputs, count, colours, whole, another, word, begin, node, end, numbers, values, seeds |
| `LimbHold` | 11 | src/bones/handling/com/_.c | state, body, at, out, fingers, palm, going, blend, stretched, braced, down |
| `OrbitView` | 11 | src/cameras/com/_.c | look, focus, ahead, spin, lift, tilt, tilts, lifts, stretch, reach, known |
| `MusicEditorView` | 10 | src/editor/com/_.c | first, count, low, high, seconds, instruments, size, scroll, zoom, playing |
| `Pendulum` | 10 | src/neurals/com/pendulum.c | height, pushes, wait, seed, tip, tipping, press, pushed, lost, by |
| `NodeMotif` | 9 | src/models/com/motif.c | motif, size, gap, dark, contrast, second, third, grain, hard |
| `SoundRead` | 9 | src/sounds/com/mixer.c | pass, started, located, ending, offset, left, now, next, value |
| `TerrainSpawnQueue` | 9 | src/streaming/com/queue.c | ptr, count, capacity, hash_keys, hash_state, hash_capacity, hash_count, hash_tombstones, lock |
| `SoundEffectData` | 8 | src/sounds/com/_.c | name, instrument, note_min, note_max, seconds_min, seconds_max, volume_min, volume_max |
| `Face` | 7 | src/parts/com/_.c | eye_size, eye_gap, eye_height, eye_turn, nose_length, nose_width, ears |
| `ItemPlaceAim` | 7 | src/items/com/_.c | terrain, realm, base, size, value, direction, data |
| `PortalPicture` | 7 | src/portals/com/_.c | eyes, size, texture, fbo, hdr, age, drawn |
| `SurfaceProbe` | 7 | src/bones/handling/com/_.c | from, to, point, normal, body, asks, hit |
| `WaySteered` | 7 | src/ai/com/_.c | way, point, left, nearest, stuck, faced, patience |
| `BodyBone` | 6 | src/bones/com/body_bone.c | on, role, hinge, min, max, cone |
| `JointDrive` | 6 | src/bones/muscles/com/_.c | pose, speed, loose, loose_speed, went, turned |
| `MixerMuffle` | 6 | src/sounds/com/mixer.c | pass, started, now, next, input, input_next |
| `ShareOften` | 6 | src/sharing/com/_.c | told, when, tick, last, still, moving |
| `TaskbarData` | 6 | src/huds/com/taskbar.c | index, component_id, spawn, tooltip_text, texture_name, hud |
| `GraphStack` | 5 | src/nodes/com/_.c | graph, count, variables_count, steps, variables |
| `NetReceived` | 5 | src/networking/com/packet_queue.c | ip, port, seq, count, next |
| `TouchButton` | 5 | src/huds/com/touch.c | click, corner, place, picture, graph |
| `BoneBound` | 4 | src/bones/muscles/com/_.c | holds, point, place, normal |
| `BrainWire` | 4 | src/editor/brains/com/_.c | source, listener, steers, aside |
| `BuilderTextures` | 4 | src/builder/com/_.c | seed, size, e, count |
| `LevelMade` | 4 | src/levels/com/_.c | look, size, mass, section |
| `MixerLevel` | 4 | src/sounds/com/mixer.c | pass, started, now, next |
| `PaceBeat` | 4 | src/neurals/com/pace.c | does, frames, since, left |
| `SoundGain` | 4 | src/sounds/com/mixer.c | pass, started, now, next |
| `SteerTo` | 4 | src/sharing/com/_.c | told, when, rotation, rest |
| `BrainField` | 3 | src/editor/brains/com/_.c | kind, source, index |
| `GroundGrid` | 3 | src/geometry/lines/lines3/com/_.c | lines, x, z |
| `GroundPush3D` | 3 | src/physics/physics3/com/_.c | push, means, holds |
| `JointLoad` | 3 | src/bones/muscles/com/_.c | mass, inertia, centre |
| `MeshSplit` | 3 | src/rendering/rendering3/com/split.c | carry, here, there |
| `ModelJoins` | 3 | src/models/com/joins.c | place, joins, side |
| `NetJournalSent` | 3 | src/networking/com/journal.c | acked, sent, next |
| `Rumble` | 3 | src/inputs/com/_.c | low, high, seconds |
| `Shape3Volume` | 3 | src/shapes/shapes3/com/_.c | position, size, kind |
| `SleepMotion` | 3 | src/vodes/beds/com/_.c | positions, rotations, start |
| `SlotGiven` | 3 | src/slots/com/_.c | item, kind, count |
| `SoundNote` | 3 | src/sounds/com/mixer.c | length, keep, step |
| `ViewOrbit` | 3 | src/editor/viewers/com/_.c | centre, distance, fitted |
| `WayRound` | 3 | src/ai/com/_.c | turn, slowed, waited |
| `BoneGround` | 2 | src/bones/muscles/com/_.c | cells, reach |
| `BrainLuck` | 2 | src/neurals/com/learning.c | value, left |
| `BrainProgress` | 2 | src/neurals/com/growth.c | left, before |
| `BuilderKind` | 2 | src/builder/com/kind.c | step, find |
| `ClusterCall` | 2 | src/neurals/com/attention.c | value, waited |
| `LayoutLinePoints` | 2 | src/transforms/layouts/com/_.c | start, end |
| `LinePoints2` | 2 | src/transforms/transforms2/com/_.c | start, end |
| `LocalLinePoints2` | 2 | src/transforms/transforms2/com/_.c | start, end |
| `ModelCut` | 2 | src/models/flesh/com/cut.c | low, joint |
| `NetJournalHeard` | 2 | src/networking/com/journal.c | heard, ready |
| `SoundData` | 2 | src/sounds/com/sound_data.c | length, value |
| `SoundDataRef` | 2 | src/sounds/com/sound_data_ref.c | value, length |
| `SoundPeaks` | 2 | src/sounds/com/mixer.c | length, value |

## Shaders

Where a shader has its inputs, set once as it compiles.

| Component | Variables | Place | Their names |
|---|---|---|---|
| `MaterialTextured3D` | 19 | src/rendering/rendering3/mat/textured.c | vertex_position, vertex_uv, vertex_color, mvp_matrix, texture, brightness, alpha_cutoff, fade, alpha, mask, fill_color, outline_color, clip, split_plane, model_matrix, sun_direction, sun_light, ambient_light, shine |
| `MaterialBone` | 12 | src/rendering/rendering3/com/material_bone.c | vertex_position, vertex_color, bone_index, mvp_matrix, bone_rows, brightness, block_brightness, paint_weights, outline, fade, alpha, split_plane |
| `MaterialPortal` | 10 | src/portals/mat/portal.c | vertex_position, mvp_matrix, view_matrix, across, size, tint, open, time, outline_plane, outline_data |
| `MaterialTextured2D` | 10 | src/rendering/rendering2/com/textured.c | vertex_position, vertex_uv, position, angle, scale, camera_matrix, texture, brightness, alpha, flip |
| `attributes_matrixui` | 10 | src/rendering/rendering2/com/matrix.c | vertex_position, vertex_uv, matrix, camera_matrix, texture, brightness, alpha, mask, fill_color, outline_color |
| `MaterialVoxStudio` | 9 | src/rendering/rendering3/mat/vox_studio.c | vertex_position, vertex_color, camera_matrix, outline, volume, volume_place, shadows, model_matrix, is_smooth |
| `MaterialColored3D` | 8 | src/rendering/rendering3/mat/colored.c | vertex_position, vertex_color, mvp_matrix, brightness, block_brightness, alpha, outline, split_plane |
| `MaterialParticle` | 8 | src/particles/sha/particle.c | columns, vertex_position, vertex_color, camera_matrix, unit, depth, opacity, lit |
| `MaterialVoxInstance` | 8 | src/rendering/rendering3/mat/instance.c | vertex_position, vertex_color, matrices, brightness, camera_matrix, alpha, outline, batch |
| `MaterialVoxInstanceSway` | 8 | src/rendering/rendering3/mat/instance_sway.c | vertex_position, vertex_color, matrices, brightness, camera_matrix, sway_data, alpha, outline |
| `MaterialGroundGrid` | 7 | src/geometry/lines/lines3/com/_.c | vertex_position, mvp_matrix, eye, zero, line_color, x_color, z_color |
| `MaterialColoredFaces3D` | 6 | src/rendering/rendering3/mat/colored_faces.c | colored, model_matrix, cube, sky_lights, block_lights, fade |
| `MaterialColoredLit3D` | 5 | src/rendering/rendering3/mat/colored_lit.c | colored, model_matrix, sun_direction, sun_light, ambient_light |
| `MaterialLine3DInstanced` | 5 | src/geometry/lines/lines3/com/_.c | t, start, end, color, camera_matrix |
| `MaterialLine2D` | 4 | src/geometry/lines/lines2/com/_.c | position, color, depth, camera_matrix |
| `FaceLights` | 3 | src/rendering/rendering3/mat/colored_faces.c | cube, sky, block |
| `InstanceCommands` | 3 | src/rendering/rendering3/mat/instance_commands.c | value, length, capacity |
| `MaterialBasic3D` | 3 | src/rendering/rendering3/mat/basic.c | vertex_position, mvp_matrix, color |
| `MaterialLine3D` | 3 | src/geometry/lines/lines3/com/_.c | position, color, camera_matrix |
| `MaterialSky` | 3 | src/sky/com/_.c | top, bottom, daylight |

## Debug tools

The state of a view or a report in `dbg/`.

| Component | Variables | Place | Their names |
|---|---|---|---|
| `ModelPicture` | 34 | src/models/dbg/picture.c | out, frames, figures, count, over, depth, look, seed, color, size, angles, angles_count, first, last, turn, top, bottom, look_at, colored, shapes, quality, smooth, light, part, spots, spots_count, lines, index, stage, waited, began, graph, model, outline |
| `ViewMotion` | 34 | src/npcs/dbg/view_motion.c | kind, out, seed, fps, motion, panel, stage, step, frames, shots, start, middle, tall, realm, terrain, npc, cameras, numbers, crowd, others, costs, cost_frames, falls_for, shove, grip, shoved, was, back, kicked, falls, down_frames, off_frames, fall_frames, went |
| `ViewCharacter` | 31 | src/npcs/dbg/view_character.c | kinds, out, holds, seed, crowd, faces, res, res_at, rested, builds, bare, undressed, joints, parts, turn, day, clip, panel, across, stage, frames, shots, count, moment, cycles, phase, cycle_shot, cycle_time, realm, npcs, cameras |
| `ViewStructure` | 23 | src/towns/dbg/view_structure.c | kinds, out, panels, seed, town, turn, hour, day, live, stage, frames, settled, shots, count, views, views_count, shown, camera, realm, terrain, homes, streamers, cameras |
| `ModelSheet` | 19 | src/debug/com/model_sheet.c | names, out, write, items, graphs, seed, stage, index, frames, realm, thing, graph, floor, models, cameras, clones, labels, clones_count, labels_count |
| `ViewWays` | 16 | src/npcs/dbg/view_ways.c | out, seed, fps, scene, stage, frames, shots, start, realm, terrain, npcs, cameras, there, went, touched, done |
| `RealmBlocksView` | 15 | src/debug/com/_.c | names, out, realms, stage, seed, page, frames, realm, cameras, models, clones, labels, grids, blocks, texts |
| `ModelVariety` | 13 | src/models/dbg/variety.c | out, models, themes, models_count, themes_count, first, model, theme, stage, waited, owner, builds, palettes |
| `TurretView` | 9 | src/turrets/dbg/turret_view.c | out, stage, frames, shots, begun, time, middle, foe, blocks |
| `SmashView` | 8 | src/vodes/dbg/smash_view.c | out, stage, time, begun, floor, count, values, solid |
| `BlockShot` | 6 | src/vodes/dbg/block_shot.c | out, names, use, stage, time, floor |
| `BrainWatch` | 6 | src/editor/brains/dbg/watch.c | out, script, window, frames, clip, clipped |
| `GraphView` | 6 | src/editor/dbg/graph_view.c | out, graph, realm, root, step, frames |
| `ModelSlices` | 6 | src/models/dbg/slices.c | seed, axes, names, out, realm, frames |
| `MusicView` | 5 | src/editor/dbg/music_view.c | out, seed, stage, frames, songs |
| `EntityExport` | 4 | src/debug/dbg/export.c | at, from, parts, file |
| `TextureSheet` | 4 | src/textures/dbg/sheet.c | names, folder, seed, graphs |
| `ThemesView` | 3 | src/colors/dbg/themes_view.c | out, seed, themes |
| `NpcSays` | 2 | src/ai/dbg/says.c | name, says |
