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
| brains that think less often and share weights, measured with 10,000 | 0.3 item 1 | a proposal for getting home and staying upright |
| graph files for blocks and items, their viewers | 0.3 item 12 | new blocks, one a task, and turret shots, by the local model |
| the last 25 systems off the main thread, one at a time by the local model | 0.3 item 9 | fewer phases, one at a time once arms and legs are in |
| getting out of bed with a gamepad | 0.4 | why saves fail and why a continued character waits for its chunks |
| arms and legs moved by their muscles | 0.3 item 13 | the pose phase out, then fingers that curl |
| clothes that fit the body, no tearing in motion first | 0.3 item 0 | shirts, vests and shorts, step 2 of its [plan](../plans/clothes_fit.md) |
| texture graphs from files, zixel's tiles and its character's sprite | 0.3 item 14 | better idle and walk from recordings of play, simple trees behind, then zwarm's |

## Paused
Begun, nobody on them now.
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
