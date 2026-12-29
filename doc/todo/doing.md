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
| npcs' ways: the search over the heat map is in and critters stray off the roads. On villagers now, home at dusk along the roads and in at their door (the neurals worker) | 0.3 item 2 | the two brains' experiments, one view of what an npc is up to that grows with each |
| new blocks from graph files, one a task, and turret shots (bullet, smoke, laser), by the local model | 0.3 items 12 and 18 | the rarest metals' turrets shoot the laser |
| the last systems off the main thread by the local model, fewer phases beside it (15 of 20 tried on a branch) | 0.3 item 9 | the other phases of step 1, landed once arms and legs are in |
| playing together, the sharing plan ([net_sync.md](../plans/net_sync.md)): chat, the players' list and step 1 are in. Step 2 too, saves and sharing use one tree code in `src/_/trees`. On step 3 now, a tree that comes, changes and goes | 0.3 item 21 | step 4, near, then small packets and npcs |
| arms and legs moved by their muscles: both work, landing (2026-12-29) | 0.3 item 13 | nobody on what's next: its cost brought down (2.6 ms a frame for 30 walking, 1.6 before), feet on smooth ground, balance by the muscles, first person and VR bodies a little ahead of the hands, the pose phase out, fingers that curl |
| a floating jelly for the main menu, its body first (starts 2026-12-29 at 20:00) | 0.3 item 17 | its skills, a grab and a sting |
| unlimited blocks: the plan is written ([unlimited_blocks.md](../plans/unlimited_blocks.md)), a yes to it is waited for | [next.md](next.md) | its step 1, tables as long as the realm has blocks |

## Paused
Begun, nobody on them now.
- shops ([current.md](current.md) 0.3 item 10): buying is in. Next selling, the stop at the door, then the smithy, farmhouse and guard tower, the houses' polish
- saves: a game that ends without the saving state ([bugs.md](bugs.md)), ending the whole game first, then a coop player leaving and the program quitting
- clothes grown to fit each body ([current.md](current.md) 0.3 item 0): nothing tears in motion any more, the fit's six steps are next ([plan](../plans/clothes_fit.md))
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
- wolves ([current.md](current.md) 0.3 item 23), once arms and legs are in
- races and body types, then character creation ([next.md](next.md))
- test_windows goals 3-4, player_shirt goal 2, tests_tidy goal 4: once their earlier goal is in
- the Quest walk's lowest lows after the combine (tst/vr/perf_walk.txt)
