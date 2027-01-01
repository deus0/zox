# Children put in a list of a fixed size, to look at

Calls of `zox_get_children`, `zox_get_children_by_id` and `zox_get_children_by_id_recursive` in the engine. Children past the list's size
are left out, with only a warning (`Exceeded Capacity`, [warnings](../todo/warnings.md)). Written by `bash bsh/lint/shape.sh --save`, do not edit.

- **loop**: the list is gone through once and nothing else. `zox_each_child` does it without one, however many there are. `zox_children`
  where the loop breaks or returns, `zox_children_collect` where it changes the children in an immediate pass
  ([collections](../patterns/collections.md))
- **list**: counted, indexed, gone through again or handed on, so a list can be right. Look at its size: is it the most there can be

| Use | Place | Size |
|---|---|---|
| loop | src/ai/fun/skills.c | `npc_skills_max` |
| loop | src/apps/sdl/inputs/sys/mouse.c | `children_capacity` |
| loop | src/apps/sdl/inputs/sys/mouse_constrain.c | `children_capacity` |
| loop | src/builder/sys/watch.c | `builder_watch_pieces` |
| loop | src/controllers/controllers3/sys/shortcuts.c | `zox_children_capacity` |
| loop | src/controllers/free_roam/sys/move.c | `zox_children_capacity` |
| loop | src/controllers/free_roam/sys/toggle.c | `zox_children_capacity` |
| loop | src/controllers/free_roam/sys/toggle.c | `children_capacity` |
| loop | src/dialogues/eve/closed.c | `zox_children_capacity` |
| loop | src/dialogues/eve/talk.c | `zox_children_capacity` |
| loop | src/editor/fun/list.c | `zox_children_capacity` |
| loop | src/huds/sys/navigator.c | `zox_children_capacity` |
| loop | src/huds/sys/terminal.c | `zox_children_capacity` |
| loop | src/huds/sys/terminal.c | `zox_children_capacity` |
| loop | src/huds/sys/terminal.c | `zox_children_capacity` |
| loop | src/inputs/fun/actions.c | `zox_children_capacity` |
| loop | src/inputs/fun/input_util.c | `zox_children_capacity` |
| loop | src/inputs/fun/input_util.c | `children_capacity` |
| loop | src/lights/lights3/transitions/transition.c | `zox_chunk_meshes_max` |
| loop | src/lights/lights3/transitions/transition_legacy.c | `zox_chunk_meshes_max` |
| loop | src/lights/lights3/transitions/transition_shared.c | `zox_chunk_meshes_max` |
| loop | src/lights/lights3/transitions/transition_shared.c | `zox_chunk_meshes_max` |
| loop | src/models/fun/run.c | `node_variables_max` |
| loop | src/models/fun/run.c | `node_variables_max` |
| loop | src/nodes/fun/graph.c | `node_variables_max` |
| loop | src/nodes/fun/graph.c | `node_variables_max` |
| loop | src/nodes/io/lines.c | `node_variables_max` |
| loop | src/nodes/io/lines.c | `node_stack_variables` |
| loop | src/pals/fun/slot.c | `layouts2_children_capacity` |
| loop | src/parts/fun/pose.c | `zox_children_capacity` |
| loop | src/parts/ins/menu.c | `zox_children_capacity` |
| loop | src/parts/ins/parts_window.c | `zox_children_capacity` |
| loop | src/parts/sys/combine.c | `zox_children_capacity` |
| loop | src/parts/sys/combine.c | `zox_children_capacity` |
| loop | src/players/fun/_.c | `zox_children_capacity` |
| loop | src/players/sys/game.c | `zox_children_capacity` |
| loop | src/regions/fun/zones.c | `zox_children_capacity` |
| loop | src/skills/auras/sys/collide.c | `zox_children_capacity` |
| loop | src/skills/auras/sys/remove.c | `zox_children_capacity` |
| loop | src/skills/sys/tentacle.c | `tentacle_bits` |
| loop | src/slots/fun/_.c | `layouts2_children_capacity` |
| loop | src/slots/fun/_.c | `layouts2_children_capacity` |
| loop | src/slots/fun/_.c | `layouts2_children_capacity` |
| loop | src/terrains/voxel/ins/graph_blocks.c | `node_variables_max` |
| loop | src/ui/interaction/fun/_.c | `layouts2_children_capacity` |
| loop | src/ui/interaction/sys/drag.c | `zox_children_capacity` |
| loop | src/ui/navigation/sys/begin.c | `layouts2_children_capacity` |
| loop | src/ui/navigation/sys/click.c | `children_capacity` |
| loop | src/ui/navigation/sys/gamepad_ui.c | `zox_children_capacity` |
| loop | src/ui/navigation/sys/gamepad_ui.c | `zox_children_capacity` |
| loop | src/ui/navigation/sys/navigation.c | `children_capacity` |
| loop | src/ui/widgets/fun/pan.c | `64` |
| loop | src/ui/windows/fun/_.c | `zox_children_capacity` |
| loop | src/vodes/chests/fun/open.c | `zox_children_capacity` |
| loop | src/vodes/fun/block_window.c | `zox_children_capacity` |
| list | src/actions/sys/select.c | `layouts2_children_capacity` |
| list | src/actions/ui/fun/_.c | `layouts2_children_capacity` |
| list | src/apps/sdl/inputs/sys/touchscreen.c | `children_capacity` |
| list | src/bones/sys/arm_control.c | `zox_children_capacity` |
| list | src/huds/fun/taskbar.c | `1` |
| list | src/huds/ins/datagrid.c | `layouts2_children_capacity` |
| list | src/huds/ins/datagrid3.c | `layouts2_children_capacity` |
| list | src/huds/ins/taskbar.c | `2` |
| list | src/huds/sys/navigator.c | `zox_children_capacity` |
| list | src/meshing/meshing3/fun/materials.c | `zox_block_materials` |
| list | src/meshing/meshing3/fun/materials.c | `zox_chunk_meshes_max - count` |
| list | src/mountains/sys/maps.c | `zox_children_capacity` |
| list | src/musics/fun/playlist.c | `64` |
| list | src/networking/fun/peers.c | `max` |
| list | src/nodes/fun/stack.c | `node_variables_max` |
| list | src/nodes/fun/stack.c | `node_variables_max` |
| list | src/nodes/fun/stack.c | `node_stack_variables` |
| list | src/nodes/io/lines.c | `node_variables_max` |
| list | src/nodes/io/lines.c | `node_variables_max` |
| list | src/npcs/sys/population.c | `zox_children_capacity` |
| list | src/pals/ui/window.c | `layouts2_children_capacity` |
| list | src/pickups/sys/drops.c | `capacity` |
| list | src/quests/sys/dialogue.c | `capacity` |
| list | src/quests/sys/dialogue.c | `capacity` |
| list | src/quests/sys/dialogue.c | `capacity` |
| list | src/stats/ui/eve/panel.c | `zox_children_capacity` |
| list | src/towns/fun/home.c | `zox_children_capacity` |
| list | src/ui/glyphs/io/save.c | `max_save_data_fonts` |
| list | src/ui/glyphs/pre/graph.c | `256` |
| list | src/ui/glyphs/sys/glyph_map.c | `256` |
| list | src/ui/navigation/sys/gamepad_ui.c | `16` |
| list | src/ui/navigation/sys/navigation.c | `zox_children_capacity` |
| list | src/ui/navigation/sys/navigation.c | `zox_children_capacity` |
| list | src/ui/touch/sys/joysticks.c | `children_capacity` |
| list | src/ui/widgets/sys/scrollbar_handle.c | `layouts2_children_capacity` |
| list | src/vodes/chests/fun/open.c | `zox_children_capacity` |
| list | src/vodes/chests/fun/open.c | `zox_children_capacity` |
| list | src/vodes/vodes3/sys/animate.c | `64` |
