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
| shops: stock on the shelves, then buying from the merchant | [current.md](current.md) 0.3 item 10 | selling, the stop at the door, then the smithy, farmhouse and guard tower, then the houses' polish |
| a NaviOctree a chunk, one heat map for every npc: the octree, its heat painted on the ground, critters going by it (the neurals worker) | 0.3 item 2 | the search and its ways home, the two brains' experiments, one view of what an npc is up to that grows with each |
| graph files for blocks and items, their viewers | 0.3 item 12 | new blocks, one a task, and turret shots, by the local model |
| the last systems off the main thread by the local model, fewer phases beside it (15 of 20 tried on a branch) | 0.3 item 9 | the other phases of step 1, landed once arms and legs are in |
| items dropped by hand, a dropper link and cooldowns, so players trade | 0.3 item 20 | dropped items through the host, once the lan works |
| playing together: chat, who is in the room, then the sharing plan step by step (agreed 2026-12-29), npcs its sixth | 0.3 item 21 | combat and items from the host ([engine.md](engine.md#networking)) |
| saves kept: why a character is not saved on leaving, why a continued one waits for its chunks | 0.4 items 0 and 1 | a game that ends without the saving state ([bugs.md](bugs.md)) |
| arms and legs moved by their muscles | 0.3 item 13 | the pose phase out, then fingers that curl |

## Paused
Begun, nobody on them now.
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
- test_windows goals 3-4, player_shirt goal 2, tests_tidy goal 4: once their earlier goal is in
- the Quest walk's lowest lows after the combine (tst/vr/perf_walk.txt)
