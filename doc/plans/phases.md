# Fewer phases

A frame has 15 phases (20 before 2026-12-29) and 10 waits (merges) today, from flecs' own 8 before 2026-09-17. This works out from the data how many it
needs. The answer on paper is 3, and 2 once poses are forces. Step 1 is half built, the rest not yet.

## What a wait is for

A phase is only worth having where there's a wait before it, and a wait is only for one thing: a system needs what **another entity's**
worker wrote **this frame**. So of every value handed from one system to another, three questions, in order:

1. Same entity? Its worker does both, in order. No wait
2. Is a frame old fine? 16 ms late, whole, and nobody can see it. No wait
3. Is it part of one picture (a hand and the sword in it, a body and the camera on it)? A wait, unless who writes it can also do the rest

A test that fails when a phase goes is a question to answer with these three, never a reason to add one.

## Today's ten, asked

| Wait | What crosses it | Asked |
|---|---|---|
| after spawn and upload | new entities, inputs | needed: only the main thread creates |
| before contacts | pushes given to a body by others (its balance, a hit) | a frame old is fine, but they're added into one value by many workers, and some would be lost. Needs a push each giver owns |
| before physics | what bodies do to each other | a frame old is fine: contacts are worked out from where bodies were |
| before follow | where a body moved to, read by its skeleton for its feet, its hands, its cameras | needed: 5 m/s is 8 cm a frame, feet would slide |
| before locals | what drives a pose (lean, twist, targets), read by the ik | not needed: nearly all of both already go by the skeleton's row, the same worker. The head's steadying, the hands' and head's of XR don't yet |
| before placing | every pose, read by the trees' placing | needed: placing is one run on the main thread |
| after placing | places, read by matrices, sounds, rays | there because matrices are on workers and placing isn't. Sounds and rays are fine a frame old |
| before drawing | matrices, cameras, what's culled | the same: gone if matrices and cameras are worked out where they're placed |
| after drawing | nothing | there because cleanup is on workers after a main thread run |
| after cleanup | tags taken off | see the open question |

## The three left

| Phase | Where | Does | Waits for |
|---|---|---|---|
| main | main thread | places what was posed, matrices, cameras, draws, presents. Then the next frame's inputs, spawning, uploads | the poses |
| update | workers | everything that thinks: state, ai, voxels, lights, ui, forces, and each body's own step | what main made |
| pose | workers | each skeleton for itself: drivers, ik, its bones' bodies. Layouts, trails, cameras' follow | where bodies moved to |

Drawing comes first in the frame and not last. The loop goes round, so it's still straight after the poses and nothing is seen later than
today. It puts all of the main thread's work in one run, where it's two runs now with the cleanup between them.

## Poses as forces, and two phases

Asked 2026-12-29: ik finds where a hand should be and a force takes it there, so why would a pose need a phase?

Half of it is so today. A near body's bones are bodies on their joints: the pose is what they want, and muscles turn them to it (`bone_body_step`).
But an arm or leg under ik skips its muscles and goes all the way at once, and so does a first person body, whose camera is on its head. The
ik works from where the bones were last frame, carried to where the body is now (`skeleton_now`), and that carrying is most of what the
pose phase waits for.

- The ik gives a wanted turn and never writes the bone's own. The muscles take it there, as strong as they are. A push, a wall or a heavy
  item then shows in the arm by itself
- A bone turns on its joint in its parent's frame and is placed after its body, so an arm never comes off a body that moved. Only what's
  held to the world is a frame old: a planted foot, a hand on a ledge. Its target is led by the body's own speed for that frame
- So poses go in update: main and update are left
- Left out: only the view, a first person camera or a headset's, and the ghost hands of VR. They're this frame's, set as main places things. The body follows it by its
  muscles, in VR too (2026-12-29): its hands and head go after the player's real ones, not exactly, and it can fall over
- To try first: a planted foot at a run, on stairs and at 30 frames a second. It must not slide or shake with the force that holds it. Bodies too
  far to be simulated have no muscles, their wanted turn is their turn

## What has to be true first

- **pushes**: a push is its giver's, read by the body it's for, in place of many adding into one value
- **poses by skeleton**: the head's steadying and XR's hands and head go by the skeleton's row as the rest do
- **matrices on the main thread** cost less than the two waits they save. To measure: placing 1000 things was 0.17 ms on 2026-12-27.
  If they cost more they stay on workers, and it's 5 phases
- **culling** is the heavy one of the camera's, and stays on workers in pose. It works out its own frustum already, from the camera's place
  a frame old it needs a margin for a fast turn
- **tags taken off in update** (open): a tag put on again by one worker while another takes it off is lost, as commands merge by worker.
  It's what stopped the spare rows patch too ([refactors.md](../todo/refactors.md), Thread safety). Without an answer cleanup stays a phase of its
  own, and it's 4

## Order of work

Each step stands alone, and is measured (average and slowest frame) before the next.

1. Names only: phases with no wait between them become one. 20 to about 10, no system does anything new. What leaned on the order inside
   one is written down, with what it hands over, and answered by the three questions
   Five are gone, the other five aren't names only (2026-12-30): inside a phase systems run in the order their modules are made, and each leans on its place
   - bodies into locals: right for all but a headset's head, posed by its camera's worker after the bones have turned (tst xr_head_frame, 0.6 radians
     off). It joins once that head goes by its skeleton's row, in step 2
   - end into render: the window's module is made first, so a frame would be shown before it's drawn
   - uploads into render: Vulkan sends a frame's uploads before its draws, so one already drawn would have the next one's data (read in the code, not run).
     Into spawn it's fine by that, but a program with no window turns uploads off by their phase
   - begin into spawn: a headset's hands and head would be read by some systems before they're located
   - writable into cleanup: an immediate system between threaded ones is a merge each
   None saves a wait, so they're not done for their own sake. Each goes with the step that takes its reason away
2. Poses in update, brought forward on 2026-12-30: every driver and the ik ask for a turn (`JointPose`) and muscles take the bone there, so nothing waits for
   them but a view. What still can't be a frame old is put on the main thread with the camera, or goes by its skeleton's row
3. Pushes owned by their givers: contacts and physics go in update
4. Sounds and rays to update, then matrices measured on the main thread
5. The tags' question, then drawing first
