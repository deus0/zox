# Player controllers

What a player's [input actions](../engine/inputs.md#the-action-layer) make its [character](characters.md) and camera do
(`src/controllers`). Npcs are moved by [ai](npcs.md) instead.

**It only turns input into requests, the owner of the subject answers.** It reads actions (`ActionJump`), never keys or
devices, and adds a tag (`TriggerJump`) the character answers. What a jump, a door or a talk does is not its to know
([what is still to move out](../todo/modularity.md)).

| Input | Read by | i.e. |
|---|---|---|
| a press | an observer of the action's `KeyDown` | use, crouch toggle |
| held | a system on the action | walk, run, crouch, attack |
| a push or pixels | a system on the action | look, zoom |
| a press that may wait | an observer keeps when, a system asks once it can | jump |

Who may act is asked in one place, [fun/act.c](../../src/controllers/controllers3/fun/act.c): playing, not held still, by its
camera.

## Jump
1. Pressed: `jump_pressed_event` keeps the time on the action (`JumpPressed`).
2. `player3d_jump_system`: tapped in the last 0.2 seconds or held, and it can jump: adds `TriggerJump`.
3. The character [jumps](characters.md#jumping).

So a tap just before landing still jumps, and holding it swims up. Tests: `jump_press`, `jump_tap`.

## The third person camera
`orbit_camera_system` ([sys/orbit.c](../../src/controllers/controllers3/sys/orbit.c), its numbers in [set/orbit.c](../../src/controllers/controllers3/set/orbit.c), a game sets its own) orbits its
`CameraTarget`, what it's doing kept in its `OrbitView`.

- **A look is at once.** What's eased is what it looks at: over the target's head, a little ahead of it. A jump goes up in the view
  without it (`orbit_rise`)
- **By itself** it swings behind the way its target means to go (`MoveDirection`, never what shoves it), after `orbit_auto_delay` with no look and no faster
  than `orbit_auto_most`. Backing towards it doesn't turn it
- **Further off** a fast target, looking down more downhill. Nothing it eases starts at once: a turn that did was seen as a jolt
- **What's in the way** brings it closer ([orbit_free.c](../../src/controllers/controllers3/fun/orbit_free.c)): smooth land, blocks, solid boxes, loose bodies, and
  anything with a `CameraBlock` (a tree: an upright column). It rises over smooth land behind it

Tests: `third_person_moves`, `third_person_inputs`, `orbit_drag`.

## Talking
A use (`TriggerActionB`) also asks to talk. `player_talk_system` finds who to, sets it as the character's `Target` and adds
`TriggerTalk`, [dialogues](dialogues.md#talking-to-someone) does the rest.

- first person: who its ray is on. An XR hand: who that hand's ray is on
- its body seen (third person, from above, a platformer): who its ray is on, if they have something to say. Else, unless the
  ray is on a [block with a use](vodes.md#a-right-click-on-one-activations) (a door: one press does one thing), the closest one with something to say in front of it, 60 degrees
  to each side, within reach (3D its ray's reach, 2D 2.5 tiles: `talk_tiles2`)

Pause (escape) pressed talking adds `TriggerLeave`, dialogues leaves the talk.

Tests: `talk_aim`, `right_click`.
