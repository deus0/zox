# Editor
The debug tools inside the game: the visual tests window and gizmos. The editor itself (its windows, menus and the
graph editor) is documented in [doc/editor](../editor/_.md); its plans in [plans/editor.md](../plans/editor.md), its
tasks in [ui.md](../todo/ui.md#editor).

## Windows as tabs

Drop a window on another's header and the two share its place, one seen at a time, a tab each above the header.

- Drag a floating window by its header. Over another window's header or tabs, a blue preview covers it: let go there. The
  dropped window is the one shown. A docked window has to float first, by its `<` button.
- Click a tab to show its window. Its `x` closes that window; a row too narrow for the names drops the `x`s, the one in the
  shown window's header stays.
- Drag a tab off its row to take the window out. It floats under the mouse and is still held, so it can go straight to an
  edge or another header.
- `<` takes only the shown window out. A window left alone has no tabs.
- Tabs move, resize and dock together: a floating set dropped on an edge docks as it is, on a header it joins that one.
- An edge still docks a window as it did, and the window that was there floats.

How it's made: [uis.md, docks](uis.md#docks).

## Scene

**Window → Scene** opens the world seen by a camera of its own, as a tab beside the game's. The game's view and camera stay
as they are, and the game keeps running. It's a window like the others: tear its tab off to float it, dock it on a side.

| On the picture | Does |
|---|---|
| Hold the right button | look round with the mouse |
| W A S D while held | fly ahead, back and sideways, the way it looks |
| E, Q while held | up, down |
| Wheel while held | faster, slower |
| Wheel | ahead, back |
| Click someone | inspect them, i.e. an npc: what it's up to is over it with the gizmos' [Npc Gizmos](../engine/tools.md#view_navi-what-npcs-ai-is-up-to) on |

- It starts behind the game's camera and looks the same way. The land there is what's loaded round the player.
- The `g` in its header hides and shows the grid: a line a metre at height 0, a bolder one each ten, x red and z blue. Land
  above height 0 covers it.
- Its keys are the player's actions ([inputs.md](../engine/inputs.md)), so while it's held they move nothing in the game.
- It costs a second drawing of the world, only while its window is seen ([uis.md](uis.md#a-cameras-picture-in-the-ui)).

Code: `src/editor/viewers`. Test: `scene_view`.

## Viewers

With something to show, an inspected entity has a yellow row for it at the top of the inspector. It opens as a tab beside the
game's, a window as the others: tear it off, stack it, dock it. A click on the component's own row (`TextureData`, `MeshVertices`,
`MeshIndicies`, `Model`, `SoundData`) does the same. One that's open already comes to the front.

**open texture**: its pixels, fitted, with its size in the title. See through ones show the checkerboard.

- The wheel zooms, dragging with the right button moves it, as in a node graph.
- It's a copy from when it was opened: a texture that changes is opened again to see it.

**open model**, **open mesh**: it on its own over a grid, fitted. The world isn't in it, nor is it in the world's view.

- Dragging with the right button turns the view round it, the wheel brings it nearer.
- It's the mesh itself, not a copy: it changes as the mesh does. A model shows its most detailed mesh.
- It's fully lit at any hour, without a sun. A mesh needs vertex colours, so one with only a texture has no row.

**open sound**: its wave, its length in the title. The header's buttons play it, pause it and stop it, a line on the wave shows
where it is. It plays a copy, the sound itself isn't triggered.

Code: `src/editor/viewers`, each kind a line of the list in `eve/open.c`. Tests: `texture_view`, `model_view`, `sound_view`, `viewer_open`.

## Brains

An inspected brain, neuron or cluster, or an npc with one (its `BrainLink`), has the row **open brain**: the running [brain](neurals.md) in the node graph window, live.

- A card is a neuron, its number in the brain's text on it. Orange says more than nothing, blue less, the louder the brighter. The action
  picked has a white edge
- A cluster is one card with how many it has and a picture of them, a pixel each, dimmed while it rests
- A wire is what one hears of another, left to right: orange adds, blue takes away, thick is a heavy weight, bright is loud now. All a cluster
  hears of one is one wire, its heaviest. One round under goes back. Violet steers
- One with a [pendulum](../engine/tools.md#brain) to keep up has it under its panel, from above: how far its feet reach, where they press (blue), its centre
  (orange) and where that would come to rest (white). **lost** is how often it lost its footing, of the times it was pushed

Editing it, while it runs or paused:

| Do | For |
|---|---|
| click a neuron | its numbers on the right, whom it hears and who hears it, the wires that aren't its own faded |
| type into a number, Enter | another weight, bias, sense, hold, threshold, rate. What's typed at **says** is said once |
| click an output, then an input | the second hears the first, or no more if it did |
| right click | a neuron or a sense added; on one: act by it, move it, remove it |
| **Pause**, **Step**, **Go** | it stands still, a frame at a time, on |
| **reward it** | a reward by hand |
| **line** | any line of [its text](../engine/tools.md#brain) |

Each is a line of its text, done between two frames, so it's what a game or a file would do. To picture one or open one from a file:
[its tool](../engine/tools.md#a-brain-in-the-window).

Code: `src/editor/brains`. Test: `brain_window`.

## Visual tests

In debug builds, press **J**, choose **Window → Tests**, or enter `/show-tests` in the terminal. The window groups the app's visual test entities into 2D UI, 3D UI, World, and Stress tabs. Use a button or enter a command such as `/test text` to run the same test. The app registers these tests before a realm loads.

Each button links to its test through `VisualTestLink`. A `Run` observer executes the tagged test for the requesting player. The Text, cube, mass chunk, and persistent 3D UI previews expire after 15 seconds through `DestroyInTime`. Popup3 uses its own short lifetime. World tests that need a realm, character, or camera report the prerequisite.

## Gizmos

Press **G** or open the Options **Debug** tab to change gizmo settings. Both read the app's settings, so the terminal can use the same controls. Try `/toggle gravity-gizmos`, `/toggle intersects`, or `/set lights-gizmos 2`. Lights uses 0 for off and positive values for octree depth plus one. **Bones Preset** sets Bone Gizmos, Transparent Mesh, and Paint Weights together. Terrain, Character, and Vode bounds use child debugger entities. Each child draws its target’s bounds using the target’s current transform. Set its gizmo mode to 0 to remove the debugger children.
