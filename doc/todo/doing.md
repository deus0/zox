# Doing

Work running or queued now, and who has it. Finished items go to [done.md](done.md); the list behind them is
[current.md](current.md). The local model queue: `bash ~/projects/zoxai/bsh/status.sh`.

## Local model queue (zoxai)
Every task taken from a doc/todo file, its file named (decided 2026-12-22); done ones go to done.md.
| task | item | state |
|---|---|---|
| about 100 small ones: test windows, first tests, duplicates, fixes, module pages | [refactors.md](refactors.md) | queued 2026-12-24 |
| inputs, one action layer | [inputs.md](../plans/inputs.md) | steps 1 to 6.4 landed (2026-12-23), 7 and 10 agreed, their core change shown first |

## Workers
One line each, its next step named. One that stops with work left has it handed on the same day, or moves to Paused.
| work | item | next |
|---|---|---|
| npcs' ways and brains: home at dusk through doors, going round each other on the way and as they wander are in. A brain that keeps a body upright was tried on a pendulum and lost to today's rule. The one view of what an npc is up to is in (the neurals worker) | 0.3 item 2 | rests (2026-12-30). Feet as physics are in to step 3 and getting up by its own limbs too ([feet.md](../plans/feet.md)). Next, step 4, legs that walk by themselves |
| new blocks from graph files, one a task, by the local model | 0.3 item 12 | more of them |
| the last systems off the main thread by the local model, fewer phases beside it (14, from 20) | 0.3 item 9 | poses in the update |
| an art pass on the people, a woman and a man as a base for the genes | 0.3 item 25 | Eve to the peak first, 95 in a hundred and more of the reference at each spot, then genes change proportions (2026-12-30). Her face is at its peak and stays as it is, abs and shoulders too. Next pelvis and seat again, a lower waist and hips, breasts that hang, calves, feet, then Adam. Then the layers film and clothes |
| unlimited blocks ([unlimited_blocks.md](../plans/unlimited_blocks.md)): steps 1 to 6 of 11 are in, a chunk lists the blocks it holds and its voxels are a byte (2026-12-30) | [next.md](next.md) | the small nodes (steps 10 and 11) are being built in three commits, speed measured before and after each: links to a hash table on their chunk (built and read), everyone reads by value (begun), the new node. They land together, as the first alone makes a chunk a little bigger. Then files |
| clothes that fit the body that wears them ([clothes_fit.md](../plans/clothes_fit.md)) | 0.3 item 0 | rests (2026-12-30): steps 1 and 2 are in, cloth that falls, folds and garments as files. Goes on when the new bodies are in the game |

## Paused
Begun, nobody on them now.
- genes ([current.md](current.md) 0.3 item 24): height, build, arms, skin and faces are in. The rest of the body, then families and wolves, after clothes that fit and feet
- the floating jelly ([current.md](current.md) 0.3 item 17): its body floats in the main menu. Next where they live, then its skills, a grab and a sting
- arms and legs by their muscles ([current.md](current.md) 0.3 item 13): both are in. Next what they cost, feet on smooth ground, balance by the muscles, then
  first person and VR bodies a little ahead of the hands, the pose phase out, fingers that curl
- playing together ([net_sync.md](../plans/net_sync.md)): the sharing plan is in, and who takes a room over saves it. Next an arm that lifts beside another player, then a server of our own
- once the look of the people is right (2026-12-30), a worker takes the towns and houses, how a town is laid out first, in drawings: the smithy, farmhouse and guard tower, the houses' polish and a more natural town layout. Shops ([current.md](current.md) 0.3 item 10): buying is in. Next selling, the stop at the door, then the smithy, farmhouse and guard tower, the houses' polish
- saves: a game that ends without the saving state ([bugs.md](bugs.md)), ending the whole game first, then a coop player leaving and the program quitting
- texture graphs from files ([current.md](current.md) 0.3 item 14): zixel's tiles, trees and character are in, zwarm's tiles and character next
- the frame's merges: places and matrices in one phase, billboards after the one wait
- biomes ([refactors.md](refactors.md) Blocks): their node graphs from the seed too. How they work now: [biomes.md](../features/biomes.md)
- sounds (doc/plans/sounds.md): the length made ahead from how long recent frames took (100ms at least, about 500 at most: less work in
  play, no gaps while a world loads), then step 5, noise, vibrato and breath as effects on a playing sound
- roads and highways ([world.md](world.md) Towns): ways compared ([highways.md](../plans/highways.md)), waiting on whether they grow in a
  simulated world. The maps tool shows what regions planned
- a body's combine made cheaper (the bone flood as a cellular automaton), then split across frames if it halves
  it: [model_grids.md](../plans/model_grids.md) goal 4
- zoxai: the speed bench and research (its doc/research), the slot scheduler

## Next up
- races and body types, then character creation ([next.md](next.md))
- test_windows goals 3-4, player_shirt goal 2, tests_tidy goal 4: once their earlier goal is in
- the Quest walk's lowest lows after the combine (tst/vr/perf_walk.txt)
