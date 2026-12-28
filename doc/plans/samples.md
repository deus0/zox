# Samples: what makes a good one (proposal, 2026-12-28)

Notes from looking at how Godot, Unity and flecs teach with small programs, then what we take from it for [sam](../../sam/readme.md).
How one is written today: [howto/samples.md](../howto/samples.md). Findings are what the pages say, marked **own** where it is our
opinion. Nothing here is copied, only ideas.

## What was found

Godot, [demo projects](https://github.com/godotengine/godot-demo-projects)
- Grouped by area: 2d (27 demos), 3d (33), audio, gui, loading, networking, xr and more. Each folder is a project of its own with a README
  (purpose, language, renderer) and a screenshot, e.g. [2d/instancing](https://github.com/godotengine/godot-demo-projects/tree/master/2d/instancing)
- The same subject appears in 2d and 3d (particles, platformer, navigation, lights and shadows, kinematic character, physics tests)
- Its [quality issue](https://github.com/godotengine/godot-demo-projects/issues/390) asks for one feature a demo, and lists complaints: it is
  hard to tell what a demo is meant to show, little is commented, some teach habits that only "just work", few are linked from the docs,
  some are too bare and some are whole games that belong elsewhere
- GDQuest's [rules for demos](https://gdquest.gitbook.io/gdquests-guidelines/creating-tutorials/coding-godot-demos-for-tutorials): keep the code
  as simple as the subject, code inline and not spread over files, no future proofing, pick one solution, explain every line, plain shapes so
  no art hides a problem. Their [essay on tutorials](https://www.gdquest.com/library/whats_wrong_with_most_godot_tutorials) says to
  start from a concrete example and not bury it under everything else being introduced at once

Unity, [EntityComponentSystemSamples](https://github.com/Unity-Technologies/EntityComponentSystemSamples)
- Grouped by package (Entities, Physics, Netcode, Graphics). Newcomers are sent to a path, "DOTS 101": Job System, Entities, Physics, Netcode
- Entities 101 goes: entities and components, systems, baking, the HelloCube samples, Kickball, StateChange. HelloCube is numbered
  folders, one idea each ("14. StateChange"). Each step has a video, 6 to 55 minutes
- The Entities samples have a README per section: Baking, Boids, Graphical, Streaming
- I found no write up of what beginners dislike. The Learn page for HelloCube is gone ([link](https://learn.unity.com/course/basics-dots-jobs-entities/tutorial/learn-entities-with-hellocube))

flecs, [examples](https://github.com/SanderMertens/flecs/tree/master/examples/c) and
[quickstart](https://github.com/SanderMertens/flecs/blob/master/docs/Quickstart.md)
- Examples are folders by feature: entities, hello_world, observers, prefabs, queries, relationships, systems, modules, reflection, script. A
  feature has many small ones: observers has nine (basics, custom_event, entity_event, monitor, yield_existing, propagate, two_components...)
- One is one C file of about 100 lines: a header comment of about 20 lines saying what the feature is, short comments on each step, and the
  program's expected output as a comment at the end ([observers/basics](https://github.com/SanderMertens/flecs/blob/master/examples/c/observers/basics/src/main.c))
- The quickstart has 16 sections in the order world, entity, id, component, tag, pair, hierarchies, type, singleton, query, system, pipeline,
  observer, module, each with a snippet. It says it is for getting the idea of what features exist

## What the three cover that we don't (own reading)

- Godot: tweens and animation, a finite state machine, navigation and pathfinding, skeleton, instancing, 2d and 3d of one subject
- Unity: baking (authored data turned into runtime data), streaming, boids (many agents), networking, an order of reading with a goal
- flecs: singletons, pairs beyond a single link, pipeline phases, modules, reflection, an observer for each kind of event, the quickstart's order

## What makes a good sample (own opinion)

1. One feature of the engine, in a name that says it. A pattern shows by being written as its doc says, several in one sample where it needs them. Not a sample a pattern
2. Under 100 lines, one file, read top to bottom, a header saying what it shows and the output at the end (flecs and we already do this)
3. Plain shapes and our own data. Nothing a user must make or download to see the point
4. What you will see is stated and checked: the log, or a picture. A sample whose picture is dull is not done
5. An order of reading: the folder says the subject, the table says what to read first, and a row says what it needs from the ones above
6. What is awkward stays in. A long call is a finding for the engine, written down, not hidden by a helper
7. It starts on its own in CI, so it cannot rot
8. Linked from the docs where it helps a reader, and says what it leaves out

## What to change in ours

- Order the readme as a path: hello, systems, queries, events, prefabs, links, parents, timing first, then a subject at a time
- A row says what it needs (the samples before it) and where the feature is documented, only where that helps
- The small subjects we lack: a singleton, a state as tags, an optional term, spawning and deleting many over time, a component with an array,
  a module of our own
- The first five a new user meets today are hello, systems, queries, events and prefabs: all log only, no picture till the sixth. Put a window earlier, so the second or third is something to look at
- Samples that need a shown model, texture or sound each repeat setup of the view. Where three share the same lines and any game would want them,
  the engine should own them (the lit cube was the first)

## The list

The second batch is done or listed in [todo/samples.md](../todo/samples.md): groups basics, nodes and levels, each a folder in
[sam](../../sam/readme.md). Order was nodes, levels, basics. A sample that needed an engine change was skipped and written down there.
