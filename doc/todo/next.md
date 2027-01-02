# Next
After this week's list ([current.md](current.md)): the features next, in order. Every other feature, by area: [world](world.md) · [dungeons](dungeons.md) · [characters](characters.md) · [gameplay](gameplay.md) · [ui](ui.md) · [rendering](rendering.md) · [engine](engine.md) · [ideas](ideas.md).
Bugs are in [bugs.md](bugs.md), refactors and optimizations in [refactors.md](refactors.md), finished work in
[done.md](done.md).

## After the bug week (2026-12-15)
First: lit blocks then mossy dirt (doc/plans/lit_blocks.md), xr hands and controllers as separate devices, settings perf tests.
- character skeleton stress tests and their optimisation (2026-12-21): many bodies spawned at once (a town's npcs
  arriving cost the Quest 7 frames of ~40ms merges and observers, current.md 0's Quest baseline), measured and made
  cheaper; mass entity spawns in general (particles too?). Investigation first: what a body's spawn costs (its
  entities, components, observers), then the approach agreed
  - 12-21 the Quest walk again, observers timed (tst/vr/profile/town_walk, observers.csv): lowest low 7fps. The town's
    arrival (frames 4546-4551): flecs' observers 30-37ms a frame, yet zoxel's own observers add up to under 1ms
    (net_voxel_generated_event 0.4-0.6, on_gravity_voxels 0.2, hierarchy_child_event 600 calls 0.07): the time is
    flecs' event emission itself (378 observers matched on every add and remove, ~500-800 adds a frame), not a
    callback. Next: count the observers each add is matched against (which match ChildOf, IsA, the body's tags),
    fewer or narrower observers, or the npcs' adds spread over frames
  - the same walk's slowest systems: combine_vox_system 88ms (frame 4549, 3 bodies) and 67ms (one), body_combine
    5.6ms; skeleton_mesh_grid_system 63ms in one frame (4770): one body's fill over its 3ms budget, a body can't
    be split by the budget (model_grids.md)

- [inputs] one action layer with input maps by context (doc/plans/inputs.md, audit doc/engine/inputs.md); touches TriggerActionA/B/E (2026-12-19)
- xr body calibration (later, doc/design/vr.md): a scene, a skeleton gizmo as tracked, the player's height logged
  standing, then arms stretched out, both triggers held to confirm: height and arm span onto their character;
  research how other VR games do it first. A metre is a block now (xr/fun/scale.c)
- ui animations by texture masks and shader inputs (a fade, a fill, a highlight), not regenerating their textures: the
  regeneration lags the ui
- texture and vox graphs flattened into a stack (compiled once, run within a frame budget); ui masks and the VR glass
  look (approved 2026-12-14, in progress)
- sounds by node graphs ([sounds.md](../plans/sounds.md) step 3 on; the realm's instruments done 2026-12-22): an
  instrument's base sound made by a graph
  - sounds as node graphs, with seeds and variables: sound and math nodes reused, sound nodes generated
  - better isolated tests (the sounds module's own, small fixtures)
  - the realm's sounds referenced from here (doc/modules/audio.md)
- fireball (doc/design/skills.md): held in the hand while the trigger is held, lighting round it, aimed, thrown on
  release; realistic flames; grass and enemies catch fire (spreading a later upgrade)
- gear slots finished, held weapons included (a weapon held in a hand slot, drawn and swung), with their animation:
  on the active ragdoll bodies (the dynamic bodies drive the swing, less hand made animation)
- chop ([design](../design/skills.md#chop)), once the voxel trees are placed (2026-12-27). On what smashing blocks does already
  ([vodes](../modules/vodes.md#smashable-blocks): gaps that grow, chips, pieces with bodies), a tree's voxels in place of a block's:
	- [ ] a hit cuts where it lands: a notch in the trunk's own voxels, chips of its wood, health at that height, healing if left
	- [ ] cut through, all above comes off as one body, by its limbs (each voxel knows its own): it tips away from the notch, falls
	  and lands. The stump stays
	- [ ] a branch cut off by itself the same way
	- [ ] lying down it's chopped again into logs, its leaves smash off as pieces and are gone
	- [ ] a sharp weapon cuts, others only knock leaves off; a lumberjack is faster and gets more wood (jobs)
	- needs voxel colliders for the fall to rest on its branches ([characters](characters.md#physics-and-movement)); on the trunk's
	  box till then
- perf tests that automate settings: each rendering setting (post effects, view distance, shadows, refresh rate)
  stepped through on a fixed scene, its frame time recorded per setting and device (desktop, Quest), so settings'
  costs are measured, never guessed (later: presets picked from the numbers). Outlines, bloom and hdr on the desktop done
  2026-12-22 (bsh/tools/perf_settings.sh); left: view distance, shadows, refresh rate, the Quest, and numbers off a quiet machine
- lit blocks (doc/plans/lit_blocks.md): grassy soil out of the sky turns to soil over time, any block by its
  components, checked as light changes, budgeted; tst lit_blocks, stress_lit_blocks. Then mossy dirt for dungeons
- xr hands and controllers as separate devices (doc/design/vr.md Controllers): now hands share the controllers'
  actions (hand_interaction_ext binds them to one pose a side, xr/openxr/input.c). A hand device each (prefab_device,
  as xr_controller), from XR_EXT_hand_tracking's joints, simultaneous with controllers (Quest's multimodal); held or
  put down by whether the controller is in its hand; the arm follows the hand, fingers posed; a put down controller
  shows as a ghost controller. Controllers alone still work. Needs the headset
- visual fly test, watch the camera fly, show a graph over the top of fps
  - camera just flys through world
  - visually see the speed ups
  - /flytest - opens a window with the render texture to this test camera - running in a seperate thingo

## Load tail rounds
- [ ] far 16's load tail (1.4s to 3.1s, after its load screen: meshes and swaps alone) is rounds of builds in a row:
      a region commits, its neighbours' borders rebuild against it, then theirs. Polling less didn't shorten it
      (experiments.md). Fewer rounds: far first reveals planned as they'll show (done under the load screen only, as
      a reveal beside one not shown yet is a hole while it's in view). Undecided: may show far-edge gaps for frames.
      First: the profiler's transition parts over a far 16 load, which stage a round waits on isn't known (2026-12-22)

## Post processing cost
- [ ] far 8 idle by post setting (2026-12-20, one run each): all on 558fps, outlines off 796, bloom off 635, both off
      548, both off and no tonemap 556, --nopost 1001. Not additive: both off is slower than outlines off alone, so
      the pass' cost isn't its effects but its render texture and full screen draw (or the cpu/gpu shared power,
      doc/howto/profiling.md). Per pixel, so it doesn't grow with chunks

## In game recording
- [ ] record the game at 60fps: each frame copied to a small ring of cached host buffers (vulkan_readback_memory_type)
      and read two or three frames later, so the game never waits on its read back (a screenshot's 22ms, was 270, is
      still over a 60fps frame); the frames encoded on a thread (gif, or a video)

## Module isolation (bsh/devops/module_deps.sh)
- [ ] a lower module can't see a higher module's components: the generated headers declare every module's
      components to all of them, so lights used saves' Loading unnoticed (moved to core, 2026-12-20); each module's
      header only its own and its dependencies', a use of a higher one a build error. No component or symbol is used that
      way now (bsh/devops/module_deps.sh, its backward lines, 2026-12-22), one variable is: cameras reads rendering's
      renderer_camera (src/cameras/fun/filters.c)

## Launch args on the ecs (src/_/args)
- [ ] every module's launch args each its own arg entity and observer (as apps' --window, src/apps/_.c), not one
      name list and a strcmp chain a module (process_arguments_apps and the 29 others): the arg's text its value, its
      help beside it

## Pages: screenshots and previews (deus.codeberg.page, codeberg.org/deus/pages)
Previews are visual reports and marketing in one: screenshots and gifs of what the game makes, current with master.
- [ ] a screenshots section, its animations too (a sword's slash and stab, walking, a door): made by CI from the game's
      own captures, refreshed with the tests' results
- [ ] /preview: six seeds' realms side by side, each a link to its gallery
- [ ] /preview/<seed> (e.g. /preview/8367282): a gallery of everything a realm makes: its blocks, items, plate and
      swords, characters and guards, towns, its colour theme; generated by the game headless (view_realm_blocks,
      guard_view) and published like the tests' report
- [ ] the galleries as a project reference: scripted tools and reviews read a realm's content from them, as they read
      the tests' report, without building the game

## Streaming

- the streamer its own entity, a child of the player's body, of the camera once detached (a ghost, a free camera):
  no streaming components on cameras; a head moving over a chunk edge (XR) no longer steps the whole stream
  (block placement lag, doc/engine/experiments.md)
- the streamer keeps its chunk until it's half a block past the edge (its own margin, in the streamer's position
  system), so walking along an edge doesn't step the stream back and forth (done 2026-12-23, tst streamer_margin)

## Vulkan XR (Vulkan is the flagship)

- the Quest build on Vulkan by default (XR on Vulkan and its multiview work: tested on the headset this week)
- VR fps: 60-70 on the Quest with post effects off and multiview off (2026-12-15), room to optimise: multiview on
  first, then profile the frame
- outlines: a cheaper pass as a second option, compared by screenshots after a VR look

## A body from a sketch (after the mvp)
- [ ] a sketch or a photo laid over a model, see through, lined up by the top of the head and the soles, with how wide each is by height (`view_model --over`)
- [ ] a model's outline from the front, side and back as a sheet to draw over, with lines at each head's height. What's drawn on it lines up by itself
- [ ] a tool that fits a graph's numbers to a drawing: it changes the pins it's told, a little at a time, and keeps what brings the two outlines nearer, by height. A front and a side
  view, as one alone says nothing of depth. Each pin stays in its range, so what comes out is still a body, and it's saved as a graph like any other to go on with by hand
- [ ] any graph with number pins, a creature or a sword too. A new race starts from the skeleton nearest to it
- [ ] what an outline can't say (muscles, a face, folds) is by hand after, over the same sketch

## Finer voxels as cards improve
- [ ] Block Res 7 (128 voxels a side of a block), the usual one on a strong card some day. The slider goes there since 2026-12-31 and 4 is the default, but a block's models
  stop at 64 voxels a side (`block_model_finest`): at 128 loading a realm went past 19 GB. The small nodes come first ([plan](../plans/unlimited_blocks.md)), then it's
  measured at 5, 6 and 7: memory, a mesh and which lods show it. Bodies have their own, Character Res, and go to 7
- [ ] people lit as our picture tool lights them (2026-12-31): the same body in the game and in the tool's light, side by side (`view_character --turn`), is flat in the game and
  round in the tool, voxel for voxel the same. What the tool does (src/models/dbg/picture_lit.c), cheapest first, each looked at by itself:
	1. a voxel's light is by how the skin faces round it, worked out as its mesh is made, not by which of 6 ways its side faces
	2. a light from a side, a weaker one opposite and the sky's from above, in place of one even light
	3. how much of the sky it sees, over some voxels and soft. Today's darkens each step's edge by itself, so a fine body is covered in lines
	4. its shadow, on itself and on the ground
- [ ] smooth models, what's left (2027-01-02). Done on the branch lighting, off by default: models drawn without their steps, made on the gpu or by marching cubes on the cpu
  (doc/modules/rendering.md there). Left
  - a town with it on: how long its slowest frame is as many models are made at once, and its memory
  - bodies in the game: the gpu's has the same faces as blocks, so their bone weights should fit as they are
  - only the part of the cube a model fills looked at by the gpu: at depth 8 most of its time goes on empty voxels, in blocks too
  - with GPU Meshing off, if the needs change

## Settings (doc/design/settings.md)
- [ ] the main menu turns settings down if it lags, a step at a time and told with an Undo ([settings.md](../design/settings.md#lag)).
  First Minimum, one setting with everything at its least, and what each setting costs measured, so the dearest goes first

- a Refresh Rate slider, its steps the display's rates (the screen's modes on a desktop, the headset's in VR), the
  highest by default, changed live; disabled with VSync off (the game runs as fast as it can)

## Trees (doc/plans/tunk_quadtrees.md)

- audit and refine the octrees (src/collections/octrees and their users): less code, fewer macros, easier to debug

## Paused (resume as workers free up, 4 at a time)

- XR player body at depth 6 and better hands (branch in ../zoxel-depth, hands worktree)
- goto pathing out of homes, near/goto by a name without its number (an old worktree, aa0ae9024235f4cc4)
- natural towns: grass, stones, hedges (doc/design/towns.md)

## Unlimited blocks (needed about 2027-01-05 to 2027-01-12)
- [ ] a realm has no limit of 255 blocks: all 11 steps built, each chunk with a list of the blocks it holds, its voxels a byte ([the plan](../plans/unlimited_blocks.md))
- [ ] later, eights that are alike kept once and shared, found by their hash (2026-12-30, the same place in octrees.md). Counted on real chunks first

## Realm variety (tool: view_realm_blocks)
- [ ] bodies: muscle and fat as sliders (a percentage each), smooth not five build types; the first pass's five
      models per part blended or the part shaped from the values directly (doc/design/parts.md, Builds)

- colours: each realm's blocks and items clearly its own (compare 10 seeds by eye, improve the colour generation)
- shapes: a little shape difference per realm in models (proportions, edges, details), later each realm its own shape
  language and preferences (round or angular, tall or squat, ornate or plain)

## Shops (doc/design/shops.md)

1. the realm's dyes in tiers, the merchant and the suit, the shop building (its own house type)
2. wares on stands, highlighted with a price over them when looked at, picked up by a click
3. buying by talking to the merchant with one, the merchant stopping who leaves without paying
4. a traveling merchant for villages with no shop ([shops.md](../design/shops.md#the-traveling-merchant)), after stealing is in: a rug on the
   ground by the square with wares on it (the shop's, src/vodes/wares), coming and going by the road, of a high level and hostile to a thief

## An elder who can hold their own ([skills.md](../design/skills.md#mana-shield))

1. the skill mana shield: a hit takes mana first and health once that's gone, a shell seen as it's hit
2. the skill call allies: allies within its reach (`combat_allies`, src/combat/fun/allies.c) fight who attacked the caller
3. elders given both and a lot of mana, in the game's data. An npc puts the shield up and calls when attacked

## Bosses ([bosses.md](../design/bosses.md))
The slime first:

1. a found chest is never loot itself ([rewards.md](../design/rewards.md), decided 2026-12-30): smashed, its loot spills and no chest drops. That's the main
   thing. Then it disappears once emptied, one a player put down stays
2. chests in tiers, each its look and its loot group (src/items/loot, src/vodes/chests)
3. a boss room, bigger and higher than the others, one a dungeon, with the highest chest in it
4. the boss: a big slime with big health, its tentacles the skill there is (src/skills/sys/tentacle.c)
5. the slam and the acid shot, skills any character can have
6. it splits into smaller slimes as it dies: what a character leaves when it dies is the game's data, so others can

Then the skinless giant, the first world boss, once people have their new bodies: its body of many chunks that stream in and its walk are tried bare first, as the most is unknown there.
Later, a play test of a world boss by a whole group in one room: several programs, each player led by orders in words (go for the left leg, fall back) that its brain carries
out, and what it sees and has told back in words. The same orders are what a player gives pals, and a captain guards.
Then the demon, once races are in and people have their new bodies. The stone guardian is an idea still.

## A world's years ([time.md](../design/time.md))
After towns are laid out anew. First as small as it can be: one empty land, a few settlers and a hundred years, a map drawn every ten, no houses and no blocks. It's step 1 of
[its plan](../plans/world_simulation.md#steps). It works if a look at the maps makes you want to know what happened to a town.
Beside it the map that's watched as it goes ([time.md](../design/time.md#watching-it)): play and pause, layers, a town's lines, then events put in by hand.
After it the [director](../design/director.md), who picks the events, by plain rules first.

## Structures from node graphs ([graphs.md](../design/graphs.md#structures))
Before the land ones, with the new house types (current.md 0.3 item 11):

1. a graph that makes one hut, drawn in roles, and view_structure shows it from a file as view_block does
2. the cottage as a file beside the code: the same rooms, doors and beds, and what a town costs to make as before
3. places marked in it (bed, chest, counter, work), read by homes and shops in place of what the code knows
4. new kinds as files, small ones for the local model: church, smithy, farmhouse, guard tower, longhouse. Then the old ones, and their code goes

## Land from node graphs ([graphs.md](../design/graphs.md#land))
Its design is a plan first, for a yes:

1. a graph that makes one chunk's voxels from its tunk's height, beside the code: the same land from both, block for block, and its time a chunk against today's
2. each node runs over a whole chunk's numbers at once, on a worker, by the nodes models have where they're the same maths
3. a view of a graph's land, a chunk alone and wide from above, as a picture, so one can be made and judged from a file alone, as blocks are
4. then the tunk's own maps, caves, what grows. Each lands when it's as fast as what it replaces. Homes, towns and dungeons stay placed in after
5. a realm's graphs are saved with it and given to who joins, so its land stays the same as the game changes ([saves.md](../modules/saves.md))

## Worlds under a dead sun ([caves.md](../design/caves.md#worlds-under-a-dead-sun))
A realm of its own kind, after caverns as big as valleys and two suns ([rendering.md](rendering.md)). What can come before, in any cave:

1. glowing mushrooms as blocks, small and tall, in a few colours, by the light of the block graphs (candles are one)
2. they grow in damp caves, more of them deeper, so a cavern has its own light
3. the biome Underground Mushroom is there already with its colours (src/biomes/fun/presets.c) and nothing underground to be in

## Skeletons and zombies ([undead.md](../design/undead.md))
After the new bodies are in the game (current.md 0.3 item 25), whose layers they are:

1. a skeleton: the bones alone, on the skeleton that walks already
2. a zombie: the body with some of its layers gone, a colour and a walk of its own
3. they spawn at night, and in dungeons
4. the virus ([virus.md](../design/virus.md)): after modifier genes (current.md 0.3 item 24). A bite gives it, its days as a stat that grows, the look by the modifier, a cure by holy light. Then a
   town with one sick in it, as a quest
   - a player who turns: guards against them, hidden by the dark and a hood, cured by the priest in the church ([virus.md](../design/virus.md#when-its-you)). The church is a house type of its own

## Bodies that stay ([physics.md](../design/physics.md#the-dead-stay))
1. a body at rest costs nothing a frame: its bones, muscles and brain stop, a shove wakes it. Measured with 100 lying about
2. it's saved, and stays for days
3. how it fell is kept with it, and played backwards by what brings it back ([physics.md](../design/physics.md#the-fall-kept)). Tried bare first: a body shoved over, then up again
4. after the new bodies: it ages a layer at a time, and what raises it or brings it back is a skill

## Conditions in dialogues ([quests.md](../design/quests.md#whats-said-depends-on-who-you-are))
1. a condition node in a dialogue's graph: a tag or a value asked of who's talking, a way on if so and one if not. First by level and what's worn, which are there now
2. a choice with a condition is left out for who doesn't meet it, and shows its icon for who does
3. the same asked before a quest is offered
4. the class, once a character has one

## Eve and Adam ([mainstory.md](../design/mainstory.md#eve-and-adam))

Small, once the new bodies are in the game:
1. two characters of the game's data with the graphs' own bodies as they are, no genome of their own rolled
2. two villages a world, at its far ends, Eve in one and Adam in the other. Always the same
3. their dialogue, a piece each visit, by what's remembered of the player and whether the other one was met

## The first quests ([quests.md](../design/quests.md#the-first-quests))
Rats, a town, flowers, wolves, a dungeon. For the first release:
1. a new game starts by a village, not a town, and one there offers the first quest
2. a rat, a small creature on four legs, on the wolf's skeleton (current.md, 0.3 item 23)
3. a quest names the one it follows (step 1 of the flowers below), and a slay quest names its kind: rats, wolves
4. the quest to find a dungeon, as the one to find a town is, then its boss slain (the boss slime below)
5. a giver asks only for what's there: a slay quest is offered while its kind lives near, the nearest town and dungeon are the ones named. Then quests made
   from what npcs need and see, with the world's simulation ([simulation.md](../design/simulation.md))

## Flowers for the elder, and your first pal ([quests.md](../design/quests.md), [zoxemon.md](../design/zoxemon.md))
The second quest of a chain, offered by the elder once the first (find a town) is handed in:
1. a quest that follows another: its giver offers it only to who handed in the one before. Any quest can name the one it follows, in the game's data
2. pick 5 flowers around the town. It's a collect quest, there already. To check: a picked flower is an item, and enough of them grow by every town
3. handed in, a few pals float round the elder, each with its name over it as a shop's wares have (src/vodes/wares), and you pick one: it's yours, the others leave.
   Which pals, and how many, is the game's data. What happens if you walk off without picking: they wait with the elder

## Dialogues in 3D on a screen
An engine option, the 2D ones stay, and zoxel picks 3D. A headset has them already, over the speaker's head and facing the player (`dialogue3_place`,
src/dialogues/fun/ui3.c), so this is the same window for a screen: clicked by the mouse, picked by a gamepad and by touch, big enough to read from where you talk,
and never behind a wall or past the screen's edge. A setting of the game's, and one a user can change

## Structures (doc/design/structures.md, after the shop)

1. the smithy and the farmhouse as house types, no farm animals yet
2. the guard tower: at the gate first, guards up in it

## Adventurers guild (doc/design/guilds.md, after shops)

1. its hall in towns and cities, the desk and who's at it
2. the board: hunts on it by the land round the town, read and taken there, handed in at the desk
3. requests by the town's own people, the guild's commission
4. mercenaries when a wave of monsters comes (with raids, doc/design/towns.md)

## Skillbooks (doc/design/items.md)

- the book as an item that teaches its skill, then its pages flipping and fading as it's read, then the beam of light and its sound

  - Build a shared rig-only fixture for the pose-maths tests: actions.c's six, xr_look_down, xr_fps, xr_wrist_stats (queued: pose-rig-fixture)
  - Merge the variant pairs to one run: xr_door/xr_door_down (queued: xr-variant-merge)
  - Keep the play-stage gate only for the voxel readers (xr_door); drop it for the rest
  - Cut the screenshot settles in xr_ui_over and xr_ui_steady: one middle-pixel measure per state, not per shot (xr_ui_over in, 12 frames a shot; xr_ui_steady left)
  - Run the batch once: list_scroll, door, terminal

## A character's own and a story ([mvp.md](mvp.md) goals 3 to 5)
Each its design first, in doc/design/, agreed before it's built.
- a player's character and an npc made one thing, only what drives it differs ([simulation.md](../design/simulation.md#who-controls-whom), 2026-12-30): first a list of
  what asks for `PlayerCharacter` (35 lines outside the tests) and why, then each moved to what it means, a few at a time
- races: catmen, orcs and more ([starting.md](../design/starting.md)), each its proportions, head, skin or fur, voice and land, as data. src/races is there
  and empty. Before character creation, which picks one
	- with evolution trees on them after ([genetics.md](../design/genetics.md#races-evolve), decided 2026-12-30): a race's data names the one it comes from and the conditions to become it, and it happens in a cocoon
- more body types and variation in each: height, build, limbs, face and hair by the seed, so a crowd has no twins. With the build sliders
  (Realm variety, above), after clothes that fit any body
	- everyone near you is one of a kind, genetically (2026-12-29): [genetics.md](../design/genetics.md)
	- a DNA viewer, a turning double helix with a rung a gene, seen through a render texture as the character viewer is, later in the editor too
	  ([genetics.md](../design/genetics.md#seeing-them)). After the first genes are in: 1) the helix of one character's genes in a window,
	  2) a rung pointed at says what it is, its part lit up on the character, 3) the pal viewer's two tabs, Body (all it
	  shows now) and DNA, once pals have genes, the player's mirror the same two for their own character (for the first release), 4) in the editor, a gene changed there grows the body again
- classes ([classes.md](../design/classes.md)): what each is good at and how it plays, the skills it starts with and grows into. The dark mage first: skeletons (above), then dark bolt, drain and raise dead,
  and the priest's with them, as light and dark are one work. src/classes is there and empty
- character creation, a simple screen first (2026-12-30): before a new game, the character seen turning, its race, class and name, and a random button. It can be in
  before races and classes are, with the name and the random button, and they join it as they come. The full one, body and face, is after the release
- more skills, each from [its how-to](../howto/skills.md), enough for every class to choose between
  - healing and holy ones ([skills.md](../design/skills.md#healing-and-holy-skills)): heal, holy smite and holy shield first (the shield beside mana shield, they share most), then the wave and the zone,
    resurrect last, as what a death leaves behind has to be there for it
- more quests: other objectives than slaying and fetching, chains, by the town's people and the guild
- after the release ([mvp.md](mvp.md)), a main story: written first, a page. Its places, people and boss are the game's own data, a realm's seed says where
