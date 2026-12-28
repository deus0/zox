# Samples
What is left to write in [sam](../../sam/readme.md), and what the samples found awkward in the engine. What was learned about good
samples and why these are the ones: [plans/samples.md](../plans/samples.md). How one is written: [howto/samples.md](../howto/samples.md).
Done items move to [done.md](done.md).

**Contents:** [To write](#to-write) · [Awkward in the engine](#awkward-in-the-engine)

## To write
Basics, only what the first eight don't show
- [ ] basics/states: a thing's state as tags, a query with `[none] !Tag`, a small state machine
- [ ] basics/spawning: many spawned and deleted over time. Spawn phase and `DestroyInTime`
- [ ] basics/changes: an observer on a component being set, beside `Dirty`
- [ ] basics/optional: an optional query term, and a singleton
- [ ] basics/array: a component of your own with an array

## Awkward in the engine
Found by writing samples, one line each. Nothing here was changed to make a sample work.
- There is no "show this model": a model's lods are built, waited on for a mesh with indices, then cloned and given `VoxMesh`, `Rotation3D` and a place (nodes/model)
- A model built by a graph has its voxel size passed to `spawn_blueprint_models_materials` and a mesh clone's origin is its corner, so a turn is about the corner (nodes/model)
- There is no "this cube takes this graph's texture": the cube copies the texture's data when it is made, so a texture drawn again needs `clone_texture_data` and `TextureDirty` by hand (nodes/pins)
- Texture node pins have a helper for a colour (`texture_node_color`) and none for a byte, an int or a float: each is `spawn_node_input` then `zox_setv` (nodes/texture)
- A graph built inside an observer is not there for the next spawn of that observer, so its pins log "has no input" and it is built at import (nodes/texture)
- A sound graph has no "play this": a preview is made, its output node's snapshot found and handed to `play_sound`, a frame later because spawns in an observer are not visible till it ends (nodes/sound)
- The debug pipe's `key` gives an action no press to observe: with `KeyDown` added to the action by hand the sound plays and the count goes up, so a press observer (`inputs.KeyDown`) can only be tried with a real key (nodes/sound)
- A level has no trigger: a pad that opens a door is a rule in the door, an each query over `PlayerCharacter` inside its system, because `OverlapEvent` tells spheres and loose bodies only (levels/door)
- A solid box that moves pushes a body out of its way and carries one standing on it up, but is not tested for coming down on one standing under it, so the walker starts on the lift (levels/lift)
