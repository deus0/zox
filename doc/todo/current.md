# Zox Next

Bug week (to 2026-12-17): bug fixes and polish, no new features. Features waiting for after it, and VR optimising,
are in next.md ("After the bug week"). In priority order, each tagged by its module.

## 0. Highest priority
1. [ ] [saves] lag and crashes since the saves work: loading a save stalls its frames (the Quest's GL build: sim
      150-570 ms a frame, 2 s at worst, 3 then 31 of 125 chunks after a minute, a tiny save: realm.txt and
      blocks.txt only); found on the desktop (--continue --profile on a copy of the save), fixed, then rechecked
      - 12-21 not reproduced on the desktop (release, a tiny save of realm.txt and blocks.txt, --continue against a new
        game, profiled): Vulkan loads in ~1050 frames at 121fps, slowest 71ms, then plays at 98fps, slowest 24ms, the
        same as a new game (99fps, slowest 70ms); GL warm the same. GL's first launch (an empty shader cache) stalls
        4.3s on vox_gpu_count_system and 2.3s on vox_gpu_mesh_system, its shaders compiled at first use, a new game
        too. Next: the Quest with --profile on its save (or its save pulled off it), the stall may be its driver's
3. [ ] [xr] Quest baseline playable: its slow frames 20fps in release (the perf tests were terrain alone, not the
      game: perf_stream_game and an XR run instead). Its defaults done (xr_lower_graphics_defaults): post processing
      off for now, fades on (its near chunks are closer), fewer npcs (wild 7.8 to 5.9 round the player); next
      optimise till it holds
      - 12-21: a Quest profile (release, 4000 frames): the cpu's frame 10.1ms, the headset showed 27fps in the house
        and 84 outside: the gpu's the limit there. Spikes: skeleton_mesh_gpu_system 68ms once (a character's mesh),
        basic3_render_system ~30ms in three frames, viewport_clear_system 20ms once
      - 12-21 in work: the profiler's raw export (profile <name> / profile end: frames.csv, systems.csv, names.csv
        in tst/profile/<name>/; doc/design/tools.md), the gpu's frame time (vulkan timestamps), the cpu over every
        thread, memory, entities, draws and indices; bsh/tools/profile_summary.sh sums it up (fps, 1% low, systems
        by average, the 10 slowest frames whole). Next: tst/vr/perf.txt on the Quest, the town's middle to a house
        (goto town / goto house)
      - 12-21 the walk after the body meshes' split (tst/vr/profile/town_walk): 80fps, lowest low 8fps (131ms, frame
        2268): combine_vox_system 85.6ms (model_grids.md goal 4, in work). Its cause too, a town's arrival: frames
        2264-2270 (7 frames) terrain_characters_spawn_system spawns the town's npcs (17 bodies: bones, equips, clothes,
        body combines) with its chunks' vodes (225) and meshes (~400): ~750-1200 commands a frame, merges ~19ms and
        observers ~20ms each of those frames (the walk's only frames over 20ms of both). Which observers and
        components: a rerun with --ids. Fix to agree on (spread the npcs' spawn over frames, or cheaper observers)
6. [ ] [parts] a body's combine off the Quest's frame (65-127ms a body, its 1% lows in a town: tst/vr/profile): the
      clothes' bone resolve is half of it (10ms of 21 on the PC, 23 flood layers over 43k voxels). General fix: the
      bone octree's weights grown by a cellular automaton through the mask's open spots, one rule for every part and
      garment, at any depth (doc/howto/mistakes.md, niche solutions); its placing (8ms) and bone write (4ms) next
      - grids, 2026-12-21: parts unpacked once, the body placed in a grid and built once (octree_from_grid), the
        flood reads only the unset: 30-31 to 24-26ms on the PC (Block Res 6), the same voxels and bones
      - looks wrong in game: moving the arms moves the shirt's torso. The bones follow the mask; the shirt's sleeves
        are as deep as the torso at Block Res 6 (a slab at each side, its slice in tst clothes_res6), so they swing
        with the arms: the shirt graph's sleeves to fit the arm (an art pass)
      - one garment fitted to each wearer: 0.3, first item
      - clothes fitted per build (gear_builds_spawn, combine_fitted), bones grown from the body a part a turn,
        stopping at air and set bones: lands at finer Block Res (cloth several voxels thick); at Block Res 4 the cloth is
        one voxel thick, a side and a sleeve one wall: pose the character models (arms out from the torso) for those
      - the player's shirt isn't one of its builds' (a log in build_body_parts: no build model for it, a body of
        build 0.99 0.75 wore the average's, stretched): find why its vox has no build group (npc shirts do?)
      - 12-21 the walk's lowest lows now (36 fps, 28ms): a gpu spike (frame fences 17ms in viewport_clear, the gpu's
        frame 30ms), skeleton_mesh_gpu_system 12.6ms (a character's mesh), a 27ms frame outside the systems
      - valgrind can't run here (the system's libraries use AVX-512): time a system with temporary logs
      - 12-21 next: the combine on octrees, no flattened arrays (doc/plans/model_grids.md goal 5): flattening is much of
        its cost (each part's walk into a grid 1-2ms at depth 7, the garment masks 0.5-1ms); placing octree to octree
        (a part's closed node placed whole) and the bone growth a cellular automaton over the octree. Measured so far
        (goal 4, PC depth 7 a body): place 3.5ms, bones 2.0 (1.6 as a flattened automaton, branch
        model-grids-combine, held), octree 0.6, bone write 0.6, slowest 9.6; split in two stages, not worth it
5. [ ] [rendering] ray (occlusion) culling of chunks, for fps: a check after the frustum's
      (doc/plans/occlusion_culling.md, its step 0 measures first)
      - step 0 done (tst occlusion_count): rays miss hidden chunks, gpu depth chosen
      - the gpu depth trial built (branch trial-gpu-occlusion 7d62a7f19): no holes, it hides 83% of the house's
        indices, none over open land; 2-5% slower on the PC (cpu bound). Next: the Quest's gpu time first (towns and
        mountains are common), then each eye's own depth pyramid (xr draws each eye in its own pass)
## 0.2 Tonight, 2027-01-01
1. [ ] [docs] the zox wiki is started, on GitHub and Codeberg both, and the doc folder shrinks by what moves to it (326 pages now)
      - a wiki is a git repo of its own at each host (`zox.wiki.git`), so it can be pushed to both as the engine is, and be a submodule here
      - the split (decided 2027-01-01): what the engine is goes to the wiki, its code and which module owns what (modules, engine, features,
        editor, io, flecs). How it's worked on stays here, kept small (howto and its standards, patterns, todo, plans)
      - to settle: design, research, ideas, blogs and the generated stats; how a module's page is kept true when its code changes, as the
        wiki has commits of its own
      - links between the docs are checked and mended as pages move
2. [ ] [samples] more samples ([samples.md](samples.md)), a poly model by its node graph first
3. [ ] [towns] now, or after the style of the people: to decide
4. [ ] [lights] an experiment: can the game's light make the voxel models look as good as their turntables (2027-01-01)
      - the turntables are `bash bsh/tool.sh view_model <model> --turn 8,60`, drawn from the voxels on the cpu with nothing on the gpu
        (src/models/dbg/picture_lit.c): a key light, a fill and the sky. Each voxel has a normal smoothed over those round it, how much of the
        sky it sees (48 rays) and a soft shadow of the key light (6 rays)
      - the same models side by side, in the game's light and in the turntable's, and then those three tried one at a time. The first two
        don't change as a model turns, so they can be made once with its mesh
      - the one that gives the most goes in the game first, its look and its cost in frames (average and the lowest low) measured
      - a choice in the settings: the light there is now stays as an option
      - beside it: [plans/lighting.md](../plans/lighting.md), and studio pictures (33 under 0.3)
      - the sun goes lower and further round in a day, so the shading of people and models moves as it does (2027-01-02). The new light follows
        the realm's sun each frame already, its height held between 20 and 34 degrees: that range is what to widen, looked at from behind too
5. [ ] [debug] the control pipe's words are terminal commands, so a playtester types them in the game too, or gives them as launch arguments
      (2027-01-01): `/goto town`, `/move 8 0 0`, `/time off`, `/near door`, `/setting Tonemap 2`. Now a line with a `/` goes to the
      terminal, and the rest are words of the pipe's own, in a list beside it (src/debug/ins/control.c)
      - each is an argument of the module it's about, with its line of help, by the one way there is for both (`spawn_launch_args`, its
        ArgInvoke event); the pipe only reads lines and passes them on, its old words the same with no `/`
      - what it answers goes to whoever asked: the terminal's log, or the pipe's replies
      - what only stands in for hands (mouse, click, key, hold, pad, stick, aim) is last, and may stay the pipe's
      - [playtest.md](../howto/playtest.md)'s table and [terminal.md](../howto/terminal.md) become one list

## 0.3 Asked for 2026-12-29
0. [ ] [parts] gear fits its wearer: a cloth item adjusts to the body's shape as it's equipped, one item for a thin, a round or a tall
      body, any person kind, player and npc ([clothes_fit.md](../plans/clothes_fit.md)). Very important with all the new clothes: each
      suit makes five models now, one a build, and a body between two builds wears the nearest
      - the way (decided 2026-12-29): the shape is read from the body's own voxels as they are, and the cloth is made round it, its
        thickness and cut kept from the item. No builds, no shape data beside the voxels, so any body fits
      - the cloth falls and settles on the body as a fit is made, a cloth simulation of some tens of steps, so a sleeve hangs in one line and isn't
        painted on each piece of an arm (2026-12-30). Later the same runs each frame for what hangs loose: tails, skirts, capes
      - a body that changes its shape (fatter, a new part, another kind) has its clothes fitted again
      - the new bodies show how loose it still is (2026-12-31, Eve and Adam in the top and shorts at Character Res 5 to 7): the shorts reach up to the chest
        and lie over the top, the top comes through them in drips, a piece stands loose by an arm, and all of it hangs too wide to see a shape.
        Polish for later, with the eyes and hair ([characters.md](characters.md)). `bsh/tools/view_character.sh --turn` shows it
      - done when: every clothes item on the thinnest, roundest and tallest body has no skin through it, no gap and no stretched
        pattern, taken off and worn by another it fits them, and a town's bodies cost no more to make than now
      - a worker of its own once the rounder bellies of 10 are in, which change the bodies it fits. Shops go on beside it
2. [ ] [neurals] brains moving npcs: both experiments are done ([neurals.md](../plans/neurals.md#two-small-brains-for-an-npc)), plain rules won both
      - its first two jobs (named 2026-12-29): steering round a town, i.e. getting home, and keeping a body upright. A small brain each
      - before getting home: the heat map every npc shares is in ([navi.md](../modules/navi.md)), critters and lower monsters go by it, critters straying off
        the roads now and then. The search over it is in, and villagers go home by it at dusk, through doors and up a shop's stairs, and out in the morning
      - a town has far fewer beds than villagers (2026-12-29, seed 1: 6 houses with 11 beds to about 70 villagers in its walls), so most are
        homeless and only some were to be. The picks: houses with room for families, and as many villagers as
        a town's beds hold with a few homeless over (with item 10)
      - the first is in: plain steering beat a brain at getting home, so every npc on its way or wandering goes round others by that (`WayRound`), the brain stays
        off till one can learn walls
      - the second didn't pass (2026-12-30): on a bare pendulum today's balance rule catches harder pushes than any brain can, as a brain takes 3 frames. The rule
        is told how late signals are once they come late, a drunk's or a giant's. Decided the same day: a
        brain needn't be the better one, it's there to react and adapt, and it does keep the body up, by a player ([neurals.md](../design/neurals.md#near-and-far)).
        First the feet as physics (decided 2026-12-30): a planted foot's press on the ground moves the body, and the balance rule's push on the whole
        body goes (`balance_carry`). Falls too often? The balancer is improved, the push doesn't come back ([feet.md](../plans/feet.md))
        The plan is agreed ([feet.md](../plans/feet.md)), its steps 1 to 3 begun as one piece, npcs first and the player tried by hand before it's kept. Counted
        beforehand: grip alone makes more people fall, as sliding feet are what saves them today, so quicker steps come with it
        Steps 1 to 3 are built, and getting up by its own hands, knees and feet. Next the legs walk by themselves (step 4), and a hand or a foot slips on ice as
        it gets up
        Grip first, by the block's friction. Shown on ice too: people slip over on it and slide, their feet going from under them (2026-12-30)
        After it: steering tried again with better eyes. The brain that lost had 3 senses for what's in its way (left, ahead, right),
        a person and a wall felt the same. A fan of 7 to 9 looks, how far each is clear, people apart from walls and whether they come nearer, and a turn as
        sharp as needed in place of one of 4 moves. The same walks as before, trained by keeping the best of many, then by reward
        Next: on a real body, the brain balancing and today's rule a reflex under it that only acts as it's about to go over. Seen beside the plain rule, pushed
        and walking. A brain senses to acts in 3 frames: see first if its balance can go by a shorter way, sense to act in one
      - tools for npc ai grow beside it (2026-12-29): over an npc in words what it does, why, where to and who it sees is in, its brain opens from there
        ([tools.md](../engine/tools.md#view_navi-what-npcs-ai-is-up-to)). What comes next is a line more there, not a tool of its own
4. [ ] [saves] src/saves/settings has folders and no module of its own: made one or folded into saves
5. [ ] [tests] zoxel's speed runs and picture tools, 10 and 13 of them, moved out of the game: the runs to the modules they measure, run with
      zoxel, the tools to dbg/ folders behind a launch argument. Then the rules its removed tests asked and no engine test does, each
      a bare one ([refactors.md](refactors.md))
7. [ ] [all] every module's declarations in their folders, the whole project: components in com/, systems in sys/, observers in eve/ (708 out of
      place on 2026-12-29, `bash bsh/lint/style.sh --list places src/<module>`), till the lint's list is empty (queued, pals first)
      - left out till their present work is in: parts, neurals, particles
8. [ ] [all] every folder a module or named as a module's parts are (`--list folders`, 223 files): tool/ and tol/ are dbg/, gen/ goes in fun/,
      fun/ has no folders by subject (queued). To decide after: platform folders (windows, android's, openxr), the wrappers of
      sdl, the maths and sounds ones
      - a rule whose list is empty loses its saved counts (doc/lint/style.md), so a single one fails ci, a rule at a time: places and folders
        first, then the others (ecs 61 files, waits 118, mainthread 29, reach 348, globals 371 on 2026-12-29)
9. [ ] [flecs] systems off the main thread that neither spawn nor draw: 22 moved on 2026-12-29, 25 left with their reasons
      - then the ones that spawn and also think (audited 2026-12-29): first the auras' search for who is near, what's sensed, a projectile's ray.
        The search goes to the workers and tags what it found, an observer spawns from the tag
      ([refactors.md](refactors.md))
      - the about 140 that spawn, measured before any moves: what each costs a frame in a played game (`--profile`, by system), and how much
        of that is working things out. Worth a move only where that is real work: a system split over 4 workers pays from about 50 us, and
        a move costs a tag, a table change and the data read again on another core
      - the ones worth it work it out on the workers and tag what's to be made, an observer of the tag spawns it after. Many can
        spawn by an observer and need no system on the main thread at all: those are listed too, whatever they cost
      - the 36 left in work again (2026-12-29). 22 moved, the 25 left say why
      - fewer phases, 14 today (20 before 2026-12-29) and the goal 6 or fewer, agreed 2026-12-29: one at a time, each measured (average and slowest frame) before the
        next, once arms and legs are in (item 13). What each needs from the data is in [phases.md](../plans/phases.md)
        1. phases with no wait between them become one, 6 of 10 gone, 14 left. The other 4 lean on their order and save no wait, so each goes with the step that
           frees it (2026-12-30)
        2. poses in update (brought forward 2026-12-30): what poses a limb only asks for a turn now (`bone_pose_set`) and its muscles take it there, so a frame
           old is fine for all but a view: a first person camera, a headset's hands and head. A planted foot at a run and at 30 frames a second is tried first
        3. a push is its giver's: contacts and physics in update. Few give one to another's row: balance, what's held, a turret's shot
        4. sounds and rays in update, matrices measured on the main thread
        5. tags put on and taken off in one frame, then drawing first
10. [ ] [towns] shops, then smithy, farmhouse and guard tower
      - none of the three is begun (2026-12-30). A worker has them next, with 11 and the town's layout under it, once one of the four now is done
      - a town laid out more naturally: today its roads are spikes out from its square. As towns grow: along the road that came
        through first, side lanes off it that bend and meet, houses facing their lane and close together by the square, looser further out, the land
        followed. Agreed 2026-12-30: drawn from above first by many seeds, two or three ways to pick from, then built
      - done: dyes, merchants, the shop's house with its merchant in it, an item's worth, its stock, buying
      - its merchant stops you at the door with a ware you haven't paid for, till then it only goes back to its place
      - the talk window covers the merchant's face, their monocle and hat with it: the talk's camera or its window leaves it clear
      - its merchant turns after you while you carry one, now only their head does, as any npc's
      - it's shut at night (decided 2026-12-30, [shops.md](../design/shops.md#shut-at-night)): 1) a door that can be locked, and kept so with its chunk, 2) a key item
        that names its lock, 3) the merchant has their shop's and locks up at dusk, unlocks by day, 4) npcs find no way through a locked door they
        have no key to. Picking locks is for later
      - an npc picks what it wears itself, by what it sees an item is worth ([items.md](../design/items.md#worth)): merchants go for the
        dearest hat they can afford. With the shop's prices, both need an item's worth
      - it sells zoxballs, potions, gear and the rest, a kind rolled first so blocks don't fill it, a potion and a zoxball always there
      - decor for your home is a kind of its own there (furniture, rugs, paintings, clocks), new ones made as files turn up by themselves
11. [ ] [towns] the houses there are now, gone over for polish once the shop is in: each type shot by view_structure in and out, by day and
      night, what looks plain or wrong listed with its picture, then done a type at a time, what the shop does well (awning, wide
      windows, lamps, a sign) reused where it fits
      - the elder's house at night: its windows are dark from outside though it's lit inside
      - upper floors are bare, a table and a lamp: the shop's has a home's things (`build_shop_home`)
12. [ ] [blocks] new blocks made as node graph files, many small ones for the local model, a block a task: written as in
      [patterns/blocks.md](../patterns/blocks.md), its sheet and `view_block`'s `no faults` in the review. Eight tasks of two or three are
      queued (2026-12-29, blocks-*), their files go to the game as they land
      - Wanted for the houses: counter, shelf, display stand and register, awning,
        forge, bellows, grindstone, water trough, fence and gate, scarecrow, chair, wardrobe, rug, curtains, banner, fireplace, stove,
        candles, chandelier, clock, painting, herbs hung to dry
13. [ ] [bones] arms and legs moved by their muscles, as [animations.md](../design/animations.md) has it (both are in, 2026-12-29): ik asks for a turn and
      never writes a bone's, a push, a wall or a heavy thing shows in the limb. An arm first, then legs with their feet planted, then
      the pose phase is gone ([phases.md](../plans/phases.md#poses-as-forces-and-two-phases)), the hands after
      - to mend: 30 walking close by cost 2.6 ms a frame where it was 1.6 (one thread, release), 30 standing 2.4 for 1.8. On smooth ground a foot goes up to
        5 cm in, a planted one doesn't look that ground up. Walking crouched it slides 9 cm, a hard shove drags one 1.1 m, and at 10 fps one can land
        up to 23 cm off for a frame
      - a body keeps itself up by its muscles, nothing holds it from outside. Then a brain that learns to (item 1): it feels its tilt, its spin
        and its feet's weight, and asks its ankles, hips, arms and steps for more or less, rewarded for standing. Trained where it can fall
        over and over, beside the balance there is, which stays till the brain is better
      - hands, arms and legs touch the terrain's voxels, alive and dead: a dead one knows a flat floor under its body only, a living one what its
        hand reaches for only, so they go into steps and walls and lie on air over an edge. The contact pushes the limb as its muscles do
      - the body aims at where the ghost will be, not where it is (2026-12-29), so it feels quicker than now: its hand and head carried on at their
        speed as far ahead as the limb is late, measured on a punch and a reach by how late and how far past. After the legs, before any brain
        ([neurals.md](../plans/neurals.md#keeping-a-body-upright))
      - a death is good for a first pass (2026-12-29). Later, what the muscles haven't mended by then: knees and hips that fold as it goes down,
        fingers and feet that come to rest, no limb in the floor as it lands (`view_motion death`)
14. [ ] [textures] textures from graph files, for zixel first (2026-12-29): a texture's graph written by hand in a file as a block's is, by the
    same reader, the graphs in code stay. `view_texture` and `view_texture_graph` beside `view_block` and `view_item` (seeds in a row, tiled
    where it tiles, enlarged, its faults in words). Then
      - hair, a scarf and leaves have no test of their own
      - its character's look is agreed (2026-12-29): tall, anime like, hair and coat along curves that trail. Then idle and walk as texture groups
      - its character's sprite made by a graph in place of its own picture (character2.bmp), from parts with their seeds and colours. Its look
        is 2D anime with Dead Cells' feel (2026-12-29): tall and slim, big hair with locks, two flat tones and a dark outline, strong poses, hair and
        cloth coming after. In as files with joints, curves and hair ([patterns/textures.md](../patterns/textures.md)),
        it stands, walks, leaps, turns round and lands
      - its animation is worked on from recordings of play: a scripted walk, stop, turn, jump and land in a real world, as a clip and
        a strip, the same run each time so a change is seen beside the one before
      - zwarm's characters by the same flows ([flow.c](../../src/animations/com/flow.c))
      - place rules (`PlaceRules`, 2D tiles have them) for block3s, and trees and dungeons' tiles by them
15. [ ] [all] what's animated is a group with a child for each flow, its children the frames (2026-12-29), once item 14 has the shape:
      - [ ] [vodes] animated blocks: a group has any flows by name, in place of two links for off and on. A placed block keeps its flow, set as it's
        switched. Today `vode_animate_system` goes up to its chunk, terrain and realm each frame, asks an octree if it's on and searches the frames
      - [ ] [textures] water: its frames textures of a group, drawn and uploaded once, the liquid draws the one shown. Today they're one long
        array, a frame copied over and uploaded again each time (`texture_animate_system`)
      - [ ] [textures] cracks the same if it fits (their frames are drawn as a block is hit), then `TextureFrames` is gone
      - [ ] [animations] one system steps a flow, for textures and models alike
17. [ ] [npcs] a floating jelly, a slime's kin, its design in [animations.md](../design/animations.md#a-floating-jelly). Its body is in
      and one is in the main menu
      - [ ] where they live: caves, water's edge, forests at night. The game's realm has its kind, spawning nowhere
      - [ ] dead, its bell goes flat and its tentacles heap up under it
      - [ ] seen when its walker turns a corner: it slips out of view, and hurrying after them its tentacles stream out flat
      - [ ] a skill that stretches its tentacles out to reach someone: a grab and a sting
      - wings after it, for what truly flies
18. [ ] [turrets] a turret's smoke is faint: puffs that are bigger and grow. Its bullets and laser are in (2026-12-30)
19. [ ] [docs] (skills done, tried next by a laser) a how-to for each kind of new content, so one is made by following a page and not by reading the code
      - in howto/, a page a kind and a table of them at the top: what it's for, a file or code, its steps in order with the files they touch,
        a whole small one to copy, the tool that shows it and its check, when it's done
      - blocks have one ([patterns/blocks.md](../patterns/blocks.md)): it moves there. Then skills, items, turrets, npcs and monsters, houses,
        clothes, plants, quests, sounds
      - what a page can't say simply is a step to make simpler in the engine: a file in place of code, a tool in place of a look by eye
      - each is tried by a small task made from the page alone. What went wrong in it is put right in the page before the next
20. [ ] [pickups] items dropped by hand on touch and in VR (2026-12-29): the keyboard and gamepad have it
      ([pickups.md](../modules/pickups.md#dropping-by-hand)). Touch wants a picture and a place for a `TouchButton` whose
      click adds `KeyDown` to the drop action. VR has no d-pad, its one free button is B, which also closes windows
21. [ ] [networking] playing on a lan works (2026-12-29): tried between two machines it didn't
      - done: why it didn't, tests of several programs, chat, the players in the room on Tab ([done.md](done.md))
      - next: sharing like saving, a step at a time ([engine.md](engine.md#networking))
      - then what's dropped goes through the host, so one player gets it ([engine.md](engine.md#networking))
      - later: between two machines the host's room never showed in the list, not reproduced ([bugs.md](bugs.md))
      - [ ] two players under half a metre apart: the arm beside the other one lifts, and goes down as they part (seen 2026-12-30 from the host's side, not the landing pose, cause not known)
      - [ ] `name_label_level` crashed once in the open reload program, just after its system's query was edited (2026-12-30), and passed in a fresh one: whether a reload loses a system's context (`zox_system_ctx`)
22. [ ] [tests] a test of the whole game in a program kept open too (2026-12-29): a game is modules as the engine is, so a change is built alone and
      loaded there as well. Today bsh/tests/open.sh sends any test that isn't headless to a program of its own: only what changed is
      built, but it's linked and started again each time. To find out first is what stops a second open program, one with a window
25. [ ] [characters] an art pass on the people: a woman and a man, stylised, slim tapering limbs, a big rounded head, large eyes, hair in locks, one skin over
      the whole body. Both the same graph with other values, which genes run between later
      - from the inside out (decided 2026-12-30): a skeleton with the proportions of anime, then muscle, fat, skin, face and hair, each looked at alone
        ([art.md](../design/art.md#a-body-from-the-inside-out))
      - the shape comes right before hair (2026-12-30), with simple eyes, lips and ears on it to judge the head by: seen as plain grey clay with no suit on, smooth as a mannequin. Legs are apart from the crotch
        down, fat is a layer over all of it, thick and thin by place, its value plain to see from lean to heavy, and hips, shoulders and neck flow
      - hair is thinner than the first four styles (2026-12-30): about twice the locks at half the width, close to the head, tips long and curved, gaps in the fringe. Then tails combed up to
        their tie, a tie as an item, braids, his short hair, a small test. A lock is a bone each today, so one of 90 locks needs them grouped before the game (64 bones a body)
      - once the shape is right: clothes on it and their details, folds, seams and hems, and cloth that moves as they do ([clothes_fit.md](../plans/clothes_fit.md)), and its hair
      - its picture tool (`view_model`: soft shadows, a backdrop, a turn) is kept as a general one, for any block, item or creature, and for posts and the store page
      - he has broader shoulders and short hair, she carries more fat at the hips, thighs and chest and has longer hair. Fat and muscle are inputs of both
      - a silhouette tool first: any figure in flat black from four sides, several values in a row, and the shape's worked on by it before anything's drawn on it
      - proportions, then head, hands and hair, then a turnover at depth 9 on a gradient backdrop, for posting and to judge the shapes by, then how they read at Block Res 4 to 6
      - depth 9 is right for muscles and sculpting (2026-12-30). Depth 10 is tried once on the finished shape, the same picture beside it at 9, with its memory and time
      - she's about nine tenths there (2026-12-30): her head and chest are furthest off, the rest is touch ups. He needs more, slimmer and less of a wedge
      - after her head (2026-12-30): her face is right and isn't touched, other eye styles come later as shapes to pick from. Softer calves that follow the leg and aren't blocky, feet shaped as feet, a rounder seat that hangs a little with a crease under it, forearms
        a little thicker from the bone, a smoother arm line, breasts less full on top and at the outside so they hang as naturally as the reference's, and waist to hips as the reference has it from the side and three quarters (`view_model --silhouette --over`)
      - a film of the layers in one turn, bones, muscle, fat, then skin, each growing over the one before, made again after each change (`view_model`)
      - brush strokes on the finished skin (2026-12-30): a node that draws a soft or a sharp line on it, raised or pressed in, for a fold under the seat or the chest, a jaw line,
        an arm's own edge. The skin smooths over whatever is under it, so no strand or pad shows as a crease
      - the picture tool also draws a model smooth, as marching cubes would, beside its voxels: a shape is judged without their steps
      - her next round (2026-12-30): full round cheeks and no hollow under the cheekbone, an even layer of fat round the thighs, the gap under an arm up to its joint
        with no skin stretched across it, and her back as it is without strokes
      - her silhouette matches the reference within 1 in a hundred of her height (2026-12-30), but the ribs under the arm. Left inside it: the hip starts with a shelf, the chest
        reads as one mass, a groove down the inner thigh, cheeks full and low
      - the three hardest areas come first (2026-12-30), measured on the surface against the reference (view_model --spot, how much of each lies within 0.5 of a hundredth of her
        height): pelvis and seat 64 to 75, the chest 35 to 42, the face 56 to 71. The goal is 85 each. Muscles, fat and skin shown next to each other
      - the first two bodies are named Eve and Adam (eve.graph, adam.graph with their layers, today woman and man), renamed once her pelvis is in
      - which way the surface faces counts before where it lies (view_model --spot draws both): a seat nearly in place still looks wrong when it goes into the thighs and hips
        wrongly. Ways to get there sooner: a clay buildup stroke (fills up to a flat level along a muscle, where today's stroke only raises or presses), and a fit that nudges
        every number, sees what it moves on the surface and solves for them. Only broad shapes, the reference itself is never copied
      - better ways to build flesh, from how sculptors and film tools do it (2026-12-30): a band, where skin is tied down and fat is full on both sides (under a seat, a breast, a
        belly: the fold isn't the muscle's edge, which runs across it at an angle), a fascia, one tight wrap round the muscles before fat goes on so their edges don't show through,
        and big shapes compared before small ones, both smoothed a lot first. Later: blends that don't bulge where two forms meet. All of it is in [sculpting.md](../research/sculpting.md)
      - what's still off on Eve (2026-12-30), after her pelvis: the neck's angle (it leans forward), the back (too full at its sides, hollow between the shoulder blades), breasts as
        teardrops with their weight low, a rounder seat, a sharper straighter line down the hips, forearms and wrists with softer boundaries, rough places in the fat, the eyes'
        shape, the side of the head and round the ears
      - Eve's shape is to be as good as the reference's, and nothing else before it. Once it is, other proportions are tried on the same layers (short, tall, broad, heavy): the
        shapes have to hold, as bones, muscles, fat and skin work the same way on every humanoid
      - then the flesh nodes' pins by doc/patterns/nodes.md: they brought about 69 pin tags of their own where shared roles or PinA, PinB with a name would do
      - body graphs for any living thing: today bones are a person's words (hips, thigh) from one skeleton node, and some pins are a person's alone (bust, fat_low, jaw, hips_at).
        Bones as lines of a graph with names of their own, then a wolf, a jellyfish and a person are the same nodes with other lines. Once her shape is right, before more races
      - muscles before fat (2026-12-30): groups that read apart, thighs too, and contours round them. A skin sinks where groups meet by itself (`crease`). The reference stays
        beside every step, people are fussy about people: hers has few strong contours and hardly a line on the thighs
      - before they go in the game, how long a body takes to make: 29 s on one thread at depth 8 (Block Res 5) without its crease, 34 with (2026-12-30). Most is each limb
        settling by itself (`skin_limbs`, `skin_settle` in src/models/flesh/fun/skin.c). Measure depth 7 too, what the game starts at
      - muscle and fat are matched to the reference first, each layer from four sides with the reference under them in one sheet, then the skin only wraps them
        (2026-12-30). The fat has to reach everywhere: today there's none above the knees, on shins, shoulders, neck and the upper chest, and the skin's file makes up for it
      - a skin smooths only where it's told: a little all over, more by place. Smoothed all the same it wipes out what muscle and fat built up
      - checked against pictures and meshes found for it, ours laid over them, then a few races and monsters the same way
      - what sets one apart is chosen by genes and gear, a list of each that anything goes with: hair short, long, tied, in tails or braids, fringes,
        earrings and collars as gear. Ears aren't among them: their shape is what a race is known by, round for the main one
      - after it, on its own word: into the game, and clothes on them. The part system stays as it is ([parts.md](../modules/parts.md)), this only gives it new models: a body is made
        whole and cut at its bones into the same 17 parts, as each voxel knows its bone (`BoneNode`). The neck goes with the head, the waist with chest or hips. Its slots' places are
        set to the new shapes, and the parts put together are the whole again, voxel for voxel (the first test)
      - next, once the shapes are right (2026-12-30): the light on them in the game nearer to the picture tool's (soft shadows, dark where things meet, light bounced off what's near), and
        how they move: weight, a lean into a turn, hands and head that follow, on the new bodies' own muscles and joints ([animations.md](../design/animations.md))
24. [ ] [genetics] everyone near you grown from their own genes, a byte a property, the body first ([genetics.md](../design/genetics.md), agreed 2026-12-30):
      - [ ] modifier genes: one that moves the ranges of others, a list of them one after the other. A woman's and a man's first, with the ranges the art pass finds, then a race's, age, and what
        one's turned into (a ghoul). `gene_narrow` does it for a whole kind today, this is for each one born
      villagers, then families, then the wolves of 23
      - what one was turned into, a child's genes and a creator's go by `genome_give` ([genetics.md](../modules/genetics.md#a-seeds-genes-and-given-ones)), and modifier genes can be children of a genome
      - [ ] heights that gather round a middle, women's 160 cm and men's 180 (2026-12-30, the ranges are in the design page). A gene's first byte is any of its part alike now
        (`gene_from_seed`), all people 150 to 180. With the modifier gene of a woman and a man, and doorways looked at for a man of 190 in a hat
      - bodies at both ends of their genes, and mixed ones, are walked and shoved bare as `locomotion` and `balance_shoved` do: one that can't
        walk narrows that gene. Four legs by the same tests, with the wolf
23. [ ] [npcs] wolves, soon: the first body on four legs in the game, after arms and legs by muscles are in, which it walks by
      - a four legged skeleton: hips and a chest on a level spine, a neck, a head with a muzzle and ears, a tail, paws. Its parts are drawn by graphs as a
        person's are, fur from the realm's theme. The bones walk, turn and are shoved on four legs already, bare (tst locomotion, balance_shoved)
      - its design first, in animations.md. Proposed: a trot, a run, a bite, a howl and lying down
      - proposed: monsters of the wild, in a pack that keeps together, on open and cold ground by the heat map ([navi.md](../modules/navi.md)). Its loot, voice and zoxball
26. [ ] [reload] game code loaded again while it runs, on windows itself (2026-12-31, another time): only through wsl today (`bash bsh/reload.sh --wsl`).
      Its steps: [dynamic_modules.md](../plans/dynamic_modules.md) step 8
27. [ ] [levels] graphs that reload in realtime (2026-12-31): a level's file saved, the open game has it ([engine.md](engine.md), Tools)
      - 2027-01-01: builds do, in a debug build (`builder_reload`, src/builder/sys/watch.c). Left: a level's own lines, textures, and builds with solid boxes someone stands on
28. [ ] [bones] a fallen body never got up, in zoxel and zoles (2026-12-31): kneeling, a foot wasn't where it's to stand, so it lay down and tried the
      same again for good. After a try that fails it's turned upright now (`capsule_rises`). Left of it:
      - a capsule body's legs are too short for it: its first try fails each time, 2 seconds lost
      - zoxel's people looked at in the game, and what hinders theirs
30. [ ] [tests] to verify, changed on 2026-12-31 with only their own tests run: the suites of bones, portals, levels, builder, senses, ai, turrets and
      controllers, and lint. What changed: getting up, a flung body faces out of a wall portal, no outlines in a portal with Post Processing off,
      senses stop at solid boxes, an npc's portal aim, the first person eye stops before a solid box
31. [ ] [models] Zeland's trees and rocks as node graphs (2026-12-31, later, not begun), on the builder and `models/poly` as the cake and the desk are
  ([poly_models.md](../plans/poly_models.md)): `rock_generate` and `tree_generate` (src/models/poly/fun) become files of `res/graphs/poly`
    - they look the same: the same rocks and the three kinds of tree (`tree_fir`, `tree_broad`, `tree_tall`), a picture of each before and after
    - the same values are given: a rock's seed, box and moss, a tree's seed and all of its `tree_form`
    - Zeland's side stays as it is: `rocks.c` and `trees.c` (its src/eve) place them on its ground by a seed, what's solid of them, felling, and how
      many triangles and milliseconds a chunk of them takes
    - the builder first needs: a seed in a graph that lines draw numbers from, a colour a face, and a mesh made once and shared by those alike
29. [ ] [neurals] getting up by a neural net (2026-12-31, later), for better looking motion: `balance_rises` says what it has to do for every kind of
      body, the way there is now stays for when it can't ([neurals.md](../plans/neurals.md))
32. [ ] [nodes] a check of every nodegraph file, headless (2027-01-01): `bash bsh/tool.sh check_graphs [<folder or file>..]`, for a project to know what an engine
      upgrade asks of its files before it runs:
      - every `.graph` of a game and of the engine read, all kinds of them: a line, a pin or a value nothing takes, a file that isn't there, what a wire
        can't carry. Each said with its file and line, and the exit code 1 with any, for CI and a commit's hook
      - then run without a window: a node that refuses its inputs, a build that places nothing
      - warnings: faces that lie on each other and would flicker (`builder_overlaps_said`, src/builder/ins/build.c, is there), a value or a name nothing reads
      - 2027-01-01: a level's whole is asked for those faces by zoles' `zoles_level` (`builder_overlaps_there`)
      - what a file was written for: names that changed in the engine listed with what they are now, so a file can be told, and later rewritten, from old to new
33. [ ] [rendering] studio pictures (2027-01-01, later): `view_poly --studio`, a picture that takes the time it needs, to show a model off
      - soft shadows, light bounced off what's beside it, a lamp or three and a plain backdrop, many samples a pixel, and no hurry
      - its own renderer over a model's triangles (src/builder/fun/balls.c finds what a line hits already), or the game's with each frame's light a little moved
        and all of them added up: the second is less to write, and glass and glow come with it
      - an option of the tool: the game's own light stays as it is
34. [ ] [tests] lint finds every wait on a frame count (2027-01-01): `waits` missed `return done && zox_tst_poly_frames > 8` in poly_graphs and
      found `zox_tst_door_frames > 20` in level_door. Any counter a ready function adds to and then compares, whatever its name or how small, with a
      line of each kind in its own test

## 0.4 Play test 2026-12-29
1. [ ] [saves] leaving a game says "Your character could not be saved": why the save fails (its log line first). A leave now
      saves first and says so on a saving screen (Cancel, and once it fails why, with Back and Leave without saving), so the error text
      the screen shows is the one to read. One cause is found and fixed (a portal open as a build without logs saves, [done.md](done.md)): whether it was this one
      is known once a leave fails again, the screen and the log now name what stopped it
4. [ ] [bones] hands stay flat open as a character walks ([characters.md](characters.md), Hands)
6. [ ] [xr] your own hat and head, as the eyes come close: a part they're in isn't drawn, at once. Good for now (2026-12-30): tried in a headset in the first
      week of January, and only if it needs polish then, a fade that starts as the brim comes near, by the same dots a body streams in with
7. [ ] [models] outlines follow the settings (2026-12-30), both parts looked at together, as one run of a model's graph draws its lines:
      - Outlines changed only shows on what's made after: the lines are baked into a block's model as its graph runs (`block_draw_outline`,
        src/models/nod/outline.c). The models already there run their graphs again, as Block Res has them do (src/models/ins/refine.c)
      - Block Res changed, the models made again have no outlines. The cause isn't known: the graph runs its outline step again there, so look at
        what's drawn after it first (a lod's mesh, a solid block's baked faces) with a picture before and after, at each Outlines step
9. [ ] [rendering] the outline pass and see through drawing don't fit together (the jelly over a vine's lines, 2026-12-30): not the jelly's model, nor the lines baked
      into blocks. Read in the code, not run: the lines are drawn over the finished picture (`outline()`, render_texture_rgb.frag) from a mask that keeps
      one model a pixel (doc/features/outlines.md), and the jelly writes it as a solid does. So it takes the place of what's seen through it, whose lines stop
      at its edge, and its own are as dark as a solid's. Wanted: lines behind it seen through it, its own fainter by how see through it is. The way
      picked (2026-12-30): solid things' lines drawn first, then what's see through blended over them, its own lines blended by how see through it is.
      One fix for all that's see through, slimes as well as the jelly, by how it's drawn and not by what it is.
      The steps and the cost on both backends written down first
11. [ ] [blocks] small models that are square boxes and shouldn't be look the same at Block Res 4, 5 and 6 (2026-12-30): lamps, posts, legs of tables and chairs,
      made round as the torch is now (`block_graph_round`, [blocks.md](../patterns/blocks.md))
## 0.5 Quest play test 2026-12-21
1. [ ] [xr] the stat pane on the left wrist: its transforms broken on the Quest (fine in the simulator), smaller
      - 12-21 fixed in the simulator (31ee863b3): full stats hide their bars, the pane drew 4x larger (its metres
        per pixel kept now) and hidden bars drew whole (3D meshes ignore scale); tst xr_wrist_stats checks both.
        Next: seen on the headset
2. [ ] [xr] start on the left controller's menu button: pauses and resumes in the simulator, an input
      only, no label (2026-12-22). The simple controller's bindings now suggested before the touch's: after it, a Quest 2
      was reported to take the simple ones, and menu to fire on Y too. Next: menu and Y pressed on the headset, the log's
      "hand's profile" lines should name oculus/touch_controller
3. [ ] [xr] the dialogue's size and place, checked on the headset (capped like the menus now)
6. [ ] [ui] a 3D window on a bone as an engine feature and test, not xr_wrist_stats (2026-12-21: wrist
      stats shouldn't be a test, a bone ui3 window should; xr_wrist_stats flaked on CI, 36 to 36 pixels): 1) a module
      test in src/ui/canvas3: a window following a bone entity (FollowTargetLink, FollowOffset), at its offset as
      the bone moves and turns, its metres per pixel kept as its content shrinks; 2) xr/fun/wrist.c placing the pane
      through that path, not its own; 3) xr_wrist_stats out once both hold
7. [ ] [android] black screen and a frozen phone on return from Home (a phone, 2026-12-21), while
      gpu_restore_android passed on the emulator: it only counts gpu links 10 frames after, on the menu. 1) restore
      smoke tests per material on desktop vulkan (no game: render_smoke's fixture, one material each): the time to
      the first drawn frame, the slowest frame while restoring, the screen after like the one before; 2) the cause
      (restoring everything in one frame? the swapchain?) fixed; 3) gpu_restore_android on the phone. First lead (desktop vulkan, gpu_restore_game,
      2026-12-21): the restore took ~8.6s to frames restored (4394 buffers, 170 textures, 173 programs) and left
      1224 meshes drawing where 679 drew before: hidden or far meshes restored too

## 0.6 Started and left open (looked back over 2026-12-23)
In work ones are in [doing.md](doing.md): far regions unloading then continents, sounds, the next inputs steps.
1. [ ] [terrains] far regions unload, a margin past the window: today they stay once spawned ([world.md](world.md) Regions).
      A region holding changes stays
2. [ ] [terrains] continents, 32 x 32 regions each (a setting), one more level on the stream queue
      ([world_simulation.md](../plans/world_simulation.md) Levels), after 1
3. [ ] [saves] a saved chunk holds the realm's time it was left at, so a load knows how long to fast forward. Only edited
      chunks save today: the rest need a stamp as they unload
4. [ ] [regions] a region's height and biome maps beside its climate's
5. [ ] [biomes] worlds look alike: seeds 2, 3, 5 and 9 have the same biome shapes shifted (`bash bsh/tool.sh maps --seeds
      1-12`). Drawn again with the noise fix, then the cause if they still do
6. [ ] [heights] the jungle's heights make a regular diagonal grid of small dips
7. [ ] [towns] roads in pieces: seed 666 leaves out 43% of its links, 343 pieces, the largest joining 8% of its towns. Waits
      on whether roads grow by history ([highways.md](../plans/highways.md)); by region is parked on branch highways
8. [ ] [sounds] [sounds.md](../plans/sounds.md) steps left: the length made ahead from recent frame times, noise vibrato and
      breath while playing (5), old and new instruments compared by pitch and loudness (6), voices (7). The main menu's
      theme still generates by the old functions
9. [ ] [xr] leave a game to the menu, start another: the camera's offset was read after it was removed (fixed with the
      spawn path), never tried on the headset or by a test
11. [ ] [tools] the maps tool's step costs by lod: a span only times a whole system. `--chunks` over 3 x 3 regions passed its
      600s once, on a busy machine: see if it does on a quiet one
12. [ ] [tools] disk: and/ holds 7 GB of Android builds, which are old. obj/ clears its own now (2026-12-23, 18 to 5 GB)
13. [ ] [git] old branches: which hold work master hasn't (settings-reset and the squashed ones look landed), then dropped

## 1. CI green
1. [ ] [tests] a check for tests no suite runs: the full suite leaves headless tests and verified modules' app tests to
      their module's build, one under #ifndef zox_module_universe is in neither. From the runner's own lists (bsh/tst.sh
      list_tsts), a scan of the source can't tell a test's kind (tried 2026-12-23). None now but a stress test

## 2. XR wrap up
2. [ ] [xr] blank icons: every icon draws in the simulator (tst xr_icons, GL and Vulkan), the Quest checked at the
      end; the 7th tab is the action bar's own (lit while it's shown, no window), kept as doc/design/ui.md says
3. [ ] [xr] the Vulkan build: its eyes upright (done 2026-12-16, the eye pass flipped), its fps against GL, the battery watched (doc/howto/playtest.md)
4. [ ] [xr] one game window open at a time: taskbar_close_others already closes the rest (tst xr_one_window
      passes); check on the headset which path opened two (the direct ActiveState writes only sync toggles). One path fixed
      2026-12-23: a window closed by resume or death left its frame on, and the next opening opened it again
## 3. Test fixes
8. [ ] [tests] shorter tests. From CI 2026-12-23: 53 minutes in all one after the other, 33 of them the 87 tests over 10s
      (750 module tests 15.2 minutes, 196 game tests 34.3). Every test over 10s is reviewed for a smaller fixture or shorter
      waits (queued 2026-12-24, 31 tasks), then the ones over 5s (queued 2026-12-25, 33 reports: shorten, manual, tool
      or keep). The end goal, later: the module tests under 10 minutes, so
      Codeberg can run them too (it only builds today)
5. [ ] [tests] render tests' windows: each the smallest its checks need (zox_tst_set_args "--window WxH", app arg
      --window), screenshots 0.73 GB in tst/ (block_vox_graphs, font_glyphs_fill, hdr_bloom, hdr_target, xr_eyes, the
      post processing toggles most); doc/howto/tests.md's render tests section says how
7. [ ] [tests] tests use their own cameras, the game camera spawns only in a game: one behind a test's view still
      draws the whole land (perf_terrain drew it twice, zox_tst_views_only only hides its view); perf_terrain uses
      the game camera till then, back to its own view after
## 4. Bugs
6. [ ] [xr] the options window about 90% of an eye's width on the Quest (62% in the simulator, half to 60% wanted:
      doc/design/ui.md); why the headset's differs
      - 12-21: capped at 35-40% (886c69641), level with the eyes; the Quest play test showed it ~30% wide, all in
        view. Next: the dialogue's on the headset (0.5's 3)
## 5. Features in work
## 5b. Content in work
## 6. Plans and audits
8. [ ] [tests] stress tests on fixture blocks (no game data), a stress kind (tst.sh stress), perf_stream_game. The kind is there already
      (zox_tst_set_stress), what is missing is a many chunks load on world_only and vox_blocks
10. [ ] [profile] the fps pass at far 8, 16 (the game's setting) and 24 against 11-20, each profiled
      (doc/howto/profiling.md)
      - 12-21: idle at far 8 is pixel bound (1280x720 481 fps, 320x180 830, the baseline's 834): --nooutlines alone
        770, --nobloom 611, yet outlines and bloom both off 526 and --nohdr 529 (a toggle's other path? unsettled).
        Parked for the Quest's lowest lows; the outlines pass first when picked up

## 7. Tidy (after the build work)
## Quest playtest notes 2026-12-14
- punch animates (the skill), the ghost arms stay with your real hands as the skeleton's swing moves away
- npcs outside towns: a saved settings.cfg keeps its old Npc Range 1, set it to 2 on the headset to try it
- the calibration scene is in next.md (xr body calibration); 3D huds over the closing lids (only the load ui over
  them) later
